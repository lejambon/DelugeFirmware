# Try ghost notes and section placement

Use the combined firmware from `integration/composition-workflow`. It includes
ghost notes, note selection and transpose, and time-range reversal.

To install the test build, back up your SD card and copy the supplied
`deluge-composition-<commit>.bin` to its root. With the Deluge off, insert the
card, hold **Shift**, and power on. Wait for the firmware update to finish
before switching off. Start the exercise in a new song.

## 1. Sketch three parts

1. Open **Song** to reach Session. Use the initial synth for **Chords**. Make
   two more synth tracks called **Bass** and **Melody**, or use three presets
   you can recognise by name. In Rows, tap an empty main-grid row for each
   new track. In Grid, use blue edit mode and tap an empty track column on
   the same section row.
2. Put all three clips in the same section. In Rows, **Shift + tap** the
   rightmost coloured section pad beside a clip to cycle its section.
   In Grid, clips on the same row already share a section. Each part needs
   its own track.
3. Set Chords and Melody to **four bars** and Bass to **one bar**. In Clip
   View, hold **Shift** and turn **Horizontal** to change the length.
   Press and turn **Horizontal** to zoom. One bar per page makes it easy to
   count the bars. Turning **Horizontal** on its own pages through them.
4. Enter a chord at the start of each bar. For the first test, keep some of
   the notes close together so they fit on the same eight visible pitch
   rows. Add a simple Bass note on beat one of its first bar. Leave the
   first two Melody bars empty and add a note in bar three and another in
   bar four.

## 2. Edit the parts together

1. Open Chords from Session. Hold **Cross-Screen**, click **Select**, then
   release both. Expect **Ghost notes on** or **GHST**. The focused clip's
   notes are bright. Other pitches in view use dim track colours.
2. Page to the third bar. Hold **Cross-Screen** and turn **Select** until
   you reach Bass. Its editable one-bar source becomes bright. The ghost
   context still corresponds to the third repetition. Turn back to Chords
   and verify that you're still in bar three, in the same register.
3. Return to Chords bar one. Hold **Vertical** and tap a chord note's
   start. Its pad pulses. Keep the selection active and hold **Shift**
   while pressing and turning **Vertical** one detent down to move the
   note down an octave. If the result is offscreen, turn **Vertical**
   without pressing it to find it again.
4. Tap **Learn** to copy. If the selection stays active with the transpose
   pending, clicking **Vertical** confirms it. Hold **Cross-Screen** and
   turn **Select** to focus Bass. Scroll the bottom visible row to the
   destination pitch and the left edge to the destination beat. Hold
   **Shift + Learn** and click **Horizontal**. The selected note appears
   in Bass. A selection paste replaces notes in the pasted span, so use
   an empty destination cell for this exercise. If you want to move the
   note completely, refocus Chords and delete the bright source note.
5. Try adding a note on a dim ghost pad within the active clip. The new
   bright note belongs to the active clip. Switch to the referenced part
   to verify that its source note is still present.

## 3. Place the section twice

1. Stop playback and press **Song** to return to Session. In Rows, hold the
   **rightmost coloured section pad** beside any of the three clips and
   press **Song**. In Grid, enter **blue edit mode**, hold the **left
   sidebar section pad** beside their row, and press **Song**. Release
   both. The Deluge opens Arranger and prompts for a start.
2. Pan with **Horizontal** until bar 1 is visible. Tap its column on the
   main grid. Expect a teal preview on all three destination rows. The
   four-bar clips set the initial duration. Turning **Select** changes
   the duration by one Arranger column per detent. Click **Select** to
   place. Three regular Arranger instances appear, covering bars 1–4.
   The bass repeats once per bar.
3. Press **Song** to return to Session and bring in the same section
   again. First tap bar 1 as a collision test. The occupied rows preview
   red, and clicking **Select** reports the collision. Tap bar 5 and
   click **Select** to place all three clips across bars 5–8. **Back**
   cancels the preview whenever it is open.
4. Press **Back** in normal Arranger to undo the second placement.
   All three instances from that placement should disappear. Press
   **Shift + Back** to redo it. Play from bar 1 and listen for the melody
   entering in bar 3 and again in bar 7.

## 4. Change the second occurrence

1. Stop playback. On the Melody track, **Shift + tap** the head of its
   bar 5 instance. It turns white. Tap a dim tail pad within that instance
   to edit its notes. Change the melody note in bar 7, then press **Song**.
2. Tap the Chords instance's tail near bar 3. The Melody ghost should show
   the original. Return with **Song** and tap the corresponding Chords
   tail near bar 7. The ghost should show the variation. Hold
   **Cross-Screen** and turn **Select** to focus it. Expect the part name
   and **Unique** on OLED, or **UNIQ** on the numeric display. Shared
   sources show **Shared** or **SHRD** when you focus them.
3. Return with **Song**. Hold the head of the second Bass instance and
   turn **Horizontal** to move it one bar later. Enter the Chords
   placement again near bar 5. Bass ghosts now begin at bar 6. When you
   cycle focus at bar 5, Bass has no placement there. Zoom the Arranger
   so each bar spans at least two columns, and use tail pads to inspect
   the exact bar. Open near bar 6 and Bass can be focused again.
4. Add a note to that Bass placement, switch focus to Chords, and press
   **Back**. Undo brings you back to the Bass source and its placement.
   Press **Song** to return to the same region of Arranger.
5. Check the earlier reversal feature while ghosts are visible. In a
   synth clip with selection finished, hold **Horizontal** and one grid
   pad, then press a second pad in a different column. Use endpoints
   that enclose a full short note. Release the encoder before **Back**
   to undo. Only the focused clip's notes should change.
6. Save the exercise song and reopen it. The placements and variation
   are part of the song. Toggle ghost notes on again to inspect them.

Ghosts show programmed notes. The edit ruler follows the focused clip's
source pattern, so a row with its own loop length or direction still uses
its normal editable positions. Section placement gives looping clips a
common duration. A clip set to play once ends after its first pass.

## Optional MIDI and audio pass

1. Save a separate copy of the exercise song. Open the synth part in
   Clip View and press **MIDI** to convert its output where supported.
   Turn **Select** to the channel your external synth receives on.
   Confirm that the notes are still present and the synth responds.
2. Route the external synth's output into the Deluge audio input. In
   Arranger, hold the **Audition** pad on an empty row and press **Select**
   to create an audio track. Hold **Learn/Input + Audition** on that row
   and turn **Select** to choose the input. Press **Select** to exit.
3. Hold **Record** and tap the audio row's **Mute** pad to arm it. Enable
   recording and press **Play** in Arranger. Once the phrase is recorded,
   press **Record** to finish, then stop playback. Play the audio take
   back and retain the MIDI clip so its pitches remain available as
   ghosts.
