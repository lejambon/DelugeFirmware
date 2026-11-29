# Composition workflow integration

`integration/composition-workflow` combines four feature branches based on
the local `upstream/main` line. Use its Release firmware for the hardware
walkthrough in [docs/COMPOSITION_WORKFLOW.md](docs/COMPOSITION_WORKFLOW.md).

| Parent branch | Ownership |
| --- | --- |
| `feature/clip-note-selection` | Latched Clip View note selection, transpose, undo and copy/paste in place for selected notes. Full-page copy keeps its usual placement. |
| `feature/clip-time-reversal` | Horizontal-first Clip View range reversal, including note expression and Undo. |
| `feature/clip-ghost-notes` | Dim overlays for other parts, switching the edit focus, and the Arranger page and placement context. |
| `feature/arranger-section-placement` | Session section-pad + Song shortcut, Arranger preview and duration, and creating the placements as one Undo action. |

Section Placement was extracted from Ghost Notes. Its early commits are
still in the Ghost Notes history. The current branch tips can each build with
their own Community Features switch.

## Songwriting intent and design

The workflow is for sketching two or three synth or MIDI parts together,
then arranging them and making variations. The player can keep the pitched
MIDI clips as a visual reference after recording external synths to audio.
The [workflow walkthrough](docs/COMPOSITION_WORKFLOW.md) describes the
hardware gestures using Chords, Bass, and Melody.

- Ghost Notes keeps the player in Clip View. In Session, the other parts
  come from the same section. In Arranger, the other parts come from
  placements intersecting the song-time page of the placement you opened.
  Switching focus keeps that page and the pitch register in view.
- The focused part has one bright editable repeat per page. Other repeats
  of that part are dim, and other parts use dim white. Pages showing a
  single editable repeat can each edit the same source loop. Shared source
  edits affect every placement using it. A Unique placement has its own
  clip. Use the real note rows and tick spans to validate projected edits.
- Selection lets the player transpose notes in place and give them to
  another part. Session offers a destination preview and a move on release.
  Arranger requires selection to be finished before switching focus.
  Pitched selection paste preserves pitch and timing, with the song beat
  used between Arranger placements from the same song.
- Section Placement carries the Session parts into Arranger as a group.
  Stock Arranger remains the song overview. Note Time Reverse is a separate
  optional way to make variations.

## Making changes

- Make standalone fixes and changes to each switch on its owning feature
  branch. Merge those branches into integration and resolve shared settings
  registrations and Clip View gesture dispatch together.
- Keep interactions that need multiple features in integration. Direct note
  moves need both Note Selection and visible Ghost Notes. Pasting a selection
  between Arranger placements uses the song beat when that context is
  available. Preserve the hardware-tested behavior when merging parent fixes.
- All four Community Features switches default to Off. The Deluge saves them
  on the SD card. Ghost Notes starts visible in new and loaded songs after
  the switch is enabled. Cross-Screen + click Select hides or shows it for
  that song.
- Update the walkthrough when the user-facing workflow changes. Keep
  gesture regression checks in the verification notes for the change.

## Local checkouts and firmware build

The main worktree at `/home/liam/git/DelugeFirmware` hosts
`integration/composition-workflow` and the shared DBT toolchain. The four
feature worktrees live under its locally ignored `.worktrees` directory at
`.worktrees/clip-ghost-notes`, `.worktrees/clip-note-selection`,
`.worktrees/clip-time-reversal`, and `.worktrees/arranger-section-placement`.
Use `git worktree list` to confirm each path.

From the feature or integration checkout you want to build:

```bash
repo=/home/liam/git/DelugeFirmware
deps="$repo/.worktrees/deps"
export DBT_NO_SYNC=1 DBT_TOOLCHAIN_PATH="$repo"
export CCACHE_DIR="$repo/.worktrees/ccache"
./dbt configure \
  -DFETCHCONTENT_SOURCE_DIR_ARGON="$deps/firmware/argon-src" \
  -DFETCHCONTENT_SOURCE_DIR_ETL="$deps/firmware/etl-src" \
  -DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache
./dbt build release
```

Configure after committing to embed the correct Git revision. Use a fresh
CMake build directory when the checkout moves. The source overrides use local
copies of the dependencies declared in `lib/CMakeLists.txt`. The DBT v22
installation and the dependency sources are on persistent storage.

For hardware testing, copy `build/Release/deluge.bin` to
`$repo/.worktrees/artifacts/deluge-composition-<commit>.bin` from a clean
integration checkout. Report the commit, embedded version, and SHA-256.

## Host checks

Run the 32-bit host suite from integration. These commands use the local
multilib sysroot and the host-specific ETL version from the tests project.

```bash
repo=/home/liam/git/DelugeFirmware
deps="$repo/.worktrees/deps"
host="$deps/host"
sysroot="$host/sysroot"
flags="-m32 -isystem $sysroot/usr/include/x86_64-linux-gnu"
flags="$flags -isystem /usr/include/x86_64-linux-gnu"
flags="$flags -B$sysroot/usr/lib/gcc/x86_64-linux-gnu/13/32/"
flags="$flags -B$sysroot/usr/lib32/ -Wl,-rpath,$sysroot/usr/lib32"
cmake -S tests -B build/host-tests -G 'Ninja Multi-Config' \
  -DCMAKE_C_FLAGS="$flags" \
  -DCMAKE_CXX_FLAGS="-isystem $sysroot/usr/include/x86_64-linux-gnu/c++/13/32 $flags" \
  -DFETCHCONTENT_SOURCE_DIR_ARGON="$deps/firmware/argon-src" \
  -DFETCHCONTENT_SOURCE_DIR_ETL="$host/deluge-tests-etl-20.39.4" \
  -DFETCHCONTENT_SOURCE_DIR_ARGPARSE="$host/argparse-src" \
  -DFETCHCONTENT_SOURCE_DIR_CPPSPEC="$host/cppspec-src" \
  -DFETCHCONTENT_SOURCE_DIR_CPPUTEST="$host/cpputest-src" \
  -DFETCHCONTENT_SOURCE_DIR_CXX-PRETTYPRINT="$host/cxx-prettyprint-src" \
  -DFETCHCONTENT_SOURCE_DIR_SIMDE="$host/simde-src"
cmake --build build/host-tests --config Release
ctest --test-dir build/host-tests -C Release --output-on-failure
```

On hardware, check the shortcuts with the corresponding switches Off, then
follow the walkthrough with the relevant switches On. Check saved switches
after a reboot and the ghost overlay when opening a different song. Check
section placement and Undo on the standalone build when changing that feature.

## Latest hardware handoff

The user confirmed the Arranger Bass opening-page fix in `817da1126`. The
follow-up review build `1502cfa2e` passed all 13 host tests. Hardware feedback
is still pending on its edit guards, expression rollback, ghost head and
tail overlap, and move messages. Its binary is
`.worktrees/artifacts/deluge-composition-1502cfa2e.bin`. Check
`git status -sb` and the feature branch tracking status before assuming the
local review fixes are on GitHub.
