/*
 * This file is part of the Synthstrom Audible Deluge Firmware.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <algorithm>
#include <cstdint>

template <typename Note>
constexpr bool selectionPasteOverlaps(const Note* notes, int32_t count, int32_t start, const Note& existing,
                                      int32_t loopLength) {
	const auto intersects = [&](int64_t left, int64_t right) {
		const auto* next = std::lower_bound(notes, notes + count, left - start, [](const Note& note, int64_t tick) {
			return static_cast<int64_t>(note.pos) + note.length <= tick;
		});
		return next != notes + count && static_cast<int64_t>(start) + next->pos < right;
	};
	int64_t end = static_cast<int64_t>(existing.pos) + existing.length;
	return intersects(existing.pos, end) || (end > loopLength && intersects(0, end - loopLength));
}
