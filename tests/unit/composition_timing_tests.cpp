#include "gui/views/composition_timing.h"
#include "gui/views/section_placement_timing.h"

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

using deluge::gui::composition::arrangerPasteStart;
using deluge::gui::composition::editableRepeatStart;

// Chords open in bar 5. A copied bar-6 note belongs at the start of Bass.
static_assert(arrangerPasteStart(384 + 96, 480) == 0);
static_assert(arrangerPasteStart(384 + 112, 480) == 16);
static_assert(arrangerPasteStart(384 + 95, 480) == -1);

// Keep the current preference for a complete repeat after a partial one.
static_assert(editableRepeatStart(480, 768, 96, 384, 768) == 480);
static_assert(editableRepeatStart(480, 768, 96, 500, 768) == 576);
static_assert(editableRepeatStart(480, 768, 96, 500, 630) == 480);

using deluge::gui::composition::timeRangesOverlap;

// A four-bar clip view reaches four one-bar Arranger columns.
static_assert(timeRangesOverlap(384, 768, 384, 480));
static_assert(timeRangesOverlap(384, 768, 672, 768));
static_assert(!timeRangesOverlap(384, 768, 768, 864));
// A sub-column view and a partially visible range both light the intersecting column.
static_assert(timeRangesOverlap(490, 496, 480, 576));
static_assert(timeRangesOverlap(470, 490, 480, 576));
static_assert(!timeRangesOverlap(470, 490, 480, 480)); // Triplet spacer.
