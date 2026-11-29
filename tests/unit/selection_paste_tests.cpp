#include "gui/views/selection_paste.h"

namespace {
struct Note {
	int32_t pos;
	int32_t length;
};
constexpr Note selection[]{{0, 4}, {8, 4}};
static_assert(selectionPasteOverlaps(selection, 2, 16, Note{8, 10}, 32));  // Tail crosses the start.
static_assert(!selectionPasteOverlaps(selection, 2, 16, Note{20, 4}, 32)); // Exact adjacency in a gap.
static_assert(!selectionPasteOverlaps(selection, 2, 16, Note{12, 4}, 32)); // Ends at the first note.
static_assert(selectionPasteOverlaps(selection, 2, 0, Note{30, 3}, 32));   // Tail wraps into the first note.
static_assert(!selectionPasteOverlaps(selection, 2, 0, Note{30, 2}, 32));
} // namespace
