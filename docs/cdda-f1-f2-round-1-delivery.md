<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music F-1 and F-2, round 1: delivery (K-UI only)

Status: **delivered 11 December 2026, 07:23 CST. Run on the console the
same day: see [Console result](#console-result-11-december-2026).**
Specs: [cdda-f1-pool-table.md](cdda-f1-pool-table.md), section 7 (the
start-up pool rows), and [cdda-f2-handover-spec.md](cdda-f2-handover-spec.md),
section 5 (direct start).
Evidence: the builds, [cdda-f1-round-1](evidence/cdda-f1-round-1/README.md)
and [cdda-f2-round-1](evidence/cdda-f2-round-1/README.md); the package,
`docs/evidence/cdda-f1-f2-round-1/`.

The two rounds go together in one K-UI build and one console session, as
F-2 5.7 allows. Built on Opus at high effort. Packaged and recorded on Opus at
medium effort.

Baseline:
- K-UI `1ea24df141e9`, installed ([round 3](cdda-bd-round.md); the
  owner's Diagnostics log of 9 December names it).
- CD music reader `2169b7ca8619`, on the card. This round does not
  change it.

## What changed

| Commit | Change |
|---|---|
| `b11dd6bf` | F-1: the six start-up pool rows. The table and the row check, the builder's flag, K-UI's switch, key, read, store and log line, with their host tests |
| `f22538ee` | F-1: the reader-inputs record `9b048ab0…`, no source change |
| `85556a4d` | F-2: the direct start for Unreal Tournament (US). The table, the route and the switch, with their host tests |
| `88487137` | F-2: the reader-inputs record `1da3862e…`, no source change |
| `70cec325` | Merge of remote Main `4e721153` (two documentation commits) |

- **F-1.** With the CD music reader and Virtual VMU Off, K-UI admits six
  programs by a reviewed row of their start-up pool: Hydro Thunder (E),
  Monaco Grand Prix (U), Monaco Grand Prix Racing Simulation 2 (E),
  PenPen (E), PenPen TriIcelon (U), NFL Blitz 2001 (U). The log says
  "Native reader: reviewed start-up pool".
- **F-2.** With the CD music reader, Unreal Tournament (US, `T15125N`)
  starts its game program `UTDC.BIN` in place of the launcher
  `1ST_READ.BIN`. The log says "CD music: this disc's launcher is
  skipped; starting UTDC.BIN". The launch record in
  `KUI/SURVEY/STREAM.TXT` then reads `BOOT UTDC.BIN`,
  `BOOTBYTES 0027CF7C`.
- No reader, menu, start-up, branding or updater change.

## The owner's decision on text A (11 December 2026)

F-2 5.3 step 3 refuses with text A when RAM patches are on. That text
cannot show. K-UI already refuses RAM patches with CD music On for every
disc, before any disc read: "RAM patches require a native game with CD
music Off" (`src/apps/games_retail.c`, about line 1144). The direct
start needs the CD music reader, so step 3 is never reached.

The owner accepts that existing refusal in place of text A. Nothing in
the code changes. F-2 5.3 step 3 and 5.6 check 2 carry a dated note.
The build had stopped before packaging on this point
([F-2 evidence](evidence/cdda-f2-round-1/README.md), "The case that does
not hold").

## The independent read (11 December 2026)

This is F-1 7.6 check 10 and F-2 5.6 check 8.

- A separate Opus reviewer read both code commits, `b11dd6bf` and
  `85556a4d`, read-only.
- **No findings in either commit.**
- Its scope:
  - the row data against the specs;
  - each row-check refusal;
  - the builder's gating;
  - the switches reach K-UI's objects only;
  - the direct start's route order;
  - the boot file name's zeroed tail;
  - the refusals come before any card write;
  - the game's SHA-256 check covers stored records.
- It ran no tests and no builds.

## Delivered

`KUI-CD-Music-F1-F2-Round-1-11DEC2026-0723-CST-70cec325e38a.zip`:
11,399,519 bytes, SHA-256
`6a4e3c358685e8e11c719bca84395cd73272af6988b2acba71c0e35da3b1bfb0`.
Kept outside Git at
`build/cdda-f1-f2-round-1/delivery/out/` in the working copy (`build/`
is ignored; round 3's ZIP was not committed either).

| File | Build | Bytes | SHA-256 | Payload CRC32 |
|---|---|---|---|---|
| `KUI/boot.kui`, `KUI/runtime.kui` (identical) | `70cec325e38a` | 3,866,924 | `890b5942…d1ce60ae0d` | `2CDA6D64` |
| `KUI/SURVEY/STREAM.TXT` (blank, 100 slots, ID `CDF63D39B46F122493D48BB99188D4E8`) | | 154,112 | `597853ef…0dfcf00b` | |
| `CONTROL/KUI/boot.kui`, `CONTROL/KUI/runtime.kui` | `1ea24df141e9` | 3,865,720 | `27152435…7bad7a1` | `7A9B4F30` |

- `CONTROL/` holds the K-UI on the owner's card today: round 3's
  delivered bytes (`docs/evidence/cdda-bd-round/kui-runtime-1ea24df141e9.kui`).
- The new K-UI is the file built by `docs/evidence/cdda-f2-round-1/gui.sh`
  in a clean worktree of `70cec325`. It is also kept as
  `docs/evidence/cdda-f1-f2-round-1/kui-runtime-70cec325e38a.kui`.
- The README, inventory and sums are `package-README.txt`,
  `package-INVENTORY.json` and `package-SHA256SUMS.txt` there. The
  script is `package.py`, the README's source `README.template.txt`.
- The ZIP was unpacked and checked: every sum holds, the two K-UI files
  are identical, the two CONTROL files are identical with SHA-256
  `27152435…`, and `runtime_package.py verify` gives each K-UI's build
  and CRC.
- Before the copy, the README asks the owner to confirm that the
  Diagnostics first line names `1ea24df141e9`, and after it
  `70cec325e38a`. It asks for no photo of that line. It names the CD
  music reader on the card, `2169b7ca8619`.
- **Retained, not in it:** the CD music reader `2169b7ca8619`.
- **Not in it:** readers, KUPs, banks, selection records, settings,
  cards, saves, games and every other module.
- Recorded as `installed` in `docs/gui-lines.json`, with `seen` "not
  yet": the owner has not copied it. Until a run names `70cec325e38a`, a
  result comes from `previous`, `1ea24df141e9`.

## Checks (host and linked only)

From the two build records ([F-1](evidence/cdda-f1-round-1/README.md),
[F-2](evidence/cdda-f2-round-1/README.md)):
- **F-1's rows.**
  - The row check on authored programs passes in the `rules`, `layout`
    and `heap` states, one refusal per line.
  - The compiled table equals the six `round-1` rows. On the owner's
    programs each extent is the whole file, and the ordinary proof finds
    no call.
  - The builder's gating and K-UI's launch check pass in every state.
  - Each row against the installed reader's packaged bytes: all six and
    the five controls pass, equal to the stored results.
- **F-2's row.**
  - The table test passes (92 checks). The compiled row equals 5.1 and
    the owner's two files.
  - The route test on a card image passes: 124 cases with the synthetic
    module, 122 with reader `2169b7ca8619`. The RAM patches case is the
    decision above.
  - The owner's `UTDC.BIN` in place gives 4.5's four results.
- **The 426 programs** [count], round 3's harness. Rows off: all 426 as
  the baseline. Rows on: the six and nothing else. The direct start's
  run is byte-identical to the baseline.
- **Other readers keep their bytes**, before and after each code
  commit: the CD music reader `2169b7ca8619` (`a53928f7…`), the
  installed dual, the Test 84 dual, the physical root and the 24 CE
  recipes.
- **K-UI** `70cec325e38a`: `check_gui_lines.py` passes from the clean
  checkout; `--verify-gui` (1,556 checks) and the CD music route test
  with reader `2169b7ca8619` run against the exact packaged bytes;
  `1ea24df141e9` rebuilt gives its delivered bytes;
  `make test-native-exit-rules` passes in all five states.
- **Independent read:** done, no findings (above).

## The console round

Settings: Background loading New (X), CD music On, Virtual VMU Off. Cold
boot from the copied card. One session, 11 launches. KOF Dream Match
1999 (US) is the control for both rounds and runs once.

| # | Disc | Why |
|---|---|---|
| 1 | KOF Dream Match 1999 (US) | Control: plays today |
| 2 | Monaco Grand Prix Racing Simulation 2 On-line (PAL), if at hand | Control for the put-back |
| 3 | PenPen TriIcelon (US) | Row. Its pool ends inside the reader's start-up memory |
| 4 | Monaco Grand Prix (US) | Row, with layout rule D2 |
| 5 | NFL Blitz 2001 (US) | Row. Its coherence check runs in full |
| 6 | Hydro Thunder (PAL) | Row |
| 7 | PenPen (PAL) | Row |
| 8 | Monaco Grand Prix Racing Simulation 2 (PAL) | Row. Expect the put-back line |
| 9 | Unreal Tournament (PAL) | Control for the game under the reader |
| 10 | Unreal Tournament (US) | The direct start. A match, the music, at least one level change |
| 11 | Unreal Tournament (US), CD music Off | The launcher's own route, as on 6 December |

For each run: does it reach play, and is the disc's music heard. Play a
few minutes past the first loading screen or level change. For Unreal
Tournament: no web browser, and end the run by switching the console
off. Send back `KUI/SURVEY/STREAM.TXT` as it is.

Reading a stop: F-1 7.9 and F-2 5.9. What the round decides: F-1 7.10
and F-2 5.10.

## Console result, 11 December 2026

Evidence: [console-2026-12-11](evidence/cdda-f1-f2-round-1/console-2026-12-11/)
(`STREAM.TXT`, its two readings, the owner's words and the Hydro Thunder
page as text; the photos are not kept).

**Which software ran** [record]. Every launch record names the CD music
reader `2169b7ca8619`, source 1. Slots 001 and 010 name `BOOT UTDC.BIN`,
which only K-UI `70cec325e38a` starts, so the new K-UI ran.

| Slot | Disc | What happened | Music in the report |
|---|---|---|---|
| 000 | KOF Dream Match 1999 (US), control | Played | 92.4 s, 0 rings dry |
| 001 | Unreal Tournament (US), direct start | Played. `BOOTBYTES 0027CF7C`, `BOOTCRC 46509B88`, IPCRC `FE2B9B73` | 124.0 s, 0 dry |
| 002 | Sega Smash Pack Volume 1 (MK-51146) | Launched, no report saved. Not in the plan; not mentioned by the owner | none saved |
| 003 | Monaco GP Racing Simulation 2 On-line (PAL), control | Played. The owner: "skipping music and laggy gameplay" | 88.2 s, 14 dry (9.52 a minute) |
| 004 | PenPen TriIcelon (US), row | Played | 65.3 s, 0 dry |
| 005 | Monaco Grand Prix (US), row | Report saved | **none**: 1 KiB of audio |
| 006 | Hydro Thunder (PAL), row | **Stop page 0x100**, no report saved | none saved |
| 007 | PenPen (PAL), row | Played. The owner: "the screen shifting issue" | 94.5 s, 0 dry |
| 008 | Monaco GP Racing Simulation 2 On-line (PAL), again | Played | 51.7 s, 4 dry (4.64 a minute) |
| 009 | Unreal Tournament (PAL), control | Played. The owner: no music "until I changed the volume" | 148.7 s, 0 dry |
| 010 | Unreal Tournament (US), direct start again | Played | 175.2 s, 0 dry |

Not run: NFL Blitz 2001 (the owner forgot it), Monaco Grand Prix Racing
Simulation 2 (PAL, 17701D; the On-line disc ran twice instead), and run
11, Unreal Tournament (US) with CD music Off (that reader writes no
survey record, and the owner did not say).

### F-2: the direct start works [console]

- Both Unreal Tournament (US) launches played with music, 0 rings dry, and
  3 streams each ended for a read of the game's (its loads in play).
- By F-2 5.10 that is "plays with its music": later launcher discs go
  through F-2 6's review, one K-UI commit each. Their game programs are
  not on hand (Looney Tunes Space Race, Rogue Spear).

### F-1: two rows play, one is silent, one stops [console]

- **PenPen TriIcelon (US) and PenPen (PAL)**: play with music, 0 dry.
  PenPen PAL's shifting picture is F-1 7.9's "distorted or rolling PAL
  picture": the TV's 50/60 Hz, not the reader.
- **Monaco Grand Prix (US)**: started and saved a report, so the row's
  hook passed. The music did not play [record]:
  - 3 PLAY requests, 0 key-ons, 1 KiB of audio, the output stuck in
    "priming";
  - 19 streams begun, 2337 not begun. "Not begun" counts streams with no
    interrupt route or no free channel (`include/kui/toy_cdda_mail.h`);
  - the game holds both spare timers (TMU1 and TMU2 "not taken again").
  Why the streams were not begun is not diagnosed. F-1 7.9 has no row for
  a silent game.
- **Hydro Thunder (PAL)**: the reader's page, code `0x100`, with SP
  `8C007F7C`. Page values in
  [owner-notes.txt](evidence/cdda-f1-f2-round-1/console-2026-12-11/owner-notes.txt).
  - SP `8C007F7C` is the disc dispatch's own stop, as decoded for
    Freestyle ([freestyle-low-keep-result.md](freestyle-low-keep-result.md),
    "Which code stopped"): a card read failed with no CD music stream
    running, a request was refused, or the game called a disc function
    the reader does not handle [code, from that decode]. The stop routine
    sits at the same address, `8C005AD0`, in the round 3 build maps; the
    dispatch's stack depth was not derived again for `2169b7ca8619`.
  - AT, VALUE and EXPECT are the worker's last read of the controller
    port's DMA status; the register rows are old stack words. Neither
    names the call.
  - F-1 7.9 lists 0x100 only as the exit stop. This is the dispatch
    stop, which 7.9 does not list. By F-1 13 that is a diagnosis for
    Fable at max, with the owner's go-ahead first.
  - When it came (start, menu or race) is not known.

### The controls [console]

- **KOF Dream Match 1999**: as before.
- **Monaco GP Racing Simulation 2 On-line**: not a row; this K-UI does
  not change its route. Its music ran dry 9.52 and 4.64 times a minute,
  and all 506 and 300 of its streams began without a spare timer of the
  game's (Test 104's rule). 389 and 201 card blocks were read again. No
  earlier saved report of its music was found to compare with: the 5
  December put-back run saved none for it. That this is what the owner
  heard as skipping is an inference, and so is a link to the missing
  timer.
- **Unreal Tournament (PAL)**: the report shows 148.7 s of music, 0 dry.
  That the music was silent until the volume was changed does not show
  in the report [inference: a volume setting, the game's or the TV's;
  not checked].

### What the round decides

- F-2: the direct start holds for Unreal Tournament (US).
- F-1: the method holds for the PenPen rows. Monaco Grand Prix (US) and
  Hydro Thunder (PAL) pass the hook and then fail, F-1 7.10's third case
  ("a row launches and fails later"): each is its own game's fault class.
  Neither is diagnosed.
- Not decided: Monaco GP Racing Simulation 2 (PAL) was not run. NFL
  Blitz 2001 was run later the same day (below).

### Follow-up the same day: NFL Blitz 2001 and Hydro Thunder with CD music Off

The owner sent four more photos and wrote: "NFL blitz gave me a blue
screen. Hydro thunder also gave me a blue screen shortly after it booted
with both off. With background reader on and CD music off, it gave me a
short blue screen". Pages as text:
[owner-notes.txt](evidence/cdda-f1-f2-round-1/console-2026-12-11/owner-notes.txt).

**Hydro Thunder (PAL) stops on every reader, at the same disc read**
[console, code]:

| Reader | Page | Reading |
|---|---|---|
| Standard `f8807cb16561` (Background Off, CD music Off) | GD REQUEST REJECTED: FN 0, CMD `0x11`, REJECT 7, SP `8C00EA60`, PR `8C1C97B2` | Command 17 is a DMA read (`include/kui/gd_service.h`). Reason 7 is `KUI_RETAIL_GD_REJECT_DESTINATION` (`include/kui/retail_gd.h`): the buffer is not memory the reader may write. PR is the game's caller |
| Standalone New `e5af01888606` (Background New, CD music Off) | GD STOP: FN 0, CMD `0x11`, LBA `85C77`, COUNT `0x75`, DEST `00830040` | The same DMA read: 117 sectors (239,616 bytes) to address `00830040`, as the game passed it (`src/core/retail_gd.c` stores the parameter unchanged) |
| CD music `2169b7ca8619` (the round) | 0x100, SP `8C007F7C` | The disc dispatch's stop; "request rejected" is one of its three causes |

- Every reader accepts a read buffer only in main RAM, by its `0C`, `8C`
  or `AC` address (`guest()` in `src/core/retail_gd.c`). `00830040` has
  none of these, so the request is refused before any read.
- The CD music reader's dispatch runs the same request check, so its
  0x100 page is very probably this refusal too [inference].
- So the stop is not the F-1 row's or the CD music reader's. Hydro
  Thunder (PAL) has no reader that takes it today. No earlier record of
  it playing on K-UI was found.
- What `00830040` means is not settled [inference, two readings]:
  1. the Dreamcast's sound memory, which starts at `00800000`: the game
     reads a sound bank straight into it;
  2. main RAM `8C830040` with its area bits removed, if the console's own
     disc service accepts such an address.
  Which it is, and how the console's own service treats it, were not
  checked. The caller at `8C1C97B2` in the game's program shows how the
  game forms the address.

**NFL Blitz 2001 (US), CD music reader** [console, code]:

- Code 0x100 with SP `8C007F7C`: the disc dispatch's stop, as Hydro
  Thunder's. Which of the three causes is not shown.
- AT and VALUE `8CB2A840`, EXPECT `8C494000`: the worker's last free
  check, the game's block and the lease's start
  (`kui_vmu_native_readonly_release_check`). That free passed, so the
  game was past its first frees. It is not the stop's cause.
- The register rows are old stack words, and the two dump pages are
  built for Kanon (FROM is R12 plus `0x410`); neither names the call.
- When the page came was not stated.

**F-1 7.10 for these two rows**: both launch and then stop at a disc
request, "a row launches and fails later". For Hydro Thunder it is the
game's own disc read, refused by every reader.

## Not established

- Run on a console 11 December; see the result above for what it did
  not cover.
- `tests/test_games_native_witness.py` fails at the base commit, in code
  neither change touches. It is not in either spec's checks and was not
  investigated.
- What each of the six games asks of its pool in play (F-1, 11).
- A CD music reader older than `2169b7ca8619` was not checked against a
  row record.
- What Unreal Tournament (US) needs from its launcher beyond what was
  read (F-2, 11). The boot sectors in memory still name `1ST_READ.BIN`
  after a direct start; whether the game reads that name was not
  checked.
