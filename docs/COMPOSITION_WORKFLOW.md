# Compose and arrange with ghost notes

Use the combined firmware from `integration/composition-workflow`.

To install it, back up your SD card and copy the supplied
`deluge-composition-<commit>.bin` to its root. With the Deluge off, insert the
card, hold **Shift**, and power on. Wait for the firmware update to finish
before switching off. Start with a new song.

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
4. Enter a chord at the start of each bar and sketch a one-bar Bass
   pattern. Write a melody in bars three and four, leaving the first
   two Melody bars empty.

## 2. Edit the parts together

1. Open Chords from Session. Hold **Cross-Screen**, click **Select**, then
   release both. Expect **Ghost notes on** or **GHST**. The focused clip's
   notes are bright. Other parts use dim white, with darker note tails.
2. To give Bass a note from Chords, go to the first bar. Hold
   **Vertical** and tap the start of the chord note you want. Hold
   **Shift** while pressing and turning **Vertical** down one detent
   to move the selected note down an octave.
3. Tap **Learn** to copy the note in place. If the selection is still
   active, click **Vertical** to confirm the transpose. Hold
   **Cross-Screen** and turn **Select** to focus Bass.
4. Hold **Shift + Cross-Screen** and click **Horizontal** to paste
   gently at the copied pitch and beat. To replace a Bass note that
   overlaps on the same pitch, use **Shift + Learn** and click
   **Horizontal**. If you want to move the note completely, switch
   back to Chords and delete its bright source note.

You can keep composing by holding **Cross-Screen** and turning **Select**
to switch parts. Grid edits apply to the focused clip.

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
   again. Tap bar 5 and click **Select** to place all three clips
   across bars 5–8. **Back** cancels while previewing.
4. Play the arrangement from bar 1 to hear how the parts fit together.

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
2. Open the Chords placement near bar 7 to compose against the new
   Melody variation. Hold **Cross-Screen** and turn **Select** to edit
   the part you want. **Unique** or **UNIQ** identifies the white
   variation. Edits to a **Shared** clip affect every placement that
   uses it.
3. Return with **Song**. Hold the head of the second Bass instance and
   turn **Horizontal** to move it one bar later. Open Chords from a tail
   pad in bar 6. At four bars per screen, the grid shows bars 5–8.
   The entry bar fades over about one second once the grid appears.
   The OLED reads **Song 5.1  1/4**, meaning bar 5 beat 1 at one quarter
   note per column. Bass ghosts are dim white in bars 6–8.
   Hold **Cross-Screen** and turn **Select** to focus Bass. The page stays
   in place. Empty pads in bar 6 briefly light up, and the OLED shows
   **Shared  Edit bar 6**.
4. Edit the bright Bass notes in bar 6. The dim repeats in bars 7–8
   follow your edits. Turn **Horizontal** to page through the Chords placement
   you opened, or press and turn it to zoom. **Song** returns to
   the same region of Arranger. Play through the changes and save
   the song.

If the display says **Edit in source clip**, hold **Cross-Screen**
and click **Select** to turn ghosts off and edit the source directly.

## Optional MIDI and audio pass

1. Save a separate copy of the song. Open the synth part in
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
