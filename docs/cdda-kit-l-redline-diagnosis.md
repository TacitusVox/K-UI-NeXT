# CD music: kit L's stop page on Redline Racer (diagnosis)

Written 19 December 2026 (CST). Diagnosis only: no build, no delivery,
no console request. Evidence:
[evidence/cdda-kit-l-redline-diagnosis/](evidence/cdda-kit-l-redline-diagnosis/README.md).

Tags: [code] source at kit L's reader commit `273f0f6037af`; [count] a
host count on the real program, read in place, or on the delivered
reader file; [console] the owner's run; [inference]; [record] earlier docs.

## In short

- The game's first heap call worked. Kit L's start row and pool were
  right. The lease went where the kit said it would [console].
- The stage then stopped in the late serial route's waiting step. That
  step looks for the SDK interrupt family in the game's image. It found
  none: phase 0x0A, detail 0x0D [code].
- Redline's SDK builds its interrupt table with the loop-shaped
  initializer (pd 1.09). The stage's copy of the family finder was
  compiled without the switch that knows that shape. So it returns -1
  on Redline [count].
- The cause is the reader recipe, not kit L's table row. The switch is
  set for the stage's objects before the late route adds the finder's
  object to the stage. That object misses it [code].
- Kit L's own model compiled the finder with the stage's main switch
  set, so it found the family. The delivered stage did not [code, count].
- The S4 spec (14 December, 5.2) had already recorded this defect and
  predicted page 0x0D for the first late row with a pd 1.07 or pd 1.09
  initializer [record].
- Fix: give the stage's finder object the stage's two SCI switches,
  for kit L's recipe only. One Makefile line, a new kit L reader and the
  K-UI trial pin. It reuses accepted machinery. Confidence in the cause:
  high.

## 1. The page, field by field

| Line | Value | Meaning | Tag |
|---|---|---|---|
| HYBRID / BUILD / NATIVE | 273F0F6037AF | Kit L's reader stage, the file K-UI pins | [console] |
| AUTOMATIC NATIVE ALLOCATOR PROBE | | The heap stage's general report page (`native_report`, `vmu_native_heap_probe_stage.c:422`). It is used for every stage refusal after the heap hook, not only allocation | [code] |
| ONLY THE SURVEY FILE WAS WRITTEN | | `stopped()` prints this last (`retail_stage.c:684`). It likely wrapped over the second line, "PERSISTENT VMU PREPARATION STOPPED" | [code] [inference] |
| PHASE | 0000000A | The SDK serial route bind (`vmu_native_sdk_sci_route_stage.inc`) | [code] |
| DETAIL | 0000000D | The waiting route's "no family in the image" (`native_sdk_sci_late.h:159-170`) | [code] |
| SDK SUBMIT | 8C0A6C2A | The pd 1.09 driver's submit site the stage found; the kit names the same address | [count] |
| INITIALIZER | 8C0D2E14 | The allocator's initializer (`add #31,r4`) | [count] |
| INITIALIZER SLOT | 8C098000 | The one literal that holds 8C0D2E14 | [count] |
| ALLOCATE | 8C0D2EC2 | The allocator's allocate routine | [count] |
| ENTRY HEAP BEGIN / BYTES | 8C221FA0 / 00DDE060 | The pool the hook saw; it ends at 8D000000. Kit L's start row names the same | [console] [code] |
| ALLOCATED PAYLOAD | 0C221FC0 | The reader's lease: pool + 0x20. The kit's model gave 8C221FC0 | [console] |
| ORIGINAL RETURN | 8C097F28 | The return after `jsr @r3` at 8C097F24 | [console] [count] |
| PROBE REFUSED / DETAIL | 0000000A | `stopped()` repeats the phase | [code] |

The call site in the original [count]:

    8C097F20  sts.l pr,@-r15
    8C097F22  mov.l @(8C098000),r3   ; 8C0D2E14
    8C097F24  jsr @r3
    8C097F26  nop
    8C097F28  lds.l @r15+,pr

`STREAM.TXT` slot 004 has the launch record only and no report. The
stage cleared 8C0EC0A0 to 8CE00000; 8C0EC0A0 is the end of the
901,280-byte program [console]. Both fit a stop inside the stage,
before the game ran.

## 2. The path to detail 0x0D

In order, in `native_sdk_sci_route_bind()` [code]:

1. Details 1 to 5 and 0x0B passed: the descriptor, the region, the
   installed lease, the clean region state, and a table place clear of
   the lease. The lease check (detail 4) proves the heap hook ran.
