<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: Cleopatra Fortune (Japan) and the pd 2.02 controller driver

Written 25 December 2026. A paper study with a build spec. Nothing here has
run on a console, and no source changed. Corrected the same day after a
second reading of the program and the code (section 8).

Tags: [code] read in this repository at `4bb02759`; [program] read in the
owner's program file, in place; [host] a host run
([evidence](evidence/cdda-odd-cleopatra/README.md)); [record] an earlier
document; [model] the start-up model of the F-1 study; [inference];
[estimate].

## In short

- **The game can have CD music.** Four things are missing: a controller
  driver family, one start-up row, one pair of exits, and three pieces in
  the reader (the stage's checks, the submit hook and the lock gate). Nothing in its memory stands in the way. [program] [host]
- **The driver is not an old one.** pd 2.02 (March 2000) keeps the same data
  as pd 1.50, which K-UI knows best. Every offset the reader reads is the same.
  The machine code differs [program]; it looks compiled without
  optimisation [inference]. No known family takes it with one variation:
  K-UI's builder refuses it, and its submit window, initializer and wrapper
  match none of families 1 to 5. [program] [host]
- **The lease fits.** The pool is 15.1 MB, from `8C18C940` to the end of
  memory. The 0x47000 lease goes at its bottom, as in the standard games.
  The game does not need round B1's fixed place. [program] [model]
- **Four rule prototypes** pass this game and move none of the 264 records
  that K-UI makes today over the 426 programs. [host]
- **15 programs carry this driver**, byte for byte the same but for
  addresses. One more would follow with one row (the PSO demo). Four more
  need a second layout form. The other nine have other blocks. [host]
- **Next step:** a build of one new reader file for this game and a K-UI
  that knows it (section 4). One launch, no control. Opus, high effort.
- **Odds:** about 0.6 that the game plays with CD music at the first run,
  about 0.8 after one fix round. [estimate]

## 1. The facts

**The program** [program]: Cleopatra Fortune, Japan, T16603M, V2.001;
558,756 bytes; CRC-32 `07C9DEEF`; SHA-256
`848feefaa177df2fdfb082c2d9becb53f4cfd2c27791ba5df110f6ccdf16658d`; loaded
at `8C010000`, file end `8C0986A4`; 37 audio tracks in the high-density
area. Libraries: Shinobi 2.22, pd 2.02, syMalloc 2.01, syBt 2.01, gdFs 2.03,
sd2 2.50.15, MANATEE 2.50.04.

### 1.1 The driver

| Part | Address |
|---|---|
| Submit window (12 bytes, 2 mod 4), resume | `8C029F32`, `8C029F3E` |
| Maple DMA start routine | `8C029DB8` |
| Gate, ready, consumer | `8C02A04C`, `8C02A0BC`, `8C02A0D8` |
| Interrupt server, its completion call, the call's literal | `8C01B4D4`, `8C01B538`, `8C01B5F0` |
| Initializer, constructor | `8C029834`, `8C02A5D0` |
| Second initializer, not used by the game's start | `8C02998C` |
| Initializer wrapper, its call and call literal | `8C01B05C`, `8C01B090`, `8C01B0E0` |
| Controller start API | `8C01264C` |
| Manager cell, first manager | `8C0A50F8`, `8C0A3FFC` |
| Lock cell, light-gun flag | `8C02C458`, `8C0A1F8C` |

**The same as family 1 (pd 1.50)** [program] [code]:
- Every manager offset the reader reads: 0FC0, 0FC4, 0FC8, 0FCC, 0FD8, 0FE8,
  1048, 10A8, 10AC, 10B0, 10B4, 10B8, 10C4, 10E8, 10F4. No shift.
- The lock pointer is made uncached by the wrapper. The server runs at
  interrupt level 15.
- The order around the DMA start. I read program 002 (family 1, submit at
  `8C04F340`) beside it. Both write 10B0 before the start. Both flip 10B8
  and 10B4, and clear 0FD8, after it. So the manager's state at the
  reader's submit hook is the one the reader checks today.
- Two receive banks of 24 slots of 1,024 bytes, and two transmit banks of
  0x3000 bytes.

**Different from family 1** [program] [code]:
1. All the code patterns. Values live on the stack, not in registers.
2. **The submit window** uses R0 to R3 only. It has one store that starts
   the DMA. The start value is a constant and the manager comes from the
   literal cell. The reader today checks R12 (value 1) and R14 (the manager
   cell) at this place. Neither holds here.
3. **The window sits at 2 mod 4**, as in pd 1.09. The encoder for that
   exists. But the reader tests for pd 1.09 by name at each place that
   allows 2 mod 4, so each must learn family 6 (section 4.3).
4. The gate's result is in R3 at the completion call. The record's check
   takes only 12 or 13 there. The reader does not use the number elsewhere.
5. **The lock gate.** When the game starts its controllers, the reader's
   gate cleans the cached lock before the first use. It replays the first
   12 bytes of the initializer, and the stage checks the wrapper's shape.
   Both are written for pd 1.50's bytes. Here the call literal is loaded
   0x32 bytes into the wrapper, not 0x2A. The first 12 bytes are six
   instructions that save PR, make room and store R4 to R7; none depends
   on its address.
6. The timer callbacks are the same cells, but the code around them has
   another shape: `8C099430`/`8C099434` (TMU1) and `8C099438`/`8C09943C`
   (TMU2), called from `8C014230` and `8C01425C`.

Point 5 is not in the triage. It is the piece most easily missed. The
stage asks for the window and the wrapper's literal **before** the lease.
Without family 6's shapes it refuses the saved record, says "NO MATCHING
NATIVE CACHE - SCANNING", and then stops with PHASE 2. [code] Code 0x47
comes later, when the gate is installed after the lease. [code]

The stage also compares the submit window with fixed words after the lease
(PHASE 9, detail 3), before it installs the gate. That check needs family
6's words too. [code]

Four facts the reader checks at each submit also hold here [program]:
- The interrupt mask is 6. The dispatcher sets it at `8C01EFDA`, and
  nothing raises it on the way to the submit. The reader takes 6 or 15.
- 0FC0 is 1 and the lock is held.
- 10C4 is 0. Its one writer is `8C02A3F0`. The constructor calls it with 0.
  The other caller is selector 5 of `8C01BFB6`, and no call found passes 5.
- The light-gun flag is 0 unless a light gun is in use. The server writes
  it, and `8C01AD92` returns at once when it is 0.

### 1.2 The controller layout

- One start routine, `8C03B4A4`. Its word is loaded once, at `8C03B5EC`.
- It passes both buffers at `8C03B4F8`, each rounded down to 32 bytes:
  receive `8C0BA740`-`8C0C6740`, transmit `8C0C6760`-`8C0CC760`. Both lie
  past the file's end and below the pool. [program]
- The rounding is why today's layout check refuses the call. It needs a new
  root form: the AND with -32 kept in R14, then the two literals. That form
  finds 156, 665 and 875 only. [host]

### 1.3 The pool

| Fact | Value |
|---|---|
| Heap initializer, its slot, release | `8C01459C`, `8C03B58C`, `8C01474C` (family 1) |
| Load, call, return | `8C03B4CE`, `8C03B4DA`, `8C03B4DE` |
| Pool | `8C18C940`-`8D000000`, 0x00E736C0 bytes (15,152,832) |

- Today's proof refuses the call because the size is worked out with a
  negate, which the proof does not follow. [host]
- The call runs once: one load of the slot, one caller of the start routine,
  and one caller of main (`8C010094`), with an endless loop after it.
  [program]
- Two ways accept it. **One start-up row** in the existing table: it gives
  the same answer and touches no other program. **A wider proof** that
  follows the negate: it changes 8 call proofs (032, 033, 156, 220, 665,
  867, 871, 875), though no record moved. [host] The row is the smaller.
- The F-1 model reached this call with the same pool and caller in its base
  run and in six other starts. [model]
- The placement check passes: the pool starts below the stage window
  (`8CE00000`-`8CF00000`), and the lease is under a quarter of it. [host]
- At start-up the game's main asks for about 2.7 MB in six blocks. Five
  add up to 0x144800 bytes. The first is worked out at run time, at least
  0x154000; its exact size was not traced. [program] Against 15.1 MB that leaves ample room, so the starving seen in
  [lease-starves-pool.md](lease-starves-pool.md) is unlikely. [inference]
  Its use in play is not measured.

### 1.4 The exits, the stack and the interrupts

- **Exits:** a pair of routines at `8C0137BC` and `8C0137F6`, 58 bytes
  apart. K-UI's nearest known pair is 54 apart. The game's main calls the
  first one from two places: `8C03B808`, inside its loop on a condition,
  and `8C03B888`, at its end. The pair alone is enough: K-UI's data-word pass
  finds no other way out. The plain pass does not. There is no loader, no
  restart and no firmware check. [program] [host]
- **Stack:** the program's own start stack, `8C00F000`; the hook sees
  `8C00EFD0`. That is inside the reader's accepted range. [program] [model]
- **Serial family:** 1, vector at `8C01F5E4`. All 15 pd 2.02 programs have
  family 1. [host]

### 1.5 The sound

- MANATEE 2.50.04 is one of the 15 MANATEE 2 builds read for
  [Test 88](cdda-background-test-88.md). Its count word is 0x12418 at 176.4
  frames, and 0x16000-0x17FFF is free. The reader knows it. [record]
- The CD music uses the last two stream ports. Whether this game leaves them
  free shows only when it runs. Coaster Works on MANATEE 2 did not.
  [record]

## 2. The 15 programs with pd 2.02

Fourteen parts of the library, up to 802 bytes each, are the same in all 15
once addresses are left out. They occur once in each, and in none of the
other 411 programs. [host] ([list](evidence/cdda-odd-cleopatra/outputs/pd202.txt),
[answers](evidence/cdda-odd-cleopatra/outputs/gates.txt))

| Id | Program | Tracks | What it needs beyond the driver and the exit pair |
|---|---|---|---|
| 156 | **Cleopatra Fortune (J)** | 37 | one start-up row |
| 875 | PSO Tentou demo (J) `CB607125` | short | one start-up row; same layout form |
| 423 | Exodus Guilty Neos (J) `F1105ED4` | short | another layout form; the pool call passes today |
| 658 | Konohana, True Report (J) `BCE80D21` | 1-3 | another layout form; 2 MB pool |
| 659 | Konohana 2 (J) `426DCE5B` | 1-3 | another layout form; 2 MB pool |
| 731 | Memories Off 2nd, Making Disc (J) `D4E77D26` | 1-3 | another layout form |
| 107 | Pachitte Chon Mage (J) `835EF2C4` | short | another layout form; the pool call is not proved; two controller starts |
| 125 | Card of Destiny (J) `353A063D` | short | another layout form; the pool call is not proved |
| 881 | Pia Carrot 2.5 (J) `5104419E` | 1-3 | another layout form; the pool call is not proved |
| 665 | The Last Blade 2 (U) `417D5FA9` | 1-3 | its pool starts at `8CE465E0`, in the stage window |
| 439 | Fatal Fury: Mark of the Wolves (U) `41DE615D` | 1-3 | the same: a pool of about 1.2 MB in the stage window |
| 480 | Garou (J) `0FBB2901` | 1-3 | the same |
| 647 | KOF 2000 (J) `205C5846` | short | the same, and the pool fails the quarter rule |
| 648 | KOF 2001 (J) `3EAA3B66` | short | the same, and the pool fails the quarter rule |
| 649 | KOF 2002 (J) `75E0E3BE` | short | the same |

The five fighting games and The Last Blade 2 need another place for the
lease. Round B1's table is the natural one, after a RAM map of each. Their
reader would also need this round's driver work. [inference]

## 3. The options

| Option | What it costs | What it gives | Judgement |
|---|---|---|---|
| A. A pd 2.02 family, this game only | one reader file, one K-UI, one launch | Cleopatra, 37 tracks | **Recommended** |
| B. Option A with a row for the PSO demo | one more row and one more launch | a demo disc with a few tracks | cheap; the owner's choice |
| C. Option A with a second layout form | a study of 423, 658, 659 and 731, then a round | four games with few tracks | later, if at all |
| D. A row in round B1's table | the driver work is still needed, plus a RAM map | nothing more | no: the pool already fits |
| E. The wider pool proof in place of the row | 8 call proofs move | nothing for this game | no |

## 4. The build

### 4.1 Base

- Reader: the standard CD music reader. Today that is `1897440c59f4` (SCI3),
  recipe `docs/evidence/cdda-run-fix/recipes/standard`, built with
  `docs/evidence/cdda-run-fix/build.sh`.
- K-UI: the build then on the owner's card. Today that is `9697e21d4a05`,
  built with `docs/evidence/cdda-group-e-round-1/kui_build.sh` and
  `NATIVE_STANDARD_MANIFEST=docs/evidence/sci4-test-kui/vga-standard-sci4-test.h`.
- Round B1 is being built now. Take its merged K-UI if it is delivered
  first. This round shares no table row with it.

### 4.2 The design

**The switch** is `KUI_NATIVE_PD202`, on only in one new file,
`retail-native-cdda-pd202.kui`. It needs `KUI_NATIVE_EARLY_SDK`,
`KUI_NATIVE_START_ROWS` and `KUI_NATIVE_EXIT_RULE_FORMS`. With it off, every helper stays today's macro.

**The family** is number 6, `KUI_VMU_NATIVE_FAMILY_PD202_V1`: no offset
shift, an uncached lock, a light-gun flag, a server at level 15, server span
0x64, submit at 2 mod 4, gate register 3.

**How a program is admitted.** By the driver's shape, not by the title. All
the parts in section 1.1 must match and occur once. The one layout form and
the one row then leave Cleopatra alone. The game reaches the new file
through one row in `src/apps/games_cdda_trials.inc` (size, CRC-32 and
SHA-256). All 32 bits of the standard capability word are taken, so the
reader is known by its file, as in round B1. The record carries its own
resolution flag. The next free one after B1's is `0x01000000`; check both.

### 4.3 The reader's commits

One behaviour change each, all under the switch.

1. **The record.** Family 6 in `kui_vmu_native_family_valid()` and the other
   helpers of `vmu_native_discovery.h`; gate register 3 for family 6 only, in
   `vmu_native_cache.c` and the schema of `vmu_native_resolution_cache.c`;
   the new exit pair as exit family 26 (free today; check it again): entries
   58 apart, vector literal at +0x6C, count 2. The shape table
   (`KUI_EXIT_SHAPE_WORD` in `vmu_native_exit.h`) is 16 bits wide and every
   bit is in use, so "58 apart" needs a wider word or a check of its own.
   Then the start-up row:
   558,756 bytes, load `8C03B4CE`, call `8C03B4DA`, pool `8C18C940`, bytes
   0x00E736C0. Host test: the encoded record comes back the same, and a
   record with any one of these changed is refused.
2. **The submit hook.** A second tail for family 6 beside pd 1.09's in
   `vmu_native_passive_hooks.S`, chosen by the same word. It does the
   window's one DMA store, then resumes. R0 to R3 are free at the resume,
   because the next code reloads them. The places that must learn family 6
   [code]:
   - `vmu_native_passive_stage.inc`: the window's fixed words (stop PHASE 9,
     detail 3), with family 6's own words and its literal; the 2-mod-4 test
     (line 543, stop PHASE 8, detail 1); and the patch encoder's condition
     (line 783).
   - `vmu_native_passive.c`: the 2-mod-4 tests at lines 1130, 1134, 2175 and
     2179, and the word that picks the tail at line 2133.
   - The R12 and R14 checks: `transfer_frame_valid()`, the first checks of
     `kui_vmu_native_passive_submit()` near line 2896, and
     `vmu_native_split_controller.inc` in both its frame check and
     `driver_restart`. Family 6 has no R12 or R14 fact. The manager is read
     from the record's cell instead.

   All other checks stay. Host and linked SH tests: one DMA store, the same
   registers and status at the resume as the original code.
