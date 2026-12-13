<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: the early SDK, round 2: pd 1.07 (the PenPen discs)

Written 13 December 2026 (CST), from
[the pd 1.07 study](cdda-early-sdk-pd107-study.md). **Not built. Not run
on a console.** For a build on Opus at high effort, once section 1's
conditions hold. The evidence is in
[`evidence/cdda-early-sdk-pd107-2026-12-12/`](evidence/cdda-early-sdk-pd107-2026-12-12/README.md).
It follows the form of round 1's spec ([cdda-early-sdk-spec.md](cdda-early-sdk-spec.md)).

**Updated 13 December 2026 (CST)**, docs only: round 2 now builds on the
CART fix ([cdda-early-sdk-cart-spec.md](cdda-early-sdk-cart-spec.md),
commit `8f3c7cac`, reader `8f3c7caca525`), and 3.1 adds syInt
1.02/1.03's install routine, from
[the nesting check](evidence/cdda-early-sdk-pd107-nesting-2026-12-12/README.md).
The parts changed: the in-short list, section 1, 3.1, 3.9, 3.11, the
checks, 6, 7, 9, 10, 11 and "Corrections, 12 December" (12). Every other
part is as written.

Tags: [program] read in the owner's programs; [code] this repository's
source at `c15eff6668b8`, or at `8f3c7cac` where it names the CART fix;
[record]; [count] a host count; [estimate]; [inference]; [design] a
choice made here.

## In short

- **What it opens.** The ten pd 1.07 programs need four parts each: the
  unrolled table, the pd 1.07 driver, syMalloc 1.01 and syBt 1.01's exit
  pair. With all four, **3 of the 10** reach the CD music reader: PenPen
  TriIcelon (J), both pressings, and its trial. All three are soundtrack
  discs (44 tracks) [count]. The other seven stay refused before launch,
  with today's texts: five at the pool's RAM span, Godzilla Generations
  and Monaco at their start-up calls [count].
- **One behaviour change, four parts.** None of the parts alone opens
  any program [count].
- **It rests on round 1.** Family 4 held in play on Wetrix+ (U)
  [record]. The pd 1.07 driver uses family 4's whole runtime contract
  and its replay tail. CART stopped at the stage's table route, which the
  ten also pass through. Section 1 says what must be known first and what
  changes if round 1 turns out to fail.
- **It builds on the CART fix.** The base is the CART fix's code and
  reader `8f3c7caca525`, once the CART round accepts it. If CART fails on
  the console, round 2 waits [design].
- **A third install routine.** 9 of the 10 select syInt's nesting mode
  before their heap call, the three PenPen discs among them; only
  Incoming stays plain. Their install routine (syInt 1.02/1.03) is
  neither the reviewed one nor 1.05's [count]. So 3.1 also takes it,
  with the unrolled initializer only, in the CART fix's style. Without
  it the PenPen discs would stop at page 10, detail 7, as CART did
  [code, inference].
- **Switches.** Every other reader keeps its bytes. K-UI builds the new
  records only for a reader that publishes a new bit (bit 28), only with
  Virtual VMU Off, and only where today's checks fail. K-UI can withdraw
  it with no new reader.
- **Delivery.** A new K-UI and a new CD music reader, together, in one
  manual-copy ZIP.
- **Room.** Worker about +0.1 to 0.4 KB of its 3,940 free bytes; stage
  about +1.1 to 3.3 KB of 173,336 below `8CF00000` (the CART fix's
  stage end `8CED5AE8`) [estimate].
- **The biggest risks.** The live image at the heap call beyond the mode
  words, which the host cannot see for these programs; the reader's
  callback on each game's nesting stack; and the release hook meeting
  1.01's initializer, which enters release's head itself.
- **Estimate.** One build and one console round, then 0 or 1 fix round.
  No part needs the strongest model to build.

## 1. Baseline and scope

- **Round 1's result is the base** [record:
  `cdda-early-sdk-round-1-delivery.md`, "Console result"]:
  - Wetrix+ (U) plays with music: family 4's hook, R13, the manager 8
    bytes lower, no light gun and the 2 mod 4 patch hold in play.
  - CART Flag to Flag (U) stops before the game at the stage's table
    route (phase 0A, detail 07). The lead is that CART's image in memory
    no longer equals its file at the heap call.
  - The controls play: KOF Dream Match 1999 (US), POD SpeedZone (US)
    and Toy Commander (PAL), recorded at `894745d0`, after this spec's
    source baseline (records only; no source changed) [record].
- **The CART fix is built on it** [record:
  `evidence/cdda-early-sdk-cart-round/README.md`]. Commit `8f3c7cac`,
  reader `8f3c7caca525`. Under `KUI_NATIVE_SCI_EARLY_LOOP`,
  `early_family()` notes a loop initializer, and `early_nesting_common()`
  then requires syInt 1.05's install routine: 0x15A before the
  initializer, 0x84 bytes, SHA-256 `98e0abcc…`, nine role loads. The
  reviewed initializer keeps the reviewed routine. Host and linked
  checks pass; not yet run on a console.
