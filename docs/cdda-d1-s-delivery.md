<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Fix S: delivery (CD music reader only)

Status: **delivered 7 December 2026, 13:41 CST.** Spec:
[cdda-d1-spec-s-h1.md](cdda-d1-spec-s-h1.md), section 2. Evidence:
`docs/evidence/cdda-d1-s/`.

**Console result, the same day:** Speed Devils US and PAL passed the intro
into the menu. Both stopped, with no page, as a race began to load: a race
does not fit in the game's pool beside the lease
([result and diagnosis](cdda-d1-s-result.md)).

The owner, 7 December 2026: "Option 1, build S". At the room question
(spec 2.7), after the code measured 328 bytes against the 280 that a 0x800
stack gives: "Stack 0x7C0, full S (Recommended)". No independent review
was asked for, and none was run. H1 is not built; it waits for S's console
result.

Baseline: K-UI `945f4e0a836c` (installed, not changed) with the CD music
reader `1d6ac3d0ead4` ([round 3](cdda-unreal-round-3-delivery.md)).

## What changed

- **`8e900dc4` (code):** the switch `TOY_DRIVER_RESTART=1`
  (`-DKUI_NATIVE_DRIVER_RESTART=1`), in the CD music reader's recipe only;
  the Makefile refuses it without `TOY_HEAP_RESTART=1`, and the worker
  refuses to compile it without suite mode, split isolation and the heap
  restart.
  - **The rule** (spec 2.2), in `driver_restart()`
    (`src/loader/vmu_native_split_controller.inc`), called from the split
    submit when a capture is pending, after the `STOPPED` branch. The seven
    conditions in the spec's order; if all hold, the capture is retired
    (pending `IDLE`, `state.pending` 0, completed + 1, the count + 1) and the
    submit goes on as any other.
  - **A refusal** (spec 2.3): RESULT `0x7000n`, AT, VALUE and EXPECT as the
    spec says; then today's path (code 1).
  - **The row** (spec 2.4): `DRIVER RESTARTS` after `HEAP RESTARTS` on the
    reader's stop page.
  - **The stack** (spec 2.7, the owner's choice): 0x7C0 under the switch,
    in C (`include/kui/vmu_native_passive.h`) and in the linker script.
- **`3226890e` (tests):** the host model
  (`tests/test_native_driver_restart_host.c`) and the linked model
  (`tests/test_native_driver_restart.py`, `tests/native_driver_restart/harness.c`),
  run by `make -f Makefile.vmu-native-toy-suite native-driver-restart-host-tests`.
- **`a46305cc`:** the reader-inputs record.
- **Not changed:** K-UI, every other module and recipe, menus, start-up,
  branding and the updater. Manual copy only; no updater catalog entry.

### Where the build departs from the spec

- **The stage changes too.** Spec 2.1 says the worker only. The stage checks
  the worker's exported stack, so it carries the same bound: in the stage
  object only `native_passive_run`'s two stack constants differ (`0x106af` →
  `0x107ef`, `0x20010700` → `0x20010840`), at the same size (2,392 bytes).
  Nothing else in the stage's code changes (`objects.txt`).
- **The stack is 0x7C0, not 0x800**, by the owner's answer: the code took
  328 bytes (`.text` +312, `.rodata` +16), more than option 1's 280.
- **The console's "counts" question (spec 2.10) cannot be answered on a
  clean run.** `DRIVER RESTARTS` is drawn only on the reader's stop page
  (`report()`). The held report (both triggers and A+B+X+Y) shows the
  playback and storage pages instead, without the row, and this reader has
  no A+B+X+Y+Start return page (round 3 found the game takes that
  combination itself) [code]. So the README asks for the count only when a
  page appears, and takes getting through the mode changes as the answer.
  Spec 2.10's "FAULT 0x100" expectation has no source in this reader.

## Delivered

`KUI-CD-Music-Driver-Restart-07DEC2026-1341-CST-8e900dc4b1a8.zip`: 429,595
bytes, SHA-256
`9a4f82a198fe9380f49faeb0343074b954fdf0a3f05cbe4472a6cb36032ab8bc`.