3. **The lock gate.** A third gate in `vmu_native_sdk_coherence.S` that
   replays this initializer's six instructions, and its window and wrapper
   shapes in `vmu_native_sdk_coherence_stage.inc` and in
   `prepare_sdk_coherence_hook()`. The call literal is at wrapper +0x32 and
   the call at +0x34. The wrapper is 104 bytes long; the layout code
   (`vmu_native_layout.c`, line 897) and the gate's blocked list protect only
   52 for this buffer form, so both need family 6's length. The gate's nine
   refusals stay as they are. Linked SH
   test: the gate with the lock clear, held and dirty; the stack and R4 to R7
   at the resume equal the original's.
4. **The recipe** and the reader-inputs record.

### 4.4 K-UI's commits

5. **The driver and the layout:** a new file
   `src/core/vmu_native_discovery_pd202.c`, in the form of
   `vmu_native_discovery_pd107.c`: the parts of section 1.1, the timer code
   of point 6, and the root form of section 1.2. It is asked only after
   families 1 to 5 find nothing.
6. **The exit pair**, in both the plain and the data-word pass.
7. **The route:** the start-up row, the resolution flag, the trial row with
   the new file's build, size and CRC-32, and a log line that names the
   family.

The prototypes in the evidence folder show the shapes for commits 1, 5 and
6. They compare with the program itself, in place. The build needs masked
patterns, as the other families have in source.

