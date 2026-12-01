/*
 * This file is part of the Synthstrom Audible Deluge Firmware.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "gui/colour/colour.h"
#include "gui/ui/sound_editor.h"
#include "gui/ui/ui.h"
#include "gui/views/arranger_view.h"
#include "gui/views/composition_timing.h"
#include "gui/views/instrument_clip_view.h"
#include "gui/views/view.h"
#include "hid/buttons.h"
#include "hid/display/display.h"
#include "hid/led/pad_leds.h"
#include "model/action/action_logger.h"
#include "model/clip/clip_instance.h"
#include "model/clip/instrument_clip.h"
#include "model/instrument/non_audio_instrument.h"
#include "model/model_stack.h"
#include "model/note/note.h"
#include "model/note/note_row.h"
#include "model/song/song.h"
#include "playback/mode/arrangement.h"
#include "playback/playback_handler.h"
#include "processing/engines/audio_engine.h"
#include "util/d_stringbuf.h"
#include <algorithm>
#include <array>
#include <cstdio>

namespace {

bool isPitchedPart(Clip* clip) {
	return clip && clip->type == ClipType::INSTRUMENT && clip->loopLength > 0
	       && (clip->output->type == OutputType::SYNTH || clip->output->type == OutputType::MIDI_OUT);
}

ClipInstance* instanceAt(Output* output, int32_t tick) {
	auto& instances = output->clipInstances;
	auto* instance = instances.getElement(instances.search(tick + 1, LESS));
	return instance && tick - instance->pos < instance->length ? instance : nullptr;
}

Clip* sessionPart(Output* output, uint8_t section) {
	Clip* first = nullptr;
	auto& clips = currentSong->sessionClips;
	for (int32_t i = 0; i < clips.getNumElements(); ++i) {
		auto* clip = clips.getClipAtIndex(i);
		if (clip->output == output && clip->section == section && clip->launchStyle != LaunchStyle::FILL) {
			if (clip == output->getActiveClip()) {
				return clip;
			}
			if (!first) {
				first = clip;
			}
		}
	}
	return first;
}

bool playsBackward(SequenceDirection direction, int32_t repeat) {
	return direction == SequenceDirection::REVERSE || (direction == SequenceDirection::PINGPONG && repeat % 2);
}

// Return 2 for a note head, 1 for a continuation, and 0 for an empty interval.
int32_t forwardCoverage(NoteRow& row, int32_t first, int32_t end, int32_t length, bool tails, bool wrap) {
	int32_t i = row.notes.search(first, GREATER_OR_EQUAL);
	auto* next = row.notes.getElement(i);
	if (next && next->pos < end) {
		return 2;
	}
	auto* prior = row.notes.getElement(i - 1);
	if (prior) {
		return static_cast<int64_t>(prior->pos) + prior->length > first
		               && NoteRow::noteHasTail(prior, tails, currentSong)
		           ? 1
		           : 0;
	}
	auto* last = row.notes.getLast();
	return wrap && static_cast<int64_t>(last->pos) + last->length > static_cast<int64_t>(first) + length
	               && NoteRow::noteHasTail(last, tails, currentSong)
	           ? 1
	           : 0;
}

int32_t backwardCoverage(NoteRow& row, int32_t first, int32_t end, int32_t length, bool tails) {
	if (!tails) {
		// Backward one-shots trigger at their reflected start. A lock can give an individual
		// note a tail, in which case it instead triggers at its reflected end below.
		int32_t firstPos = std::max<int32_t>(1, length - end + 1);
		int32_t endPos = length - std::max<int32_t>(first, 1) + 1;
		const auto* atZero = row.notes.getElement(0);
		if (!first && atZero->pos == 0 && !NoteRow::noteHasTail(atZero, false, currentSong)) {
			return 2;
		}
		for (int32_t i = row.notes.search(firstPos, GREATER_OR_EQUAL); i < row.notes.getNumElements(); ++i) {
			const auto* note = row.notes.getElement(i);
			if (note->pos >= endPos) {
				break;
			}
			if (!NoteRow::noteHasTail(note, false, currentSong)) {
				return 2;
			}
		}
	}

	int32_t sourceFirst = length - end;
	int32_t sourceEnd = length - first;
	int32_t index = row.notes.search(sourceEnd, LESS);
	auto* note = row.notes.getElement(index);
	int32_t coverage = 0;
	if (note) {
		int64_t noteEnd = static_cast<int64_t>(note->pos) + note->length;
		if (noteEnd > sourceFirst && NoteRow::noteHasTail(note, tails, currentSong)) {
			if (noteEnd <= sourceEnd) {
				return 2;
			}
			coverage = 1;
			// This note is already sounding at the start of the square. An earlier note may start inside it.
			auto* earlier = row.notes.getElement(index - 1);
			if (earlier && static_cast<int64_t>(earlier->pos) + earlier->length > sourceFirst
			    && NoteRow::noteHasTail(earlier, tails, currentSong)) {
				return 2;
			}
		}
	}

	// A note extending past the forward loop boundary starts partway through a reverse pass.
	auto* last = row.notes.getLast();
	int64_t overshoot = static_cast<int64_t>(last->pos) + last->length - length;
	if (overshoot > sourceFirst && NoteRow::noteHasTail(last, tails, currentSong)) {
		return overshoot <= sourceEnd ? 2 : 1;
	}
	return coverage;
}

int32_t ghostCoverage(NoteRow& row, int32_t first, int32_t end, int32_t length, SequenceDirection direction,
                      bool tails) {
	int32_t coverage = 0;
	while (first < end) {
		int32_t repeat = first / length;
		int32_t phase = first % length;
		int32_t width = std::min(end - first, length - phase);
		if (width == length) {
			return 2;
		}

		int32_t strength = playsBackward(direction, repeat)
		                       ? backwardCoverage(row, phase, phase + width, length, tails)
		                       : forwardCoverage(row, phase, phase + width, length, tails, repeat > 0);
		coverage = std::max<int32_t>(coverage, strength);
		if (coverage == 2) {
			break;
		}
		first += width;
	}
	return coverage;
}

constexpr RGB ghostHead{19, 19, 19};
constexpr RGB ghostTail{7, 7, 7};

} // namespace

void InstrumentClipView::syncGhostFocus() {
	auto* clip = getCurrentInstrumentClip();
	int32_t start = currentSong->lastClipInstanceEnteredStartPos;
	if (ghostFocusClip != clip || ghostInstanceStart != start) {
		ghostFocusClip = clip;
		ghostInstanceStart = start;
		ghostEntryPosition = -1;
		ghostFocusPosition = {};
		ghostFocusPosition.loopStart = std::max<int32_t>(start, 0);
		startGhostCue(GhostCue::NONE);
	}
}

deluge::gui::composition::GhostFocusPosition InstrumentClipView::getGhostFocusPosition() {
	syncGhostFocus();
	return ghostFocusPosition;
}

void InstrumentClipView::restoreGhostFocusPosition(deluge::gui::composition::GhostFocusPosition position) {
	syncGhostFocus();
	ghostEntryPosition = -1;
	ghostFocusPosition = position;
}

bool InstrumentClipView::inGhostPage() const {
	bool editingProjectedNotes = getRootUI() == this && getCurrentUI() == &soundEditor && soundEditor.inNoteEditor();
	return currentSong && (getCurrentUI() == this || editingProjectedNotes) && currentSong->areGhostNotesVisible()
	       && ghostFocusPosition.entryOutput && ghostFocusClip == getCurrentClip()
	       && ghostInstanceStart == currentSong->lastClipInstanceEnteredStartPos;
}

int32_t InstrumentClipView::ghostPageOffset(int32_t column) const {
	return TimelineView::getPosFromSquare(column, 0, currentSong->xZoom[NAVIGATION_CLIP]);
}

int32_t InstrumentClipView::ghostPageEnd() const {
	return std::min<int64_t>(ghostFocusPosition.entryEnd,
	                         static_cast<int64_t>(ghostFocusPosition.pageStart) + ghostPageOffset(kDisplayWidth));
}

int32_t InstrumentClipView::getPosFromSquare(int32_t square, int32_t localScroll) const {
	if (localScroll == -1 && inGhostPage()) {
		return ghostFocusPosition.pageStart - ghostFocusPosition.loopStart + ghostPageOffset(square);
	}
	return TimelineView::getPosFromSquare(square, localScroll);
}

int32_t InstrumentClipView::getSquareFromPos(int32_t pos, bool* rightOnSquare, int32_t localScroll) {
	if (localScroll == -1 && inGhostPage()) {
		return TimelineView::getSquareFromPos(pos - (ghostFocusPosition.pageStart - ghostFocusPosition.loopStart),
		                                      rightOnSquare, 0, currentSong->xZoom[NAVIGATION_CLIP]);
	}
	return TimelineView::getSquareFromPos(pos, rightOnSquare, localScroll);
}

InstrumentClipView::GhostEditResult InstrumentClipView::ghostRepeatEdit(int32_t start, int64_t end) {
	auto* clip = getCurrentInstrumentClip();
	auto* instance = instanceAt(clip->output, ghostInstanceStart);
	if (!instance || instance->clip != clip || start < 0 || end <= start
	    || end > std::min<int32_t>(clip->loopLength, instance->pos + instance->length - ghostFocusPosition.loopStart)) {
		return GhostEditResult::OUTSIDE;
	}
	int32_t repeat = (ghostFocusPosition.loopStart - ghostInstanceStart) / clip->loopLength;
	return playsBackward(clip->sequenceDirectionMode, repeat) ? GhostEditResult::SOURCE_ONLY
	                                                          : GhostEditResult::EDITABLE;
}

InstrumentClipView::GhostEditResult InstrumentClipView::ghostSourceEdit(int32_t pitch, int32_t start, int64_t end) {
	auto result = ghostRepeatEdit(start, end);
	if (result != GhostEditResult::EDITABLE) {
		return result;
	}
	auto* clip = getCurrentInstrumentClip();
	int32_t repeat = (ghostFocusPosition.loopStart - ghostInstanceStart) / clip->loopLength;
	auto* row = clip->getNoteRowForYNote(pitch);
	SequenceDirection direction = row ? row->sequenceDirectionMode : SequenceDirection::OBEY_PARENT;
	if ((direction != SequenceDirection::OBEY_PARENT && playsBackward(direction, repeat))
	    || (row && row->loopLengthIfIndependent && row->loopLengthIfIndependent != clip->loopLength)) {
		return GhostEditResult::SOURCE_ONLY;
	}
	return GhostEditResult::EDITABLE;
}

InstrumentClipView::GhostEditResult InstrumentClipView::ghostPadEdit(int32_t x, int32_t y) {
	int32_t left = getPosFromSquare(x);
	int32_t right = getPosFromSquare(x + 1);
	if (right > ghostPageEnd() - ghostFocusPosition.loopStart) {
		return GhostEditResult::OUTSIDE;
	}
	return ghostSourceEdit(ghostPitchForPad(x, y), left, right);
}

bool InstrumentClipView::ghostPadEditable(int32_t x, int32_t y) {
	return ghostPadEdit(x, y) == GhostEditResult::EDITABLE;
}

int32_t InstrumentClipView::ghostPitchForPad(int32_t x, int32_t y) {
	auto* clip = getCurrentInstrumentClip();
	const int32_t anchor = clip->getYNoteFromYDisplay(y, currentSong);
	auto hidden = AccidentalRows::Layout().hiddenYNotes(y);
	if (!hidden) {
		return anchor;
	}
	const int32_t relativeStart = ghostFocusPosition.pageStart - ghostInstanceStart;
	const int32_t first = std::max<int32_t>(0, relativeStart + ghostPageOffset(x));
	const int32_t end = std::min(ghostPageEnd() - ghostInstanceStart, relativeStart + ghostPageOffset(x + 1));
	char memory[MODEL_STACK_MAX_SIZE];
	auto* model = currentSong->setupModelStackWithCurrentClip(memory);
	auto occupiesPad = [&](int32_t pitch) {
		auto* stack = clip->getNoteRowForYNote(pitch, model);
		auto* row = stack->getNoteRowAllowNull();
		if (first >= end || !row || !row->notes.getNumElements() || stack->getLoopLength() <= 0) {
			return false;
		}
		if (ghostSourceEdit(pitch, getPosFromSquare(x), getPosFromSquare(x + 1)) == GhostEditResult::EDITABLE) {
			SquareInfo square;
			row->getSquareInfo(x, stack->getLoopLength(), square);
			return square.numNotes > 0
			       && (square.squareType != SQUARE_NOTE_TAIL
			           || NoteRow::noteHasTail(square.firstNote, clip->allowNoteTails(stack), currentSong));
		}
		return ghostCoverage(*row, first, end, stack->getLoopLength(), row->getEffectiveSequenceDirectionMode(stack),
		                     clip->allowNoteTails(stack))
		       > 0;
	};
	if (!occupiesPad(anchor)) {
		for (int32_t pitch = hidden->first; pitch <= hidden->last; ++pitch) {
			if (occupiesPad(pitch)) {
				return pitch;
			}
		}
	}
	return anchor;
}

void InstrumentClipView::showGhostSourceOnly() {
	display->displayPopup(display->haveOLED() ? "Edit in source clip" : "CLIP");
}

void InstrumentClipView::editableGhostColumns(int32_t& first, int32_t& last, bool& fullPage) {
	first = last = -1;
	fullPage = true;
	for (int32_t x = 0; x < kDisplayWidth; ++x) {
		if (ghostPageOffset(x) == ghostPageOffset(x + 1)) {
			continue; // Triplet spacers are never playable.
		}
		bool editable = false;
		for (int32_t y = 0; y < kDisplayHeight && !editable; ++y) {
			editable = ghostPadEditable(x, y);
		}
		if (editable) {
			if (first < 0) {
				first = x;
			}
			last = x;
		}
		fullPage &= editable;
	}
}

void InstrumentClipView::startGhostCue(GhostCue cue) {
	ghostCue = cue;
	ghostCuePending = cue != GhostCue::NONE;
	ghostCueLevel = 0;
}

bool InstrumentClipView::requireGhostSourceEdit(int32_t pitch, int32_t start, int64_t end) {
	switch (ghostSourceEdit(pitch, start, end)) {
	case GhostEditResult::EDITABLE:
		return true;
	case GhostEditResult::OUTSIDE:
		display->displayPopup(display->haveOLED() ? "Outside editable repetition" : "VIEW");
		return false;
	case GhostEditResult::SOURCE_ONLY:
		showGhostSourceOnly();
		return false;
	}
	return false;
}

bool InstrumentClipView::ghostPageIntervalEditable(int32_t start, int32_t end) {
	if (!inGhostPage()) {
		return true;
	}
	if (end > ghostPageEnd() - ghostFocusPosition.loopStart
	    || ghostRepeatEdit(start, end) != GhostEditResult::EDITABLE) {
		showGhostSourceOnly();
		return false;
	}
	return true;
}

bool InstrumentClipView::ghostCopyRowsEditable(int32_t start, int32_t end) {
	auto* clip = getCurrentInstrumentClip();
	const bool filtered = getNumNoteRowsAuditioning() > 0;
	for (int32_t i = 0; i < clip->getNumNoteRows(); ++i) {
		auto* row = clip->noteRows.getElement(i);
		if (filtered) {
			int32_t y = clip->getYVisualFromYNote(row->y, currentSong) - clip->yScroll;
			if (y < 0 || y >= kDisplayHeight || !auditionPadIsPressed[y]) {
				continue;
			}
		}
		auto* note = row->notes.getElement(row->notes.search(start, GREATER_OR_EQUAL));
		if (note && note->pos < end && !requireGhostSourceEdit(row->y, start, end)) {
			return false;
		}
	}
	return true;
}

bool InstrumentClipView::ghostOverwriteRowsEditable(int32_t start, int32_t end) {
	auto* clip = getCurrentInstrumentClip();
	char memory[MODEL_STACK_MAX_SIZE];
	auto* model = currentSong->setupModelStackWithCurrentClip(memory);
	for (int32_t i = 0; i < clip->getNumNoteRows(); ++i) {
		auto* row = clip->noteRows.getElement(i);
		const int32_t loopLength = model->addNoteRow(row->y, row)->getLoopLength();
		for (int32_t index = 0; index < row->notes.getNumElements(); ++index) {
			const auto* note = row->notes.getElement(index);
			int64_t noteEnd = static_cast<int64_t>(note->pos) + note->length;
			// clearArea repeats its window at the clip loop interval on longer rows.
			int64_t windowStart = static_cast<int64_t>(note->pos / clip->loopLength) * clip->loopLength + start;
			if (note->pos >= windowStart + (end - start)) {
				windowStart += clip->loopLength;
			}
			bool touchesClear = windowStart < loopLength && windowStart < noteEnd;
			if ((touchesClear || noteEnd > static_cast<int64_t>(loopLength) + start)
			    && !requireGhostSourceEdit(row->y, note->pos, noteEnd)) {
				return false;
			}
		}
	}
	return true;
}

bool InstrumentClipView::ghostNudgeEditable(int32_t offset) {
	auto* clip = getCurrentInstrumentClip();
	if (clip->getWrapEditLevel() < clip->loopLength
	    && ghostRepeatEdit(0, clip->loopLength) != GhostEditResult::EDITABLE) {
		showGhostSourceOnly();
		return false;
	}
	for (const auto& press : editPadPresses) {
		if (!press.isActive) {
			continue;
		}
		auto* row = accidentalRows.noteRowForPress(press);
		const auto* note = row ? row->notes.getElement(row->notes.searchExact(press.intendedPos)) : nullptr;
		if (!note) {
			showGhostSourceOnly();
			return false;
		}
		if (!requireGhostSourceEdit(row->y, note->pos, static_cast<int64_t>(note->pos) + note->length)) {
			return false;
		}
		int32_t target = note->pos + offset;
		if (target < 0) {
			target += clip->loopLength;
		}
		else if (target >= clip->loopLength) {
			target -= clip->loopLength;
		}
		if (!requireGhostSourceEdit(row->y, target, static_cast<int64_t>(target) + note->length)) {
			return false;
		}
	}
	return true;
}

void InstrumentClipView::setGhostNotesArrangerEntry(int32_t start, int32_t length, int32_t position) {
	ghostFocusClip = nullptr;
	ghostFocusPosition = {};
	startGhostCue(GhostCue::NONE);
	if (start < 0 || length <= 0 || !isPitchedPart(getCurrentClip())) {
		return;
	}
	syncGhostFocus();
	ghostFocusPosition.entryOutput = getCurrentClip()->output;
	ghostFocusPosition.entryStart = start;
	ghostFocusPosition.entryEnd = start + length;
	ghostFocusPosition.returnScroll = currentSong->xScroll[NAVIGATION_ARRANGEMENT];
	ghostFocusPosition.returnZoom = currentSong->xZoom[NAVIGATION_ARRANGEMENT];
	ghostFocusPosition.returnTrack = currentSong->arrangementYScroll;
	ghostEntryPosition = std::clamp<int32_t>(position, start, start + length - 1);
	if (currentSong->areGhostNotesVisible()) {
		prepareGhostPage();
	}
}

void InstrumentClipView::prepareGhostPage() {
	auto& page = ghostFocusPosition;
	page.referenceTick = ghostEntryPosition;
	page.pageStart =
	    deluge::gui::composition::pageContaining(page.entryStart, page.referenceTick, ghostPageOffset(kDisplayWidth));
	page.loopStart =
	    deluge::gui::composition::loopPositionAt(page.referenceTick, page.entryStart, getCurrentClip()->loopLength)
	        .start;
	currentSong->xScroll[NAVIGATION_CLIP] = std::max<int32_t>(0, page.pageStart - page.loopStart);
	ghostEntryPosition = -1;
	startGhostCue(GhostCue::ENTRY);
	renderUIsForOled();
}

int32_t InstrumentClipView::ghostNotesArrangerPlaybackPosition() {
	return inGhostPage() ? ghostFocusPosition.pageStart : -1;
}

bool InstrumentClipView::returnFromGhostPage() {
	if (!inGhostPage()) {
		return false;
	}
	int32_t cueStart = ghostFocusPosition.pageStart;
	int32_t cueEnd = ghostPageEnd();
	auto* output = getCurrentClip()->output;
	currentSong->xScroll[NAVIGATION_ARRANGEMENT] = ghostFocusPosition.returnScroll;
	currentSong->xZoom[NAVIGATION_ARRANGEMENT] = ghostFocusPosition.returnZoom;
	currentSong->arrangementYScroll = ghostFocusPosition.returnTrack;
	changeRootUI(&arrangerView);
	arrangerView.startGhostReturnCue(cueStart, cueEnd, output);
	return true;
}

void InstrumentClipView::updateGhostPageFocus(ClipInstance& instance, int32_t loopStart, bool showFocus) {
	auto* clip = static_cast<InstrumentClip*>(instance.clip);
	int32_t bottomPitch = getCurrentInstrumentClip()->getYNoteFromYDisplay(0, currentSong);
	if (clip == getCurrentClip() && instance.pos == ghostInstanceStart && loopStart == ghostFocusPosition.loopStart
	    && !showFocus) {
		currentSong->xScroll[NAVIGATION_CLIP] = std::max<int32_t>(0, ghostFocusPosition.pageStart - loopStart);
		return;
	}
	confirmSelectionEdit();
	if (auto* action = actionLogger.firstAction[BEFORE]) {
		actionLogger.closeAction(action->type);
	}
	currentSong->setCurrentClip(clip);
	currentSong->lastClipInstanceEnteredStartPos = instance.pos;
	ghostFocusClip = clip;
	ghostInstanceStart = instance.pos;
	ghostFocusPosition.loopStart = loopStart;
	currentSong->xScroll[NAVIGATION_CLIP] = std::max<int32_t>(0, ghostFocusPosition.pageStart - loopStart);
	clip->yScroll = clip->getYVisualFromYNote(bottomPitch, currentSong);
	opened();
	renderUIsForOled();
	if (showFocus) {
		int32_t first, last;
		bool fullPage;
		editableGhostColumns(first, last, fullPage);
		startGhostCue(!fullPage && first >= 0 ? GhostCue::EDIT_SPAN : GhostCue::NONE);
		if (display->have7SEG()) {
			display->displayPopup(clip->isArrangementOnlyClip() ? "UNIQ" : "SHRD");
		}
	}
}

namespace {

int32_t editableLoop(const ClipInstance& instance, int32_t pageStart, int32_t pageEnd) {
	return deluge::gui::composition::editableRepeatStart(instance.pos, instance.pos + instance.length,
	                                                     instance.clip->loopLength, pageStart, pageEnd);
}

ClipInstance* placementOnPage(Output* output, int32_t first, int32_t end, int32_t reference) {
	auto& instances = output->clipInstances;
	ClipInstance* previous = nullptr;
	for (int32_t i = std::max<int32_t>(0, instances.search(first + 1, LESS)); i < instances.getNumElements(); ++i) {
		auto* instance = instances.getElement(i);
		if (instance->pos >= end) {
			break;
		}
		if (!isPitchedPart(instance->clip) || instance->pos + instance->length <= first) {
			continue;
		}
		if (instance->pos + instance->length > reference) {
			return instance;
		}
		previous = instance;
	}
	return previous;
}

} // namespace

bool InstrumentClipView::navigateGhostPage(int32_t offset) {
	using namespace deluge::hid::button;
	auto& page = ghostFocusPosition;
	if (Buttons::isShiftButtonPressed()) {
		return true;
	}
	auto& zoom = currentSong->xZoom[NAVIGATION_CLIP];
	bool zooming = Buttons::isButtonPressed(X_ENC);
	if (zooming) {
		if ((offset > 0 && zoom <= 3) || (offset < 0 && zoom >= kMaxZoom)) {
			return true;
		}
		zoom = offset > 0 ? zoom >> 1 : zoom << 1;
	}
	int32_t width = ghostPageOffset(kDisplayWidth);
	auto next = static_cast<int64_t>(page.pageStart);
	if (zooming) {
		next = deluge::gui::composition::pageContaining(page.entryStart, page.referenceTick, width);
	}
	else {
		next += static_cast<int64_t>(offset) * width;
	}
	int32_t last = deluge::gui::composition::pageContaining(page.entryStart, page.entryEnd - 1, width);
	int32_t nextStart = std::clamp<int64_t>(next, page.entryStart, last);
	if (!zooming && nextStart == page.pageStart) {
		return true;
	}
	page.pageStart = nextStart;
	if (!zooming) {
		page.referenceTick = page.pageStart;
	}
	startGhostCue(GhostCue::NONE);
	auto* instance = instanceAt(getCurrentClip()->output, ghostInstanceStart);
	if (!instance || instance->pos >= ghostPageEnd() || instance->pos + instance->length <= page.pageStart) {
		instance = instanceAt(page.entryOutput, page.entryStart);
	}
	if (instance && isPitchedPart(instance->clip)) {
		updateGhostPageFocus(*instance, editableLoop(*instance, page.pageStart, ghostPageEnd()), false);
	}
	if (zooming) {
		if (display->haveOLED()) {
			renderUIsForOled();
		}
		displayZoomLevel();
	}
	else {
		showGhostPagePosition();
	}
	return true;
}

void InstrumentClipView::showGhostPagePosition() {
	if (display->have7SEG()) {
		displayNumberOfBarsAndBeats(ghostFocusPosition.pageStart, 1, true, "FAR");
	}
	else {
		renderUIsForOled();
	}
}

namespace {

void formatSongTime(char* buffer, size_t size, int32_t tick, uint32_t bar) {
	uint32_t position = tick;
	uint32_t beat = bar / 4;
	uint32_t sub = bar / 16;
	auto measure = static_cast<unsigned long>(position / bar + 1);
	auto beatInBar = static_cast<unsigned long>((position % bar) / beat + 1);
	if (position % beat == 0) {
		snprintf(buffer, size, "%lu.%lu", measure, beatInBar);
	}
	else {
		auto subdivision = static_cast<unsigned long>((position % beat) / sub + 1);
		auto remainder = static_cast<unsigned long>(position % sub);
		if (remainder) {
			snprintf(buffer, size, "%lu.%lu.%lu+%lu", measure, beatInBar, subdivision, remainder);
		}
		else {
			snprintf(buffer, size, "%lu.%lu.%lu", measure, beatInBar, subdivision);
		}
	}
}

} // namespace

bool InstrumentClipView::renderGhostPageOLED(deluge::hid::display::oled_canvas::Canvas& canvas) {
	if (!inGhostPage()) {
		return false;
	}
	view.displayOutputName(getCurrentClip()->output, false);
	char position[32];
	uint32_t bar = currentSong->getBarLength();
	formatSongTime(position, sizeof(position), ghostFocusPosition.pageStart, bar);
	char zoom[24];
	uint32_t width = ghostPageOffset(1);
	if (width && width < bar && bar % width == 0) {
		snprintf(zoom, sizeof(zoom), "1/%lu", static_cast<unsigned long>(bar / width));
	}
	else if (width >= bar && width % bar == 0) {
		snprintf(zoom, sizeof(zoom), "%lu bar/col", static_cast<unsigned long>(width / bar));
	}
	else {
		DEF_STACK_STRING_BUF(noteLength, 24);
		currentSong->getNoteLengthName(noteLength, currentSong->xZoom[NAVIGATION_CLIP], nullptr, false);
		snprintf(zoom, sizeof(zoom), "%s%s", noteLength.data(), inTripletsView() ? " triplet" : "");
	}
	char label[80];
	snprintf(label, sizeof(label), "Song %s  %s", position, zoom);
	int32_t timeY = OLED_MAIN_TOPMOST_PIXEL + (OLED_MAIN_HEIGHT_PIXELS == 64 ? 12 : 3);
	canvas.clearAreaExact(0, timeY, OLED_MAIN_WIDTH_PIXELS - 1, timeY + kTextSpacingY - 1);
	canvas.drawStringCentredShrinkIfNecessary(label, timeY, kTextSpacingX, kTextSpacingY);

	const char* owner = getCurrentClip()->isArrangementOnlyClip() ? "Unique" : "Shared";
	int32_t first, last;
	bool fullPage;
	editableGhostColumns(first, last, fullPage);
	if (first < 0) {
		snprintf(label, sizeof(label), "%s  Edit in source clip", owner);
	}
	else if (fullPage) {
		snprintf(label, sizeof(label), "%s", owner);
	}
	else {
		int32_t start = ghostFocusPosition.pageStart + ghostPageOffset(first);
		int32_t end = ghostFocusPosition.pageStart + ghostPageOffset(last + 1);
		if (start % bar == 0 && end % bar == 0) {
			auto firstBar = static_cast<unsigned long>(start / bar + 1);
			if (static_cast<uint32_t>(end - start) == bar) {
				snprintf(label, sizeof(label), "%s  Edit bar %lu", owner, firstBar);
			}
			else {
				snprintf(label, sizeof(label), "%s  Edit %lu-%lu", owner, firstBar,
				         static_cast<unsigned long>(end / bar));
			}
		}
		else {
			char lastPosition[32];
			formatSongTime(position, sizeof(position), start, bar);
			formatSongTime(lastPosition, sizeof(lastPosition), ghostFocusPosition.pageStart + ghostPageOffset(last),
			               bar);
			if (first == last) {
				snprintf(label, sizeof(label), "%s  Edit %s", owner, position);
			}
			else {
				snprintf(label, sizeof(label), "%s  Edit %s-%s", owner, position, lastPosition);
			}
		}
	}
	canvas.drawStringCentredShrinkIfNecessary(
	    label, OLED_MAIN_TOPMOST_PIXEL + (OLED_MAIN_HEIGHT_PIXELS == 64 ? 44 : 31), kTextSpacingX, kTextSpacingY);
	return true;
}

void InstrumentClipView::renderGhostPagePlayhead() {
	if (isUIModeActive(UI_MODE_EXPLODE_ANIMATION) || isUIModeActive(UI_MODE_ANIMATION_FADE)) {
		return;
	}
	if (ghostCue != GhostCue::NONE) {
		if (ghostCuePending) {
			ghostPulseStart = AudioEngine::audioSampleTimer;
			ghostCuePending = false;
			if (ghostCue == GhostCue::ENTRY) {
				showGhostPagePosition();
			}
		}
		uint32_t elapsed = AudioEngine::audioSampleTimer - ghostPulseStart;
		uint8_t level = elapsed < kSampleRate ? 12 - (12 * elapsed / kSampleRate) : 0;
		if (!level) {
			ghostCue = GhostCue::NONE;
		}
		if (level != ghostCueLevel) {
			ghostCueLevel = level;
			uiNeedsRendering(this);
		}
	}
	int32_t column = 255;
	if (PadLEDs::flashCursor != FLASH_CURSOR_OFF && playbackHandler.isEitherClockActive()
	    && arrangement.hasPlaybackActive()) {
		int32_t tick = arrangement.getLivePos();
		if (tick >= ghostFocusPosition.pageStart && tick < ghostPageEnd()) {
			column = TimelineView::getSquareFromPos(tick - ghostFocusPosition.pageStart, nullptr, 0,
			                                        currentSong->xZoom[NAVIGATION_CLIP]);
		}
	}
	uint8_t columns[kDisplayHeight];
	uint8_t colours[kDisplayHeight]{};
	std::fill_n(columns, kDisplayHeight, column >= 0 && column < kDisplayWidth ? column : 255);
	PadLEDs::setTickSquares(columns, colours);
}

void InstrumentClipView::switchGhostFocus(int8_t offset) {
	syncGhostFocus();
	auto* clip = getCurrentInstrumentClip();
	bool arrangerPage = inGhostPage();
	if (arrangerPage && (selectionActive || rangeAnchor >= 0)) {
		display->displayPopup(display->haveOLED() ? "Can't move notes\nbetween clips\nfrom Arranger" : "SESS");
		return;
	}
	auto partForOutput = [&](Output* output) -> Clip* {
		if (arrangerPage) {
			auto* instance =
			    placementOnPage(output, ghostFocusPosition.pageStart, ghostPageEnd(), ghostFocusPosition.referenceTick);
			return instance ? instance->clip : nullptr;
		}
		if (output == clip->output) {
			return clip;
		}
		auto* part = sessionPart(output, clip->section);
		int32_t position = ghostFocusPosition.loopStart + TimelineView::getPosFromSquare(0);
		return part && part->launchStyle == LaunchStyle::ONCE && position >= part->loopLength ? nullptr : part;
	};

	int32_t count = 0;
	int32_t activeIndex = 0;
	for (auto* output = currentSong->firstOutput; output; output = output->next) {
		if (isPitchedPart(partForOutput(output))) {
			if (output == clip->output) {
				activeIndex = count;
			}
			++count;
		}
	}
	if (!offset) {
		return;
	}
	bool moving = !arrangerPage && selectionActive;
	if (moving && selectedRangeNotes.empty()) {
		display->displayPopup(display->haveOLED() ? "No notes selected" : "NONE");
		return;
	}
	if (count < 2) {
		display->displayPopup(display->haveOLED()
		                          ? (arrangerPage ? "No other part on this page" : "No other part in this section")
		                          : "ONE");
		return;
	}
	if (offset % count == 0) {
		return;
	}
	int32_t delta = offset;
	if (moving) {
		ghostMovePreview = true;
		ghostMoveOffset = (ghostMoveOffset + offset) % count;
		delta = ghostMoveOffset;
	}
	int32_t target = (activeIndex + delta % count + count) % count;
	for (auto* output = currentSong->firstOutput; output; output = output->next) {
		auto* part = partForOutput(output);
		if (!isPitchedPart(part) || target-- != 0) {
			continue;
		}
		if (moving) {
			ghostMoveDestination = part == clip ? nullptr : static_cast<InstrumentClip*>(part);
			char message[80];
			auto count = static_cast<unsigned>(selectedRangeNotes.size());
			snprintf(message, sizeof(message), "Move %u %s to %.38s", count, count == 1 ? "note" : "notes",
			         part->output->name.get());
			if (ghostMoveDestination && !display->haveOLED()) {
				display->popupText(part->output->name.get());
			}
			else {
				display->displayPopup(ghostMoveDestination ? message
				                                           : (display->haveOLED() ? "Move cancelled" : "CANC"));
			}
			return;
		}
		confirmSelectionEdit();
		if (arrangerPage) {
			auto* instance =
			    placementOnPage(output, ghostFocusPosition.pageStart, ghostPageEnd(), ghostFocusPosition.referenceTick);
			updateGhostPageFocus(*instance, editableLoop(*instance, ghostFocusPosition.pageStart, ghostPageEnd()),
			                     true);
			return;
		}
		focusSessionGhostPart(static_cast<InstrumentClip*>(part));
		return;
	}
}

void InstrumentClipView::focusSessionGhostPart(InstrumentClip* destination) {
	if (auto* action = actionLogger.firstAction[BEFORE]) {
		actionLogger.closeAction(action->type);
	}
	int32_t position = ghostFocusPosition.loopStart + TimelineView::getPosFromSquare(0);
	int32_t bottomPitch = getCurrentInstrumentClip()->getYNoteFromYDisplay(0, currentSong);
	currentSong->setCurrentClip(destination);
	syncGhostFocus();
	auto source = deluge::gui::composition::loopPositionAt(position, 0, destination->loopLength);
	ghostFocusPosition.loopStart = source.start;
	currentSong->xScroll[NAVIGATION_CLIP] = source.phase;
	destination->yScroll = destination->getYVisualFromYNote(bottomPitch, currentSong);
	opened();
	view.displayOutputName(destination->output, false, destination);
}

void InstrumentClipView::renderGhostNotes(uint32_t whichRows, RGB image[][kDisplayWidth + kSideBarWidth],
                                          uint8_t occupancyMask[][kDisplayWidth + kSideBarWidth]) {
	auto* active = getCurrentInstrumentClip();
	if (!isPitchedPart(active)) {
		return;
	}
	syncGhostFocus();
	bool inArranger = inGhostPage();
	std::array<int32_t, kDisplayWidth> starts;
	std::array<int32_t, kDisplayWidth> ends;
	int32_t pageStart = inArranger ? ghostFocusPosition.pageStart : ghostFocusPosition.loopStart;
	for (int32_t x = 0; x < kDisplayWidth; ++x) {
		int32_t left = inArranger ? ghostPageOffset(x) : getPosFromSquare(x);
		int32_t right = inArranger ? ghostPageOffset(x + 1) : getPosFromSquare(x + 1);
		starts[x] = std::min<int64_t>(kMaxSequenceLength, static_cast<int64_t>(pageStart) + left);
		ends[x] = std::min<int64_t>(kMaxSequenceLength, static_cast<int64_t>(pageStart) + right);
		if (inArranger) {
			ends[x] = std::min(ends[x], ghostPageEnd());
		}
	}
	int32_t visibleStart = starts.front();
	int32_t visibleEnd = ends.back();

	std::array<int32_t, kDisplayHeight> pitches;
	std::array<std::optional<YNoteRange>, kDisplayHeight> hiddenPitches;
	AccidentalRows::Layout layout;
	for (int32_t y = 0; y < kDisplayHeight; ++y) {
		pitches[y] = active->getYNoteFromYDisplay(y, currentSong);
		hiddenPitches[y] = layout.hiddenYNotes(y);
	}

	std::array<std::array<uint8_t, kDisplayWidth>, kDisplayHeight> ghostStrength{};
	std::array<std::array<bool, kDisplayWidth>, kDisplayHeight> focusedNotes{};
	for (auto* output = currentSong->firstOutput; output; output = output->next) {
		if (output->type != OutputType::SYNTH && output->type != OutputType::MIDI_OUT) {
			continue;
		}
		auto drawPart = [&](Clip* part, int32_t start, int32_t end) {
			if (!isPitchedPart(part) || end <= visibleStart) {
				return;
			}
			bool focused = inArranger && part == active && start == ghostInstanceStart;
			auto* clip = static_cast<InstrumentClip*>(part);
			char memory[MODEL_STACK_MAX_SIZE];
			auto* model = setupModelStackWithSong(memory, currentSong)->addTimelineCounter(clip);
			for (int32_t y = 0; y < kDisplayHeight; ++y) {
				if (!(whichRows & (1 << y))) {
					continue;
				}
				auto drawPitch = [&](int32_t pitch, bool accidental) {
					auto* stack = clip->getNoteRowForYNote(pitch, model);
					auto* row = stack->getNoteRowAllowNull();
					if (!row || !row->notes.getNumElements()) {
						return;
					}
					int32_t length = stack->getLoopLength();
					if (length <= 0) {
						return;
					}
					auto direction = row->getEffectiveSequenceDirectionMode(stack);
					bool tails = clip->allowNoteTails(stack);
					RGB colour = accidental ? AccidentalRows::accidentalColour(rowColour[y]) : rowColour[y];
					RGB tail = accidental ? colour.forTail() : rowTailColour[y];
					RGB blur = accidental ? colour.forBlur() : rowBlurColour[y];
					std::array<RGB, kDisplayWidth> editableNotes{};
					std::array<uint8_t, kDisplayWidth> editableOccupancy{};
					std::array<bool, kDisplayWidth> editableColumns{};
					if (focused) {
						int32_t first = kDisplayWidth;
						int32_t last = 0;
						for (int32_t x = 0; x < kDisplayWidth; ++x) {
							editableColumns[x] = !focusedNotes[y][x]
							                     && ends[x] == static_cast<int64_t>(pageStart) + ghostPageOffset(x + 1)
							                     && ghostSourceEdit(pitch, getPosFromSquare(x), getPosFromSquare(x + 1))
							                            == GhostEditResult::EDITABLE;
							if (editableColumns[x]) {
								first = std::min(first, x);
								last = x + 1;
							}
						}
						if (first < last) {
							row->renderRow(
							    this, colour, tail, blur, editableNotes.data(), editableOccupancy.data(), false, length,
							    tails, kDisplayWidth, pageStart - ghostFocusPosition.loopStart,
							    currentSong->xZoom[NAVIGATION_CLIP], first, last, false, row->locksTakeEffect(clip));
						}
					}
					for (int32_t x = 0; x < kDisplayWidth; ++x) {
						if (editableColumns[x]) {
							if (editableOccupancy[x]) {
								focusedNotes[y][x] = true;
								image[y][x] = editableNotes[x];
								if (occupancyMask) {
									occupancyMask[y][x] = editableOccupancy[x];
								}
							}
							continue;
						}
						int32_t first = std::max(start, starts[x]);
						int32_t last = std::min(end, ends[x]);
						if (first >= last || (focused ? focusedNotes[y][x] : ghostStrength[y][x] == 2)) {
							continue;
						}
						int32_t strength = ghostCoverage(*row, first - start, last - start, length, direction, tails);
						if (strength && !focused) {
							ghostStrength[y][x] = std::max<int32_t>(ghostStrength[y][x], strength);
						}
						else if (strength) {
							focusedNotes[y][x] = true;
							image[y][x] = (strength == 2 ? colour : tail).adjustFractional(1, 10);
							if (occupancyMask) {
								occupancyMask[y][x] = 64;
							}
						}
					}
				};
				drawPitch(pitches[y], false);
				if (auto hidden = hiddenPitches[y]) {
					for (int32_t pitch = hidden->first; pitch <= hidden->last; ++pitch) {
						drawPitch(pitch, true);
					}
				}
			}
		};

		if (inArranger) {
			auto& instances = output->clipInstances;
			int32_t i = std::max<int32_t>(0, instances.search(visibleStart + 1, LESS));
			for (; i < instances.getNumElements(); ++i) {
				auto* instance = instances.getElement(i);
				if (instance->pos >= visibleEnd) {
					break;
				}
				drawPart(instance->clip, instance->pos, instance->pos + instance->length);
			}
		}
		else if (output != active->output) {
			auto* part = sessionPart(output, active->section);
			if (part) {
				drawPart(part, 0, part->launchStyle == LaunchStyle::ONCE ? part->loopLength : visibleEnd);
			}
		}
	}
	for (int32_t y = 0; y < kDisplayHeight; ++y) {
		for (int32_t x = 0; x < kDisplayWidth; ++x) {
			int32_t strength = ghostStrength[y][x];
			if (!strength || focusedNotes[y][x]
			    || (image[y][x] != deluge::gui::colours::black && image[y][x] != deluge::gui::colours::grey)) {
				continue;
			}
			image[y][x] = strength == 2 ? ghostHead : ghostTail;
			if (occupancyMask) {
				occupancyMask[y][x] = 64;
			}
		}
	}
	if (inArranger && ghostCueLevel) {
		int32_t bar = currentSong->getBarLength();
		int32_t pulseBar = ghostFocusPosition.referenceTick / bar * bar;
		for (int32_t x = 0; x < kDisplayWidth; ++x) {
			bool entryColumn = ghostCue == GhostCue::ENTRY && starts[x] < pulseBar + bar && ends[x] > pulseBar;
			for (int32_t y = 0; y < kDisplayHeight; ++y) {
				if ((whichRows & (1 << y)) && image[y][x] == deluge::gui::colours::black
				    && (entryColumn || (ghostCue == GhostCue::EDIT_SPAN && ghostPadEditable(x, y)))) {
					image[y][x] = RGB{ghostCueLevel, ghostCueLevel, ghostCueLevel};
				}
			}
		}
	}
}
