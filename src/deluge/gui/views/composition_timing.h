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

constexpr bool fitsBetween(int32_t start, int32_t length, int32_t previousEnd, int32_t nextStart) {
	return start >= previousEnd && length > 0 && length <= nextStart - start;
}

} // namespace deluge::gui::composition