2. The exact-owner admission did not know Redline (0). The structural
   discovery refused (-1): the table is not set up yet at this call.
   That is expected for a late program.
3. `kui_native_sdk_sci_late_waits()` was true: Redline's size and
   SHA-256 match kit L's row (`kui_native_redline_row`), the VBR was
   valid, and SR had MD set with mask 15. Otherwise the page would show
   detail 6 or 7.
4. `native_sdk_sci_route_wait()` called the family finder (through the
   cached scope, which calls it unchanged when its guards fail). The
   finder did not return 1, so `kui_native_sdk_sci_late_wait()` got no
   family and returned 0x0D. Nothing was written to the game.

## 3. Why the finder found nothing

### 3.1 The program uses the loop initializer [count]

`early_family()` needs exactly one SDK table initializer. It knows
three shapes: the reviewed one (always), the loop one (only under
`KUI_NATIVE_SCI_EARLY_LOOP`) and the unrolled one (only under
`KUI_NATIVE_SCI_EARLY_UNROLLED`). Head counts in the originals:

| Program | Reviewed | Loop | Unrolled head |
|---|---|---|---|
| Redline Racer (J) | 0 | 1, at 8C0E0DFA | 0 |
| Suzuki Alstare (PAL, US) | 1 | 0 | 0 |
| Dave Mirra (PAL, US) | 1 | 0 | 0 |
| F1 Racing Championship (PAL) | full family; the early finder is not used | | |

The host finder (`tools/native_sci_family_probe.c`) on the real
programs [count]:

| Program | Stage object's switches (none) | Stage TU's switches (loop, unrolled) |
|---|---|---|
| Redline Racer (J) | **-1** | 1: vector 8C0E0E78, plain 8C0E0EAC, nesting 8C0E0FF8, default 8C0E118C |
| The five other late rows | 1 | 1, the same roles |

The loop switch alone is enough for Redline [count]. The roles with the
switches equal the kit's own report. The late mark over the file image
is 02A0CA36, as the kit reported [count].

### 3.2 The delivered stage has the finder without the loop [code, count]

The recipe (`Makefile.vmu-native-toy-suite` at `273f0f6037af`):

- Lines 1359 and 1379: `$(STAGE_OBJ): private FLAGS +=
  -DKUI_NATIVE_SCI_EARLY_LOOP=1` (and `..._UNROLLED=1`).
- Line 1440, in the `TOY_LATE_ROUTE` block: `override STAGE_SRC +=
  src/core/native_sdk_sci_family.c`.
- Make expands a rule's targets when it reads the line. At lines 1359
  and 1379 the finder's object is not in `STAGE_OBJ` yet. So it gets
  neither switch.

The recipe's own compile lines (`make -n`, no build) confirm it: the
stage's main file and `native_sdk_sci_route.c` have both switches;
`native_sdk_sci_family.c` has neither (`outputs/compile-switches.txt`).

The delivered reader file confirms it too (`outputs/reader-finder.txt`):

- It holds two copies of the family fingerprints. Only the first has
  the loop and unrolled ones. That copy is in the route discovery
  (`native_sdk_sci_route.o`), which includes the same `.inc`.
- I compiled the stage's finder object by its recipe line. Its
  `kui_native_sdk_sci_family_find` (2,588 bytes) matches the reader at
  offset 0x25754. The only differing words are its 47 relocation slots.

The stage's two finder copies therefore disagree on Redline: the
discovery knows the loop shape, the waiting route's finder does not.

### 3.3 This was already found, and foreseen [record]

The S4 spec (`cdda-s4-family-reuse-spec.md`, 5.2, 14 December) found the
same recipe defect by the same dry run: the discovery has both switches,
the finder neither. It counted 41 of the 426 programs where the two
disagree, all pd 1.07 or pd 1.09, none a late row then. It says: "A
future late row with a pd 1.07 or pd 1.09 initializer would get its
family with S4. Today it would stop with page 0x0D." Redline is the
first such row. S4 is not built. Neither the kit nor our batch 2
review connected that note to kit L. The early-SDK spec (3.1) set the
loop switch for the stage's route discovery, before the late route
added the finder to the stage.

## 4. What the kit, the review and K-UI expected

- **Kit L's model** compiled `native_sdk_sci_family.c` with the stage
  TU's whole switch set (its `checks/study/bind.sh` uses the last line
  of `flags.txt`; `checks/stage/build.sh` the same way). So its
  "production family proof" found the family. The real stage builds
  that object with fewer switches [code].