- **Conditions before commit 1:**
  1. CART's stop is diagnosed far enough to say whether the cause is
     CART's own image or the table route in general. If it is the route,
     its fix comes first and becomes this round's base. Then one static
     read for the ten, before commit 1: whether any of them selects
     syInt's nesting handler before its heap call (the stage takes the
     nesting handler only with the reviewed install routine,
     `native_sdk_sci_family.inc:235-238`). In the files all ten name the
     plain handler [count]. If any switches, that program waits for the
     matching install-routine rule.
     Met: CART's cause is the route in general for a program that
     selects the nesting mode (CART spec 2); its fix is built
     (`8f3c7cac`); the static read is done (below) and found that the
     ten need a routine rule of their own, which 3.1 now holds.
  2. Met: round 1's controls (C1 to C3 below) play on round 1's reader
     [record: `894745d0`].
  3. **New: the CART fix is accepted on the console** (CART spec 5.2:
     CART starts with no page, the pad works, music in a race; the
     controls as before). If CART fails, round 2 waits. A failure that
     names the nesting handler or its stack also bears on the nine pd
     1.07 programs that select it [inference].
- **Condition 1, checked 12 December** (static read, host only;
  [evidence](evidence/cdda-early-sdk-pd107-nesting-2026-12-12/README.md)).
  **9 of the 10 select the nesting mode before their heap call**, all
  three PenPen discs among them; only Incoming keeps the plain mode
  [count, program]. Each calls CART's mode routine (`0x80000000` into the
  install's mode cell) before the routine that makes the heap call (868:
  `8C096700` at `8C0174FC`, then the start routine at `8C017522`, heap
  call `8C01021E`); Monaco GP RS2 only on its flagged pass, which is also
  the only pass that makes the heap call. syInt 1.02/1.03's install
  routine is one shape in all ten and a third permutation: 0x182 before
  the unrolled initializer (not 0x15A), its first 0x84 bytes SHA-256
  `8cfeaac60a0036998636d905bfb0abd98c71dd1050de493bdc1cb2b746af4b61`
  (no address), roles at +0x20 R7 INTEVT, +0x2E R4 nesting, +0x30 R0
  EXPEVT, +0x36 R2 event+4, +0x38 R3 event−4, +0x40 R4 plain. Its arms
  store what the reviewed ones store, and the nesting handler passes the
  reviewed fingerprint [count]. **So round 2 as written would stop all
  three PenPen discs at page 10, detail 7, as CART** [code, inference]:
  it needs the CART fix's routine rule extended to the unrolled
  initializer (that distance, fingerprint and role table) before
  commit 1. Not established: stores through computed addresses; the
  live image beyond the mode words; anything on a console.
  **Done in 3.1** (13 December): the routine rule for the unrolled
  initializer, with the full role table (ten loads).
- **What changes if round 1 fails.** If later evidence shows family 4
  does not hold (a control or Super Speed Racing fails in play in a way
  that names family 4), this round waits. Family 5 shares every family-4
  helper and the same tail, so it takes the same fix. The table, the
  allocator and the exit parts do not depend on family 4 and stay as
  written. The host counts do not change.
- **The reader:** the CART fix's reader `8f3c7caca525` once the CART
  round accepts it (366,372 bytes, SHA-256
  `8af846530b7cb2496d674fa854b35dedf55eb8f1732a9c8fc14fb2a88620c49d`,
  payload CRC32 `50288D09`), recipe
  `evidence/cdda-early-sdk-cart-round/build.sh new` (round 1's recipe at
  `8f3c7cac`) [record]. The source is `8f3c7cac` or later. If CART
  fails on the console, round 2 waits; it does not fall back to round
  1's `2e92c839c1aa` (366,120 bytes, SHA-256
  `2fa4d805807f88316d35b7fa9492612622e71b3c95e0d31545d1eb309a702865`,
  payload CRC32 `0AFE03D3`). Say the base in the record.
- **K-UI:** `daa1ec0316e1`, installed [record: `gui-lines.json`], or the
  installed K-UI at the start; built by [docs/gui-lines.md](gui-lines.md).
- **Read first:** `docs/accepted-progress.md`, as AGENTS.md asks.
- **Before commit 1:** verify remote Main's head and merge it if it moved;
  run `python3 tools/check_gui_lines.py` from the clean checkout and merge
  any line it names; rebuild the base reader with its recipe and confirm
  its bytes.
- **In scope:** the Games loading path for the CD music route: the
  reader's stage and worker, the shared native core under the new
  switches, K-UI's discovery, record builder, gate, admission and key,
  their tests.
- **Not in scope:** the RAM-end tolerance (round 3); Godzilla's wrapper
  and Monaco's row (round 4); layout rule D2 for family 5; Dream Passport;
  menus, start-up, branding, the updater; every other reader and route.
- **By the owner's standing request of 5 December:** the checks in
  section 5 and no more. No mutation testing. One independent read.

## 2. The behaviour change

| Program | Disc | Audio tracks | Pool K-UI proves (R4, R5) | 1.01's pool | Exits |
|---|---|---|---|---|---|
| 868 | PenPen TriIcelon (J, T17001M) | 44 | `8C1FC8C0` + `C43740` | `8C1FC8E0` to `8CE40020` | family 21, plain scan |
| 869 | PenPen trial version (J, 6107102) | 44 | `8C1FBA20` + `C445E0` | `8C1FBA40` to `8CE40020` | family 21, plain scan |
| 870 | PenPen TriIcelon (J, T17001M), syInt 1.02 | 44 | `8C1F0D20` + `C3F2E0` | `8C1F0D40` to `8CE30020` | family 21, plain scan |