### 4.5 Host checks

1. **Accepted readers.** `check-run-fix-readers.sh`: all twelve rebuild to
   their bytes after commit 4. Record the reader-inputs hash.
2. **Room.** The worker and stage of the new file against the standard's.
   Expect about +0.3 to 0.6 KB in the worker [estimate]. Stop and ask above
   1 KB, or if the file does not link in its span.
3. **The game's own program through the launch path:** record, encode,
   schema, stage replay, lease, both hooks and the lock gate, on program 156
   by path.
4. **The linked SH models** of commits 2 and 3.
5. **All 426 programs** through the production route
   (`real_route_prod.sh`), before and after: only 156 moves, from refused to
   ready. The refusal text of the other 14 pd 2.02 programs may change; no
   other may.
6. **The launcher path** with the packaged file (`trial_route.py`): 156 takes
   the new file. A missing or different file gives the refusal text and no
   other reader.
7. **VGA:** `make test-game-vga` and `tools/check_native_test_vga.py`.
8. **K-UI:** `python3 tools/check_gui_lines.py`, `make verify-gui`,
   `make test-shared-game-launch`, `tests/test_games_native_witness.py`;
   boot.kui equals runtime.kui.

Then one independent read of the commits and one round of fixes.

**Stop and ask first** if an accepted reader's bytes move, if any other
program's route or record moves, if the check of step 3 cannot place the
lease at `8C18C940`, or if the game needs a change outside this switch.

