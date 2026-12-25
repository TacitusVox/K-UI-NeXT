<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music reader: fixes S and H1 for the two D-1 stops (spec)

Status: **written 7 December 2026. S built and delivered as `8e900dc4b1a8`
(stack 0x7C0, the owner's choice):
[cdda-d1-s-delivery.md](cdda-d1-s-delivery.md). H1 not built.**
The owner: "Write the S and H1 spec". This specifies the two fixes that the
[stops study](cdda-d1-stops-study.md) recommends, in the CD music reader
only:
- **S.** Speed Devils E, J and U. The game stops and starts its controller
  driver again while the reader still holds a capture, and the reader stops
  with code 1.
- **H1.** Heisei Mahjong J and Spec Ops Omega Squad U. A small routine
  starts the heap again over the reader's lease, and the reader stops with
  code `0x100`.

Baseline: K-UI `945f4e0a836c`, installed, which does not change, with the
CD music reader `1d6ac3d0ead4`
([round 3](cdda-unreal-round-3-delivery.md)). Source `fa3ddaf2`. One
behaviour change per round: S first, then H1 after S's console result.

Tags:
- [page]: the owner's photos of round D-1 ([record](cdda-d1-round.md));
- [code]: this repository's source;
- [program]: the games' machine code, read privately on the computer (no
  game bytes are in the repository);
- [inference] and [estimate].