[count: `landing107.json`, `tally107.txt`]

The other seven stay refused before launch [count]:
- Seventh Cross, Incoming, Puyo Puyo 4 (940, 941) and Tetris 4D: the
  pool ends 32 bytes past RAM (round 3).
- Godzilla Generations: its call goes through a wrapper's tail jump.
- Monaco GP RS2: its call uses registers set before the window.

No other program of the 426 changes: no other program has the unrolled
fingerprint with an early stub, the pd 1.07 window, syMalloc 1.01 with a
pd 1.07 driver, or the pd 1.07 exit pair [count]. 3.1's install-routine
rule is reached only with the unrolled initializer, so it changes no
other program either [code, count].

## 3. The rules

| Switch | Default | Set for | What it does |
|---|---|---|---|
| `KUI_NATIVE_SCI_EARLY_UNROLLED` | 0 | the CD music reader's stage only | the unrolled table initializer, its install routine (syInt 1.02/1.03) and syInt 1.02's EXPEVT print (3.1) |
| `KUI_NATIVE_PD107` | 0 | every K-UI object; the CD music reader's stage, worker and entry | family 5 and heap family 7 are valid records; exit family 21's row; their live paths (3.2, 3.5 to 3.8) |
| `KUI_NATIVE_PD107_DISCOVERY` | 0 | K-UI only, never a reader's recipe | family 5's discovery and layout; family 7's discovery and call proof; exit rule 21 (3.3, 3.4) |
| `KUI_NATIVE_PD107_ALLOWED` | 0 | `games_retail.o` only | K-UI's withdraw value |

`KUI_NATIVE_PD107` requires `KUI_NATIVE_EARLY_SDK`,
`KUI_NATIVE_HEAP_V201` and `KUI_NATIVE_EXIT_RULE_FORMS`: a build without
them is an `#error`.

### 3.1 The table (the reader's stage only)

In `early_family()` (`src/core/native_sdk_sci_family.inc`), under
`KUI_NATIVE_SCI_EARLY_UNROLLED`, beside round 1's loop:
- a window at an even offset starting `E640` and `94xx`; its 0x54 bytes
  match a new fingerprint by `normalized()` with no holes: SHA-256
  `d542acea9a115f59859f51b9aba4eb050531f4282b9c7798e841816dd8e5c101`;
- `literal_at(p+at,load+(uint32_t)at,4u,0u,0x56u)`; the original default
  handler is `u32(p+at+0x56u)`;
