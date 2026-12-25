<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Study: the early SDK's pd 1.07 programs

Written 13 December 2026 (CST). A host study, documentation only: no
source change, no build for a console, nothing run on a console. The
evidence and its rerun are in
[`evidence/cdda-early-sdk-pd107-2026-12-12/`](evidence/cdda-early-sdk-pd107-2026-12-12/README.md).
The spec it leads to: [cdda-early-sdk-pd107-spec.md](cdda-early-sdk-pd107-spec.md).

Baseline: this repository at `c15eff6668b8`, with round 1's console
result recorded ([cdda-early-sdk-round-1-delivery.md](cdda-early-sdk-round-1-delivery.md)).
Round 1's builds: K-UI `daa1ec0316e1`, CD music reader `2e92c839c1aa`.
Round 1's controls (KOF, POD, Toy Commander PAL) were recorded after
this baseline, at `894745d0`: all three play [record]. That commit
changed records only, so no count here changes.

Tags: [program] read in the owner's programs; [code] this repository's
source; [record] an earlier document; [count] a host count over the 426
programs, by the scripts named; [inference]; [estimate]; [design] a
choice made here.

## In short

- **The ten.** pd 1.07 and syMalloc 1.01: Seventh Cross, Godzilla
  Generations, Incoming, Monaco Grand Prix Racing Simulation 2, PenPen
  TriIcelon ×2 and its trial, Puyo Puyo 4 ×2, Tetris 4D. Nine are
  soundtrack discs; Tetris 4D has 2 tracks [count]. Today K-UI refuses all
  ten [count].
- **The table (question 1).** One SHA-256 over the unrolled
  initializer's first 0x54 bytes, with no holes, finds one window in each
  of the ten and in no other program K-UI's table check reaches [count].
  PenPen 870's EXPEVT stub has `EFFF` where the reviewed stub has `E1FF`:
  syInt 1.02's word, which loads −1 into the stack pointer instead of R1
  on the CPU exception path. The reader never runs that path. A second
  exact fingerprint admits it safely [inference, design].
- **The driver (question 2).** A hook of today's kind. The runtime
  contract is family 4's: manager fields 8 bytes lower, read field by
  field; R13; the cached lock; no light gun; one server, span 0x38
  [program, count]. The window has another order and its second literal
  load falls just after it. Family 4's own replay tail is equivalent
  [code, inference]. The layout needs new witnesses and a TMU1
  registration order of its own [count].
- **The allocator (question 3).** syMalloc 1.01 is one module, the same
  in all ten (and Dream Passport) [count]. A reviewed rule finds it: an
  E1-style family (working name family 7, layout 4). The start-up proof
  reads the call in 8 of the ten once it admits `NEG` for this family
  only [count]. Godzilla calls through a wrapper's tail jump. Monaco's
  call uses registers set before the window, and runs only when a flag
  is set [program].
- **A new finding.** 1.01 puts its pool at R4+32 with R5 bytes. In 7 of
  the ten the start-up passes R4+R5 = the end of RAM, so the pool ends
  32 bytes past RAM. Only the three PenPen pools stay inside [count for
  the eight proved calls; program, read by hand, for Godzilla and
  Monaco].
- **The exits.** All ten carry syBt 1.01's exit pair, which calls the
  system vector and returns. Today's exit check knows none of it [count].
  A new exit rule is needed for any of the ten.
- **Landing (question 4).** With the table rule, the driver family, the
  allocator family and the exit rule: **3 of 10 reach A**, the three
  PenPen discs (44 tracks each). Five more stop only at the RAM span.
  With a RAM-end tolerance as well: **8 of 10** (7 soundtrack discs and
  Tetris 4D). Godzilla and Monaco stop at their start-up calls [count].
- **The design (question 5).** Round 2 opens the three PenPen discs. The
  RAM-end tolerance is the next round (+5), then Godzilla's wrapper and
  Monaco's row (+2). Each round waits for the console result of the one
  before. No part needs the strongest model to design. A stop after the
  console round may need it (ask first).
- **It rests on round 1.** Wetrix+ (U) plays with music, so family 4
  holds in play [record]. CART stopped at the stage's table route; the ten
  pass through that same route. Its cause must be known first.

## 1. The ten programs