## 5. The console round

One ZIP by manual copy: `boot.kui`, `runtime.kui` and
`retail-native-cdda-pd202.kui`. One launch: CD music On, New (X), RAM
patches Off, Virtual VMU Off.

**No control.** The change reaches one named disc. Checks 1 and 5 cover the
rest. That is the owner's rule of 13 December.

**In the game:** start it, use the controller in the menu, play a few
minutes with music, let one track loop or change, then save the report (both
triggers with A+B+X+Y).

| What the owner sees | What it means | Next |
|---|---|---|
| Music and play, report saved | The family works | Accept the disc; ask about option B |
| K-UI refuses the game | The route or the builder | Read `launch-timing.txt` and the text |
| "NO MATCHING NATIVE CACHE", then PHASE 2 | The record's checks, or the lock gate's shapes | Commit 1 or 3 |
| PHASE 8 detail 1, or PHASE 9 detail 3 | The stage's 2-mod-4 test, or its submit window | Commit 2 |
| PHASE 9 detail 0x47 | The lock gate's table in the worker | Commit 3 |
| The reader's page at the first controller read | The submit hook or its frame checks; the page has the number | Commit 2 |
| A page from the lock gate (reason 0x0002000n) | Which of its nine checks refused | Commit 3 |
| It plays, the controller works, no music | The stream ports or the disc calls; the report shows which | The sound part, not the family |
| It plays, then hangs with no page | The pool ran out, or a write into the lease | Note where; then `lease-starves-pool.md` |