- **Kit L's heap row** (call 8C097F22, return 8C097F24, pool
  8C221FA0 + DDE060, whole) was right. The console's pool, payload and
  return match the model [console].
- **Our review** (`cdda-cl-batch2-review.md`, L) checked the call site,
  the slot and the pool. It did not check the finder object's switches,
  though S4's 5.2 had recorded the gap. Its caveat 2 holds: late route
  plus pd 1.09 had not run [record].
- **K-UI's READY** was right for what K-UI checks: the late row, bits
  25, 29 and 11, the pd 1.09 driver and the start row
  (`games_native_cache.inc:876-890`). K-UI does not run the stage's
  finder. Its own finder is built without the loop on purpose; it only
  decides the reader-only fallback (early-SDK spec 3.1) [code].
- The batch 2 failure doc expected a stop in kit L to point at shared
  code. It does: a shared recipe defect that only kit L's row reaches
  [inference].

## 5. Fix options

| Option | What | Cost | Risk |
|---|---|---|---|
| **L1 (recommended)** | In the `TOY_REDLINE` block: `$(BUILD)/stage/src/core/native_sdk_sci_family.o: private FLAGS += -DKUI_NATIVE_SCI_EARLY_LOOP=1 -DKUI_NATIVE_SCI_EARLY_UNROLLED=1`. Name the object explicitly, so the line order does not matter. New kit L reader; K-UI's `trial_l` pin (build, bytes, CRC) | One reader build, one K-UI build, host checks, packaging | Low for the stage. Only kit L's recipe sets `TOY_REDLINE`, so every other reader stays byte-identical |
| L2 | The same line for every `TOY_LATE_ROUTE` + `TOY_EARLY_SDK` reader | Rebuilds and re-qualifies every late-route reader | The five late rows' answers are unchanged [count], but the reader bytes move. Fold it into the next change that rebuilds those readers |
| L3 | Build S4 (the waiting route reuses the discovery's family) | Spec amendment first: S4 predates S5's cached bind. Then a build | Larger; mixes a speed change with the fix |
| L4 | Withdraw Redline's trial row (K-UI only) | One K-UI build | K-UI refuses Redline again before launch |

L1 reuses accepted machinery: the late route (round 3, bit 25, accepted
14 December on Suzuki ×2 and F1) and the loop-shape proof (early SDK,
pd 1.09), which the same stage already uses in its route discovery. No
new mechanism. What is new on a console is the combination: a
loop-shape early family bound late.

Why both switches in L1, not only the loop: they make the stage's two
finder copies equal, as the discovery's own test expects. The five
other late rows give the same answer either way [count]. Only Redline
needs the loop.

Host checks for L1 (for its spec): the finder on the six late rows with
the new object's switches; the new reader's fingerprint count (loop
copies 2); `trial_route.py` with the new pair; the other kit and
standard readers rebuilt byte-identical; `check_gui_lines.py`,
verify-gui, test-game-vga.

## 6. The smallest console evidence

One launch: Redline Racer (J), T15002M V1.001, CRC-32 48F9DCCB, with
the L1 reader and its K-UI. CD music On, Background New (X), RAM
patches Off, Virtual VMU Off. Pass: no stop page, the title, a race
with CD music. Bring back `STREAM.TXT`, `launch-timing.txt` and a photo
of any stop page. No control: the change reaches one reader and one
K-UI pin, and host checks cover every other route [inference].

## 7. Unmeasured

- Whether the game's RAM at the heap call equals the file in the
  family's region. The kit's model says so; S4's mutation sweep found no
  case where the two finders differ. Not checked here [inference].
- Every step after the waiting route on a console: the front page's
  late bind at the take-over for this loop-shape family, the mark
  check, the installer, the worker, music, input, a race and a restart.
  These rest on the kit's model only [record].
- The repeat launch (stored record) and the virtual VMU.
- I did not rebuild the whole kit L reader. I compiled only the
  finder object and compared it with the delivered file. I did not run
  the stage.
- The line that "ONLY THE SURVEY FILE WAS WRITTEN" overwrote is an
  inference from the code's line order; the photo was not checked here.

## 8. Next steps and recommended model and effort

| Step | Model and effort | Ultracode |
|---|---|---|
| L1 spec and build (one Makefile line, K-UI pin, host checks) | Opus, high | off |
| Packaging and the test list | Opus, medium | off |
| Reading the console result | Opus, medium | off |
| L2 or S4, later, only if asked | Opus, high | off |

None of these needs max effort or Fable: the cause is shown, and the
fix reuses accepted machinery.