| Id | Disc | Tracks | syInt | Shinobi |
|---|---|---|---|---|
| 1107 | Seventh Cross (J, T38802M) | 13 | 1.03 | 1.25 |
| 502 | Godzilla Generations (J, HDR-0004) | 20 | 1.03 | 1.09 |
| 583 | Incoming (J, T15001M) | 10 | 1.03 | 1.09 |
| 753 | Monaco Grand Prix Racing Simulation 2 (J, T17701M) | 18 | 1.03 | 1.27 |
| 868 | PenPen TriIcelon (J, T17001M) | 44 | 1.03 | 1.09 |
| 869 | PenPen trial version (J, 6107102) | 44 | 1.03 | 1.09 |
| 870 | PenPen TriIcelon (J, T17001M), the other pressing | 44 | 1.02 | 1.08 |
| 940 | Puyo Puyo 4 (J, 6107109) | 4 | 1.03 | 1.27 |
| 941 | Puyo Puyo 4 (J, HDR-0014) | 23 | 1.03 | 1.27 |
| 1315 | Tetris 4D (J, T20801M) | 2 | 1.03 | 1.25 |

All ten: pd 1.07, syMalloc 1.01, syBt 1.01, syTmr 1.00 [record:
`banners.json`]. drv107.py finds pd 1.07's submit window in exactly these
ten of the 426 [count: `drv107.txt`].

Dream Passport (J, 292) also has the unrolled table and syMalloc 1.01. It
has no early INTEVT stub, no pd 1.07 window and no pd 1.07 exit pair
[count]. It is not one of the ten and is counted only where it matches.

## 2. Question 1: the table

### 2.1 One fingerprint

- The window is the unrolled initializer: `MOV #64,R6` (`E640`), then
  `MOV.W @(disp,PC),R4` (`94xx`); the `MOV.L` at +4 loads the default
  handler into R0 from +0x56 [record: the early-SDK study, 3.2].
- The SHA-256 of its first 0x54 bytes, no holes:
  `d542acea9a115f59859f51b9aba4eb050531f4282b9c7798e841816dd8e5c101`.
  It matches 11 windows in 11 programs: the ten and Dream Passport. No
  program has two [count: `sci107.txt`].
- Why 0x54: the 0x5A shape hashed whole gives two hashes, because +0x54
  is a pad halfword before the literal. Leaving out the pad and the
  literal leaves one fingerprint [count].
- In all ten the window is at 2 mod 4. The literal at +0x56 is the
  default handler, as `literal_at(p+at,load+at,4,0,0x56)` requires. The
  event, common and default checks pass. The selected handler is the
  plain common one [count: `sci107.json`].
- No instruction reads the pad [count: the readers of +0x4C to +0x56].

### 2.2 No ambiguity over the 426

- 170 programs have the early INTEVT stub that `early_family()` starts
  from. With the unrolled shape counted beside the reviewed and the loop
  shapes, every one of the 170 has exactly one initializer [count]. The
  ten have 0 reviewed, 0 loop, 1 unrolled.
- Dream Passport has no early stub, so `early_family()` never reaches its
  table [code: `native_sdk_sci_family.inc:198`].
- So the rule adds one initializer to each of the ten and changes no
  other program's result [count].

### 2.3 PenPen 870's EXPEVT word

- `early_family()` also fingerprints the EXPEVT stub (the 0x34 bytes
  before the INTEVT stub), with three holes [code:
  `native_sdk_sci_family.inc:199-208`].
- In 870 it differs at +0x12: `EFFF` (`MOV #-1,R15`) where the reviewed
  stub has `E1FF` (`MOV #-1,R1`). Its SHA-256 with the three holes zeroed
  is `75ad6a3a353ecc9fe5d20acf4c0a13ef5252b1ca2a159fd76be061a22fc7ec26`
  [program, count]. It is the only program of the 426 with it.
- 870 is the one syInt 1.02 program (8 October 1998); the other nine are
  1.03 (30 October) [record]. 1.03 fixed the word [inference].
- The stub is copied to VBR+0x100 and +0x400: the CPU's general
  exception and TLB paths [code: `native_sdk_sci_family.inc:101`]. On
  that path 1.02 overwrites the stack pointer. That is the game's own
  behaviour, with or without K-UI.
