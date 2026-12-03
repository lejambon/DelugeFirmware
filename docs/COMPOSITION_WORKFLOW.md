# Compose and arrange with ghost notes

Use the combined firmware from `integration/composition-workflow`.

To install it, back up your SD card and copy the supplied
`deluge-composition-<commit>.bin` to its root. With the Deluge off, insert the
card, hold **Shift**, and power on. Wait for the firmware update to finish
before switching off.

Hold **Shift** and click **Select** to open Settings. In **Community
Features**, enable **Ghost Notes** (**GHST**), **Note Selection** (**NSEL**),
and **Section Placement** (**SECT**). These switches stay enabled across
boots. Start with a new song. For chromatic sketching, set **Settings →
Defaults → Scale → Init Scale → None** before creating the song and clips.

In scale mode, out-of-scale notes appear on a neighboring row. The song key
determines whether they appear below or above their pitch. Ghost Notes uses the
focused clip's layout even when the other part is chromatic.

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

1. Open Chords from Session. The focused clip's notes are bright. Other
   parts use dim white, with darker note tails. To temporarily hide or show
   ghosts for this song, hold **Cross-Screen** and click **Select**.
2. To give Bass a note from Chords, go to the first bar. Hold **Vertical**
   and tap the start of the chord note you want. Press and turn **Vertical**
   one detent counterclockwise to move it down an octave. Add **Shift**
   when you want to move one pitch row instead.
3. While the note is selected, hold **Cross-Screen** and turn **Select**
   until the display shows **Move 1 note to Bass**. Release
   **Cross-Screen** to move the note. It stays selected in Bass. Click **Vertical** to keep the move
   and finish selecting. Press **Back** immediately after the move to return
   to Chords with the note still selected at its transposed pitch. You can
   retry the move, click **Vertical** to keep the transpose, or press
   **Back** again to restore the original pitch and exit selection.
   **Back** during the preview cancels it.

If you see **Starts past destination loop**, choose a note in the first
bar of Chords so its full length fits in the one-bar Bass clip.

With selection finished, hold **Cross-Screen** and turn **Select** to
switch parts. Grid edits apply to the focused clip.

In scale mode, a selection tap on a shared pad picks the visible pitch. A
two-pad pitch span includes accidentals assigned to those rows, even when
another note covers them. With a selection latched, **Shift + press and turn
Vertical** moves it by scale rows. Pasting or moving a selected note to another
part keeps its pitch and adds it as an accidental if needed.

## 3. Place the section twice

1. Stop playback and press **Song** to return to Session. In Rows, hold the
   **rightmost coloured section pad** beside any of the three clips and
   press **Song**. In Grid, enter **blue edit mode**, hold the **left
   sidebar section pad** beside their row, and press **Song**. Release
   both. The Deluge opens Arranger and prompts for a start.
   If you turned **Vertical** to reorder a held section in Grid, release the
   section pad to finish the reorder before holding it again for placement.
2. Pan with **Horizontal** until bar 1 is visible. Tap its column to
   preview the three parts in teal. Click **Select** to place them across
   bars 1–4 with the default Session repeat setting. Bass repeats once per
   bar. A finite Session repeat count sets the starting number of passes.
   Each pass is the length of the longest clip. Turn **Select** to step
   between whole passes, or hold **Shift** and turn **Select** to trim by
   one column at the current zoom. You can also hold the start pad and tap
   the last column on the same row. The display shows the adjusted length
   even before you tap a start column.

3. Press **Song** to return to Session and bring in the same section
   again. Tap bar 5 and click **Select** to place all three clips
   across bars 5–8. **Back** cancels while previewing.
4. To listen during a preview, use **Play** or **Horizontal + Play** as in
   stock Arranger. Hold the preview's start pad and press **Play** to start
   or restart the existing arrangement from that exact point. With the
   internal clock, playback stops when there are no placements left to play.
   When adding a section at the end, use **Horizontal + Play** from an earlier
   page to hear the lead-in. Stop playback before clicking **Select** to
   commit the preview. **Shift + click Select** leaves it open and shows
   **Finish placing first**. If Sticky Shift is latched, tap **Shift** to
   unlatch it before committing. Finish or cancel the preview before opening
   Settings.

## 4. Change the second occurrence

1. Stop playback. In Arranger, tapping a dim **tail** opens the
   placement. Tapping the bright **head** removes it. On the Melody
   track, **Shift + tap** the head of its bar 5 placement to make it
   white. This conversion clears Undo history. Tap its tail, change
   the melody note in bar 7, then press **Song**. If existing notes look
   pale in Clip View, press and turn **Horizontal** to zoom in. Deluge
   shows notes in a pale colour when they start between the grid lines
   at the current zoom.

   If you make the wrong placement white, note its start and length,
   then remove it by tapping its head. In Session Rows, hold the
   original clip’s main-grid pad and press **Song** to drag it into
   Arranger. Use **Horizontal** to position it and release the pad.
   Restore the original length using Arranger’s length controls.
2. Open the Chords placement near bar 7 to compose against the new
   Melody variation. Hold **Cross-Screen** and turn **Select** to edit
   the part you want. **Unique** or **UNIQ** identifies the white
   variation. Edits to a **Shared** clip affect every placement that
   uses it. In Arranger, finish selecting before switching focus. Click
   **Vertical** to keep pending edits, or press **Back** to cancel them.
   To move notes between clips, open the source clip from Session.
3. To bring Bass in later for the second occurrence, return with **Song**,
   hold the head of that Bass placement, and turn **Horizontal** to move it
   one bar later. Open Chords at bar 6, then switch focus to Bass. Edit the
   bright Bass notes in bar 6. The dim repeats in bars 7–8 follow your edits.
4. Press and turn **Horizontal** to zoom as needed. The brief zoom popup
   shows the new grid resolution. On OLED, the position and zoom readout
   stays up to date after the popup clears. Press **Song** to return to the
   same Arranger overview. A soft blue pulse marks the visible time range
   with a stronger tint on the focused track. Play through the changes
   and save the song.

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
