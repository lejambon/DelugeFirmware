/*
 * This file is part of the Synthstrom Audible Deluge Firmware.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <algorithm>
#include <cstdint>

namespace deluge::gui::composition {

constexpr bool fitsBetween(int32_t start, int32_t length, int32_t previousEnd, int32_t nextStart) {
	return start >= previousEnd && length > 0 && length <= nextStart - start;
}

constexpr int32_t defaultSectionLength(int32_t passLength, int32_t repeats, int32_t maxLength) {
	return std::min<int64_t>(static_cast<int64_t>(passLength) * std::max(repeats, int32_t{1}), maxLength);
}

constexpr int32_t stepSectionLength(int32_t length, int32_t passLength, int8_t offset, int32_t maxLength) {
	const int32_t maxPasses = maxLength / passLength;
	if (!offset || !maxPasses) {
		return length;
	}
	int32_t passes = length / passLength;
	if (offset < 0 && length % passLength) {
		++passes;
	}
	const int32_t target = std::clamp<int64_t>(static_cast<int64_t>(passes) + offset, 1, maxPasses) * passLength;
	return (offset > 0 ? target > length : target < length) ? target : length;
}

} // namespace deluge::gui::composition