- The reader does not use that path. The stage's table route compares
  the INTEVT stub, the handlers and the card entries, not the EXPEVT stub
  [record: round 1's delivery, "CART's stop"]. The reader's fault capture
  is elided under `KUI_NATIVE_SPLIT_CONTROLLER_GENERAL` [code:
  `vmu_native_fault_capture.c:7-16`].
- **Verdict:** a second exact EXPEVT fingerprint, beside the reviewed one,
  admits 870 and nothing else [count, design]. Without it, 870 stays
  refused and the other two PenPen discs still open.

### 2.4 The rule [design]

In `early_family()`, under a new switch (working name
`KUI_NATIVE_SCI_EARLY_UNROLLED`), set for the CD music reader's stage
only, as round 1's loop rule:
- a window at an even offset starting `E640 94xx`, whose 0x54 bytes match
  the fingerprint by `normalized()` with no holes, and
  `literal_at(p+at,load+at,4u,0u,0x56u)`; the original default handler is
  `u32(p+at+0x56)`; it counts in the same `initializers`;
- the EXPEVT stub: today's fingerprint or the 1.02 one.

K-UI's own finder stays without it, as in round 1 [record: round 1's
spec 3.1]: K-UI does not check the table on the CD music route.

## 3. Question 2: the driver

### 3.1 The window

- pd 1.07's submit window: `63E2 9050 023E 12D6 E500 63E2` at S, S at
  2 mod 4, in exactly the ten [count].
- In order: R3 = @R14 (the manager); R0 = `10EC` (a `MOV.W` literal at
  S+0xA6); R2 = @(R0,R3) (the register base); `MOV.L R13,@(24,R2)`, the
  one MDST store; R5 = 0; R3 = @R14 again [program].
- S+12 is `9050` again: R0 = `0FD0` (literal at S+0xB0). S+14 is `0356`:
  `MOV.L R5,@(R0,R3)` [count].
- pd 1.09's window is `904E 63E2 023E 12D6 904F E500`, literals `10EC` at
  S+0xA0 and `0FD0` at S+0xAA [code: `vmu_native_passive_stage.inc:596-599`].
- Family 4's replay tail sets R0 = `10EC`, R3 = @R14, R2 = @(R0,R3),
  stores R13, R0 = `0FD0`, R5 = 0, and resumes at S+12 [code:
  `vmu_native_passive_hooks.S:210-232`].
- At S+12 pd 1.07's own code has R0 = `10EC`; the tail leaves `0FD0`.
  S+12's first instruction loads R0 = `0FD0` before anything reads it.
  R2, R3, R5 and the store are the same. **So family 4's tail replays pd
  1.07's window** [code, program, inference].
- Nothing branches into S+2..S+11, except one image word in Tetris 4D at
  `8C02C790` that names an address inside it [count]. K-UI's literal
  island proof holds it as data (5).

### 3.2 The parts, the same in all ten

Found from S alone, offsets read in PenPen 868, then compared in all ten
[count: `drv107.txt`]. Each part's SHA-256 with its literal words zeroed
is one value in all ten:

| Part | Where | Bytes |
|---|---|---|
| DMA start routine to the consumer's head (block) | S−0x8E to S+0x12E | 0x1BC |
| Driver entry and its pool | S−0x3D2 | 0x138 |
| Constructor (the entry's call at +0x70) | its literal | 0x124 |
| Wrapper (calls the entry, capacity 0xC000) | 0x80 before its load | 0xF4 |
| API (calls the wrapper) | 0x88 before its load | 0xDC |
| Server (`CMP/PZ R12; BF/S; MOV #0,R13; MOV.L; JSR @R2; NOP`) | entry 0x38 before the JSR | 0x40 |
| TMU1 and TMU2 dispatchers, and their registrations | as today's `timers()` finds them | 0x24, 0x10 |

- The wrapper comes in two versions [count]. Version B (Seventh Cross,
  Tetris 4D, Monaco, Puyo Puyo 4 ×2) adds a write
  `A05F6920 |= 0x3000` after its call, so its pool sits 0xC later.
  Version A: Godzilla, Incoming and the three PenPens.
- PenPen 868 against pd 1.09's reviewed tables: 174 of 222 block
  instructions in common (displacements masked), longest common run 24;
  the server differs in 15 halfwords; the entry head differs [count]. So
  pd 1.09's tables cannot be reused: pd 1.07 needs its own.

### 3.3 The manager's fields, one by one

Read by hand in PenPen 868's routine, entry and constructor [program].
The parts are the same code in all ten (3.2). Offsets are from the
manager. "Today" is pd 1.46/1.50 as K-UI's checks use them [code:
`vmu_native_runtime.c:101-134`, `vmu_native_live.c:92-104`]:

| What K-UI checks | Today | pd 1.09 (family 4) | pd 1.07: what the code does there |
|---|---|---|---|
| Cell − static manager | 0x10FC | 0x10F4 | 0x10F4: the routine's R14 literal less the entry's static manager, all ten [count] |
| Raw TX buffer | 0xFC4 | 0xFBC | 0xFBC: the entry stores the TX buffer |
| Raw RX buffer | 0xFC8 | 0xFC0 | 0xFC0: the entry stores the RX buffer |
| Phase flag | 0xFC0 | 0xFB8 | 0xFB8: the routine sets it |
| RX slots | 0xFE8+4i | 0xFE0+4i | 0xFE0+4k: the constructor writes them |
| TX bank 0 and 1 | 0x10A8, 0x10AC | 0x10A0, 0x10A4 | 0x10A0, 0x10A4: the constructor writes them |
| DMA source, P2 | 0x10B0 | 0x10A8 | 0x10A8: the routine's source |
| bank ^ phase, twice | 0x10B4, 0x10B8 | 0x10AC, 0x10B0 | 0x10AC and 0x10B0: the routine toggles them together |
| A zero word | 0x10C4 | 0x10BC | 0x10BC: a mode flag the code only ever sets to 0 |
| Register base `A05F6C00` | 0x10F4 | 0x10EC | 0x10EC: the window's literal |
| Pending, cleared after the start | (0xFD8) | 0xFD0 | 0xFD0: S+14's store |

Other fields the code uses, which K-UI does not check: ports at 0xF90,
a copy from 0xFAC to 0xFB0, the next bank at 0xFC4, 0xFCC and 0xFD4
[program].

Every checked field is today's offset less 8, as in pd 1.09. This was
read field by field, not assumed from a shift. Three of these are the
fields round 1 could not confirm in pd 1.09's code (0x10AC as bank ^
phase, 0x10BC zero, 0xFB8 the phase) [record]. In pd 1.07's code they
read as family 4 expects [program].

### 3.4 Differences from pd 1.09 and from pd 1.46/1.50

| Item | pd 1.46 / 1.50 (families 2, 1) | pd 1.09 (family 4) | pd 1.07 |
|---|---|---|---|
| Window | `9028 63E2 023E 12C6 9029 63E2` | `904E 63E2 023E 12D6 904F E500` | `63E2 9050 023E 12D6 E500 63E2` |
| Alignment of S | 0 mod 4 | 2 mod 4 | 2 mod 4 |
| Literals `10EC`, `0FD0` | | S+0xA0, S+0xAA | S+0xA6, S+0xB0 (the second loaded at S+12) |
| Start value | R12 | R13 | R13 |
| Manager fields | today's | less 8 | less 8 (3.3) |
| Lock cell | | holds lock + 4 | holds lock + 4; 11 words, 56 loads, 0 stores through them |
| Light gun | yes | none | none |
| Server span | 0x4A / 0x3A | 0x38 | 0x38, one server |
| Routine, gate, ready, consumer | | S−0x8A, S+0x8A, S+0xF4, S+0x10A | S−0x8E, S+0x90, S+0xF8, S+0x10E |
| Driver entry | | S−0x3D2 | S−0x3D2 |
| TMU dispatchers | today's | today's | today's |
| TMU registrations | today's | today's | TMU1 in another order; TMU2's first words today's |
| Root of the game's call | today's forms | today's first form | today's first form in 9; Monaco by layout rule D2 |
| Layout witnesses | today's | pd 1.09's (round 1) | new: entry, constructor, wrapper (A and B), API |

[count: `drv107.json`, `layout107.json`; code: round 1's spec 3.2-3.3]

### 3.5 The timers and the roots

- Today's `timers()` refuses all ten [count: `layout107.json`]. The
  dispatchers match today's witness in all ten. What differs is TMU1's
  16-byte registration: another instruction order, the same in all ten
  (SHA-256 `2c561667…`). TMU2's registration starts with today's words
  [count].
- The early-SDK study said the dispatchers match in none of the ten. That
  was the registration check, not the dispatchers (section 9).
- The game's call to the API: today's first root form finds exactly one
  call in 9; Monaco's is found only by layout rule D2 (a JSR whose delay
  slot stores a register). TX − RX is 0xC020 in all ten [count].

### 3.6 Verdict [design]

A hook of today's kind: one 12-byte window at 2 mod 4 with one MDST
store, the consumer through one literal slot, gate and ready at fixed
places, the lock as family 4 has it. The stop rule's first case does not
apply.

