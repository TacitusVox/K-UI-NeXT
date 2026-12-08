<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Fix A: AUDIO64's ring past its command history (written spec)

Status: **written spec, 8 December 2026. Built and delivered the same day
as `1d54e56020a9` ([delivery](cdda-fix-a-delivery.md)); run on the console
the same day, as predicted ([result](cdda-fix-a-result.md)).** The owner, 8 December 2026: "Write Fix A's spec and then stop",
then "Build please".

- Diagnosis: [H1's result, section 2](cdda-h1-result.md#2-spec-ops-why-the-music-was-absent-choppy-and-cut).
- Baseline:
  - CD music reader `c542d3eebd59` (H1, [delivery](cdda-h1-delivery.md)),
    run on the console on 8 December;
  - K-UI `945f4e0a836c`, installed and not changed.
- Tags as in the result: [console], [code], [program], [model], [record],
  [inference]. [build] marks this repository's own built modules, read on
  the computer.

## In short

- **The change:** `SPARE_AUDIO64` goes from 0xd000 to 0xd040
  (`src/loader/toy_cdda_output.c:267`).
  - AUDIO64's ring becomes 0xD040..0xFFFF, with 12,160 frames a plane
    (276 ms). That is 64 frames fewer than now.
- **Why:** over a movie library's fill, AUDIO64's command history writes
  into 0xD000..0xD00B every 128 commands. That is where the ring's first
  guard word sat [program, model]. Spec Ops lost its ring 61 times this way
  [console].
- **0xD040 rather than the result's 0xD010:** 0xD040 is the lowest place
  past the history that keeps both planes on a 32-byte boundary. Every
  ADPCM ring so far has been on one. 0xD010 would put the planes on 16 and
  8 bytes ([section 1](#why-0xd040-and-not-0xd010)).
- **Code:** one 4-byte literal in the worker changes. No growth is
  expected [build].
- **Reach:** every admitted AUDIO64 game. Not changed: MANATEE, NAMIHEI,
  every other reader and K-UI.
- **New checks:**
  - a host scenario that makes the history's stores at 0xD000..0xD00B;
  - each of the 18 admitted AUDIO64 builds started over the fill on the
    ARM7 model.
- **Console:** Spec Ops US through two mission starts, and Toy Commander
  PAL. Two further items are optional.
- **What it does not fix:**
  - music missing until a volume change (result, section 7);
  - the one lost ring per movie;
  - Heisei.

## 1. The change

### The place [code]

| | Now (`c542d3eebd59`) | Fix A |
|---|---|---|
| Ring | 0xD000..0xFFFF | 0xD040..0xFFFF |
| Frames a plane | 12,224 (277 ms) | 12,160 (276 ms) |
| Bytes a plane | 6,112 | 6,080 |
| Planes at | 0xD020, 0xE800 | 0xD060, 0xE820 |
| Guard lines at | 0xD000, 0xFFE0 | 0xD040, 0xFFE0 |
| Guard words read at each look | 0xD000, 0xD01C, 0xFFE0, 0xFFFC | 0xD040, 0xD05C, 0xFFE0, 0xFFFC |
| Most a look leaves ahead of the chip | 9,871 frames (224 ms) | 9,807 frames (222 ms) |

- **How the frames follow:** `place()` (`:759`) sizes the ring from the
  constant: `END_AUDIO64 - at - 64` frames.
  - The ring is ADPCM: half a byte a frame in each of the two planes, so
    a byte a frame in all.
  - Nothing else in the reader names the place.
- **The size stays regular:** 12,160 is a multiple of 8, the unit `pour()`
  stores and wraps on. It is also a multiple of 64, as 12,224 and
  MANATEE 2's 8,128 are.
- **The drift room is unchanged:** 2,048 frames, and the 53 ms it covers.
- **Below the ring,** 0xD000..0xD03F is left to the driver's history.

### Why 0xD040 and not 0xD010

**How far the history reaches** [program, model]:
- Each command's record is 16 bytes at 0xC800 + index, with the index
  below 0x800.
- ARM7 word stores ignore address bits 0-1, so a record reaches 0xD00B at
  most. On the model, which stores unaligned, it reaches 0xD00E.
- The end marker goes at the wrapped index, inside the history.
- So any place from 0xD00C is clear of the history.

**How the planes are aligned** [code, record]:
- Every ADPCM ring delivered so far had both planes on a 32-byte boundary:
  - the spare rings: 0x16020 and 0x17000, 0x15020 and 0x16800, 0xD020 and
    0xE800;
  - the table's rings: placed on 32 bytes, with planes of 32,736, 16,384
    or 8,192 bytes.
- 0xD010 would start the planes at 0xD030 and 0xE808, on 16 and 8 bytes.
  No ADPCM channel has run from such an address.
- 16-bit samples have run from a 4-byte boundary: Test 85's table rings,
  where POD SpeedZone played [console]. So the chip is not known to need
  32 bytes. But for ADPCM, it is not known not to.
- Under `place()`'s rule, both planes are on 32 bytes only when the place
  is a multiple of 64. 0xD040 is the first such place above 0xD00B.

**The cost:** 48 frames (1.1 ms) more than 0xD010 would take, so 64 frames
(1.45 ms) in all.

### What it does not change

- **One lost ring per movie** [program, code].
  - The movie library's fill covers every place, including the new one.
  - The game pauses the CD first. The first look after the movie finds
    the fill at the guard, and the ring is placed again.
  - Placing afresh after a driver stop is a separate change
    ([result, section 2](cdda-h1-result.md#other-options-and-why-not-now)).
- **Music missing until a volume change**
  ([result, section 7](cdda-h1-result.md#7-the-owners-answers-8-december-2026)).
  By inference, the CD mixers sit at 0 after an AUDIO64 start. Fix A does
  not touch this.
- **Not changed either:**
  - Heisei's dry rings;
  - MANATEE's and NAMIHEI's rings (`SPARE_GEN2`, `SPARE_GEN1`);
  - every other reader and K-UI.

### Code size [build]

- In H1's linked worker, `place()` loads the place from one 4-byte literal:
  `mov.l` at `8C10ADA8` loads 0xD000, beside a load of 0x10000.
- No other instruction loads that literal.
- So fix A should change that one word and add no code against the 8
  bytes of code left. Section 3, check 2, confirms it.

### No new build switch

- The constant is compiled only with `TOY_CDDA_AUDIO64=1`, and only the
  CD music reader's recipes set that.
- Only `Makefile.vmu-native-toy-suite` compiles `toy_cdda_output.c`.
  - The `cdda-*toy*` modules in `config/distribution.json` come from the
    older toy-pilot recipe (`tools/package.py`), not from this file.
- The fix is meant for every AUDIO64 build from now on, so it gets no
  switch:
  - The control (H1's bytes) is rebuilt from the tree before commit 1, as
    H1's own control was.
  - A revert is a revert of commit 1.

## 2. The source

### Commit 1 (code): the place, its comments and its tests

**The reader:**
- `src/loader/toy_cdda_output.c`:
  - `:267`: the define;
  - `:105-108`: the ring's place and frames, and "from the end of the
    command history", which the history's reach over a fill contradicts;
  - `:261-266`: why 0xD040: the history's reach over a fill, and the
    planes on 32 bytes;
  - `:504-508`: "224 ms at most, of 277" becomes 222 of 276;
  - `:762`.
- `src/loader/toy_suite_report_save.inc:316`: RT's place under AUDIO64 is
  now 0xD040 (0xD000 before fix A).
- `Makefile.vmu-native-toy-suite:905`: the AUDIO64 switch's comment.

**The host model** (`tests/test_toy_cdda_output.c`):
- the new place and frames:
  - `SPARE_AT` (`:125`);
  - `RUN_ROOM` (`:2522`);
  - the builds' checks (`:2555-2556`): the ring, the frames, and the guard
    words at 0xD040 and 0xFFFC;
- stores that must still hit the guard lines:
  - the guard scenario (`:2737-2738`): its stores go to the first guard
    word (`O.ring`) and the last;
  - the lend scenario's store (`:3021`): the first guard word;
- messages (`:37`, `:2536`, `:2613`).

**New scenario, `audio64_history`:**
- In a running play, make the history's stores as the console takes
  them:
  - 0xFFFFFFFF, then 0, at 0xD000;
  - the words at 0xD004 and 0xD008 (an index 12 bytes off its grid);
  - every second, for a minute.
- Required:
  - no ring lost, none begun again, no rearm;
  - no wrong frames;
  - the four guard words intact.

**The AUDIO64 harness** (`tests/test_toy_cdda_output_audio64.c`):
- `RING_FIRST` becomes 0xd040 (`:65`), with its message (`:146`) and the
  header (`:37`).

**The AUDIO64 corpus check** (`tests/test_toy_cdda_output_audio64.py`):
- `RING` (`:53`);
- the admitted builds' ring and frames (`:200`: `0d040`, `12160`);
- the docstring (`:25`, `:31`, `:238`).

**New scenario, over the fill.** Each of the 18 admitted builds is started
from sound memory as the game leaves it after a movie:
- 0x44504D44 over all 2 MiB;
- the image over 0..0x5160, with the rest of that span cleared;
- a zero word at 0x30040.

Then:
- 1,000 commands, one at a time, with timer interrupts between them. This
  follows the study's `drv_hist.py`, which sends code 0x40.
- An access outside sound memory gets a page of the fill, also as
  `drv_hist.py` does.

Required:
- **The check fails** if any build that ran stores anywhere in
  0xD010..0xFFFF. A store in 0xD010..0xD03F misses the ring, but it would
  contradict the reach in section 1.
- **One line is printed for each build, with its full SHA-256:**
  - the history index after the start;
  - the stores into 0xD000..0xD00F, by address and driver pc;
  - the accesses outside sound memory.
- **A build is listed as not established, and counted, not passed,** if:
  - its start-up does not run over the fill on the model; or
  - it makes no store into 0xD000..0xD00F in the 1,000 commands, so the
    crossing was never reached.

  The record names each such build.

**The take and pitch checks:**
- `tests/test_toy_cdda_output_audio64_pitch.py:207` and
  `tests/test_toy_cdda_output_audio64_take.py:209`: `0d040`, `12160`.

**Mutations** (`tests/test_toy_cdda_output_mutations.py:434`):
- The existing mutant's source string becomes `0xd040`.
- New mutant: the ring back at 0xd000 ("AUDIO64's ring where its
  history's end marker reaches").
- Both mutants must make the host test fail.

### Commit 2 (tool): the decoder

**The decoder** (`tools/toy_cdda_report.py:31-34`):
- AUDIO64's place is taken from the reported frames:
  0x10000 - 64 - frames.
  - 12,224 frames gives 0xD000; 12,160 gives 0xD040.
  - So reports from before and after fix A both read right.
- MANATEE and NAMIHEI keep their table entries.

**The tests:**
- `tests/test_toy_cdda_report.py`:
  - keeps its slots (12,224 frames, read as 0x00D000);
  - still reads Test 93's and Test 94's console files byte for byte;
  - its docstring now says AUDIO64's place is taken from the frames.
- `tests/test_toy_cdda_report_slots.c` gains one AUDIO64 slot at 12,160
  frames. It must read as "at 0x00D040 …, 12160 frames a plane (276 ms)".

### Commit 3: the reader-inputs record

- Run `python3 tools/stage_distribution.py --print-reader-inputs` and put
  the result into `config/distribution.json`.
- This is its own commit, as `6b42b5f2` was for H1.

## 3. Checks on the computer (the build step)

**Before building:**
- Read `docs/accepted-progress.md` (AGENTS.md).
- Fetch Main. It must already be in the branch; as of the last fetch,
  `31279870` (28 November) is. If Main has moved, merge it first in its
  own commit and redo check 1 at the merge.
- Run `python3 tools/check_gui_lines.py --installed-has 618a538c`. It
  should pass with `945f4e0a836c`, as for H1.

**The trees,** each a clean worktree, with the recipe from
`docs/evidence/cdda-h1/build.sh` (`$FIVEB TOY_HEAP_ROUTINE=1`):
- **B** is the branch before commit 1. Its build inputs equal
  `c542d3ee`'s.
- **U** is the branch after commit 3.

**The checks:**
1. **Control.** In B, H1's recipe at H1's label gives H1's delivered bytes
   (`bc9a48b3…`).
2. **One word.** In U, the same recipe at H1's label:
   - its worker differs from B's control in one byte: the low byte of
     `place()`'s literal, 0xD000 to 0xD040;
   - among the objects, only `toy_cdda_output.o` differs;
   - the stage differs only in the worker it carries.
3. **The new reader.** U at commit 1's label:
   - `tools/runtime_package.py verify`;
   - its bytes, SHA-256 and payload CRC32 recorded.
4. **Room and stack:**
   - the worker's code is still `0xBF3C`, with 8 bytes left, and its data
     is as in H1;
   - the stage still ends at `8CED4828`;
   - `stack_depth.py` gives the same chains as for H1.
5. **Other readers.** Each is the same in B and U:
   - the installed New `f8807cb16561`;
   - Test 84's `4abc63b0cc58`;
   - the Standard physical reader;
   - all 24 Windows CE recipes.
6. **Host:**
   - `toy-cdda-output-host-test`, all nine ways;
   - `toy-cdda-output-mutation-check`, with the two place mutants;
   - `toy-cdda-report-tool-test`, with the recipe's switches.
7. **Corpus.** This needs the owner's sound-driver archive: 178 files named
   by SHA-256, in this session's scratch `drivers/` folder on 8 December.
   If they are gone, the corpus checks are not run, and the record says so.
   - Run `toy-cdda-output-audio64-check`, `-take-check` and
     `-pitch-check` with the recipe's switches, in B and in U.
   - U's results must equal B's except for the place and the new
     fill scenario.
   - A check that already fails in B fails the same way in U and is no
     evidence. The take check has failed under RESERVE since Test 96.
8. **Linked, on the new reader:**
   - `make test-games-native-cdda-route CDDA_READER_MODULE=…`;
   - `tools/check_native_test_vga.py`;
   - `make test-game-vga`;
   - `tests/test_stage_hook_putback.py`;
   - `tests/test_stage_tv60.py`;
   - `tests/test_stage_memory_fit.py`;
   - the data-word proof (`xrl`).
9. **Reader inputs.** After commit 3, `tests/test_stage_distribution.py`
   and `tests/test_nightly.py` pass.

**Not rerun, and why:**
- **Not rerun:**
  - H1's routine and restart tests on the originals
    (`test_native_heap_routine.py`, `test_native_heap_restart.py`);
  - S's driver restart;
  - 5b's memory fit on the originals;
  - the free differential.
- **Why:** these exercise the stage and the worker's routine. Check 2
  shows the worker differs only in the output's literal.
- **No independent review:** none was asked for.
- **No launch timings:** fix A does not touch launching.

**Stop and report, with no workaround, if:**
- the control does not give H1's bytes;
- check 2 shows any other difference;
- the worker no longer fits its room;
- the fill scenario finds a store in 0xD010..0xFFFF;
- or any check passes in B and fails in U.

## 4. Delivery

**The ZIP:**
- Module-only manual-copy ZIP, named with America/Chicago time:
  `KUI-CD-Music-AUDIO64-Ring-<DDMONYYYY>-<HHMM>-CST-<build>.zip`.
- `KUI/apps/games/retail-native-cdda.kui`: the new reader.
- `CONTROL/KUI/apps/games/retail-native-cdda.kui`: H1's `c542d3eebd59`.
  - 361,576 bytes, SHA-256 `bc9a48b3…`, payload CRC32 `A99B790D`;
  - checked against its recorded hash before it goes in.
- `README.txt`, `INVENTORY.json`, `SHA256SUMS.txt`.
- Nothing else: no K-UI, no KUP, no banks, settings or user data.

**The README:**
- Its first step: confirm that the Diagnostics page's first line reads
  `Running K-UI 3.0 RC1 SD runtime build 945f4e0a836c`. It asks for no
  photo.
- Then the steps of section 5, and "going back" with `CONTROL/`.

**The records:**
- `docs/cdda-fix-a-delivery.md`;
- the evidence in `docs/evidence/cdda-fix-a/`;
- pointers from the result and the coverage plan.

Manual copy only; no updater catalog entry.

## 5. The console run

**Settings, as for H1:**
- cold boot from the K-UI CD every time;
- Virtual VMU Off, with a real VMU in port A if a game saves;
- Background loading On - New (X);
- CD music On.

**The steps:**
1. **Spec Ops: Omega Squad (US, T-41704N), about 10 minutes.**
   - Go through two mission starts if you can; each plays a short movie
     first.
   - Note at each mission start: is there music before you touch the
     volume? If not, does one volume change in the pause menu bring it in?
   - Note in play: is the music continuous? Do sound effects still cut
     it?
   - Save the report in a mission (both triggers and A+B+X+Y for about
     three seconds, then Start).
2. **Toy Commander (PAL, MK-5102050), about five minutes of the first
   level.**
   - Save the report while music plays.
   - Note: is the music clean, at the right pitch? Any lag?
3. **Optional: Spec Ops again,** only if the music was missing at a mission
   start in step 1.
   - Start a mission. If the music is missing, save the report at once,
     before touching the volume.
   - The save ends that launch. The report's mixer reading (MX) then shows
     whether the CD mixers were at 0 (result, section 7).
4. **Optional, and not fix A's question:** a quiet MANATEE 2 game (Mr.
   Driller T1402N or JAH-MONG T-43401M) for three minutes, with the report
   saved while music plays.
   - It shows whether this reader's line makes MANATEE 2 music choppy by
     itself ([result, section 3](cdda-h1-result.md#what-is-not-established)).
5. **Send** `KUI/SURVEY/STREAM.TXT` and the notes.

## 6. Prediction, and how the result will be read

| What | Expected | If not |
|---|---|---|
| The ring in Spec Ops' and Toy Commander's reports | At 0xD040, 12,160 frames a plane (276 ms) | The new reader did not run: check the copy |
| Spec Ops: reason at the save | Not RING with detail GUARD | — |
| Spec Ops: rings lost to a guard | About one per mission movie: 1 to 3 in the run, against 61 | A steady rate means the history account is wrong or incomplete. It is read before anything else is built |
| Spec Ops: rearms at the save | 0 or 1 | — |
| Spec Ops in play | Continuous; effects no longer cut it | Cuts with few losses: another cause, read first |
| Spec Ops at a mission start, before a volume change | The music may still be missing: section 7's cause, not fix A's | — |
| Toy Commander PAL | No ring lost; none run dry; rates within its earlier sessions (Unreal round 3: 2.32 blocks read again a second, 14.72 overruns a second, 8.05% rebuilt); clean music | Garbled or wrong-pitch music: the new place. Go back to `CONTROL/` |

**Not used to judge fix A:**
- the optional items;
- whether any CD music plays at all after a movie, which is section 7's
  cause.

## 7. Commits of the round

1. **Code:** the place, its comments and its tests (section 2).
2. **Tool:** the decoder and its tests.
3. **The reader-inputs record.**
4. **Evidence:**
   - `docs/evidence/cdda-fix-a/`: the build, check and package scripts and
     their outputs;
   - the module.
5. **Docs:** the delivery record and the pointers.

## 8. Model and effort

| Step | Model | Effort | Ultracode |
|---|---|---|---|
| Build: commits 1-3 and the checks | session model | high | off |
| Package, record, push | session model | medium | off |
| Read the console result, if as predicted | session model | medium | off |
| Diagnose it, if not | the strongest model (Fable), on the owner's Fable usage, only with the owner's go-ahead | max | off |

## Not in this round

- the decoder's labels for the study's history table (result, section 6,
  item 3);
- the read-only reading of Spec Ops' volume path (result, section 7);
- Heisei's cut-phase diagnostic (result, section 3);
- the sweep of the 426 programs for AUDIO64 games that link the fill;
- placing the ring afresh after a driver stop.

Each waits for the owner.

## Not measured

- **On the console, all of fix A.**
- **The game's command rate,** and so how soon the crossings came.
- **The first history record over the fill** [model, inference].
  - It goes outside sound memory: on the model to 0xC800 + 0x44504D44,
    that is 0x44511544..0x44511553.
  - Where the console's mirror puts it is not established.
  - Its low 16 bits are 0x1544..0x1553, so no mirror that drops only high
    address bits puts it in the ring.
- **MANATEE 1's own history** [record, not read].
  - MANATEE 1's ring at 0x15000 also sits right after a 2 KiB history,
    MANATEE's at 0x14800.
  - Whether that history's index can start off its grid was not read.
- **The other 17 AUDIO64 builds' history writers.** These are read on the
  model only by the fill scenario in this round's checks. Until then, the
  record ([Test 95's study](evidence/cdda-background-test-95/study/driver.md))
  is the evidence.

## Related

- [cdda-h1-result.md](cdda-h1-result.md): the diagnosis, and the options
  set aside.
- [cdda-h1-delivery.md](cdda-h1-delivery.md): the baseline, and the recipe
  and checks reused here.
- [cdda-background-test-93.md](cdda-background-test-93.md): AUDIO64 in the
  reader, and the ring at 0xD000.
- [cdda-background-test-86.md](cdda-background-test-86.md): the spare
  rings, and ADPCM.
