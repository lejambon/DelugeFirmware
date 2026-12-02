/*
 * This file is part of the Synthstrom Audible Deluge Firmware.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "gui/colour/colour.h"
#include "gui/ui/ui.h"
#include "gui/views/arranger_view.h"
#include "gui/views/section_placement_timing.h"
#include "hid/display/display.h"
#include "hid/display/oled.h"
#include "memory/general_memory_allocator.h"
#include "model/action/action.h"
#include "model/action/action_logger.h"
#include "model/clip/clip_instance.h"
#include "model/consequence/consequence_clip_instance_existence.h"
#include "model/model_stack.h"
#include "model/output.h"
#include "model/song/song.h"
#include "playback/mode/arrangement.h"
#include "playback/playback_handler.h"
#include "util/finally.h"
#include <algorithm>
#include <cstdio>
#include <new>

namespace {

bool isSectionPart(const Clip* clip, int32_t section) {
	return clip->section == section && clip->launchStyle != LaunchStyle::FILL;
}

int32_t placementLength(const Clip& clip, int32_t sectionLength) {
	return clip.launchStyle == LaunchStyle::ONCE ? std::min(clip.loopLength, sectionLength) : sectionLength;
}

bool canPlaceOn(Output* output, int32_t start, int32_t length) {
	if (start < 0 || length > kMaxSequenceLength - start) {
		return false;
	}
	auto& instances = output->clipInstances;
	int32_t index = instances.search(start, GREATER_OR_EQUAL);
	auto* before = instances.getElement(index - 1);
	auto* after = instances.getElement(index);
	return deluge::gui::composition::fitsBetween(start, length, before ? before->pos + before->length : 0,
	                                             after ? after->pos : kMaxSequenceLength);
}

void showTrackProblem(const char* description, const char* shortText, Output* output) {
	if (display->haveOLED()) {
		char message[48];
		snprintf(message, sizeof(message), "%s %.28s", description, output->name.get());
		display->displayPopup(message);
	}
	else {
		display->displayPopup(shortText);
	}
}

} // namespace

void ArrangerView::beginSectionPlacement(uint8_t section) {
	if (playbackHandler.playbackState || playbackHandler.recording != RecordingMode::OFF) {
		display->displayPopup(display->haveOLED() ? "Stop playback to place" : "STOP");
		return;
	}

	int32_t length = 0;
	auto& clips = currentSong->sessionClips;
	for (int32_t i = 0; i < clips.getNumElements(); ++i) {
		auto* part = clips.getClipAtIndex(i);
		if (!isSectionPart(part, section)) {
			continue;
		}
		for (int32_t j = 0; j < i; ++j) {
			auto* other = clips.getClipAtIndex(j);
			if (other->output == part->output && isSectionPart(other, section)) {
				showTrackProblem("Two clips on", "DUPL", part->output);
				return;
			}
		}
		length = std::max(length, part->loopLength);
	}
	if (!length) {
		display->displayPopup(display->haveOLED() ? "Section has no clips to place" : "NONE");
		return;
	}

	sectionToPlace = section;
	sectionPlacementStart = -1;
	sectionPassLength = length;
	sectionPlacementLength =
	    composition::defaultSectionLength(length, currentSong->sections[section].num_repetitions, kMaxSequenceLength);
	currentSong->xZoomForReturnToSongView = currentSong->xZoom[NAVIGATION_CLIP];
	currentSong->xScrollForReturnToSongView = currentSong->xScroll[NAVIGATION_CLIP];
	changeRootUI(this);
	showSectionPlacement();
}

std::optional<int32_t> ArrangerView::heldPadPlaybackPosition() const {
	if (sectionToPlace >= 0 && sectionStartPad >= 0) {
		return sectionPlacementStart;
	}
	if (isUIModeActive(UI_MODE_HOLDING_ARRANGEMENT_ROW)) {
		return lastInteractedArrangementPos;
	}
	return std::nullopt;
}

void ArrangerView::showSectionPlacement(bool showLength) {
	uiNeedsRendering(this);
	if (display->haveOLED()) {
		display->cancelPopup();
		renderUIsForOled();
	}
	else if (sectionPlacementStart < 0 && !showLength) {
		display->displayPopup("TAP");
	}
	else {
		uint32_t zoom = currentSong->xZoom[NAVIGATION_ARRANGEMENT];
		displayNumberOfBarsAndBeats(showLength ? sectionPlacementLength : sectionPlacementStart, zoom, !showLength,
		                            "FAR");
	}
}

void ArrangerView::renderSectionPlacementOLED(deluge::hid::display::oled_canvas::Canvas& canvas) {
	deluge::hid::display::OLED::clearMainImage();
	const int32_t top = OLED_MAIN_TOPMOST_PIXEL + 2;
	auto line = [&](const char* text, int32_t row) {
		canvas.drawStringCentredShrinkIfNecessary(text, top + row * 10, kTextSpacingX, kTextSpacingY);
	};
	const uint32_t bar = currentSong->getBarLength();
	const uint32_t beat = bar / 4;
	const uint32_t sixteenth = bar / 16;
	const uint32_t length = sectionPlacementLength;
	if (sectionPlacementStart < 0) {
		line("Tap a column", 0);
	}
	else {
		const uint32_t start = sectionPlacementStart;
		char title[40];
		snprintf(title, sizeof(title), "Section %d  At %lu.%lu.%lu", sectionToPlace + 1,
		         static_cast<unsigned long>(start / bar + 1), static_cast<unsigned long>((start % bar) / beat + 1),
		         static_cast<unsigned long>((start % beat) / sixteenth + 1));
		line(title, 0);
	}
	char passCount[16]{};
	if (length % sectionPassLength == 0) {
		snprintf(passCount, sizeof(passCount), "  x%lu", static_cast<unsigned long>(length / sectionPassLength));
	}
	char label[48];
	snprintf(label, sizeof(label), "Len %lu.%lu.%lu%s", static_cast<unsigned long>(length / bar),
	         static_cast<unsigned long>((length % bar) / beat), static_cast<unsigned long>((length % beat) / sixteenth),
	         passCount);
	line(label, 1);
}

void ArrangerView::endSectionPlacement() {
	sectionToPlace = -1;
	sectionPlacementStart = -1;
	sectionStartPad = -1;
	display->cancelPopup();
	renderDisplay();
	renderUIsForOled();
	uiNeedsRendering(this);
}

void ArrangerView::commitSectionPlacement() {
	if (sectionPlacementStart < 0) {
		showSectionPlacement();
		return;
	}
	if (playbackHandler.playbackState || playbackHandler.recording != RecordingMode::OFF) {
		display->displayPopup(display->haveOLED() ? "Stop playback to place" : "STOP");
		return;
	}

	auto& clips = currentSong->sessionClips;
	Consequence* pending = nullptr;
	auto releasePending = util::finally([&] {
		while (pending) {
			auto* consequence = pending;
			pending = pending->next;
			consequence->~Consequence();
			delugeDealloc(consequence);
		}
	});

	// Reserve both the placements and their undo records before changing any arranger row.
	for (int32_t i = 0; i < clips.getNumElements(); ++i) {
		auto* part = clips.getClipAtIndex(i);
		if (!isSectionPart(part, sectionToPlace)) {
			continue;
		}
		auto* output = part->output;
		int32_t length = placementLength(*part, sectionPlacementLength);
		if (!canPlaceOn(output, sectionPlacementStart, length)) {
			showTrackProblem("No room on", "FULL", output);
			return;
		}
		if (!output->clipInstances.ensureEnoughSpaceAllocated(1)) {
			display->displayError(Error::INSUFFICIENT_RAM);
			return;
		}

		void* storage = GeneralMemoryAllocator::get().allocLowSpeed(sizeof(ConsequenceClipInstanceExistence));
		if (!storage) {
			display->displayError(Error::INSUFFICIENT_RAM);
			return;
		}
		ClipInstance placement;
		placement.pos = sectionPlacementStart;
		placement.length = length;
		placement.clip = part;
		auto* consequence =
		    new (storage) ConsequenceClipInstanceExistence(output, &placement, ExistenceChangeType::CREATE);
		consequence->next = pending;
		pending = consequence;
	}

	if (!pending) {
		endSectionPlacement();
		return;
	}
	auto* action = actionLogger.getNewAction(ActionType::CLIP_INSTANCE_EDIT, ActionAddition::NOT_ALLOWED, false);
	if (!action) {
		display->displayError(Error::INSUFFICIENT_RAM);
		return;
	}

	char memory[MODEL_STACK_MAX_SIZE];
	auto* model = setupModelStackWithSong(memory, currentSong);
	while (pending) {
		auto* consequence = static_cast<ConsequenceClipInstanceExistence*>(pending);
		Error error = consequence->revert(AFTER, model);
		if (error != Error::NONE) {
			action->revert(BEFORE, model);
			actionLogger.discardAction(action);
			display->displayError(error);
			return;
		}
		pending = pending->next;
		action->addConsequence(consequence);
	}

	actionLogger.closeAction(ActionType::CLIP_INSTANCE_EDIT);
	actionLogger.deleteLog(AFTER);
	for (int32_t i = 0; i < clips.getNumElements(); ++i) {
		auto* part = clips.getClipAtIndex(i);
		if (isSectionPart(part, sectionToPlace)) {
			auto& instances = part->output->clipInstances;
			auto* placement = instances.getElement(instances.searchExact(sectionPlacementStart));
			arrangement.rowEdited(part->output, sectionPlacementStart, sectionPlacementStart + placement->length,
			                      nullptr, placement);
		}
	}
	endSectionPlacement();
	display->displayPopup(display->haveOLED() ? "Section placed" : "PLAC");
}

void ArrangerView::renderSectionPlacement(uint32_t whichRows, RGB image[][kDisplayWidth + kSideBarWidth],
                                          uint8_t occupancyMask[][kDisplayWidth + kSideBarWidth]) {
	auto& clips = currentSong->sessionClips;
	for (int32_t y = 0; y < kDisplayHeight; ++y) {
		auto* output = outputsOnScreen[y];
		if (!output || !(whichRows & (1 << y))) {
			continue;
		}
		Clip* part = nullptr;
		for (int32_t i = 0; i < clips.getNumElements(); ++i) {
			auto* clip = clips.getClipAtIndex(i);
			if (clip->output == output && isSectionPart(clip, sectionToPlace)) {
				part = clip;
				break;
			}
		}
		if (!part) {
			continue;
		}
		int32_t length = placementLength(*part, sectionPlacementLength);
		int64_t end = static_cast<int64_t>(sectionPlacementStart) + length;
		bool valid = canPlaceOn(output, sectionPlacementStart, length);
		for (int32_t x = 0; x < kDisplayWidth; ++x) {
			int32_t left = getPosFromSquare(x);
			int32_t right = getPosFromSquare(x + 1);
			if (left < end && right > sectionPlacementStart) {
				bool first = left <= sectionPlacementStart;
				image[y][x] = valid ? (first ? RGB{12, 160, 160} : RGB{6, 65, 65}) : RGB{140, 12, 8};
				if (occupancyMask) {
					occupancyMask[y][x] = 64;
				}
			}
		}
	}
}
