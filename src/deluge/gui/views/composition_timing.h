/*
 * This file is part of the Synthstrom Audible Deluge Firmware.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <cstdint>

class Output;

namespace deluge::gui::composition {

struct GhostFocusPosition {
	int32_t loopStart = 0;
	Output* entryOutput = nullptr;
	int32_t entryStart = -1;
	int32_t entryEnd = 0;
	int32_t pageStart = 0;
	int32_t referenceTick = 0;
	int32_t returnScroll = 0;
	int32_t returnZoom = 0;
	int32_t returnTrack = 0;
};

constexpr int32_t pageContaining(int32_t start, int32_t tick, int32_t width) {
	return start + ((tick - start) / width) * width;
}

constexpr int32_t reflectTick(int32_t tick, int32_t loopLength) {
	return loopLength - 1 - tick;
}

struct LoopPosition {
	int32_t start;
	int32_t phase;
};

constexpr LoopPosition loopPositionAt(int32_t tick, int32_t placementStart, int32_t loopLength) {
	int32_t phase = (tick - placementStart) % loopLength;
	return {tick - phase, phase};
}

constexpr int32_t editableRepeatStart(int32_t placementStart, int32_t placementEnd, int32_t loopLength,
                                      int32_t pageStart, int32_t pageEnd) {
	int32_t start = pageStart > placementStart ? pageStart : placementStart;
	int32_t first = loopPositionAt(start, placementStart, loopLength).start;
	int32_t next = first + loopLength;
	int32_t end = pageEnd < placementEnd ? pageEnd : placementEnd;
	return first < start && static_cast<int64_t>(next) + loopLength <= end ? next : first;
}

constexpr int32_t arrangerPasteStart(int32_t sourceSongTick, int32_t destinationRepeatStart) {
	return sourceSongTick - destinationRepeatStart;
}

constexpr bool timeRangesOverlap(int32_t start, int32_t end, int32_t otherStart, int32_t otherEnd) {
	return start < end && otherStart < otherEnd && start < otherEnd && otherStart < end;
}

constexpr bool fitsBetween(int32_t start, int32_t length, int32_t previousEnd, int32_t nextStart) {
	return start >= previousEnd && length > 0 && length <= nextStart - start;
}

} // namespace deluge::gui::composition