## 6. What stays unmeasured

- Everything on a console.
- How much of its pool the game uses in play.
- Whether it leaves the last two stream ports free, and how it asks for its
  CD tracks. The disc calls go through the usual gdFs library. I did not
  follow them.
- The record itself. Family 6 does not pass today's schema, so no record of
  this game was encoded. The gates were asked one by one.
- The new file's room, until it links.
- The new driver and layout inside the record builder. The count of "0
  moved" covers the negate and the exit pair. A family asked only after
  families 1 to 5 fail cannot move a record they make. [inference]
- The driver's own recovery after more than 60 failed starts
  (`8C01AC72`-`8C01AC98`). It was not compared with family 1's.
- Each code pattern of families 1 to 5, one by one. K-UI's builder refuses
  the game, and the submit window, the initializer and the wrapper were
  compared by hand. [host] [program]
- The second layout form that four other programs would need.

## 7. Model and effort

| Step | Model | Effort | Ultracode |
|---|---|---|---|
| The build and its host checks | Opus | high | off |
| The independent read | Opus | high | off |
| Package, README, records | Opus | medium | off |
| Reading the console result | Opus | medium; high for a stop page | off |

The work reuses accepted forms: pd 1.09's second tail, the start-up rows,
the exit pairs and the trial route. No step needs max effort.

## 8. What the second reading changed

A second reader repeated the evidence run and read program 156 and the
reader's code again. The addresses, the pool, the layout, the counts and
the recommendation held. Four things were wrong or missing:

- The first stop without the lock gate's shapes is PHASE 2, before the
  lease, not code 0x47 after it.
- Section 4.3 left out the stage's fixed submit window, the tests for 2 mod
  4, the wrapper's length and the full exit shape word.
- "The exception path near line 2896" is the submit routine's own check.
- One test in `gates.c` compared a value with itself. It now binds the
  initializer to the manager cell. The rerun gave the same output: all 15
  programs are bound.
