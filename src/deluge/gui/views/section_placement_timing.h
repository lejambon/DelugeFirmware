/*
 * This file is part of the Synthstrom Audible Deluge Firmware.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <cstdint>

namespace deluge::gui::composition {

constexpr bool fitsBetween(int32_t start, int32_t length, int32_t previousEnd, int32_t nextStart) {
	return start >= previousEnd && length > 0 && length <= nextStart - start;
}

} // namespace deluge::gui::composition