The record: a new driver family (working name **family 5, pd 1.07**) that
shares every family-4 helper (shift 8, R13, cached lock, no gun, span
0x38) and family 4's replay tail. It differs in the window the stage
compares and in K-UI's discovery tables. A new family number keeps an
older reader from replaying it. Folding pd 1.07 into family 4 would make
every family-4 check accept two windows; the study does not choose that.

## 4. Question 3: the allocator

### 4.1 syMalloc 1.01

- Its initializer: 28 halfwords (23 exact, five `MOV.L` loads with their
  registers fixed) at a 4-aligned address. In exactly 11 programs, the
  ten and Dream Passport. Its first four words alone match nowhere else
  [count: `heap101.txt`].
- The module, +0x000 to +0x268 with its two literal pools as holes, has
  one SHA-256 in all 11: `f8965e5dba444db4…` [count].
- One slot each: the one image word holding the initializer's address
  [count].
- Its cells sit where the reviewed cells sit: cursor, begin, bytes and
  begin copy at sentinel+0x20, +0x24, +0x28, +0x2C [count].
- Its identity literals: begin at +0x148, copy +0x14C, bytes +0x150,
  sentinel +0x154, cursor +0x158. Today's direct form has begin, copy and
  bytes at +0x14C, +0x150, +0x154 [count, code].
- Its entries: stub +0x34 (`RTS; NOP`), allocate's thunk +0xA6 and body
  +0xAA, release's thunk +0x162 and head +0x166, realloc +0x21E, extent
  0x268 [count].
- Its shape in `metadata()`'s terms: {0x268, 0xAA, 0x166, mask 3}.
  Today's three: {0x1D0, 0xE2, 0x1B0, 1}, {0x268, 0xAE, 0x160, 3},
  {0x270, 0xE4, 0x1B0, 3} [code: `vmu_native_heap.c:72-79`].

### 4.2 What the initializer does

Read in PenPen 868 [program]:
- begin = (R4 + 32) & ~31. The bytes cell gets R5 as it is. The begin
  block's size word gets R5 >> 5 (32-byte units).
- The sentinel, the cursor and the begin block are linked as one free
  block. Then it branches (`BRA`, +0x30) into release's head with R4 =
  begin + 32.
- So 1.01's pool is [R4+32, R4+32+R5) for a 32-aligned R4 [inference].
  After the call the state is the one `fresh()` expects with heap bytes
  R5 [inference].
- Allocate carves from the top, as today's families do, so the stage's
  bottom transaction works the same way [program, inference].
- The initializer enters release's head itself. Whether the reader's
  release hook is armed by then is a question for the build (section 10).

### 4.3 Release's head at 2 mod 4

- Its ten words are syMalloc 2.01's form, with the save word `6503`:
  `0002 93xx 4009 4009 C90F 6503 0002 2039 CBF0 400E`; the mask literal
  is `FF0F`; the word after the head is `2448` [count].
- It is at initializer + 0x166, so at 2 mod 4 in all 11 [count].
- Today three places and the worker refuse a release not at 0 mod 4
  [code: `vmu_native_resolution_cache.c:361`,
  `vmu_native_passive_stage.inc:238`, `:335`; `vmu_native_passive.c:1103-1108`].
- The patch encoder builds the 20-byte joint at either alignment [code:
  `vmu_native_patch.h:29-42`]. After the head, release reads only R4 and
  R5, so the V201 replay (which writes R5) fits [program, code:
  `vmu_native_passive_hooks.S:405-414`].

### 4.4 The start-up call

The production proof (`kui_vmu_native_heap_call_discover`), run on a
copy of `vmu_native_heap.c` with the design's three edits
(`heap_design.diff`): the 1.01 shape, 1.01 read as the direct layout, and
`NEG Rm,Rn` admitted for this family only [count: `landing107.json`]:

| Program | Call | R4 | R5 | R4+R5 | 1.01's pool |
|---|---|---|---|---|---|
| Seventh Cross | proved | `8C7C77C0` | `00838840` | `8D000000` | to `8D000020` |
| Tetris 4D | proved | `8C1E2DC0` | `00E1D240` | `8D000000` | to `8D000020` |
| Incoming | proved | `8CAF7D40` | `005082C0` | `8D000000` | to `8D000020` |
| PenPen 868 | proved, with `NEG` | `8C1FC8C0` | `00C43740` | `8CE40000` | `8C1FC8E0` to `8CE40020` |
| PenPen 869 | proved, with `NEG` | `8C1FBA20` | `00C445E0` | `8CE40000` | `8C1FBA40` to `8CE40020` |
| PenPen 870 | proved, with `NEG` | `8C1F0D20` | `00C3F2E0` | `8CE30000` | `8C1F0D40` to `8CE30020` |
| Puyo Puyo 4 (940) | proved | `8C3041A0` | `00CFBE60` | `8D000000` | to `8D000020` |
| Puyo Puyo 4 (941) | proved | `8C397EC0` | `00C68140` | `8D000000` | to `8D000020` |
| Godzilla Generations | not proved | | | `8D000000` by reading | |
| Monaco GP RS2 | not proved | | | `8D000000` by reading | |

