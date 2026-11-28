/*
 * This file is part of the Synthstrom Audible Deluge Firmware.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "gui/colour/colour.h"
#include "gui/views/composition_timing.h"
#include "gui/views/instrument_clip_view.h"
#include "gui/views/view.h"
#include "hid/display/display.h"
#include "model/action/action_logger.h"
#include "model/clip/clip_instance.h"
#include "model/clip/instrument_clip.h"
#include "model/instrument/non_audio_instrument.h"
#include "model/model_stack.h"
#include "model/note/note.h"
#include "model/note/note_row.h"
#include "model/song/song.h"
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
		return tails && static_cast<int64_t>(prior->pos) + prior->length > first ? 1 : 0;
	}
	auto* last = row.notes.getLast();
	return tails && wrap && static_cast<int64_t>(last->pos) + last->length > static_cast<int64_t>(first) + length ? 1
	                                                                                                              : 0;
}

int32_t backwardCoverage(NoteRow& row, int32_t first, int32_t end, int32_t length, bool tails) {
	if (!tails) {
		// One-shot instruments trigger at the reflected note position, including tick zero.
		if (!first && row.notes.getElement(0)->pos == 0) {
			return 2;
		}
		return forwardCoverage(row, std::max<int32_t>(1, length - end + 1), length - std::max<int32_t>(first, 1) + 1,
		                       length, false, false);
	}

	int32_t sourceFirst = length - end;
	int32_t sourceEnd = length - first;
	int32_t index = row.notes.search(sourceEnd, LESS);
	auto* note = row.notes.getElement(index);
	int32_t coverage = 0;
	if (note) {
		int64_t noteEnd = static_cast<int64_t>(note->pos) + note->length;
		if (noteEnd > sourceFirst) {
			if (noteEnd <= sourceEnd) {
				return 2;
			}
			coverage = 1;
			// This note is already sounding at the start of the square. An earlier note may start inside it.
			auto* earlier = row.notes.getElement(index - 1);
			if (earlier && static_cast<int64_t>(earlier->pos) + earlier->length > sourceFirst) {
				return 2;
			}
		}
	}

	// A note extending past the forward loop boundary starts partway through a reverse pass.
	auto* last = row.notes.getLast();
	int64_t overshoot = static_cast<int64_t>(last->pos) + last->length - length;
	if (overshoot > sourceFirst) {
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

constexpr std::array ghostColours{RGB{63, 29, 3}, RGB{7, 32, 65},  RGB{44, 8, 63},
                                  RGB{8, 56, 32}, RGB{64, 12, 23}, RGB{40, 55, 5}};

} // namespace

void InstrumentClipView::syncGhostFocus() {
	auto* clip = getCurrentInstrumentClip();
	int32_t start = currentSong->lastClipInstanceEnteredStartPos;
	if (ghostFocusClip != clip || ghostInstanceStart != start) {
		ghostFocusClip = clip;
		ghostInstanceStart = start;
		ghostEntryPosition = -1;
		ghostFocusPosition.loopStart = std::max<int32_t>(start, 0);
		ghostFocusPosition.referenceColumn = 0;
		ghostFocusPosition.referenceOffset = 0;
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

void InstrumentClipView::setGhostNotesArrangerEntry(int32_t start, int32_t length, int32_t position) {
	ghostFocusClip = nullptr;
	if (start < 0 || length <= 0 || !isPitchedPart(getCurrentClip())) {
		return;
	}
	syncGhostFocus();
	ghostEntryPosition = std::clamp<int32_t>(position, start, start + length - 1);
	if (currentSong->showGhostNotes) {
		setGhostFocusPosition(ghostEntryPosition);
		ghostEntryPosition = -1;
	}
}

void InstrumentClipView::setGhostFocusPosition(int32_t position) {
	auto* clip = getCurrentInstrumentClip();
	int32_t start = std::max<int32_t>(ghostInstanceStart, 0);
	auto [loopStart, local] = deluge::gui::composition::loopPositionAt(position, start, clip->loopLength);
	ghostFocusPosition.loopStart = loopStart;
	int32_t repeat = (loopStart - start) / clip->loopLength;
	if (playsBackward(clip->sequenceDirectionMode, repeat)) {
		local = deluge::gui::composition::reflectTick(local, clip->loopLength);
	}

	auto& scroll = currentSong->xScroll[NAVIGATION_CLIP];
	uint32_t zoom = currentSong->xZoom[NAVIGATION_CLIP];
	int32_t columnOffset = getPosFromSquare(ghostFocusPosition.referenceColumn, 0, zoom);
	// Keep the beat under the same column if it fits in this source loop.
	int32_t alignment = inTripletsView() ? currentSong->tripletsLevel * 3 : zoom;
	int32_t unaligned = std::max<int32_t>(0, local - columnOffset);
	scroll = unaligned / alignment * alignment;
	ghostFocusPosition.referenceColumn = std::clamp<int32_t>(getSquareFromPos(local), 0, kDisplayWidth - 1);
	ghostFocusPosition.referenceOffset =
	    std::max<int32_t>(0, local - getPosFromSquare(ghostFocusPosition.referenceColumn));
}

int32_t InstrumentClipView::ghostNotesArrangerPlaybackOffset(int32_t localScroll) {
	if (!currentSong->showGhostNotes || !isPitchedPart(getCurrentClip())) {
		return localScroll;
	}
	syncGhostFocus();
	if (ghostInstanceStart < 0) {
		return localScroll;
	}

	auto* clip = getCurrentInstrumentClip();
	auto* instance = instanceAt(clip->output, ghostInstanceStart);
	if (!instance || instance->clip != clip) {
		return localScroll;
	}

	int32_t repeat = (ghostFocusPosition.loopStart - ghostInstanceStart) / clip->loopLength;
	int32_t local = std::clamp<int32_t>(localScroll, 0, clip->loopLength - 1);
	if (playsBackward(clip->sequenceDirectionMode, repeat)) {
		local = deluge::gui::composition::reflectTick(local, clip->loopLength);
	}
	int64_t offset = static_cast<int64_t>(ghostFocusPosition.loopStart - ghostInstanceStart) + local;
	return std::min<int64_t>(offset, instance->length - 1);
}

void InstrumentClipView::switchGhostFocus(int8_t offset) {
	syncGhostFocus();
	auto* clip = getCurrentInstrumentClip();
	int32_t repeat = (ghostFocusPosition.loopStart - std::max<int32_t>(ghostInstanceStart, 0)) / clip->loopLength;
	int32_t left = getPosFromSquare(ghostFocusPosition.referenceColumn);
	int32_t right = getPosFromSquare(ghostFocusPosition.referenceColumn + 1);
	int32_t offsetWithinColumn =
	    std::clamp<int32_t>(ghostFocusPosition.referenceOffset, 0, std::max<int32_t>(0, right - left - 1));
	int32_t local = std::min(left + offsetWithinColumn, clip->loopLength - 1);
	if (playsBackward(clip->sequenceDirectionMode, repeat)) {
		local = deluge::gui::composition::reflectTick(local, clip->loopLength);
	}
	int32_t tick = ghostFocusPosition.loopStart + local;
	bool inArranger = ghostInstanceStart >= 0;
	if (inArranger) {
		auto* current = instanceAt(clip->output, ghostInstanceStart);
		if (!current || current->clip != clip) {
			return;
		}
		tick = std::min(tick, current->pos + current->length - 1);
	}

	// Resolve each output at the same time before changing the active clip.
	auto partForOutput = [&](Output* output, int32_t& start) -> Clip* {
		start = -1;
		if (inArranger) {
			auto* instance = instanceAt(output, tick);
			if (!instance) {
				return nullptr;
			}
			start = instance->pos;
			return instance->clip;
		}
		if (output == clip->output) {
			return clip;
		}
		auto* part = sessionPart(output, clip->section);
		return part && part->launchStyle == LaunchStyle::ONCE && tick >= part->loopLength ? nullptr : part;
	};

	auto* destination = clip;
	int32_t destinationStart = ghostInstanceStart;
	int32_t count = 0;
	int32_t activeIndex = 0;
	for (auto* output = currentSong->firstOutput; output; output = output->next) {
		int32_t start;
		auto* part = partForOutput(output, start);
		if (isPitchedPart(part)) {
			if (part == clip && start == ghostInstanceStart) {
				activeIndex = count;
			}
			++count;
		}
	}
	if (count < 2 || offset % count == 0) {
		return;
	}
	int32_t target = (activeIndex + offset % count + count) % count;
	for (auto* output = currentSong->firstOutput; output; output = output->next) {
		int32_t start;
		auto* part = partForOutput(output, start);
		if (isPitchedPart(part) && target-- == 0) {
			destination = static_cast<InstrumentClip*>(part);
			destinationStart = start;
			break;
		}
	}

	confirmSelectionEdit();
	// Further edits belong to an independent undo action on the newly focused part.
	if (auto* action = actionLogger.firstAction[BEFORE]) {
		actionLogger.closeAction(action->type);
	}
	int32_t bottomPitch = clip->getYNoteFromYDisplay(0, currentSong);
	currentSong->setCurrentClip(destination);
	currentSong->lastClipInstanceEnteredStartPos = destinationStart;
	ghostFocusClip = destination;
	ghostInstanceStart = destinationStart;
	destination->yScroll = destination->getYVisualFromYNote(bottomPitch, currentSong);
	setGhostFocusPosition(tick);
	opened();

	if (inArranger && display->haveOLED()) {
		char label[48];
		const char* kind = destination->isArrangementOnlyClip() ? "Unique" : "Shared";
		if (destination->output->type == OutputType::MIDI_OUT) {
			int32_t channel = static_cast<NonAudioInstrument*>(destination->output)->getChannel();
			snprintf(label, sizeof(label), "%s MIDI %ld", kind, static_cast<long>(channel + 1));
		}
		else {
			snprintf(label, sizeof(label), "%s %.36s", kind, destination->output->name.get());
		}
		display->displayPopup(label);
	}
	else {
		view.displayOutputName(destination->output, false, destination);
		if (inArranger) {
			display->displayPopup(destination->isArrangementOnlyClip() ? "UNIQ" : "SHRD");
		}
	}
}

void InstrumentClipView::renderGhostNotes(uint32_t whichRows, RGB image[][kDisplayWidth + kSideBarWidth],
                                          uint8_t occupancyMask[][kDisplayWidth + kSideBarWidth]) {
	auto* active = getCurrentInstrumentClip();
	if (!isPitchedPart(active)) {
		return;
	}
	syncGhostFocus();
	bool inArranger = ghostInstanceStart >= 0;
	int32_t repeat = (ghostFocusPosition.loopStart - std::max<int32_t>(ghostInstanceStart, 0)) / active->loopLength;
	bool backward = playsBackward(active->sequenceDirectionMode, repeat);

	std::array<int32_t, kDisplayWidth> starts;
	std::array<int32_t, kDisplayWidth> ends;
	for (int32_t x = 0; x < kDisplayWidth; ++x) {
		int32_t left = getPosFromSquare(x);
		int32_t right = getPosFromSquare(x + 1);
		starts[x] = std::clamp<int64_t>(static_cast<int64_t>(ghostFocusPosition.loopStart)
		                                    + (backward ? active->loopLength - right : left),
		                                0, kMaxSequenceLength);
		ends[x] = std::clamp<int64_t>(static_cast<int64_t>(ghostFocusPosition.loopStart)
		                                  + (backward ? active->loopLength - left : right),
		                              0, kMaxSequenceLength);
	}
	int32_t visibleStart = std::max<int32_t>(0, backward ? starts.back() : starts.front());
	int32_t visibleEnd = backward ? ends.front() : ends.back();

	std::array<int32_t, kDisplayHeight> pitches;
	for (int32_t y = 0; y < kDisplayHeight; ++y) {
		pitches[y] = active->getYNoteFromYDisplay(y, currentSong);
	}

	int32_t outputIndex = 0;
	for (auto* output = currentSong->firstOutput; output; output = output->next, ++outputIndex) {
		if (output->type != OutputType::SYNTH && output->type != OutputType::MIDI_OUT) {
			continue;
		}
		RGB head = ghostColours[outputIndex % ghostColours.size()];
		RGB tail = head.adjustFractional(2, 5);
		auto drawPart = [&](Clip* part, int32_t start, int32_t end) {
			if (!isPitchedPart(part) || (part == active && (!inArranger || start == ghostInstanceStart))) {
				return;
			}
			auto* clip = static_cast<InstrumentClip*>(part);
			char memory[MODEL_STACK_MAX_SIZE];
			auto* model = setupModelStackWithSong(memory, currentSong)->addTimelineCounter(clip);
			for (int32_t y = 0; y < kDisplayHeight; ++y) {
				if (!(whichRows & (1 << y))) {
					continue;
				}
				auto* stack = clip->getNoteRowForYNote(pitches[y], model);
				auto* row = stack->getNoteRowAllowNull();
				if (!row || !row->notes.getNumElements()) {
					continue;
				}
				int32_t length = stack->getLoopLength();
				if (length <= 0) {
					continue;
				}
				auto direction = row->getEffectiveSequenceDirectionMode(stack);
				bool tails = clip->allowNoteTails(stack);
				for (int32_t x = 0; x < kDisplayWidth; ++x) {
					int32_t first = std::max<int32_t>(start, starts[x]);
					int32_t last = std::min(end, ends[x]);
					if (first >= last
					    || (image[y][x] != deluge::gui::colours::black && image[y][x] != deluge::gui::colours::grey)) {
						continue;
					}
					int32_t strength = ghostCoverage(*row, first - start, last - start, length, direction, tails);
					if (strength) {
						image[y][x] = strength == 2 ? head : tail;
						if (occupancyMask) {
							occupancyMask[y][x] = 64;
						}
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
}
