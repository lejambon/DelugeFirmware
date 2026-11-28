/*
 * Copyright © 2019-2023 Synthstrom Audible Limited
 *
 * This file is part of The Synthstrom Audible Deluge Firmware.
 *
 * The Synthstrom Audible Deluge Firmware is free software: you can redistribute it and/or modify it under the
 * terms of the GNU General Public License as published by the Free Software Foundation,
 * either version 3 of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY;
 * without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program.
 * If not, see <https://www.gnu.org/licenses/>.
 */

#include "model/consequence/consequence_note_array_change.h"
#include "definitions_cxx.hpp"
#include "model/clip/instrument_clip.h"
#include "model/note/note_row.h"

ConsequenceNoteArrayChange::ConsequenceNoteArrayChange(InstrumentClip* newClip, int32_t newNoteRowId,
                                                       NoteVector* newNoteVector, bool stealData,
                                                       bool recreateMissingRow)
    : recreateMissingRow(recreateMissingRow) {
	type = Consequence::NOTE_ARRAY_CHANGE;
	clip = newClip;
	noteRowId = newNoteRowId;
	if (recreateMissingRow) {
		auto* row = clip->getNoteRowFromId(noteRowId);
		muted = row->muted;
		colourOffset = row->colourOffset;
		probabilityValue = row->probabilityValue;
		fillValue = row->fillValue;
		iteranceValue = row->iteranceValue;
		loopLengthIfIndependent = row->loopLengthIfIndependent;
		sequenceDirectionMode = row->sequenceDirectionMode;
	}

	// Either steal the data...
	if (stealData) {
		backedUpNoteVector.swapStateWith(newNoteVector);
	}

	// Or clone it...
	else {
		backedUpNoteVector.cloneFrom(newNoteVector);
	}
}

Error ConsequenceNoteArrayChange::restoreMissingRow() {
	// Recalculating the scale can prune empty melodic rows between the edit and its restoration.
	if (!recreateMissingRow || !backedUpNoteVector.getNumElements() || clip->getNoteRowFromId(noteRowId)) {
		return Error::NONE;
	}
	auto* row = clip->noteRows.insertNoteRowAtY(noteRowId, nullptr);
	if (!row) {
		return Error::INSUFFICIENT_RAM;
	}
	row->muted = muted;
	row->colourOffset = colourOffset;
	row->probabilityValue = probabilityValue;
	row->fillValue = fillValue;
	row->iteranceValue = iteranceValue;
	row->loopLengthIfIndependent = loopLengthIfIndependent;
	row->sequenceDirectionMode = sequenceDirectionMode;
	row->lastProcessedPosIfIndependent = 0;
	row->repeatCountIfIndependent = 0;
	row->currentlyPlayingReversedIfIndependent = false;
	return Error::NONE;
}

Error ConsequenceNoteArrayChange::revert(TimeType time, ModelStack* modelStack) {
	if (auto error = restoreMissingRow(); error != Error::NONE) {
		return error;
	}
	NoteRow* noteRow = clip->getNoteRowFromId(noteRowId);
	if (!noteRow) {
		return recreateMissingRow ? Error::NONE : Error::BUG;
	}

	noteRow->notes.swapStateWith(&backedUpNoteVector);

	return Error::NONE;
}