- Only the PenPens need `NEG` (`655B`, R5 = −R5) [count]. The F-1 table
  holds PenPen (PAL) and PenPen TriIcelon (US) as rows for the same word
  [record: `cdda-f1-pool-table.md`]. Here the proof admits it for family
  7 only, so no other program's proof changes [design].
- **Godzilla Generations** [program, read by hand]. The start-up computes
  R4 = X+32 and R5 = `8CFFFFE0` − X, as PenPen does, and calls a game
  routine at `8C0355A0` through a literal `JSR` at `8C01021E`. That
  routine stores R4 and R5 in globals, clears a table of 0x1000
  eight-byte entries, and jumps to the initializer through the slot:
  `MOV.L` at `8C0355D0`, `JMP @R3`, delay `MOV.L @R15+,R14`. R4 and R5
  reach the initializer unchanged; PR is the start-up's return
  (`8C010222`). Today's proof needs a `JSR` within 16 bytes of the slot
  load and finds a `JMP` [code]. The reviewed tail form that exists
  (`tail_initializer`, `vmu_native_heap.c:412-440`) is another
  compiler's wrapper reached by a `BSR`; it does not match.
- **Monaco GP RS2** [program, read by hand]. R13 (the cell's address)
  and R14 (−32) are set in the prologue, before the window. R4 = X+32 and
  R5 = ((cell & `E0000000`) | `0D000000`) − X − 32, so R4+R5 =
  `8D000000`. The whole set-up runs only if a flag word (`8C159358`) is
  not zero (`TST`, `BT` past the call). The proof stops on the registers
  from before the window: the class F-1 gave Monaco Grand Prix (US) and
  Racing Simulation 2 (PAL) rows for [record].
- These are the "Monaco call" and "timers" the early-SDK study left open:
  the call is above; the timers are in 3.5.

### 4.5 The pool past the end of RAM

- In 7 of the ten, the start-up passes R4+R5 = `8D000000`, the end of
  main RAM [count, program]. 1.01 adds 32 to the start and keeps R5, so
  its pool's last 32 bytes lie past RAM. On the Dreamcast main RAM
  repeats from `0D000000`, so they fall on its first 32 bytes
  [inference].
- That is the game's own arithmetic, with or without K-UI. Whether the
  game writes those bytes is not established.
- Today K-UI and the stage refuse such a pool at the RAM span: the
  identity's `span(begin,heap_bytes)` and the placement's span [code:
  `vmu_native_stage_placement.c:15-18`, `:74`]. landing107 shows it:
  `in_ram` and `placed` false [count].
- The reader's own accesses: the sentinel and cursor (static cells), the
  begin block's header, and the placeholder's header at begin + lease +
  32. All are inside RAM [inference: `fresh()`, `bottom_placeholder()`].
- The PenPen pools end at `8CE40020` (`8CE30020` for 870), inside RAM.
- **The tolerance [design].** For family 7 only, where begin + bytes is
  exactly the end of RAM + 32 in the same area: K-UI and the stage check
  the span to the end of RAM (bytes − 32); the bottom transaction keeps
  the allocator's own bytes (R5). Nothing else changes. With it, the five
  pools pass every pool rule and the placement [count:
  `as_heap_to_ram_end`]. It admits a pool the game itself sizes past
  RAM: a safety decision for the owner, and a behaviour change of its
  own.

### 4.6 The allocator rule [design]

E1's pattern [record: `cdda-e1-allocator-spec.md` 3]:
- family 7, layout 4 (`metadata()` needs family + 1 = 2 × layout);
- the whole module against one reviewed code table, pools as holes;
- the cells from the initializer's own five literals, checked against
  the identity literals at +0x148, +0x14C, +0x150;
- begin = R4+32 wherever K-UI, the stage probe and the budget take the
  pool from the call (today they take R4 as the pool's start);
- release at initializer + 0x166 (2 mod 4) accepted for family 7 in the
  three places and the worker; the replay with `6503` as for 2.01;
- `NEG` in the start-up proof for family 7 only;
- the placement line as the direct family's: no dispatch cell, no table.

This is a reviewed rule (an exact module, an exact call proof). The stop
rule's second case does not apply.

## 5. The exits

- All ten carry one pair of syBt 1.01 exits, in no other program
  [count: `exit107.txt`]:
  - first, 18 bytes at 0 mod 4: `STS.L PR,@-R15; MOV.L vector,R2;
    MOV.L @R2,R3; MOV #1,R4; JSR @R3; NOP; LDS.L @R15+,PR; RTS; NOP`;
  - second, 24 bytes, 18 later at 2 mod 4: `STS.L PR; MOV.L cleanup,R3;
    JSR @R3; NOP; MOV.L vector,R3; MOV.L @R3,R0; MOV #2,R4; JSR @R0;
    NOP; LDS.L; RTS; NOP`;
  - one shared vector literal, `8C0000E0`, at +0x30.
- The pair's SHA-256 with its three displacements as holes is one value
  in all ten (`7f02c156…`). The vector is loaded only by the pair's two
  loads; nothing loads the boot entry `8C008300` [count].
- Today's check knows the ordinary pair, the PVR pair and pd 1.46's early
  pair, which jumps [code: `vmu_native_exit.c:97-107`, `:585-603`]. It
  refuses all ten in every pass: first, rules 12 to 20, data-word proof
  [count].
- The five windows the reader would patch (the two exits, 12 bytes each;
  the submit window; the initializer; release's 20 bytes) in one
  production scan [count]:
  - 8 pass the plain scan;
  - Seventh Cross: a literal-pool word at `8C10CC84` decodes as a `BSR`
    into the first exit's window;
  - Tetris 4D: words reach the submit window (`8C02C790`) and release's
    window;
  - K-UI's island proof holds all five in both.
- **Design:** exit family 21, a K-UI rule with bit 9 in `KUIXRL01`, as
  group B's rules [record: `cdda-group-b-exit-study.md`]. The reader gets
  the record row (count 2, the second entry 18 after the first, 12 bytes
  each) and the bit, no rule code.

## 6. Question 4: landing

Production gates in landing107.c, with each design as stated above; the
table, driver and exit parts as the scripts check them [count:
`tally107.txt`]. Groups as `groups.py`: F the table, E the allocator, D
the driver or layout, C a pool rule or the placement, B the exits, A every
gate passes.

| Disc | Tracks | Today | Round 2 (table, driver, allocator, exits) | Round 3 (+ RAM-end tolerance) |
|---|---|---|---|---|
| Seventh Cross | 13 | F | C: pool ends 32 bytes past RAM | **A** (exits by the island proof) |
| Tetris 4D | 2 | F | C: the same | **A** (island proof) |
| Godzilla Generations | 20 | F | E: call through a wrapper's tail jump | E |
| Incoming | 10 | F | C: the same | **A** |
| Monaco GP RS2 | 18 | F | E: registers set before the window | E |
| PenPen TriIcelon (868) | 44 | F | **A** | **A** |
| PenPen trial (869) | 44 | F | **A** | **A** |
| PenPen TriIcelon (870) | 44 | F | **A** (its EXPEVT print) | **A** |
| Puyo Puyo 4 (940) | 4 | F | C: the same | **A** |
| Puyo Puyo 4 (941) | 23 | F | C: the same | **A** |
| **Reaching A** | | **0** | **3** (3 soundtrack discs) | **8** (7 soundtrack discs) |

- Each of the four parts is needed by every one of the ten: without any
  one, none reaches A [count].
- Godzilla needs a reviewed wrapper form (or an F-1-style row) and the
  tolerance. Monaco needs an F-1 row, the tolerance, and layout rule D2
  for family 5 [count, design]. Both are a later round.
- "A" here means K-UI would build a record. It does not mean the game
  plays: see 7 and 10.

## 7. Start order and the live image

- Static read [count: `heap101.json`]: in all ten, the table initializer
  is in a routine one call down from the call the start-up routine makes
  just before the heap call. So the table is set up before the heap call
  [inference]. Godzilla: the same, before its wrapper call.
- The F-1 start-order model reached none of the ten [record:
  `cdda-f1-study-2026-12-11/start-order.jsonl`]. So whether the image in
  memory still equals the file at the heap call is not known.
- That is round 1's lead for CART's stop: at the heap call CART's image
  no longer equals its file, and the stage's table route refused (phase
  0A, detail 07) [record]. The ten pass through the same route.
- The stage reads the interrupt templates from memory. It takes the
  plain common handler, or the nesting one only with the reviewed install
  routine [code: `native_sdk_sci_family.inc:235-238`]. In the files all
  ten name the plain handler [count]. Whether any of them switches to the
  nesting handler before its heap call was not read here; checked
  afterwards: 9 of 10 do, all three PenPen discs among them (spec,
  section 1, "Condition 1, checked 12 December").
- The PenPen pools end at `8CE40020`. The stage window runs to
  `8CED59E8`. What PenPen keeps above its pool, and whether it writes
  there before its heap call, is not known.

## 8. Question 5: the design

The spec: [cdda-early-sdk-pd107-spec.md](cdda-early-sdk-pd107-spec.md).

- **Round 2** (the spec): the table rule and 870's print; family 5; the
  allocator family 7; exit family 21. Opens the three PenPen discs. It is
  the smallest round that opens any of the ten (6).
- **Round 3**: the RAM-end tolerance. +5 (Seventh Cross, Incoming, Puyo
  Puyo 4 ×2, Tetris 4D). A separate behaviour change: it admits a pool
  past RAM. The owner may fold it into round 2 (8 at once); the PenPen
  discs would then show which part a stop belongs to. AGENTS.md asks for
  one behaviour change with its console comparison first, so the spec
  keeps it out.
- **Round 4**: Godzilla's wrapper form and Monaco's row, with D2 for
  family 5. +2. Needs a small study first: the F-1 model reached neither.
- Each round waits for the one before on the console.
- **It rests on round 1.** Family 4 held in play (Wetrix+ (U)). If later
  evidence says it does not, round 2 waits: family 5 shares every family-4
  helper and takes the same fix. The table, allocator and exit parts do
  not depend on it. CART's stop is in the table route the ten also use;
  its cause must be named before round 2 is built.

**Fable.** Not needed for this design: the hook is of today's kind and a
reviewed rule finds the allocator. Diagnosing a stop after round 2's
console run may need the strongest model at max effort. That would use
the owner's Fable usage; ask first.

## 9. Corrections to the early-SDK study

- **The pad.** It said Monaco's unrolled table has `FFFF` before the
  literal and the others `0000`. It is the other way round: the nine
  with `58a8629b…` have `FFFF`; Monaco and Dream Passport, with
  `d55fa601…`, have `0000` [count: `sci107.json`].
- **The timers.** It said the TMU dispatchers match none of the ten. They
  match in all ten; TMU1's registration order is what today's `timers()`
  refuses [count].
- **Monaco's root.** It found no root form for Monaco among today's
  first-pass forms. Layout rule D2 finds it [count: `layout107.json`]; D2
  is not allowed for family 4 in round 1 [record: round 1's spec 3.3].

## 10. Not established

- Nothing here ran on a console. Every count is a host count.
- The live image at the heap call, for all ten (7). CART's stop shows it
  matters. In particular, whether any of the ten selects syInt's nesting
  handler before its heap call.
  Checked afterwards: 9 of 10 do, on a third install routine, which the spec's 3.1 now takes (spec, section 1 and 12).
- Whether CART's cause is CART's own or the table route's in general.
- Whether the release hook is armed when 1.01's initializer enters
  release's head (4.2).
- What PenPen keeps above its pool, inside the stage window (7).
- Whether the seven games write the 32 bytes past RAM, and what lies
  where they land.
- Monaco's flag word at run time; Godzilla's and Monaco's pools beyond
  the hand reading.
- Which word reaches release's window in Tetris 4D (the scripts name the
  window only).
- Whether the CD music reader plays these games' sound drivers. Not
  read.
- The field reading in 3.3 is by hand in one program; the scripts show
  only that the code is the same in all ten.
- The designs are not code: landing107 runs the allocator design as a
  copy of one file, and assumes the table, driver and exit parts as
  stated.

## 11. Evidence

All in [`evidence/cdda-early-sdk-pd107-2026-12-12/`](evidence/cdda-early-sdk-pd107-2026-12-12/README.md):
`sh rerun.sh BUNDLE OUT` rebuilds the two host harnesses and reruns every
count in about 31 seconds. A second full run reproduced every output byte
for byte. Programs are read in place with `python3 -I`; no program bytes
are stored.
