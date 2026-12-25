<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music rule E1: delivery (K-UI and CD music reader)

Status: **delivered 9 December 2026, 07:01 CST. Run on the console 9
December: Ms. Pac-Man Maze Madness and Jedi Power Battles, which K-UI
`945f4e0a836c` refuses, started and played with no page. Ms. Pac-Man's
music played, with one silence the reader's counters do not show. Freestyle
Scooter did not start, on any reader (not an E1 fault). KOF Dream Match 1999 (control) as before
([result](#console-result-9-december-2026)).**
Spec: [cdda-e1-allocator-spec.md](cdda-e1-allocator-spec.md).
Evidence: `docs/evidence/cdda-e1-round/`.

The owner, 9 December 2026: "Start building and KOF as control". KOF Dream
Match 1999 (US, T3101N) is a required control row (spec section 7, commit
`b97b6d12`).

Built on Opus at high effort, with ultracode off. Packaged and recorded on
Opus at medium effort.

Baseline:
- K-UI `945f4e0a836c`, installed ([round D-1](cdda-d1-round.md)).
- CD music reader `201d5199b434`, H2-A ([record](cdda-h2a-delivery.md)).

## What changed

- **`dac0a612` (reader side).**
  - The shared record form is heap family 5, layout 3, under
    `KUI_NATIVE_HEAP_V201`.
  - The stage gets the 2.01 tables and checks.
  - The worker's row is (5, 3).
  - The release hook adds `mov r0,r5`, so 2.01's release gets the saved
    mask in R5.
  - `retail_entry.S` publishes KUIXRL01 `0x8000003F`.
  - The toy-suite switch `TOY_HEAP_V201`.
- **`36d3b303` (K-UI side).**
  - The 2.01 scan runs only when no allocator is found, only for the
    combined CD music reader publishing bit 31, and only with Virtual VMU
    Off.
  - It adds the builder's `heap_v201` argument, the gate, the 2.01
    repeat keys, the log line `Native reader: allocator syMalloc 2.01` and
    `Makefile.dc`'s flags.
  - It adds host tests.
- **`2ef39f4e`:** the reader-inputs record. This is K-UI build
  `2ef39f4e2f3c`.
- **Not changed:** every other module and recipe; menus, start-up,
  branding and the updater. Manual copy only; no updater catalog entry.

### Where the delivery departs from the spec

- **Routing: 29 keep today's text, plus 2 that now meet the pool rule.**
  The spec says "28 READY and 31 with today's text". The routing run gives
  28 READY and 29 with the control's result and text. The 2 Jeremy
  McGrath Supercross 2000 programs (PAL and US) give POOL_SMALL instead of
  UNSUPPORTED. Checks 1 and 6 already predicted this: their new record
  meets the pool rule. Both are still refused.
- **The recipe line.** Spec 3.7 puts `TOY_HEAP_V201=1` in H2-A's
  `build.sh`. It is in this round's `docs/evidence/cdda-e1-round/build.sh`
  instead (line 47), so H2-A's evidence stays as it was delivered. The
  built reader's `toy-suite-config` names the switch, and the reader
  publishes `0x8000003F` (check `xrl`).
- **"175" in check 2** is the spec's table-match count. It includes 6 of
  the 18 ambiguous programs. It was not recounted.
- **The hook's absolute address** is 4 bytes lower than the spec's
  estimate of `0x8C10B902`. The hook's size, 0xA8, and its literals at
  +0x98 are as specified.
- **The test harness's `fixture_build_heap`** never calls the real
  `kui_vmu_native_resolution_cache_build_heap`. `route59.sh` runs a
  one-line sed copy of `tests/test_games_native_cache.c` so that, for an
  original program, it calls the real builder with `heap_v201`. The
  repository's test file is unchanged.

## Delivered

`KUI-CD-Music-Allocator-201-09DEC2026-0701-CST-2ef39f4e2f3c-36d3b303a1cd.zip`:
11,807,479 bytes, SHA-256
`dcdcd321c5bb141da4934a091b5e8bd7e5767cca45d3bb82891fd729f967f3e1`.

| File | Build | Bytes | SHA-256 | Payload CRC32 |
|---|---|---|---|---|
| `KUI/boot.kui`, `KUI/runtime.kui` (identical) | `2ef39f4e2f3c` | 3,857,552 | `2537a045…5426c0f6` | `615FFE6B` |
| `KUI/apps/games/retail-native-cdda.kui` | `36d3b303a1cd` | 362,864 | `d7defb96…986b4bf70` | `AD1D95F1` |
| `KUI/SURVEY/STREAM.TXT` (blank, ID `41CD821AA7728625F25939923C590EF8`) | | 154,112 | `30205b73…b2b32e9f1f72ca0` | |
| `CONTROL/KUI/boot.kui`, `CONTROL/KUI/runtime.kui` | `945f4e0a836c` | 3,857,004 | `61698c30…83eada6` | `53EF35E9` |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` | `201d5199b434` | 362,084 | `a9b589d4…4515365` | `3B02955D` |

- `CONTROL/` holds the files on the owner's card today:
  - the K-UI from round D-1's delivered archive, which is also kept as
    `kui-runtime-945f4e0a836c.kui`;
  - the reader from `docs/evidence/cdda-h2a/`.

  Both were checked against their recorded hashes. Rebuilding K-UI at
  `945f4e0a` gives the same `61698c30…` bytes (`gui.txt`).
- The new reader's bytes are also in
  `retail-native-cdda-36d3b303a1cd.kui`. The README, inventory and sums are
  in `package-README.txt`, `package-INVENTORY.json` and
  `package-SHA256SUMS.txt`.
- Before the copy, the README asks the owner to confirm that the
  Diagnostics first line names `945f4e0a836c`, and after it
  `2ef39f4e2f3c`. It asks for no photo of that line.
- **Not in it:** KUPs, banks, selection records, settings, cards, saves,
  games and every other module.

## Room and stack

| Build | Code | Read-only data | Data | Stack | Stage ends |
|---|---|---|---|---|---|
| `201d5199b434` rebuilt (= delivered) | `0xBF54` | `8C10BFA4`, 0xAAC | `AC10CA60` | 0x7C0 | `8CED4A28` |
| `36d3b303a1cd` (E1) | `0xBF50` | `8C10BFA0`, 0xAB4 | `AC10CA60` | 0x7C0 | `8CED4D28` |

- **The worker's data did not move.** It stays at `AC10CA60`, so the
  spec's stop rule (3.9) did not apply.
- The worker's code is 4 bytes shorter and its read-only data 8 bytes
  longer.
- The stage grew by 0x300 bytes: the 2.01 tables and checks. It still ends
  far below `8CF00000`.
- `stack_depth.py` passes on both. The worst callback is 1,608 bytes on
  both.

## Checked on the computer

Clean worktrees: B at `f725286f` and U at `2ef39f4e` (K-UI) / `36d3b303`
(reader). The files are `build.sh`, `gui.sh`, `build-output.txt`,
`gui.txt` and `checks.txt` (51 steps, none failed). Spec section 5,
checks 1 to 8, and no more:

| Check | Result |
|---|---|
| 1. Records over the 426 (`check1.py`, `check1.txt`) | With the switch off, and with the switch on but no bit: 426 of 426 equal round D-1's 16 columns, 164 records. With the bit: 164 → 194; 30 new, all family 5, kind 1, layout 3, not tail, layout rule 0, each replayed in the new decoder. The data-word proof is used by 2 (Test Drive Le Mans, Le Mans 24 Hours). The pool rule refuses 2 (Jeremy McGrath). 0 other rows changed. K-UI's decoder builds with `KUI_NATIVE_TAIL_HEAP_PROOF=1` (`decoder-flags`) |
| 2. The 2.01 tables on the originals (`check2.txt`) | The 2.01 scan finds 59, and the stage's check passes 59: the E1 list, none of the other 367. The plain scan finds 319 (families 1 and 3), all passing, none of the 59. Four targeted refusals on Ms. Pac-Man (fixed word in allocate, in release, a role literal, `6703` in a 2.01 head): each is refused by K-UI and by the stage |
| 3. The allocator steps with each game's own code (`check3-v201-execution.json`) | 28 of 28 programs: the placeholder and payload land where specified; the mask and the stack come back |
| 4. The release hook, linked | `restart-test-new`: 12 tests, 0 skipped. It includes Ms. Pac-Man's own 2.01 release through the linked hook at mask 0 and 15, with a pointer and with 0. `restart-test-control`: 12 tests, OK; only the 2 tests that need the 2.01 build were skipped. H2-A's start tests (4) and H1's routine tests (10) pass on the new build and on the control, none skipped. S's driver restart passes |
| 5. The worker's host build | `heap-tests`, including `syMalloc 2.01: 42 targeted cases` and the heap family and lease checks (11,778) |
| 6. K-UI's gate | The fifth state, `heap`, of `run_native_exit_rules.sh` passes: `PASS syMalloc 2.01 in the launch check` (bit 31, withdraw value, Virtual VMU Off only, its own repeat keys, READER_TOO_OLD under the plain key, the line before the pool rule, the proof's switch and bits, no record stored for a rule's layout). Launch check 152,347; builder 32,192 |
| 7. Standing | See the paragraph below this table |
| 8. One independent review, medium effort, session model | No correctness finding (below) |

**Check 7 in detail.**
- **Room and stack:** in the section above.
- **Readers, byte for byte:**
  - The control recipe gives `a9b589d4…` (= delivered) in B and in U.
  - The installed New dual reader, Test 84's dual reader and the Standard
    physical reader are equal in B and U.
  - All 24 Windows CE recipes are the same.
  - The 22 objects that differ between the two controls differ only in
    symbols or relocations.
- **K-UI's objects against `945f4e0a836c` rebuilt:** 265 are identical and
  5 differ:
  - `vmu_native_heap.o` and `vmu_native_resolution_cache.o`: the 2.01
    code;
  - `games_retail.o`: the gate, the key and the log line, plus renumbered
    switch tables;
  - `main-runtime.o` and `games_library.o`: the build text only, with
    equal section sizes.
- **The four existing exit-rule states** keep their counts:
  - off: launch check 150,093, hints 1,688;
  - forms: launch check 150,093, hints 1,802;
  - rules: launch check 151,908, builder 12,070, exit rules 82,026,
    island proof 3,291;
  - layout: launch check 152,120, layout rules 2,503, builder 12,608.
- **Placement under the switch:** stage placement 1,601,455 and bottom
  placement 28,791.
- **Then, all passing:**
  - the hints test;
  - the CD music route on the new reader;
  - the reader's VGA and `make test-game-vga`;
  - hook put-back, TV 60 and memory fit;
  - `xrl`: published `0x8000003F`; allowed `0x3F` as the combined reader
    and `0x00` as another module; the 2.01 rule for the combined reader
    only;
  - `xrl-control`: `0x3F`, no 2.01 rule;
  - the reader-inputs record and `stage_distribution.py`.
- **The K-UI package:**
  - `runtime_package.py verify`;
  - `boot.kui` is byte-equal to `runtime.kui`;
  - `--verify-gui` with the stage;
  - the receipt;
  - `check_gui_lines.py` from the clean checkout;
  - two 2.01 strings in K-UI.
- **Production routing over the 59 originals** (`route59.sh`,
  `route59.json`, `route59.txt`). This is K-UI's launch check with the
  K-UI flags and the packaged readers, on the CD music route with Virtual
  VMU Off:
  - new reader: 28 READY (family 5, layout 3, all replayed);
  - 29 with the control's result and text;
  - 2 POOL_SMALL (above);
  - the 2.01 log line on 30 launches.

  The control reader gives UNSUPPORTED on all 59.
- **Suites that skip:** `test_vmu_native_heap_execution.py` (6) and
  `test_vmu_native_heap_call_execution.py` (10) skip in
  `native-placement-host-tests`, because that target supplies no original
  programs. Check 3 runs the 2.01 steps on the originals instead.

### The review

One reviewer read `git diff f725286f 2ef39f4e` against spec sections 3 and
4. It ran nothing, because no SH toolchain was installed in its setting.
It found no correctness bug. It confirmed:
- the gates;
- that each repeat-launch record is read back under the key it was
  written with;
- the hook's layout, by instruction count;
- the 2.01 tables, by script against the evidence file;
- that builds without the switch keep the same code.

Its notes:
- **Incremental K-UI builds.** The new global
  `-DKUI_NATIVE_HEAP_V201=1` (`Makefile.dc:298`) does not make every K-UI
  object depend on `Makefile.dc`. An incremental build could mix objects
  built with and without it. The delivered K-UI is a clean build from a
  clean worktree, so it is not affected.
- **Admission does not itself check Virtual VMU Off.** Admission
  (`native_sdk_proof_capability.h:27`) and the hint path check bit 31 but
  not Virtual VMU Off. No code path writes a family-5 record that would
  reach them, and spec 3.2 uses this single function by design.
- **The recipe line** (above).

None needs a code change for this round.

## Not measured

Left unmeasured, by the owner's rule on usage:
- **Any console run.**
- **No mutation testing**, by the owner's word of 8 December.
- **The time of K-UI's extra scan** at a first launch, and of the extra key
  reads.
- **Everything in spec section 9** is still open: per-game CD audio use,
  MANATEE 2.02.04, when Aqua GT's and 102 Dalmatians' whole starts run,
  Speed Devils Online's race load, and 2.01's calloc and realloc.
- **The R5 change on a DIRECT32 program** is covered on the console by
  KOF's control row only.

## Inputs

The originals were read in place. None is in the repository; the record
wires stay in scratch.

| Input | Bytes | SHA-256 | Used for |
|---|---|---|---|
| Ms. Pac-Man Maze Madness (US) | 1,375,232 | `fbe1efb3…19a57` | Checks 2 to 4 |
| Freestyle Scooter (PAL) | 849,824 | `b93aa97d…bec9c` | Checks 1 to 3, routing |
| Speed Devils Online (PAL)<br>*Corrected 25 December 2026:* the US disc has the same file. It is only the launcher; the game is `SDO.BIN` ([study](cdda-speed-devils-online-study.md)). | 506,932 | `6c71116a…cfbfb` | The same |
| Aqua GT (PAL) | 515,276 | `a93944f5…d2e34` | The same |
| KOF Dream Match 1999 (US, T3101N) | 2,369,764 | `0bb29b1b…98266` | Control row; its record is family 3 (DIRECT32) with a release slot, replayed, and unchanged in check 1 |
| The 426 programs of the 20 November corpus | | `docs/evidence/cdda-e1-spec-2026-12-09/discs-e1.json` lists the 59 | Checks 1 to 3, routing |
| UT US `UTDC.BIN` and H1's and H2-A's originals | | as in their records | Check 4 |

**Kinds of evidence:**
- **On the originals:**
  - K-UI's production scan and builder;
  - the stage's check;
  - the SH model of each game's own allocate and release;
  - the linked release hook with Ms. Pac-Man's own code;
  - routing of the 59 with the packaged readers.
- **Linked admission:** route, VGA, put-back, TV 60 and memory-fit tests
  on the packaged reader, and the K-UI package checks.
- **Console:** none yet.

## On the console (asked for in the README)

Settings for every run:
- Background loading On - New (X), CD music On, Virtual VMU Off;
- a cold boot each time;
- the Diagnostics first line checked by the owner, with no photo.

The runs:
1. **Ms. Pac-Man Maze Madness (US):** into a maze, a few minutes, and the
   report saved while the music plays.
2. **Freestyle Scooter (PAL) or Speed Devils Online (PAL):** a run or a
   race, and whether a race loads.
3. **Star Wars Episode I: Jedi Power Battles:** a level for five minutes
   or more. It is expected to be silent.
4. **POD SpeedZone (TAIL32), the control:** a race with music.
5. **KOF Dream Match 1999 (US), the second control (DIRECT32):** a match
   with music. This is the owner's addition of 9 December.
6. **Optional:** Aqua GT (PAL) until a page or a game over; and
   `launch-timing.txt` after Ms. Pac-Man's first and second launches.

What to send back:
- `KUI/SURVEY/STREAM.TXT`;
- one line per game;
- for a refusal, the Diagnostics log lines.

Reading the result: Opus at medium effort if it is as expected. If it
fails, the strongest model at max effort, which **runs on Fable and uses
the owner's Fable usage: ask first**.

## Console result, 9 December 2026

Received 08:06 CST. Evidence: `docs/evidence/cdda-e1-round/console-2026-12-09/`
(`STREAM.TXT`, its reading `reports.txt`, and `owner-notes.txt`).
All four slots name the reader `36d3b303a1cd`. The owner checks the
Diagnostics first line before every run.

The owner's words: "Ms. Pac Man music cut out at some point and I didn't
notice. It popped back in when I changed music volume. Nothing noticed on
Star Wars. Freestyle Scooter didn't boot, but probably something to do with
it being PAL and every PAL game being very finicky".

| Row | Game | Report | Result |
|---|---|---|---|
| 1 | Ms. Pac-Man Maze Madness (US) | Saved | Started and played with no page. **First console run of MANATEE 2.02.04.** 212.4 s of music, 0 rings run dry, 0 keys dropped, 0 channels taken, 0 rings begun again. At the save: the drive playing track 4, the output playing, the CD mixers at 0F1F and 0F0F. The game sent 3 PLAY, 4 PAUSE, 1 RELEASE. One silence, which came back when the owner changed the music volume |
| 2 | Freestyle Scooter (PAL) | Launch record only | Did not start. The reader's cold stage ran (`CLEAR 8C0DF7A0-8CE00000`), so K-UI admitted it and the bootstrap began. No report was saved, and what the screen showed is not yet known |
| 3 | Jedi Power Battles (US, `1ST_USA.BIN`) | Saved | Played with no page. No CD play command (0 PLAY), output off, as expected |
| 4 | POD SpeedZone | Not run | No slot |
| 5 | KOF Dream Match 1999 (US), control | Saved | As before: 93.3 s of music on MANATEE 1.01.3B, 0 rings run dry, 0 keys dropped |
| Optional | Aqua GT | Not run | No slot; no `launch-timing.txt` |

### What it answers

- **The decision of spec section 7:** the reader's hooks hold on syMalloc
  2.01 in play for the two of the 28 that ran. Ms. Pac-Man played a few
  minutes and Jedi Power Battles played with no page. Each saved its
  report through the reader, which runs beside the game. **So the rule
  stays** [record: slots 000 and 002].
- **The release hook's R5 change on DIRECT32:** KOF played and saved as
  before [record: slot 003]. POD (TAIL32) was not run.

### Ms. Pac-Man's silence

- **The reader's counters show no break** [record]. Every count that a
  dry ring, a dropped key, a taken channel or a lost guard raises is 0.
  The drive and the output were playing at the save.
- **What the report cannot show.** This report does not keep the levels
  (Test 96's `L2`), so it cannot say whether a level went to 0 during the
  silence. It keeps only the CD mixers as last read, after the volume
  change.
- **[inference]** The music came back when the game wrote its volume,
  which points to a level, not to the ring or the drive. That level could
  be the game's own CD level or MANATEE 2.02.04's. The game sent more
  PAUSE than PLAY (4 to 3), so it does stop the CD itself at times.
  Neither is measured.
- **Not an E1 question:** the allocator rule decides whether the game
  starts and plays. The music's level is the CD music reader's own,
  shared with every MANATEE 2 game.

### Freestyle Scooter

- **What is known:** K-UI admitted it, and the reader's stage ran and
  cleared memory [record: slot 001]. Nothing after that is recorded.
- **Not known:** what the screen showed (a page, a black screen, a
  restart), and whether it starts with CD music Off. The owner's view is
  that PAL games are finicky. Earlier PAL runs, among them Toy Commander
  (PAL, from Test 93) and Unreal Tournament (PAL, its round 1), did start
  under the CD music reader, so PAL alone does not explain it [record:
  earlier rounds].
- **The owner, 9 December:** "Freestyle scooter just reboot the console
  after the bootstrap." That matches Monaco Grand Prix (PAL) before the
  hook put-back ([cdda-hook-putback.md](cdda-hook-putback.md), Console
  result). Monaco's own start filled the low area that held the reader's
  hook with 0xFF. The put-back is in this reader (`putback-new` passed), so
  a reboot here is either a fill it does not cover or another cause
  [inference].
- **The owner's video, 9 December (9.3 s, read frame by frame; kept out
  of the repository).** It shows, in order [console]:
  - K-UI's launch screen: Background loading On - New (X), CD music On,
    build `2ef39f4e2f3c`;
  - the reader's stage, `BUILD 36D3B303A1CD`: `LEFTOVER CLEARED`, `SURVEY
    ON / REPORT SAVES TO SLOT 004`, `BOOT BYTES 000CF7A0`, `READER
    INSTALLED BEFORE BOOTSTRAP 2`, `ENTERING OWNER BOOTSTRAP 2`;
  - after the bootstrap: COLD 01 to 06, `USING VERIFIED NATIVE MAPPING
    CACHE`, `NATIVE DISCOVERY COMPLETE - ARMING HOOK`;
  - the worker: COLD 32 to 35 (relocated, armed), 36 and 37 (`SDK HOOKS
    INSTALLED`), 40 and 41 (`SDK SCI ROUTE READY / LEVEL 1`, route bound),
    42 to 45 (auxiliary and read-ahead bound), then `72 KIB VMU / 284 KIB
    BACKGROUND`;
  - then black, about 2.5 s, then the console's own start-up screen (white,
    the orange logo beginning; the TV names 720x480i at 60 Hz). That is
    the reboot.
- **So [inference]:** every step of the reader's start-up passed, and the
  reboot came after the hand-over to the game, before any picture of the
  game. No reader page and no `LOW AREA PUT BACK` line showed. The
  put-back shows a line only when it has something to put back. So either
  the game never reached its heap call (the hook), or the low area was
  intact there, or the reboot came after it. This is the same shape as
  Monaco's before the put-back, but the video cannot tell which.
- **The owner, 9 December, after the video:** "Wouldn't boot with
  background reader on or off with the music reader off. It's a broader
  problem than the music/background reader." So with CD music Off,
  Freestyle Scooter (PAL) does not start with Background loading New or
  with Background loading Off (the Standard reader) [console]. **Not an E1
  or CD music fault:** K-UI's other launch routes fail too. The cause is
  not known.
- **Studied 9 December, two passes:** [freestyle-scooter-reboot.md](freestyle-scooter-reboot.md).
  The first pass did not find the cause. The second did: the game's own
  start-up writes zeros over `8C004100`–`8C007FFF`, where every reader
  lives, after its heap set-up and before its next disc call [program,
  code]. That also explains why no `LOW AREA PUT BACK` line showed: the
  put-back runs at the heap set-up, before the clear. The fix (skip that
  clear in this one program) was built later that day:
  [freestyle-low-keep-spec.md](freestyle-low-keep-spec.md); console
  result: [freestyle-low-keep-result.md](freestyle-low-keep-result.md).

### Not measured in this run

- POD SpeedZone, Aqua GT, Speed Devils Online, `launch-timing.txt`.
- The 26 other programs of the 28.