| File | Build | Bytes | SHA-256 | Payload CRC32 |
|---|---|---|---|---|
| `KUI/apps/games/retail-native-cdda.kui` | `8e900dc4b1a8` | 360,344 | `72a4c7b6…19509938d` | `59BA5558` |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` (to go back) | `1d6ac3d0ead4` | 359,928 | `acd495d5…e1825b2c` | `9D5F85A9` |

- `CONTROL/` is round 3's delivered file, checked against its recorded
  hash; the same file name as the new reader, as the README says.
- The new reader's bytes are also in
  `docs/evidence/cdda-d1-s/retail-native-cdda-8e900dc4b1a8.kui`.
- The README, inventory and sums are `package-README.txt`,
  `package-INVENTORY.json` and `package-SHA256SUMS.txt`.
- K-UI: `python3 tools/check_gui_lines.py --installed-has 618a538c` passes
  (the installed `945f4e0a836c` contains rule D1, which comes after D2). No
  owner's log names `945f4e0a836c` yet (`docs/gui-lines.json`), so the
  README asks first for the Diagnostics first line.

## Room and stack

From the linked worker (`native-worker.map`, `readers.txt`):

| Build | Code | Read-only data ends | Data starts | Data ends | Stack | Left |
|---|---|---|---|---|---|---|
| `1d6ac3d0ead4` rebuilt | `0xBE0C` | `8C10C908` | `AC10C920` | `AC110700` | 0x900 | 24 bytes of code, 4 of data |
| `8e900dc4b1a8` | `0xBF44` (+312) | `8C10CA50` (`.rodata` +16) | `AC10CA60` | `AC110840` | 0x7C0 | **16 bytes of code**, 4 of data |

**Stack** (`stack.txt`, round 2's `stack_depth.py` on both): every entry the
same; the deepest is `split_submit`, 1,608 bytes as this tool counts it
(1,660 with the indirect callback, as round 2's record counts it).
`driver_restart` is its own function (288 bytes), called from the split
submit, and its chain is not the deepest. At 0x7C0 that leaves
1,984 − 1,660 − 64 (the 16 guard words) = **260 bytes above the guard
words**, against 580 at 0x900. The spec's floor is 256 (the split capture's
own at its entry): **it passes by 4 bytes.** H1 must not take more stack
under this switch without measuring again.

## Checked on the computer

| Check | Result |
|---|---|
| Readers, byte for byte (`readers.txt`) | In clean worktrees before (`8ff3a3f7`) and after (`8e900dc4`): the CD music recipe without the switch, at label `1d6ac3d0ead4`, gives the delivered bytes (`acd495d5…`) in both. The installed New `f8807cb16561`, Test 84's `4abc63b0cc58` and the Standard physical reader are the same before and after; so are all 24 Windows CE recipes (`ce.txt`) |
| Objects (`objects.txt`, the control against the new build) | 92 identical, 29 differ. In allocated sections: the worker object (`vmu_native_passive.o`: `driver_restart` new, 288 bytes; the split submit 884 → 892; `report` 1,784 → 1,800 and its strings; a renamed switch table), the stage's stack constants (above), the blobs that carry them and the build-ID text |
| Host model (`tests/test_native_driver_restart_host.c`, the production C as `tests/test_vmu_native_split_controller.c` builds it) | With the switch 5,626 checks, without it 1,439: spec 2.8 (a) to (f). The ordinary cycle is the same line in both builds: 9 submitted and completed, 1,808 reads, 0 restarts |
| Linked model (`tests/test_native_driver_restart.py`, `linked.txt`) | Speed Devils US's own code in an SH-4 model (below), with the production C at the submit and the completion. All six sequences and E/J pass (8 tests) |
| Speed Devils E and J | Init (118 instructions), start (191), gate (33), ready (11), consumer (65), exit (82), shutdown (51), restart (41) and registration (82): **0 instructions differ** from the US program in both; only PC-relative literal values differ (driver at +0xA70 in E and +0x80 in J; game at +0x460 and +0x80). So the linked result stands for them [inference] |
| Existing reader tests on the new module | `test_native_heap_restart.py` (UT PAL and US, 10 tests), `native-heap-restart-free-host-tests`, `native-lifetime-prepared-host-tests`, `test_native_top_stack.py` (against `b3fd7835b486`'s recipe), `test_stage_hook_putback.py` (new and control), `test_stage_tv60.py`, `check_native_test_vga.py`, `make test-game-vga` (64 profiles): pass (`tests.txt`) |
| CD music routes with the new module | 94 cases on FAT32 and exFAT, as before |
| K-UI's view of the module (`xrl`) | Publishes `0x3f`; allowed as the combined reader |
| K-UI | `check_gui_lines.py --installed-has 618a538c`: PASS |
| Reader-inputs record | `a46305cc`. `tests/test_stage_distribution.py` (7) and `tests/test_nightly.py` (19) pass |

### The linked model's sequences

| Sequence | Result |
|---|---|
| (1) Ordinary, 8 frames | Both builds identical: the same read digest (`cccb3857843987de`), 950 reads, 8 submits, completions and consumer calls; no retire |
| (2) D-1's case without the switch | Code 1, RESULT 0, at game IMASK 0 and 15: the console's page |
| (2) and (3) with the switch, the stale end taken before the next start | The game's gate gives −3, the reader is not called and the bit is acknowledged; the retire, then a normal completion: 9 of 9, 1 restart |
| (4) The stale end taken after the start | Gate −1 while the DMA runs; once it ends, gate 0 and one completion |
| (5) Five mode changes in a row | 13 of 13, 5 restarts, at game IMASK 0 and 15 |
| (6) A frame between the shutdown and the restart | Code 0x47, RESULT `0x20020` at `A05F6C04`, in both builds: unchanged, as the spec says |

**A finding from (6) [program]:** the shutdown (`8C0F7EC4`) removes the
interrupt entries the registration stored at +4 to +16 of `8C34697C`, but
not +0, the per-frame server (`0x900`). So the server stays registered
through the shutdown and polls; each restart registers another. With a
frame between the shutdown and the restart, the server meets the running
transfer and both builds stop with 0x47. D-1's console page was code 1,
not 0x47, so in D-1's run no frame came between them [inference: the mode
change runs with interrupts masked]. If S's console run shows 0x47, this is
why.

**What the model runs and does not run.** It runs Speed Devils US's own
driver (init, start, gate, ready, consumer, exit), the restart (`8C0F79D8`)
with its registration, the shutdown, the DMA-end handlers and the OS's own
interrupt register, remove and dispatchers. Stand-ins, not run: the
exception entry and VBR vectors, the frame timer's start (`8C0F41DA`), the
driver's log (`8C109374`), the hardware (a model of `ISTNRM`, `IML4NRM`, the
controller DMA and the PVR and Holly words the code reads), the game's
callers of the restart and the shutdown, and the reader's heap lease and
exits (the fixture's). TICK is not observable in the model.

## Inputs

The originals were read in place; none is in the repository.

| Input | Bytes | SHA-256 | Used for |
|---|---|---|---|
| Speed Devils US `1ST_READ.BIN` (T-17702N) | 3,564,486 | `622b44d86fec45d0855f427e4de68337d0f986997c466f5d997acaa7822371bd` | The linked model (original-backed) |
| Speed Devils E (T-17702D-50) | 3,565,030 | `4604500e26b36421eb152d0cabd6415a761c4c7a99f9b695de32db75c63cbe3a` | The instruction comparison with US |
| Speed Devils J (T-17702M) | 3,564,678 | `ddd8015f89b68d2008353aadcfaec2691be85c61fa7cd67959f94969d1f2aaf7` | The same |
| UT PAL `1ST_READ.BIN` (T-15113D-50) | 2,611,836 | `101b81464233019e37b4e6c4c7dd5b9323c7aecfd42089a4544d06cc323e4da1` | `test_native_heap_restart.py` |
| UT US `UTDC.BIN` | 2,609,020 | `7da438734ab69aa823033da43dcada5c2f7a281f7e078d20189d7373a710adb3` | The same |
| CD music reader `1d6ac3d0ead4` (delivered) | 359,928 | `acd495d5a06e9f075539cbdcf0684aca48f4604904569de167f41624e1825b2c` | CONTROL; rebuilt before and after, the same bytes |

**Kinds of evidence:**
- **On the originals:** the linked model (US), the E/J comparison and UT's
  heap restart tests.
- **Authored models:** the host model's fixtures, and the linked model's
  hardware and stand-ins above.
- **Linked admission:** `xrl`, the CD music routes and the VGA checks on the
  packaged module.
- **Console:** none yet.

## On the console (asked for in the README)

Speed Devils US, Background loading New, CD music On, Virtual VMU Off: past
the intro into the menus; menu, race, menu three times or more, with the
controls working and the music back after each; how long it is silent. Both
pages of any reader page. E or J the same, if at hand. The Diagnostics first
line first.

**Reading the result** (spec 2.6):
- **Through the mode changes, no page:** S did what it was meant to.
- **FAULT 1, RESULT `0x7000n`:** S saw the case and condition n failed; AT,
  VALUE and EXPECT name the word.
- **FAULT 1, RESULT 0:** code 1 for another reason; DRIVER RESTARTS says
  how many retires came first.
- **FAULT 0x47, FRAME PR inside the driver:** a frame between the shutdown
  and the restart (the finding above).
- **No page, the music gone, the game hung:** first
  [lease-starves-pool.md](lease-starves-pool.md).

## Not measured

- **No console run.** No independent review.
- **TICK:** whether the music recovers after a mode change, and how long it
  is silent: not observable in either model.
- **Not run in the linked model:** the exception entry and VBR vectors, the
  frame timer's start, the driver's log, the game's callers of the restart
  and the shutdown, and the reader's heap lease and exits (see above).
- **Whether the game calls**, during a mode change, the SDK functions that
  reach the DMA-end path (spec 1.3). A 0x47 would show it.
- **The 28 other group A programs with a family 2 or 3 driver:** not read.
  S changes only their code 1 stops.
- **The DRIVER RESTARTS count on a clean run:** not visible (above).

## Next (not started; the owner decides)

After S's console result: reading it (medium effort if as expected; the
strongest model at max if it fails), then round H1 (spec section 3),
whose room and stack are measured against what S leaves: 16 bytes of code
and 4 bytes of stack above the floor.
