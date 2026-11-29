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
   notes are bright. Other parts use dim white, with darker note tails.
2. Page to the third bar. Hold **Cross-Screen** and turn **Select** until
   you reach Bass. Its editable one-bar source becomes bright. The ghost
   context still corresponds to the third repetition. Turn back to Chords
   and verify that you're still in bar three, in the same register.
3. Return to Chords bar one. Hold **Vertical** and tap a chord note's
   start. Its pad pulses. Keep the selection active and hold **Shift**
   while pressing and turning **Vertical** one detent down to move the
   note down an octave. If the result is offscreen, turn **Vertical**
   without pressing it to find it again.
4. Tap **Learn** to copy. Expect **Copied … in place** or **INPL**.
   If the selection stays active, click **Vertical** to confirm the
   transpose. Hold **Cross-Screen** and turn **Select** to focus Bass.
   Put an unrelated Bass note on the same beat at a different pitch.
5. Scroll pitches away from the copied note and change zoom. Hold
   **Shift + Cross-Screen** and click **Horizontal** to paste gently.
   Return to the copied pitch and beat. The note appears at the exact
   pitch and clip position it had in Chords. The unrelated note stays.
6. Try the gentle paste again. Expect **Notes overlap** or **OVLP**.
   Change the length of the Bass note, then hold **Shift + Learn** and
   click **Horizontal** to overwrite. The copied duration comes back.
   A sustain on the same pitch can be replaced if it overlaps, even if
   it starts earlier. Other pitches and gaps stay intact. **Back** undoes
   one paste. If you want to move the note completely, refocus Chords and
   delete the bright source note.
7. **Learn + click Horizontal** copies the visible page. A page copy
   still pastes relative to the destination viewport.
8. Try adding a note on a dim ghost pad within the active clip. The new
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
   four-bar clips set the initial duration. The OLED keeps the start,
   length, and controls visible during preview. Turning **Select**
   changes the duration by one Arranger column per detent. Click
   **Select** to place. Expect **Section placed** or **PLAC**.
   Three regular Arranger instances appear, covering bars 1–4.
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

1. Stop playback. In Arranger, tapping a dim **tail** opens the
   placement. Tapping the bright **head** removes it. On the Melody
   track, **Shift + tap** the head of its bar 5 placement to make it
   white. This conversion clears Undo history. Tap its tail, change
   the melody note in bar 7, then press **Song**.

   If you make the wrong placement white, note its start and length,
   then remove it by tapping its head. In Session Rows, hold the
   original clip’s main-grid pad and press **Song** to drag it into
   Arranger. Use **Horizontal** to position it and release the pad.
   Restore the original length using Arranger’s length controls.
2. Tap the Chords instance's tail near bar 3. The Melody ghost should show
   the original. Return with **Song** and tap the corresponding Chords
   tail near bar 7. The ghost should show the variation. Hold
   **Cross-Screen** and turn **Select** to focus it. Expect the part name
   and **Unique** on OLED, or **UNIQ** on the numeric display. Shared
   sources show **Shared** or **SHRD** when you focus them. Editing a
   shared clip changes every placement that uses that clip.
3. Return with **Song**. Hold the head of the second Bass instance and
   turn **Horizontal** to move it one bar later. Open Chords from a tail
   pad in bar 5 or 6. At four bars per screen, both open bars 5–8.
   The entry bar fades over about one second once the grid appears.
   The OLED reads **Song 5.1  1/4**, meaning bar 5 beat 1 at one quarter
   note per column. Bass ghosts are dim white in bars 6–8.
   Hold **Cross-Screen** and turn **Select** to focus Bass. The page stays
   in place. Empty pads in bar 6 briefly light up, and the OLED shows
   **Shared  Edit bar 6**. Bar 6 is bright and editable. Bars 7–8 show
   much dimmer repeats that update when you edit bar 6.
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

## 5. Check paging on a longer placement

1. On a copy of the exercise song, extend a Chords placement to eight
   bars with room on its track. At four bars per screen, tap a tail pad
   in its sixth bar. Expect the second page, placement bars 5–8, and a
   brief pulse on the tapped bar.
2. Turn **Horizontal** left to the first page and right to the second.
   Horizontal ranges over the Chords placement you opened, even
   after focusing Bass. If Bass goes out of view on the next page,
   focus returns to Chords. Press and turn **Horizontal** and check
   that the zoom readout updates while you turn. At one bar per page
   on Chords, the OLED shows the song position and **1/16**, without
   the edit-range label when the whole page is editable. The numeric
   display shows position on paging and current zoom while adjusting.
   **Song** returns to the corresponding area of normal Arranger.

The bright repeat is the edit target. Dim repeat pads show linked notes
and reject direct edits. If a reversed pass or independently timed row
can’t map safely to source editing, the display says **Edit in source
clip**. Use **Cross-Screen + click Select** to turn ghosts off and work
in the normal clip editor. In-place paste from an Arranger page must
fit the focused repetition, but can land offscreen when its timing and
pitches map safely. A clip set to play once ends after its first pass.

To check the focus guard, select a note on a page with just one pitched
part and hold **Cross-Screen** while turning **Select**. Expect **No other
part on this page**. Your selection remains active.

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
