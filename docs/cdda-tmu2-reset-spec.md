<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music reader: TMU2 set back before the game (spec)

A written spec, 11 December 2026, 23:18 CST. Documentation only. The
owner approved the build on 11 December: "Yes, build it on Opus high and
run the count". The cause is in the
[MagForce title study](cdda-magforce-title-demo-study.md).

Built and delivered the same night as `5e4a7842d3c6`:
[delivery record](cdda-tmu2-reset-round-1-delivery.md). The build
found three statements here that do not hold as written (4.2's other
timer literals, 2.4's "names", 4.2's "not in OFF's stage at all"); the
record corrects them. The design is unchanged.

Tags: [program], [code], [record], [design], [inference], as in the study.

## 1. What changes and why

- **The cause.** MagForce Racing's clock reads TMU2 as
  `FFFFFFFF - TCNT2` and never sets TMU2's reload, TCOR2. K-UI's
  KallistiOS leaves TCOR2 at `00BE41F0`, one second. So the game's clock
  jumps about 342,600 ms each second, and the title's 60 s wait ends
  within a second. [program, code: the study]
- **The change.** The CD music reader's stage writes FFFFFFFF, the reset
  value, to TCOR2 and TCNT2 just before bootstrap 2. [design]
- **Only the CD music reader changes.** The dual, physical, Standard and
  Windows CE readers keep their bytes, and so does K-UI. [design]
  - This round can fix one launch: MagForce E with CD music On.
  - With CD music Off, and on the US disc, nothing changes.
- **One behaviour change:** the TMU2 state that every CD music launch
  starts with. It applies to every game on this reader, with no title
  list, as AGENTS.md asks. [design]

## 2. The design

### 2.1 Where

- **The site.** `src/loader/retail_stage.c`, in the stage's main, right
  before the `#if KUI_STAGE_LOW_CHECK` block that ends with
  `kui_retail_bootstrap_enter()` (lines 1876 to 1882 today). [code]
- **The CD music reader's stage reaches it.**
  `src/loader/vmu_native_heap_probe_stage.c:99` includes `retail_stage.c`.
  `kui_retail_bootstrap_enter` has no other caller in `src/`. [code]
- **Why before bootstrap 2, not after it returns.** Bootstrap 2 is the
  disc's own code. If a disc's bootstrap 2 sets TMU2, its values must
  win, as on a console. [design]
- **Why C, not `retail_stage.S`.** This call is the stage's one way into
  bootstrap 2, and the switch reaches the C file through `$(STAGE_OBJ)`,
  as the other stage switches do. [design]

### 2.2 What

Under `#if KUI_STAGE_TMU2_RESET`, two 32-bit volatile stores, in this
order:

    TCOR2 (FFD80020) = FFFFFFFF
    TCNT2 (FFD80024) = FFFFFFFF

- **TCOR2 first.** If TMU2 runs and underflows between the two stores, it
  reloads FFFFFFFF. [design]
- **Nothing else is written.** [design, code]
  - Not TCR2. Its UNIE and UNF bits stay, so the CD music reader's
    `timer_choose` still bars TMU2 and takes TMU1
    (`src/loader/toy_wire_stream.c:771`).
  - Not TSTR, TOCR or IPRA, and nothing of TMU0 or TMU1.
- **A short comment** names the study and says why TCR2 is left.
- **No new report row and no display line.**

### 2.3 The switch

- `Makefile.vmu-native-toy-suite`: `TOY_TMU2_RESET ?= 0`. With 1, add
  `-DKUI_STAGE_TMU2_RESET=1` to `$(STAGE_OBJ)`'s private `FLAGS`. Any
  value but 0 or 1 is an error. Stage only. [design]
- It depends on no other switch.
- It is printed into `$(BUILD)/toy-suite-config` only when it is 1, as
  `TOY_GAME_STACK` is (line 1270). So the switch-off build's
  configuration file stays as it is.

### 2.4 What a game then sees

- **MagForce.** Its start-up stops TMU2, sets the prescaler and starts
  it. It leaves TCOR2 and TCNT2 as it found them. [program: the study]
  - With FFFFFFFF in both, the clock gains one tick every 80 ns and never
    jumps.
  - The study's host model, with these values, takes the demo branch
    60.17 s after the title appears
    ([`clock_model.txt`](evidence/cdda-magforce-title-demo-2026-12-12/clock_model.txt),
    "reset values"). [program, model]
- **Other games.** [inference]
  - A game that programs TMU2 itself overwrites both registers, so it
    sees no change.
  - A game that reads TMU2 without programming it reads what a console
    gives after reset.
- **Back in K-UI.** When a game returns to K-UI, its runtime sets TMU2
  again (`timer.c` lines 83 and 84). [code]
- **The stage's own timer.** The stage's card reader uses TMU1 only. It
  writes TCOR1, TCNT1 and TCR1, and starts and stops TMU1
  (`src/loader/sd_reader.c:517-537`, `552`). No stage code names TMU2's
  registers today. [code]

### 2.5 Not changed by this round

- **Unchanged:** every reader but the CD music reader, K-UI, TMU0 and
  TMU1.
- **Still missing:** the US disc's K-UI record.
- **Counted separately:** how many of the 426 programs read TMU2 this
  way. That count runs beside this build and is recorded on its own.

