#include "gui/views/section_placement_timing.h"
#include <limits>

using deluge::gui::composition::defaultSectionLength;
using deluge::gui::composition::stepSectionLength;

static_assert(defaultSectionLength(96, -2, 384) == 96);
static_assert(defaultSectionLength(96, -1, 384) == 96);
static_assert(defaultSectionLength(96, 0, 384) == 96);
static_assert(defaultSectionLength(96, 1, 384) == 96);
static_assert(defaultSectionLength(96, 3, 384) == 288);
static_assert(defaultSectionLength(96, 5, 380) == 380);
static_assert(defaultSectionLength(std::numeric_limits<int32_t>::max(), 9999, 384) == 384);

static_assert(stepSectionLength(200, 96, 1, 384) == 288);
static_assert(stepSectionLength(200, 96, -1, 384) == 192);
static_assert(stepSectionLength(200, 96, 2, 384) == 384);
static_assert(stepSectionLength(200, 96, -2, 384) == 96);
static_assert(stepSectionLength(192, 96, 1, 384) == 288);
static_assert(stepSectionLength(192, 96, -1, 384) == 96);
static_assert(stepSectionLength(192, 96, 0, 384) == 192);
static_assert(stepSectionLength(95, 96, -1, 384) == 95);
static_assert(stepSectionLength(95, 96, 1, 384) == 96);
static_assert(stepSectionLength(96, 96, -1, 384) == 96);
static_assert(stepSectionLength(289, 96, 1, 380) == 289);
static_assert(stepSectionLength(289, 96, -1, 380) == 288);
static_assert(stepSectionLength(100, 96, 5, 380) == 288);
static_assert(stepSectionLength(300, 96, -5, 380) == 96);