- it counts in the same `initializers`: exactly one across all shapes.
- The EXPEVT stub: today's fingerprint, or a second one with the same
  three holes, SHA-256
  `75ad6a3a353ecc9fe5d20acf4c0a13ef5252b1ca2a159fd76be061a22fc7ec26`
  (syInt 1.02's `EFFF` at +0x12).

**The install routine for the unrolled initializer** (added 13
December) [design; count: the nesting check's `nest107.txt`]. On the
CART fix's code (`8f3c7cac`), in `early_family()` and
`early_nesting_common()`, under `KUI_NATIVE_SCI_EARLY_UNROLLED`, in the
CART fix's style:
1. `early_family()` notes which shape its one initializer is: reviewed,
   loop or unrolled. Under the unrolled switch this shape takes the place
   of the CART fix's `loop` flag.
2. Each shape has its own distance, fingerprint and role table:

   | Initializer | Install routine | Before the initializer | 0x84 bytes, SHA-256 | Role loads |
   |---|---|---|---|---|
   | reviewed | the reviewed one | 0x15A | `84c30a9f…` (`early_install`) | today's four |
   | loop | syInt 1.05's | 0x15A | `98e0abcc…` (`early_install_loop`) | the CART fix's nine |
   | unrolled (new) | syInt 1.02/1.03's | **0x182** | `8cfeaac60a0036998636d905bfb0abd98c71dd1050de493bdc1cb2b746af4b61` (new, `early_install_unrolled`) | ten, below |

   The new window has no hole: its bytes hold no address (one SHA-256
   in all ten, at different places) [count]. `normalized()` reads it,
   as the other two.
3. The ten role loads of syInt 1.02/1.03's routine, each a
   `MOV.L @(disp,PC),Rn` read by `install_literal()`, offsets from the
   routine's start; each value is computed as the CART fix computes its
   nine. All ten must hold, else 0 [count: the same in all ten]:

   | Offset | Register | Role |
   |---|---|---|
   | +0x20 | R7 | INTEVT template + 0x30 |
   | +0x26 | R3 | `0x80000000`, the mode it compares with R4 |
   | +0x2E | R4 | the nesting handler (common + 0x14C) |
   | +0x30, +0x42 | R0 | EXPEVT template + 0x30 |
   | +0x36, +0x44 | R2 | event + 4 |
   | +0x38, +0x4C | R3 | event − 4 (the saved-SP word) |
   | +0x40 | R4 | the plain handler (common) |

   The load at +0x1A (R3, `FF00001C`, CCR) is the cache write-back's,
   not a role. The fingerprint covers its instruction; the table leaves
   it out [design].
4. Neither initializer accepts another's routine. The unrolled
   initializer refuses the reviewed and the 1.05 routines; the reviewed
   and loop initializers refuse the 1.02/1.03 routine.
5. The distance, the shape parameter and argument, and the fingerprint
   and table choice are macros, as the CART fix's are. Without the
   unrolled switch the preprocessed source is `8f3c7cac`'s, with and
   without the loop switch. The recipe sets both switches; a build with
   the unrolled switch and without `KUI_NATIVE_SCI_EARLY_LOOP` is an
   `#error`, so the shape macros have one form [design].

Why it is safe, as the CART fix's 2.5: the routine's two arms store what
the reviewed arms store (nesting: both template words ← the nesting
handler, event + 4 ← 0, event − 4 ← R5; plain: both ← the plain handler,
event + 4 ← 0, event − 4 ← 0), and the nesting handler passes the
reviewed fingerprint with its event word in all ten [count]. The rule
proves the routine; it excuses no word [design].

Everything after it is the CART fix's: "the plain handler, or the
nesting one when its routine and handler are exactly the reviewed ones
for that initializer". K-UI's own finder stays without either rule, as
in round 1: K-UI does not check the table on the CD music route
[record].

### 3.2 Family 5: the record form (shared)

In `include/kui/vmu_native_discovery.h`, under `KUI_NATIVE_PD107`:
- `KUI_VMU_NATIVE_FAMILY_PD107_V1 5u`, valid in `family_valid()`.
- Every family-4 helper is true or the same for family 5:
  `kui_vmu_native_pd109(f)` is `f==4u || f==5u`. So shift 8, start value
  R13, cached lock, no gun, server span 0x38 [study 3.3, 3.4].
- A new `kui_vmu_native_pd107(f)` names only the window.

The record's fields for family 5 [count: `drv107.json`]:

| Field | Family 5 | Family 4 |
|---|---|---|
| `submit` | S, at 2 mod 4 | S, at 2 mod 4 |
| `resume` | S+12 | S+12 |
| `initializer` | S−0x3D2 | S−0x3D2 |
| `manager_cell` | the DMA start routine's R14 literal (routine at S−0x8E) | the same (routine at S−0x8A) |
| `manager_initial` | `manager_cell` − 0x10F4 | the same |
| `lock_cell` | the gate's literal: the cell, which holds lock cell + 4 | the same |
| `consumer`, `gate`, `ready` | S+0x10E, S+0x90, S+0xF8 | S+0x10A, S+0x8A, S+0xF4 |
| `gate_register` | 12 | 12 |

### 3.3 Family 5's discovery and layout (K-UI only)

A new file, `src/core/vmu_native_discovery_pd107.c`, under
`KUI_NATIVE_PD107_DISCOVERY`, as round 1's pd 1.09 file. Witness lists are
exact halfwords with PC-relative literals as holes, derived from the ten;
check 3 proves them on all 426:
1. **The window** at S, 2 mod 4: `63E2 9050 023E 12D6 E500 63E2`; S+12 is
   `9050` and S+14 is `0356`; the halfwords at S+0xA6 and S+0xB0 are
   `10EC` and `0FD0`.
2. **The DMA start routine** at S−0x8E: its R14 literal is the manager
   cell; its lock literal is the lock cell.
3. **The server**: one; `CMP/PZ R12; BF/S; MOV #0,R13;` the consumer's
   load; `JSR @R2; NOP`, 0x38 bytes after its entry.
4. **The gate, the consumer and the ready** at S+0x90, S+0x10E, S+0xF8,
   each with the consumer's slot loaded once and named by one word.
5. **The driver entry** at S−0x3D2: it loads the static manager (cell −
   0x10F4) and stores the two buffers at +0xFBC and +0xFC0.
6. **The lock cell** holds lock cell + 4, and no store goes through any
   load of it.
7. The record's header and image SHA-256 as `finish()` does.

**The layout**, as round 1's family-4 function, with pd 1.07's own lists:
- the driver entry and its constructor: manager offsets today's less 8;
- the wrapper, version A or B (B adds `A05F6920 |= 0x3000` after its call,
  its pool 0xC later), whose call of the entry has 0xC000 in R7;
- the API that calls the wrapper: one;
- `timers()` with pd 1.07's TMU1 registration as a second accepted
  witness (16 bytes; SHA-256 `2c561667…` in all ten); the dispatchers and
  TMU2 as today;
- no `gun()`: `gun_flag` 0;
- today's first root form only: exactly one call, literal R5 and R6, TX −
  RX = 0xC020. No layout rule applies to family 5 in this round.

A public wrapper, `kui_vmu_native_discover_layout_pd107()`, fills nothing
on failure.

### 3.4 Family 7: syMalloc 1.01 (shared core, discovery K-UI only)

In `src/core/vmu_native_heap.c` and its header, under `KUI_NATIVE_PD107`
(the discovery and proof parts under `KUI_NATIVE_PD107_DISCOVERY`):
- **The shape.** Family 7, layout 4: {extent 0x268, allocate 0xAA,
  release 0x166, mask 3}; `metadata()` reads it as the direct layout (no
  dispatch cell, no table) [study 4.1].
- **The module.** The initializer at 0 mod 4, its 28 halfwords (23 exact,
  five `MOV.L` with fixed registers), and the whole module +0x000 to
  +0x268 against one reviewed table, its two pools as holes. Exactly 11
  programs match [count].
- **The cells** from the initializer's five literals (copy +4 R2, bytes +8
  R1, begin +0xC R6, sentinel +0x14 R4, cursor +0x18 R2), at sentinel +
  0x20 to +0x2C; the identity literals at +0x148 (begin), +0x14C (copy),
  +0x150 (bytes) name the same cells.
- **The pool.** One helper gives the pool from the call: family 7,
  begin = (R4 + 32) & ~31 and bytes = R5; every other family, today's.
  K-UI's pool rules, `native_budget_prepare()` (its begin-cell check) and
  the stage probe's hook (`vmu_native_heap_probe_stage.c:850`) use it.
  The call record keeps the R4 and R5 the call passes.
- **The call proof.** `call_expression()` admits `NEG Rm,Rn` for family 7
  only, under the same rules as the other two-register forms
  (`heap_design.diff`).
- **Release at 2 mod 4.** For family 7 only: initializer at 0 mod 4 and
  release at initializer + 0x166 pass the three alignment checks
  (`vmu_native_resolution_cache.c:361`, `vmu_native_passive_stage.inc:238`,
  `:335`) and the worker's (`vmu_native_passive.c:1103-1108`).
  `readonly_release_replay_valid()` accepts the save word `6503` for
  family 7, as for 2.01. The 20-byte joint is encoded as today for that
  alignment.
- **The placement.** `allocator_state_excludes_stage()` treats family 7
  as the direct family: the sentinel's 0x30 bytes, no dispatch cell or
  table.
- **The release hook and the initializer.** 1.01's initializer ends with
  a `BRA` into release's head. The build reads where the stage arms the
  release joint relative to the initializer's run and records it. If the
  joint can be armed before the game's initializer runs, the hook's check
  must pass that first release (of the whole begin block); state how, with
  a host test.

### 3.5 Exit family 21 (rule K-UI only, record form shared)

As group B's rules [record: `cdda-group-b-exit-study.md`]:
- **The rule** (under `KUI_NATIVE_EXIT_RULES`, bit 9): one pd 1.07 pair:
  - first, 18 bytes at 0 mod 4: `4F22 D2xx 6322 E401 430B 0009 4F26 000B 0009`;
  - second, 18 later: `4F22 D3xx 430B 0009 D3xx 6032 E402 400B 0009 4F26 000B 0009`;
  - the two vector loads name one pool word holding `8C0000E0`; the
    cleanup is a routine in the image;
  - the census: exactly those two loads of the vector, no load of the boot
    entry `8C008300`;
  - the windows `{first,12}` and `{first+18,12}` with the three hook
    windows in today's interior scan, plain or with the island proof.
- **The record form** (under `KUI_NATIVE_EXIT_RULE_FORMS`): a row for
  family 21, count 2, no third entry, no thunk, and a new flag PAIR18
  (`entries[1] == entries[0] + 18`); `kui_vmu_native_exit_window()` gives
  12 for both entries. `KUI_VMU_NATIVE_EXIT_RULE_LAST` becomes 21.
- The reader gets the row and the bit, no rule code. The stage replays
  K-UI's record as for families 12 to 20.

### 3.6 K-UI: the gate, the builder, admission and key

Following round 1 (its spec 3.4):
- **The bit.** `KUI_NATIVE_PD107_BIT 0x10000000` in
  `include/kui/native_exit_rule_capability.h`, beside bits 31, 30 and 29;
  `kui_native_pd107_allowed()` as `kui_native_early_sdk_allowed()`. The
  reader's exit-rule bits become `0x3ff`; K-UI offers bit 9 only to a
  module that publishes it.
- **The launch check.** In `src/apps/games_native_cache.inc`: `pd107` =
  allowed for this module and Virtual VMU Off; a builder flag beside
  round 1's, not a rule bit.
- **The builder.** Where today's discovery and round 1's family 4 both
  fail and the flag is set, family 5's; then the allocator (family 7 only
  with the flag), the call, release, exits with the three hook windows,
  pool rules, as today. No launch that has a record today does more work.