## 3. The build recipe

- **The command.**
  - Start from 4cb9553b3834's recipe
    ([its README](evidence/cdda-magforce-stack-round-1/README.md)).
  - Add `TOY_TMU2_RESET=1`.
  - Set `BUILD_ID=` the code commit's first 12 hex digits.
  - Use `BUILD=build/tmu2-new`.
- **The file.** The output `retail-toy-test-105.kui` is copied as
  `retail-native-cdda-<BUILD_ID>.kui`.

## 4. The implementer's checks

By the owner's standing request of 5 December: these checks only.
- No mutation testing.
- No separate review agent. The main session reads the diff and the
  outputs.
- Anything more is asked for first.

### 4.1 Commits

1. **The switch, the stage code and the new test.** One behaviour
   change.
2. **The reader-inputs record:** `reader_inputs_sha256` in
   `config/distribution.json`
   (`python3 tools/stage_distribution.py --print-reader-inputs`), in its
   own commit as before.
3. **Build evidence** in `docs/evidence/cdda-tmu2-reset-round-1/`.
   Documentation only.
   - A README: the recipe, the hashes, the payload CRC32 and the stage's
     end.
   - The check outputs and the new `.kui`, as the MagForce round's
     folder holds them.

Before commit 1, verify remote Main's head, and merge it if it moved.

### 4.2 The new test

`tests/test_stage_tmu2_reset.py --build NEW --off OFF`. These are
linked checks on the built stage. They are not console runs.

- **The order.** In NEW's linked stage, find each call to
  `_kui_retail_bootstrap_enter`. In the same function, before it, there
  must be two 32-bit stores of FFFFFFFF:
  - first to FFD80020, then to FFD80024;
  - with no call between them and the bootstrap call, apart from the
    low check's snapshot.
- **The new literals.** FFD80020 and FFD80024 appear in NEW's stage only
  as those stores need them. They do not appear in OFF's stage at all.
- **The other timer literals** (`FFD80000` to `FFD8002C`) are the same
  set in NEW and OFF. Today that set is the card reader's TSTR and TMU1
  registers.
- **TCR2.** Nothing stores to FFD80028 in either build.
- **The model.** Base the test on `tests/test_stage_low_check.py`, which
  finds the calls in main the same way.

### 4.3 Bytes

- **Switch off.** 4cb9553b3834's recipe at label `4cb9553b3834` must give
  `6b6f3400…3770182f`, before and after commit 1.
- **The other readers.** Each must give the same bytes before and after:

      SCRATCH=… bash docs/evidence/cdda-f1-round-1/readers.sh BEFORE AFTER tmu2

- **The new file against `4cb9553b3834`, part by part:** run
  `parts_in_module.py` as in
  [the MagForce spec, 4.4](cdda-magforce-stack-spec.md#44-bytes).
  - Expected: both low readers, the worker's image and the auxiliary's
    image differ in the label only.
  - The two records differ in their hash words only.
  - The stage differs, by design.
  - Anything else is a finding.

### 4.4 K-UI, VGA, placement and the standing tests

- **The same checks as
  [the MagForce spec, 4.5](cdda-magforce-stack-spec.md#45-k-ui-vga-placement-and-the-standing-tests),**
  with these differences:
  - the control label is `4cb9553b3834`;
  - the old stage end is `8ced5228`; record the new one;
  - `test_toy_route_rebind_linked.py` gets the sizes 30,656 and 2,688 if
    the auxiliary is unchanged, and the new stage end.
- **Placement of the 426 programs** at the old and the new end must be
  identical. A difference is a finding: stop and report it.
- **The known false failures** are the ones listed there. Anything else
  is a finding.
- **No allocator run.** Nothing in the game's memory changes. The
  stage's end is covered by placement.

## 5. Delivery and the console round

- **The ZIP.**
  - A manual-copy ZIP, module only. K-UI `70cec325e38a` is unchanged.
  - The new reader replaces the CD music reader file. `CONTROL/` holds
    `4cb9553b3834`.
- **Before each run,** the README asks the owner to confirm the
  Diagnostics page's first line: "Running K-UI 3.0 RC1 SD runtime build
  70cec325e38a". No photo is asked for.
- **The runs.**
  1. **MagForce Racing (E), CD music On.** Leave "press start"
     untouched. It should stay about a minute before the demo (before
     this fix, under a second). Then press Start: the menu, then one race
     with music. If you happen to notice, each of the two screens before
     the title should stay about 3 seconds.
  2. **KOF Dream Match 1999 (US), CD music On:** music as before. This is
     the control.
  3. **At most one more CD music disc,** chosen from the count if it
     names one the owner has, to show the change on a second game.
- **What refutes it.**
  - The demo again within a second or two means the diagnosis, or the
    write, is wrong. Stop and diagnose.
  - A change in KOF means the change reaches more than TMU2.
- **Reports:** `STREAM.TXT` as usual.

## Not established

- Whether a console's boot ROM leaves TMU2 at its reset values: the study
  did not examine it.
- Whether any CD music game relied on K-UI's one-second reload. None is
  known. The count shows which games read TMU2 at all.
- MagForce's race and lap times on the same clock: not traced.
