#include "gui/views/composition_timing.h"

using deluge::gui::composition::fitsBetween;
using deluge::gui::composition::loopPositionAt;
using deluge::gui::composition::reflectTick;

// Focusing a short part in the third bar keeps both its source phase and its occurrence.
constexpr auto bass = loopPositionAt(227, 32, 96);
static_assert(bass.start == 224 && bass.phase == 3);
constexpr auto chords = loopPositionAt(bass.start + bass.phase, 32, 384);
static_assert(chords.start == 32 && chords.phase == 195);

// A moved variation has its own phase and a reverse pass reflects only within that pass.
constexpr auto variation = loopPositionAt(227, 208, 32);
static_assert(variation.start == 208 && reflectTick(variation.phase, 32) == 12);
static_assert(reflectTick(reflectTick(variation.phase, 32), 32) == variation.phase);

// Allow touching boundaries, and detect overlaps on either side of a proposed placement.
static_assert(fitsBetween(96, 96, 96, 192));
static_assert(!fitsBetween(95, 96, 96, 192));
static_assert(!fitsBetween(96, 97, 96, 192));
static_assert(!fitsBetween(96, 0, 96, 192));

using deluge::gui::composition::pageContaining;
static_assert(pageContaining(384, 384, 384) == 384);
static_assert(pageContaining(384, 480, 384) == 384);
static_assert(pageContaining(384, 864, 384) == 768);
static_assert(pageContaining(384, 1151, 384) == 768);
