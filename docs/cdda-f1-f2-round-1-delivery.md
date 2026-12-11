<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music F-1 and F-2, round 1: delivery (K-UI only)

Status: **delivered 11 December 2026, 07:23 CST. Not yet copied by the
owner. Nothing has run on a console.**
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

## Not established

- Nothing ran on a console.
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