- **Admission.** Family 5, heap family 7 and exit family 21 records,
  fresh or stored, only where `kui_native_pd107_allowed()`.
- **The key.** Adds the text `"pd 1.07 1"` after the proof's, as round 1's
  `"controller pd 1.09 1"`.
- **The card.** Such a record is never written to the `.nvr` cache.
- **The log.** "Native reader: controller pd 1.07".
- **`Makefile.dc`:** as round 1's three lines, for the three new switches.
- **The witness test** gains one statement, as round 1's: family 5's
  discovery is called only in the builder, and no loader makefile sets
  its switch.

### 3.7 The reader's stage

- 3.1's table rule and its install routine.
- The window check (`vmu_native_passive_stage.inc:596-599`): for family 5,
  pd 1.07's six words and `10EC` at S+0xA6, `0FD0` at S+0xB0; else page 9,
  3, as today.
- Family 7's heap: the probe hook's pool from 3.4's helper; the 2 mod 4
  release; the `6503` replay check.
- Exit family 21: the record replay, as families 12 to 20.

### 3.8 The reader's worker and entry

- Family 5 arms family 4's tail (`kui_vmu_native_passive_submit_pd109`):
  it replays pd 1.07's window [study 3.1].
- The 2 mod 4 release for family 7; family 7 in the configuration check;
  family 21's row.
