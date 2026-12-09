<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music rule E1: delivery (K-UI and CD music reader)

Status: **delivered 9 December 2026, 07:01 CST. Not yet run on a
console.**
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
| Speed Devils Online (PAL) | 506,932 | `6c71116a…cfbfb` | The same |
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