No independent review was run ([section 6](#6-review)).

## In short

- **S, the rule.** Take a controller submit that finds one capture still
  pending. If the game's driver shows it was started again (its ready word
  is 1) and the controller DMA is idle, the reader retires that capture
  and takes the new one. Otherwise it stops with code 1 as today, now with
  a RESULT that names the condition that failed.
- **Why that sign is enough.** In Speed Devils' driver, a start cannot meet
  a pending capture. The ready word goes back to 1 only in two places:
  - after the consumer, where the reader completes its capture;
  - in the driver's init.

  So a pending capture with the ready word at 1 means the init ran after
  the capture: the driver was started again [program].
- **The study's open checks, settled** ([section 1](#1-the-studys-open-checks-settled)):
  - A stale DMA end cannot complete the new capture early. The game's own
    gate refuses it, and so does the reader's completion.
  - A retired capture carries no card write in this reader, which is
    reader-only. One TICK and one controller sample are lost.
  - The study's part (a), the shutdown proof for driver families 2 and 3,
    is not needed. It is dropped.
  - A new page row, DRIVER RESTARTS, counts the retires.
- **H1.** It uses Unreal Tournament's second heap start, as built and run
  on the console, for two more images. The routine's word for the
  initializer points at UT's handler.
  - New: a row kind for the routine, the stage's proof of the routine's 26
    instructions and of its callers, and a second return address.
  - The handler's assembly does not change.
  - Heisei's and Spec Ops' initializers free the pool the way UT's does
    [program].
- **Both** fixes sit behind switches set only in the CD music reader's
  recipe. K-UI and every other reader keep their bytes. Each round is a
  module-only manual-copy ZIP against K-UI `945f4e0a836c`.
- **One question for the owner before S is built: room**
  ([2.7](#27-room-and-the-owners-question-code-estimate)). S needs about
  180 to 250 bytes [estimate], and the worker has 24 bytes free.
  Recommended: take 256 bytes from the worker's stack (0x900 to 0x800), under
  S's switch only, after measuring the deepest path again.

## 1. The study's open checks, settled

### 1.1 S: a stale end of the controller DMA [program, code]

The controller DMA's end is bit 12 of Holly's normal interrupt status
(`ISTNRM`, `0xA05F6900`).
- **Speed Devils' shutdown** (`8C0F7EC4`, US):
  - masks interrupts;
  - clears the enables of bits 12 and 13 (`0xA05F6920`);
  - unregisters its four handlers;
  - calls the driver's exit (`8C1092D0`);
  - clears its library state.
- **The restart** (`8C0F79D8`) registers the handlers again, which sets
  the enables again, and calls the init (`8C108BDC`).
- **None of them writes `ISTNRM`** [program]. So a DMA end that came while
  the enables were off stays latched. It is taken when the restart puts the
  interrupt mask back.
- **What the game does with it.** The DMA-end handler (`8C0F773A`) goes
  through the driver's gate (`8C1091D6`) to the consumer. The gate returns:
  - −3 when the ready word is not 0;
  - −1 when the DMA is busy;
  - −2 on the driver's lock.

  On a refusal the consumer, and so the reader's completion, is not called.
  The second handler (`8C0F7858`) then acknowledges the bit [program].
- **When the stale end is taken:**
  - Right after the restart, the init has set the ready word to 1, so the
    gate returns −3.
  - After the next start, the ready word is 0. While the new DMA runs, −1.
    Once the new DMA has ended, the consumer runs for that new transfer,
    which is then complete. Completing the new capture at that point is
    correct [program, inference].
- **The reader's own check.** Its completion refuses a transfer that is
  still running: `transfer_context_valid` requires `MDST` 0. Otherwise it
  falls to the shutdown proof, which refuses family 2, and stops with code
  0x47 [code].

So S needs no check of `ISTNRM`.

### 1.2 S: what a retired capture holds [code]

- **The reader is reader-only.** The CD music reader is built in suite mode
  (`TOY_SUITE_MODE=66`), so `reader_only()` is true. Each capture leaves the
  game's list as it is: no overlay, no filtered list, no card write
  ("Hardware receives the exact original SDK list",
  `src/loader/vmu_native_passive.c`).
- **What can be pending at a submit.** Three kinds, none of which holds card
  work:
  - the split capture (`CAPTURED`);
  - the full path's fast capture (`PREPARED`);
  - the general reader-only capture (pending, with the pair `IDLE`).
- **Retiring one loses:**
  - that transfer's controller words for the reader (the game lost them
    too: its shutdown never ran the consumer);
  - one TICK of the reader's cooperative service, which runs at each
    completion (`KUI_NATIVE_COOP_PUMP`);
  - one sample of the exit gesture.
- **No TICK while the driver is down.** Between the shutdown and the
  restart no completion comes, so the music gets no TICK for that time,
  with or without S [code, inference]. How long that is was not measured.

### 1.3 S: the study's part (a) is dropped [code, program]

The study's part (a) would have accepted driver families 2 and 3 in the
shutdown routine's proof (`controller_shutdown_source`), so that the retire
could rest on it. S rests instead on the driver's own words. The reader
already reads them at every split capture: manager + `0xFC0` and `MDST`.
So:
- `controller_shutdown_source`, `controller_shutdown_valid` and
  `controller_suspended` do not change;
- for every game on this reader, S changes only a submit that stops with
  code 1 today.

**What part (a) covered and S does not:** a completion that comes after the
shutdown and before the restart. Today that stops with 0x47 for family 2.
In Speed Devils:
- the per-frame server (`8C0F7A80`) is reached only from the handler
  registered for event `0x900`, one of the four the shutdown unregisters
  [program];
- the DMA-end path (`8C0F7D28`) has 26 other calls, in the SDK's
  peripheral library (`8C0F7FB0` to `8C0F8B30`). Who calls those during a
  mode change was not traced [program].

The console showed code 1, not 0x47. [2.6](#26-what-could-still-stop-speed-devils-inference)
says how a 0x47 would show.

### 1.4 S: the sign of a restart [program]

In Speed Devils (US):
- **The start** (`8C109006`) needs three things: the ready word (manager +
  `0xFC0`) at 1, the DMA idle and the driver's lock. The reader's submit is
  inside the start, at `8C109118`, before the DMA is started. The start sets
  the ready word to 0 at its end.
- **Who writes 1 to the ready word.** Only the two inits (`8C108BDC`,
  `8C108CF8`) and the ready routine (`8C109218`). The completion path calls
  the ready routine after the consumer. The reader's completion runs at the
  consumer's call (`8C0F7D62`).
- **So:** in the driver's own cycle, the reader has always completed its
  capture before the next start. A pending capture at a start means an init
  ran after the capture.
- **The manager cell** (`8C3594F8`). The init writes it with the same
  manager each time. The reader already checks that manager at every split
  capture.

**Speed Devils E and J.** K-UI's own discovery finds their driver's init,
gate, ready routine and consumer at the same distances from each other as
in the US program: the gate − `0x5FA`, + `0x42` and + `0x58` [program: the
study's `stops-summary.json`]. Their code was not read; the build compares
it ([2.8](#28-checks-for-the-build)).

### 1.5 H1: how the two initializers free the pool [program]

- Heisei Mahjong's and Spec Ops' heap code is UT's, byte for byte, apart
  from the literal pools.
- Their initializers end as UT's does. They free the whole pool through the
  dispatch table's entry +4, which is K-UI's recorded release, with r4 the
  pool's payload and PR unchanged. Under the handler, PR is the handler's
  return point, which is what step 3a checks.
- So the handler's steps 3, 3a and 4 to 8 apply to them unchanged.

### 1.6 H1: the routine and its callers [program]

| | Heisei Mahjong J (T2202M) | Spec Ops Omega Squad U (T41704N) |
|---|---|---|
| Image | 1,806,532 bytes | 847,492 bytes |
| SHA-256 | `138dcde30b203880126073f7d5525e1b455c143c0268ee5c634a5a9d776d7149` | `171b3fc09ffed0045d20f9a9f69c294f904c991bdc3c13abcd828f321bfae537` |
| Startup slot (K-UI's record) and its call | `8C010774`, call `8C010694` | `8C0249EC`, call `8C024932` |
| Routine | `8C014F4C` | `8C024A56` |
| The register of its first call | r3 | r2 |
| The function it calls first | `8C0E9C16`: returns at once | `8C092E4A`: returns at once |
| The cell that holds the program's end | `8C1A4A54`, holding `8C560100` | `8C0D1A80`, holding `8C5297A0` |
| The pool it works out | `8C560120`, `0xA9FEE0` bytes, to `8D000000` | `8C5297C0`, `0xAD6840` bytes, to `8D000000` |
| Its word for the initializer (the slot) | `8C014FD0`, holding `8C0E9BBC` | `8C024AB4`, holding `8C092DF0` |
| Callers: the load of the routine into r3, the `jsr @r3`, the return | `8C0101D0`, `8C0101D2`, `8C0101D6` (the first frame; D-1's GAME PR); `8C0565D0`, `8C0565D4`, `8C0565D8` | `8C02270C`, `8C02270E`, `8C022712` |

- **Pool.** The pool each routine works out equals K-UI's record for its
  image.
- **The slot.** Each routine's word for the initializer is loaded only by
  that routine.
- **Callers.** Heisei's second caller has one instruction between the load
  and the `jsr`: a store of r14 through r2, which leaves r3 alone. The
  callers do not use r0 after the call.
- **The routine's 26 instructions** are the same in both programs, apart
  from the register of the first call and the literal offsets.
- **What the handler sees.** The routine pops its own frame before the jump:
  `add #4`, then `lds.l @r15+,pr` in the jump's delay slot. So the handler
  enters with what UT's call gives it, apart from PR:
  - r4 and r5 hold the pool;
  - PR is the caller's return;
  - SP is the caller's stack.

### 1.7 H1: the hook put-back [code]

The put-back (`TOY_HOOK_PUTBACK`) covers only the startup slot
(`hook_putback_arm`, `src/loader/vmu_native_heap_probe_stage.c`). UT's
second slot is written once, by `native_restart_install`, and keeps the
handler for the game's life. The routine's word will do the same.

### 1.8 H1: what D-1's page does not say [page, code]

D-1's Heisei page shows SP `AC007FB8`. That is the low resident's own hook
stack, not the game's stack (`toy_exit_saved`,
`src/loader/vmu_native_passive.c`). So the game's stack at the routine's
call is not known.
- Step 2 checks that stack against the same windows as the first install,
  which passed (`kui_native_owner_stack_ok`).
- The worker is armed at the first install, before the game's first frame
  [code]. So step 2's armed check holds for Heisei's first-frame call.

## 2. Fix S (round S)

### 2.1 The switch

- `TOY_DRIVER_RESTART=1` in `Makefile.vmu-native-toy-suite` adds
  `-DKUI_NATIVE_DRIVER_RESTART=1` to the worker only. The stage does not
  change.
- It requires `TOY_HEAP_RESTART=1`, and so `TOY_TOP_STACK=1`. It is for the
  CD music reader's recipe only, and the stack of
  [2.7](#27-room-and-the-owners-question-code-estimate) is set on top of
  that recipe's. The Makefile refuses it otherwise, as it does for
  `TOY_HEAP_RESTART`.
- The worker refuses to compile it without suite mode
  (`KUI_TOY_SUITE_MODE`, reader-only) and split isolation
  (`KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION`), with `#error`.
- The CD music recipe becomes round 3's with `TOY_DRIVER_RESTART=1`.

### 2.2 The rule

The rule goes in `kui_vmu_native_passive_split_submit`
(`src/loader/vmu_native_split_controller.inc`), after the `STOPPED` branch
and before the capture or the full submit.

If a capture is pending (`state.pending`), check the following in this
order. The first that fails gives the refusal's index n:

| n | Condition | What is read |
|---|---|---|
| 1 | The worker is armed | `state.armed` |
| 2 | Exactly one capture is pending: submitted = completed + 1 | the two counts |
| 3 | No overlay is pending | `overlay.pending`: always 0 in this reader; kept as the capture's own guard |
| 4 | The frame: present; r12 = 1; r14 in RAM and the driver's manager cell (physical), as the submit's own check | the frame |
| 5 | The manager the cell holds is in RAM and is the record's (`manager_initial`, physical) | the word at r14 |
| 6 | The driver's ready word is 1 | manager + `0xFC0` |
| 7 | The controller DMA is idle | `MDST` (`0xA05F6C18`) = 0 |

The words are read as the split capture reads them (`split_controller_word`),
so the host model sees the same reads.

If all seven hold, the reader retires the capture:
- `controller_pair.pending` = `IDLE`, `state.pending` = 0 and
  `++state.completed`. These are the completion's retire at a shutdown, but
  to `IDLE`, since the driver runs again.
- The count of driver restarts goes up by one.
- Then the submit goes on as any other: the split capture takes the new
  transfer, or the full submit does.

The submit hook runs with interrupts masked (the split capture checks for
IMASK 15) [code].

### 2.3 A refusal

- **A capture is pending and condition n fails.** S writes the witness with
  `failure_witness`:
  - RESULT `0x7000n`;
  - AT: the address read; for r12 and r14, the register's number (12, 14);
    for the worker's own words, their address in the worker;
  - VALUE: what was read;
  - EXPECT: what was wanted.

  Then the path is today's. The split capture declines because a capture is
  pending, and the full submit stops with code 1.
- **No capture is pending.** S does nothing and writes nothing.
- **No other code changes.** The `0x7` family is new in this reader [code].

### 2.4 The row

- `DRIVER RESTARTS`, with the count, after `HEAP RESTARTS` on the reader's
  page (`report()`, the suite branch), under the switch.
- The count is one word in the worker's data, cleared with it.

### 2.5 What stays the same

- **A submit with nothing pending:** S reads `state.pending` and goes on as
  today.
- **Unchanged code:**
  - the completion;
  - the shutdown paths: `controller_shutdown_valid`, `controller_suspended`
    and the warm fallback;
  - the full submit;
  - UT's heap restart.
- **Other readers and K-UI:** no change. This recipe without the switch
  gives `1d6ac3d0ead4`'s bytes ([2.8](#28-checks-for-the-build)).
- **Other games on this reader** [inference]. S changes only a submit that
  stops with code 1 today. Suppose a game's driver set its ready word to 1
  by some other route. Then the worst case is a later completion that meets:
  - no capture (code 8);
  - or a running transfer (0x47).

  Either is a stop with a page. Nothing changes a list, since the reader
  only reads the game's controller lists.

### 2.6 What could still stop Speed Devils [inference]

| Page | Meaning |
|---|---|
| FAULT 1, RESULT `0x7000n` | S refused; n names the condition (2.2) |
| FAULT 1, RESULT 0 | Code 1 for another reason, such as the stack check, with no capture held or after a retire. DRIVER RESTARTS says how many retires came before |
| FAULT 0x47 at a completion, FRAME PR inside the driver | A completion between the shutdown and the restart ([1.3](#13-s-the-studys-part-a-is-dropped-code-program)) |
| FAULT 8 | A completion with nothing pending; not expected |
| No page, the music gone, the game hung | First [lease-starves-pool.md](lease-starves-pool.md), as AGENTS.md asks; then the gap without TICKs (1.2) |

### 2.7 Room, and the owner's question [code, estimate]

**Free today**, from round 3's linked map:
- **Code:** 24 bytes. After that, the data moves up by 32 and meets the
  stack at `AC110700`.
- **Data:** 4 bytes.

**Needed** [estimate]:

| Part | Bytes |
|---|---|
| The seven conditions and their reads | 100 to 130 |
| The retire and the count | 20 to 30 |
| The refusal's witness | 30 to 50 |
| The row | 30 to 40 |
| **In all** | **About 180 to 250** |

The count takes the 4 bytes of data. **The code does not fit as the worker
stands.** There are two ways. They are asked now, so the build need not
stop:

1. **Recommended: the stack from 0x900 to 0x800, under
   `KUI_NATIVE_DRIVER_RESTART` only.** That gives 280 bytes for code (24 +
   256).
   - The deepest measured path is 1,660 bytes (`split_submit`, with the
     indirect callback). At 0x800 it leaves 324 bytes above the guard
     words, against 580 today (round 3's count).
   - The stack's own note in `include/kui/vmu_native_passive.h` says the
     deepest path "needs under 2 KiB with every audited margin". 0x800 is
     2 KiB.
   - The build measures the path again with `stack_depth.py`, since S adds
     to `split_submit`'s frame. It stops and asks if fewer than 256 bytes
     are left above the guard words, the split capture's own floor at its
     entry.
   - Round 3's spec offered this same step (its option 2). The owner then
     chose its option 1, fewer codes, which in the end meant none.
2. **The stack to 0x880, with the rule only:** no witness, no count and
   no row. That is about 120 to 160 bytes against 152 [estimate], so it may
   not fit, and then the build stops and asks. A refusal would show only
   code 1, as today. A retire would show nothing.

If option 1 does not fit either (more than 280 bytes), the build stops and
asks. H1's room ([3.6](#36-room-estimate)) is decided after S's build,
from what S leaves.

### 2.8 Checks for the build

Before the build:
- merge current Main into the branch if it has moved (AGENTS.md, "VGA in
  native reader tests");
- keep an input inventory with the full hashes of the originals used:
  Speed Devils E, J and U, and UT PAL and US. The record separates the
  runs on the originals from the authored models, the linked admission and
  the console tests.

The commits:
1. code: the switch, the rule, the refusal's witness, the count and its
   row, and the stack (by the owner's answer to 2.7);
2. tests: the host model and the linked model;
3. the reader-inputs record;
4. evidence and docs.

| Check | What it shows |
|---|---|
| Host model: the production C as `tests/test_vmu_native_split_controller.c` builds it, with the switch | (a) Ordinary cycles: no retire, count 0, and the same calls, reads and state as the build without the switch. (b) For each kind of pending capture (`CAPTURED`, `PREPARED`, general), with the driver's words as after Speed Devils' init: the submit retires it (pending `IDLE`, completed + 1, count + 1) and takes the new capture. Its completion then runs as usual, with its TICK. (c) Five restarts in a row, with captures between: count 5, nothing else drifts. (d) Each of the seven conditions failing in turn: code 1 as today, RESULT `0x7000n`, and AT, VALUE and EXPECT the word read; the capture stays pending. (e) Without the switch, (b)'s inputs stop with code 1 and RESULT 0, `1d6ac3d0ead4`'s behaviour. (f) A completion after a retire with nothing pending stops with 8, and one while the new transfer runs stops with 0x47: unchanged, and shown |
| Linked model: `tests/test_native_driver_restart.py`, built as `test_native_heap_restart.py` is | **The setup.** Speed Devils US's own code runs in one SH model: the restart (`8C0F79D8`) with its registration and init; the start; the DMA-end handlers (`8C0F773A`, `8C0F7858`) with the gate, consumer and ready routine; the shutdown (`8C0F7EC4`) with the exit; the per-frame server. A model of `ISTNRM`, `IML4NRM` and the controller DMA's registers stands in for the hardware: a started DMA ends after a set number of steps and latches bit 12. At the submit (`8C109118`) and the completion call (`8C0F7D62`), the model calls the production C, compiled for the host, with the frame taken from the SH registers. **The sequences:** (1) ordinary frames. (2) D-1's case: a start, the shutdown before the end is taken, the restart, the next start. Code 1 without the switch, a retire with it. (3) The stale end taken before the next start: gate −3, the reader not called, the bit acknowledged. (4) The stale end taken after it: −1 while the DMA runs; once it has ended, one completion of the new capture. (5) Five mode changes in a row, at game IMASK 0 and 15. (6) A polled completion between the shutdown and the restart: 0x47, unchanged, and shown. **A limit.** If a part of the game's code cannot run in the model, the record says which. At the least, the sequences run with the driver's own start, gate, consumer, ready routine, init and exit |
| Speed Devils E and J | Their driver's init, start, gate, ready routine, consumer and exit, and their shutdown and restart, compared with the US program's, instruction by instruction, with PC-relative literals and branch targets set aside. If they match, the linked model's result stands for them [inference]. If not, the record says so, and E and J are not asked for on the console until they are read |
| Room gate | The bytes left after the code commit ([2.7](#27-room-and-the-owners-question-code-estimate)) |
| Stack | `stack_depth.py` (`docs/evidence/cdda-unreal-round-2`), as 2.7 says |
| Readers, byte for byte | In clean worktrees, before and after. This recipe without `TOY_DRIVER_RESTART`, at label `1d6ac3d0ead4`, gives the delivered bytes (`docs/evidence/cdda-unreal-round-3/retail-native-cdda-1d6ac3d0ead4.kui`) in both. The installed New `f8807cb16561`, Test 84's `4abc63b0cc58`, the Standard physical reader and the 24 Windows CE recipes are the same before and after |
| Objects | `objcmp` against `1d6ac3d0ead4`: only the worker object, the blobs that carry it and the build-ID text differ |
| Existing reader tests on the new module | `test_native_heap_restart.py` (UT, both programs), `native-heap-restart-free-host-tests`, `native-lifetime-prepared-host-tests`, `test_native_top_stack.py`, `test_stage_hook_putback.py`, `test_stage_tv60.py`, `check_native_test_vga.py`, `make test-game-vga`, the CD music routes (`test-games-native-cdda-route`) and `xrl` |
| K-UI | `check_gui_lines.py --installed-has 618a538c`: round D-1's rule D1, which comes after rule D2 (`9633dfdc`) |
| The reader-inputs record | Its own commit; then `test_stage_distribution.py` and `test_nightly.py` |

The settled game matrices are not repeated. No independent review is part
of the build.

### 2.9 Delivery

A module-only manual-copy ZIP, as round 3's, holding:
- `KUI/apps/games/retail-native-cdda.kui`, the new reader;
- `CONTROL/KUI/apps/games/retail-native-cdda.kui`, which is
  `1d6ac3d0ead4`, for going back;
- the README, which asks the owner first to confirm that the Diagnostics
  page's first line names `945f4e0a836c` (no log has named it yet;
  `docs/gui-lines.json`);
- the inventory and the sums.

Its name: `KUI-CD-Music-Driver-Restart-<date>-<time>-CST-<build>.zip`.

### 2.10 Console questions

Speed Devils (US), with Background loading New, CD music On and Virtual
VMU Off, as in round D-1:

| Question | What answers it | Expected |
|---|---|---|
| Does it get past the intro into the menus? | Start the game | Yes, with music [inference] |
| Does it keep going through mode changes? | Menu, race, menu: three times or more | No reader page; the controls work |
| Does the music come back after each mode change? | Listen | It may stop during the change and should come back after it [inference]. How long it stops is the question |
| What are the counts? | At the end, A+B+X+Y+Start; photograph both pages | FAULT 0x100, DRIVER RESTARTS 1 or more [inference], HEAP RESTARTS 0. If the game goes back to its title instead of showing a page, say so |
| E and J | The same, if at hand and 2.8 found their driver the same | The same |

The settled games are not asked for again: S changes only a submit that
stops today. [2.6](#26-what-could-still-stop-speed-devils-inference) reads
a stop.

## 3. Fix H1 (round H1, after S's console result)

### 3.1 The switch

- `TOY_HEAP_ROUTINE=1` adds `-DKUI_NATIVE_HEAP_RESTART_ROUTINE=1` to the
  stage and the worker. It requires `TOY_HEAP_RESTART=1`.
- It is built on the reader the owner keeps after S's console result: S's
  recipe if S stays, otherwise round 3's. The owner says which.

### 3.2 The rows

A second reviewed table in `include/kui/native_heap_restart.h`, under the
switch. A row is chosen as UT's are, by the image's size and SHA-256.
- **A row holds:**
  - the size and SHA-256;
  - the startup slot;
  - the slot, which is the routine's word for the initializer;
  - the routine;
  - the cell;
  - two callers, each a load address and a return address. Spec Ops has
    one caller; its second is its first again.
- **The values:** the table in
  [1.6](#16-h1-the-routine-and-its-callers-program).
- **Checked against K-UI.** The host test checks the rows against K-UI's
  own discovery on the originals: the startup slot, the initializer and the
  pool. UT's rows are checked against K-UI's the same way
  (`test_rows_match_kui`).
- **K-UI needs no rows for these images.** It holds UT's only because its
  proof finds UT's two pointers to the initializer ambiguous. It admits
  Heisei Mahjong and Spec Ops today [code, page: round D-1].

### 3.3 The stage's proof

The proof runs in RAM, before any patch, at the same point as UT's bind
(`native_restart_bind`). For a routine row:
1. **The record.** Not an arena, and the record's startup slot is the
   row's, as for UT.
2. **The slot** holds the record's initializer, as for UT.
3. **The initializer's first six instructions**, from the stage's copy
   taken before any patch, with their two loads naming the record's cells,
   as for UT.
4. **The routine's 26 instructions.** Each is compared with its expected
   halfword, and the PC-relative loads by opcode and register only. The
   first call's register is r2 or r3, the same in its load and its `jsr`.
   Then each load's literal:
   - the first: a function whose first two instructions are `rts` and
     `nop`;
   - the two loads of the cell: both the row's cell;
   - the three constants: `E0000000`, `80000000` and `0D000000`;
   - the last: its literal's address is the row's slot.
5. **The pool.** Worked out from the cell's word as the routine does it, it
   equals the record's pool, both its start and its size.
6. **Each caller.** At the row's load address, a `mov.l` of r3 from the
   literal pool whose literal is the routine; and `jsr @r3` at the return
   − 4.

Any difference stops the stage as UT's bind does (report 9), with `0x5A`
in place of `0x57`, so that the page tells the routine's proof from UT's.
The build takes the 26 halfwords from the two originals and checks that
they agree, apart from the call register and the displacements. They go in
the source as UT's six do.

Then, as for UT:
- the stage fills the handler's block, with the second return;
- it finds the handler behind the trace table (0x58);
- after the release entry and the exits are patched, it writes the
  handler's entry into the slot, publishes it and reads it back (0x59).

### 3.4 The worker

- **The block.** The handler's block gains a second return address,
  `KUI_NATIVE_HEAP_RESTART_PR2` at offset 36 (`BLOCK_BYTES` 40), under the
  switch only. The stage fills it with the row's second return. For UT's
  rows it fills the first again.
- **Step 2.** It accepts the frame's PR when it equals either return,
  compared physically as today. Otherwise it stops with 0x31, as today:
  AT the frame word, EXPECT the first return.
- **Nothing else changes:**
  - the handler's assembly (its offsets are the same);
  - steps 3, 3a and 4 to 8;
  - the count and the HEAP RESTARTS row;
  - round 3's cheap free and lease checks (the block's slot is set for these
    rows too).

### 3.5 What stays the same

- **UT's rows:** the same proof and the same block words. Step 2 is in
  effect the same, since UT's second return is its first.
- **Every other image:** no row, so nothing is written.
- **The routine's word** stays pointed at the handler for the game's life
  ([1.7](#17-h1-the-hook-put-back-code)).

### 3.6 Room [estimate]

- **The stage.** About 0.3 KiB more [estimate]. The stage ends at
  `8CED4148` (UT round 2's record), far below K-UI's stage window end,
  `8CF00000`.
- **The worker.** About 20 to 30 bytes of code and 4 bytes of data
  [estimate]. With the 32-byte rounding, the data may take 32 bytes more.
- **The gate** is measured on S's build. If H1 does not fit in what S
  leaves, the build stops and asks, with the options measured then, such as
  dropping S's witness.

### 3.7 Checks for the build

| Check | What it shows |
|---|---|
| The rows against K-UI | [3.2](#32-the-rows) |
| The stage's proof: host, the production C on the originals | Both images bind. Mutations, each refused with 0x5A: every routine instruction, every literal, the cell's value (a different pool), each caller's load and `jsr`, the startup slot, the initializer's six. A UT image still binds with the routine switch on, as before |
| The handler with the games' own code: the SH model of `test_native_heap_restart.py`, extended; the originals supplied as `KUI_HEISEI_STARTUP` and `KUI_SPECOPS_US_STARTUP` | Each caller of each image runs: the routine's call, the jump into the handler, then steps 2 to 8 with the games' own initializer, allocator and release. After each start: the state equals the first install's, word for word; the count rises by one; R8 to R14, GBR, MACH, MACL and SR are restored. Several starts in a row, with allocations between. A PR that is neither return: 0x31. Step 3a on Heisei's path through the dispatch table. All of it at game IMASK 0 and 15 |
| The free and lease checks on their layouts | Round 3's `FreeCheckTests` with these two programs' allocate and release |
| UT unchanged | `test_native_heap_restart.py`, as it stands, passes on the new build |
| Room, stack, readers, objects, existing tests, K-UI, reader-inputs record | As [2.8](#28-checks-for-the-build). The control is the reader H1 starts from |

### 3.8 Delivery

As [2.9](#29-delivery), with the reader H1 starts from in `CONTROL/`. Its
name: `KUI-CD-Music-Heap-Routine-<date>-<time>-CST-<build>.zip`.

### 3.9 Console questions

With Background loading New, CD music On and Virtual VMU Off:

| Question | What answers it | Expected |
|---|---|---|
| Heisei Mahjong J: past its first frame, and a hand played with music and controls? | Start the game; play a hand | Yes [inference] |
| Heisei's count | A+B+X+Y+Start; photograph both pages | FAULT 0x100, HEAP RESTARTS 1 or more |
| Spec Ops US: into a mission, with music? | Play for 10 minutes | No page. HEAP RESTARTS, on the page after A+B+X+Y+Start, shows whether its routine ran |

**Reading a stop:**
- **0x31 with AT 15:** the game's stack at the routine's call is outside
  both windows ([1.8](#18-h1-what-d-1s-page-does-not-say-page-code)).
- **0x31 with AT the frame word:** a caller that is not in the row.
- **Stage report 9 with 0x5A at the launch:** the proof refused. The image
  differs from the reviewed one, or RAM changed before the bind.
- **0x100 in the first frame:** no row was selected.
- **0x32 to 0x36:** the steps, as for UT.
- **A hang with no page:** first
  [lease-starves-pool.md](lease-starves-pool.md).

## 4. The rounds, and the model and effort for each step

| Step | Model and effort | Ultracode |
|---|---|---|
| This spec | Done on the session model at max effort. The strongest model was recommended for it and was not used | Off |
| The owner's answer on S's room ([2.7](#27-room-and-the-owners-question-code-estimate)) | – | – |
| Round S: the code, the host and linked models, the comparisons, the reader-inputs record | High effort, the session model | Off |
| Round S: the package and records | Medium | Off |
| Reading S's console result | Medium if it is as expected; the strongest model at max if it fails | Off |
| Round H1, after S's result: the build | High | Off |
| Round H1: the package and records | Medium | Off |
| Reading H1's console result | As for S | Off |
| An independent review of this spec (optional; ask first) | The strongest model at max, one reviewer | Off |

After that, H2 (the six programs of shape 3) needs its own study first,
once S and H1 have run on the console
([study](cdda-d1-stops-study.md#fix-h2-the-whole-start-again)).

## 5. Not measured

- **No console run** of either fix, and **no independent review** of this
  spec.
- **S:**
  - How often a mode change meets a pending capture. D-1's run met one at
    the first mode change after the intro.
  - How long a mode change keeps the driver stopped. So also how long the
    music goes without a TICK, and whether it recovers.
  - Speed Devils E's and J's driver code: not read. The build compares it
    (2.8).
  - Whether the game calls, during a mode change, the 26 SDK functions that
    reach the DMA-end path (1.3). A 0x47 would show it.
  - The 28 other group A programs with a family 2 or 3 driver: not read for
    S's sign. S changes only their code 1 stops.
  - Room and stack: estimates. The build measures them.
- **H1:**
  - The games' stack at the routine's calls (1.8).
  - When Spec Ops' routine runs, and when Heisei's second caller
    (`8C0565D4`) runs.
  - The two games' pool use after a second start, against the lease: not
    measured, as for UT. If either hangs with no page, read
    [lease-starves-pool.md](lease-starves-pool.md).
  - Room: an estimate, which depends on S's build.
- **Out of scope:**
  - Marionette Handler: group D, with a family 3 initializer; K-UI refuses
    it.
    *Corrected 25 December 2026:* the DIRECT32 replay of 14 December has
    changed that. The game can be opened now
    ([study](cdda-hidden-start-study.md)).
  - The six programs of shape 3 (H2).
  - Group E's four programs.

## 6. Review

None was run. The author rechecked the claims against the source and the
games' code on the computer.

An independent read is optional and is the owner's choice. A reviewer
would read the two games' code and the reader's source without this spec's
conclusions, and answer three questions:
- Is a pending capture with the ready word at 1 possible only after a
  driver restart (1.4)?
- Can a stale end complete the new capture early (1.1)?
- Do the routines and their callers prove as 3.3 says?

It costs one reviewer agent on the strongest model at max.