- The entry's capability record: bit 28 and exit bits `0x3ff`.
- The recipe: round 1's plus `TOY_PD107=1`, which sets the reader's
  switches.

### 3.9 What stays the same

Every other reader and module keeps its bytes (switches off). In this
reader, families 1 to 4, heap families 1, 3 and 5 and exit families 1 to
20 keep today's paths. The reviewed and loop initializers keep their
routines as the CART fix has them (`8f3c7cac`). K-UI's finder, menus,
start-up, branding and the updater do not change.

### 3.10 What a refusal does

The seven not opened are refused before launch, as today. The sentence
on screen is today's for every cause; the Diagnostics log names the
check [record: `cdda-group-b-exit-study.md`, the result table]:
- five at the pool's span (the pool ends past RAM);
- Godzilla and Monaco at the start-up call proof.

A stage refusal is a page, as today.

### 3.11 Room

- The worker: family 5 in the helpers, the 2 mod 4 release, the row:
  about +0.1 to 0.4 KB of 3,940 free [estimate].
- The stage: the table rule and two prints, the window check, family 7
  (the module table of up to 0x268 bytes if the stage checks the module
  as it does 2.01's), the row: about +1 to 3 KB [estimate]. The install
  routine (3.1): one 32-byte fingerprint, a ten-entry role table and the
  distance choice, about +0.1 to 0.3 KB [estimate]; the CART fix's like
  rule measured +252 bytes [record]. In all, about +1.1 to 3.3 KB of
  173,336 below `8CF00000`: the CART fix moved the stage end from
  `8CED59E8` to `8CED5AE8` (+0x100) [record: the CART round's
  `outputs/room.txt`].
- **Stop rule:** if the worker grows by more than 1 KiB, or the stage by
  more than 4 KiB, stop and ask before going on.
- K-UI: the discovery and layout tables (about 1.5 KB of witness words),
  family 7, the rule: about +4 to 8 KB [estimate].

## 4. Commits

One behaviour change, in two source commits delivered only together, then
a record:
1. **The reader's side:** 3.1 (with its install routine), 3.2, the shared parts of 3.4 and 3.5,
   3.7, 3.8, with host tests. Nothing produces a new record yet.
2. **K-UI's side:** 3.3, the discovery parts of 3.4, the rule of 3.5,
   3.6, with host tests.
3. **The reader-inputs record** (`config/distribution.json`), after the
   comparisons. No source change.

Then the evidence and the delivery record in docs-only commits, and
`docs/gui-lines.json`'s `installed` when it is delivered.

## 5. Checks for the build

These and no more. No mutation testing. The originals are read in place.
1. **The base.** The base reader rebuilt from its recipe has its recorded
   bytes.
2. **The table.** Over the 426 with the stage's switch: the ten gain one
   initializer each (870 only with its EXPEVT print); every other
   program's result is unchanged [compare `sci107.json`]. The CART
   fix's static counts stay as its `outputs/check2-static-all-new.txt`
   (129 reviewed, 31 loop with syInt 1.05's routine), and the files of
   the ten give 1 with the plain handler.
   - **2a. The install routine, host cases** (authored model, as the CART
     fix's check 3). `tests/test_native_sdk_sci_early_family.c` with the
     unrolled switch, its fixture from a pd 1.07 original (`--unrolled
     PATH`, as the CART fix's `--loop`). Named cases, no bit sweep: the
     unrolled fixture with syInt 1.02/1.03's routine in its nesting arm
     is admitted with the nesting handler; refused (−1 for the nesting
     handler, the plain one still admitted) with each of the ten loads
     naming another word (its literal + 4), with the reviewed routine and
     with the 1.05 routine before the unrolled initializer, and with the
     1.02/1.03 routine before the reviewed and before the loop
     initializer. The existing cases, the CART fix's four among them,
     pass unchanged with the switch on and off.
   - **2b. The nesting image** (original-backed, a modelled image, not a
     live one: the F-1 model reaches none of the ten). On each of the
     ten files with the nesting arm's stores applied as `nest107.txt`
     names them (both template words ← the nesting handler, event + 4 ←
     0, event − 4 ← that program's stack top), `early_family()` gives 1
     with the nesting handler selected, all ten. Nine of these images are
     what the static read says the game makes; Incoming's is a test only.
     (`8f3c7cac`'s source has no unrolled initializer, so it gives −1 for
     the ten with or without these stores: no comparison is drawn.)
   - **2c. Switch off.** Without the unrolled switch the preprocessed
     `native_sdk_sci_family.c` and `native_sdk_sci_route.c` equal
     `8f3c7cac`'s, with and without the loop switch (as the CART round's
     check 4).
3. **The driver.** Family 5's discovery over the 426: exactly the ten;
   every family 1 to 4 result unchanged; the layout passes in the nine
   whose root is today's first form.
4. **The allocator.** Family 7 over the 426: exactly 11 (the ten and
   Dream Passport); the eight proved calls give `landing107.json`'s pools;
   Godzilla and Monaco none; every other heap result unchanged.
5. **The exits.** Family 21 over the 426: exactly the ten; the scan as
   `landing107.json` (8 plain, 2 by the island proof); every other exit
   result unchanged.
6. **The launch check.** K-UI's production admission over the 426,
   against the packaged reader's bytes: exactly 868, 869 and 870 gain a
   record; the other seven refused as 3.10 says; every other program's
   record byte for byte as the base K-UI's.
7. **The replay.** A host test runs family 4's tail and pd 1.07's window
   with S+12 and S+14 on a register model: the same R2, R3, R5, R13, the
   same MDST store and the same store at S+14.
8. **Other modules** keep their bytes.
9. **VGA and the catalog.** `make test-game-vga`; the linked catalog and
   the handoff in the module the GUI selects (AGENTS.md).
10. **The witness test's pins**, as round 1's check 8.
11. **Room** within 3.11's stop rule.

One independent read of the two commits.

## 6. Delivery

A manual-copy ZIP, named in America/Chicago time with both builds:
`KUI-CD-Music-pd107-<DDMMMYYYY>-<HHMM>-CST-<K-UI build>-<reader build>.zip`.
It holds:
- `KUI/boot.kui` and `KUI/runtime.kui`, the new K-UI, identical;
- `KUI/apps/games/retail-native-cdda.kui`, the new reader;
- `KUI/SURVEY/STREAM.TXT`, blank (100 slots, a new ID);
- `CONTROL/KUI/boot.kui`, `CONTROL/KUI/runtime.kui` and
  `CONTROL/KUI/apps/games/retail-native-cdda.kui`: the base builds, to go
  back (K-UI `daa1ec0316e1` and the CART fix's reader `8f3c7caca525`,
  once accepted);
- `README.txt`, `INVENTORY.json`, `SHA256SUMS.txt`.

Not in it: KUPs, banks, selection records, settings, cards, saves, games,
other modules. The README's first step: confirm that the Diagnostics
page's first line names the new K-UI build (no photo). Both halves must
be copied. Record the K-UI as `installed` in `docs/gui-lines.json`.

## 7. The console round

Background loading New (X), CD music On, Virtual VMU Off; a cold boot
from the copied root (not Restart K-UI).

| Run | Disc | Before | Look for |
|---|---|---|---|
| 1 | PenPen TriIcelon (J), the pressing at hand | K-UI refused it | The log line "controller pd 1.07". No page 10, 7. The game starts and the pad works. Music in play, a few minutes |
| 2 | The other pressing, if at hand (870 has syInt 1.02) | Refused | The same |
| 3 (optional) | PenPen trial version (J) | Refused | The same |
| C1 | KOF Dream Match 1999 (US) | Plays | As before: pd 1.46, family 2 |
| C2 | POD SpeedZone (US) | Plays | As before: pd 1.50 |
| C3 | Toy Commander (PAL) | Plays | As before |
| C4 | Wetrix+ (U) | Plays with music (round 1) | As in round 1: family 4 unchanged |
| C5 | CART Flag to Flag (U, MK-51007) | Plays (the CART round) | As in the CART round: syInt 1.05's routine and the nesting handler unchanged |

All three PenPen runs take the nesting handler, on syInt 1.02/1.03's
routine (3.1): the static read says so; the console shows it only by
passing page 10 [count, inference].

End each run as in earlier rounds and note where the console goes: the
exit pair is new. Bring back `KUI/SURVEY/STREAM.TXT`.

**The decision it answers:** does the reader hold on a pd 1.07 program in
play: the pd 1.07 window through family 4's tail, the unrolled table
with syInt 1.02/1.03's nesting handler, 1.01's pool at R4+32 with
release at 2 mod 4, and syBt 1.01's exits? If
yes, round 3 (the RAM-end tolerance) is next.

**Expected** [inference]: the PenPen runs start and the pad works.
Whether the music is heard depends on the game's sound driver, which the
study did not read. The controls as before.

| Result | Meaning | Next |
|---|---|---|
| K-UI's refusal text before the bootstrap | No new record | Check the Diagnostics line and that the new reader is in place; then K-UI's log |
| "NO MATCHING NATIVE CACHE - SCANNING", then page 2, 10 | The record did not replay | Diagnose the replay |
| Page 10 with 6 or 7 | The table rule, the install-routine rule (3.1), or the live table beyond the mode words | Stop. Check the reader in place (STREAM.TXT names it); then the route on the page's values, as the CART spec's 5.2 |
| Page 9 with 3 | The window check | Diagnose 3.7 |
| Page 9 with 2, 4 or 5 | The install, the slot, the heap windows or the release replay | Diagnose 3.4 and 3.7 |
| A page from the transfer checks at the first controller read | An offset, the start value or the lock pointer | The page's code names the check |
| The game runs, the pad is dead or wrong | The hook's replay | Check 7's model against the page or report |
| A hang with no page | A reader's lease can starve the game; or the reader's callback on the game's nesting stack | [lease-starves-pool.md](lease-starves-pool.md) first; then the nesting stack, with C5's result |
| The console goes to the Dreamcast menu where K-UI is expected | The exit pair's hook | Diagnose 3.5 |
| A control differs (C5 included) | The changed shared lines reached it | Stop. Run it on `CONTROL/` |

## 8. The estimate

- **This round:** one build and one console round; 0 or 1 fix round
  [estimate]. A new driver family has run once (round 1); a new allocator
  family and a new exit family have not.
- **Playable with CD music On after the round:** 1 game (3 discs) if it
  holds [estimate].
- **The rounds after it** [design, count]:
  - Round 3: the RAM-end tolerance (study 4.5). +5: Seventh Cross,
    Incoming, Puyo Puyo 4 ×2, Tetris 4D. One build, one console round.
    The owner may fold it into this round (8 at once); the spec keeps it
    out because AGENTS.md asks for one behaviour change at a time.
  - Round 4: Godzilla's wrapper form and Monaco's row, with D2 for family
    5. +2. A small study first.
  - So about three console rounds, one small study and their fix rounds
    for all ten, if each holds.
- **Landing with the install routine** [count, code, inference]. "A" is
  K-UI's gates (the study, 6). K-UI does not check the table on this
  route, so 3.1's routine rule changes no A count: 3 in round 2 (868,
  869, 870), 8 in round 3. What it changes is the stage after A: without
  it, every program that selects the nesting mode stops at page 10, 7.
  With it, on the static read, all 3 of round 2 and all 8 of round 3
  pass the table route: seven on the nesting handler, and Incoming on
  the plain one, which needs no routine rule. Godzilla and Monaco
  (round 4) also select the nesting mode and carry the same routine
  (Monaco differs only in two pad halfwords outside the 0x84 bytes), so
  round 4 needs no further routine work.

## 9. Model and effort

| Step | Model and effort | Ultracode |
|---|---|---|
| CART's diagnosis (condition 1) | Done (the CART spec); its fix is built | off |
| Reading the CART round's console result (condition 3) | As the CART spec's 7 | off |
| The build from this spec | Opus, high | off |
| The one independent read | Opus, high | off |
| Packaging and records | medium | off |
| Reading a console result that is as expected | medium | off |
| Diagnosing a result that is not | The strongest model at max effort. That step would run on Fable and use the owner's Fable usage: ask first | off |
| Round 3's spec (the tolerance) | Opus, high | off |
| Round 4's study (Godzilla, Monaco) | Opus, max | off |

## 10. Not established

- Nothing here was built or run on a console. The CART fix, this
  round's base, is built but not yet run on a console.
- The live image at the heap call beyond the mode words, for all ten:
  the copies, the handlers, the entries. The F-1 start-order model
  reached none of the ten. The mode read is static only.
- Which start-up branches run on a console: 868 to 870 call the start
  routine only when a call before it (868: `8C09A1A4`) returns 0 or 3; Monaco
  selects the mode and calls the heap only on its flagged pass.
- Stores through computed addresses: the check searched only PC-relative
  literals of a mode cell or of a base up to 60 bytes below it. One
  could change a mode cell unseen.
- How deep the reader's callback goes on each game's nesting stack, and
  whether nested interrupts above the SCI level reach it during the
  callback. The stack tops are known (868 `8C1A7158`, 869 `8C1A62B8`,
  870 `8C19BA70`; the other six in the check's README); their room is
  not.
- Godzilla's dispatcher argument, Monaco's flag path and Seventh Cross's
  thunk were read by hand; the other six by the script.
- 3.1's install-routine rule is a design, not code. Its fingerprint and
  roles are host counts over the ten; no rule was run.
- Whether Toy Commander's higher overrun count in round 1 is that build
  or run-to-run spread (one run each) [record].
- Where the release joint is armed relative to 1.01's own entry into
  release's head (3.4).
- What PenPen keeps above its pool (`8CE40020` to the stage's end,
  `8CED5AE8` with the CART fix, more after this round), and whether it
  writes there before its heap call.
- Whether the CD music reader plays PenPen's sound driver.
- The field reading behind 3.2 was by hand in one program; the parts are
  the same code in all ten [count].
- The room figures are estimates.

## 11. Working names

- Driver family 5, pd 1.07: `KUI_VMU_NATIVE_FAMILY_PD107_V1`.
- Heap family 7, layout 4: syMalloc 1.01.
- Exit family 21, rule bit 9, flag PAIR18.
- Capability bit 28: `KUI_NATIVE_PD107_BIT 0x10000000`.
- Switches: `KUI_NATIVE_SCI_EARLY_UNROLLED`, `KUI_NATIVE_PD107`,
  `KUI_NATIVE_PD107_DISCOVERY`, `KUI_NATIVE_PD107_ALLOWED`; recipe flag
  `TOY_PD107`.
- syInt 1.02/1.03's install routine: fingerprint `early_install_unrolled`,
  0x182 before the unrolled initializer.

## 12. Corrections, 12 December

From the nesting check and the CART fix; each is a record of what the
evidence says, not a redesign.
- **The nesting handler's rule.** Section 1 and the study (7) cite
  `native_sdk_sci_family.inc:235-238` for "the nesting handler only with
  the reviewed install routine". At `8f3c7cac` that test is at `:270-273`,
  and with the loop initializer it takes syInt 1.05's routine instead.
- **Condition 1's role list** names six roles. The routine has ten role
  loads (3.1's table); the list left out the second loads at +0x42,
  +0x44, +0x4C and the `0x80000000` load at +0x26.
- **"CART's mode routine."** The nine do not call CART's routine: each
  has its own, with CART's seven instructions in another order.
- **The stage end.** 3.11 and section 10 used `8CED59E8` (173,592 bytes
  below `8CF00000`). On the CART fix's base it is `8CED5AE8` (173,336).
- **Condition 1's fallback.** It said a program that selects the
  nesting mode "waits for the matching install-routine rule". Nine do,
  the three PenPen discs among them, so the rule is in this round (3.1).
