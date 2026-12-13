<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: the early SDK, round 3: pd 1.07's RAM-end tolerance

Written 13 December 2026 (CST), from
[the pd 1.07 study](cdda-early-sdk-pd107-study.md) (4.5, "The
tolerance") and round 2's accepted result
([delivery](cdda-early-sdk-pd107-round-2-delivery.md)). **Not built.
Not run on a console.** For a build at high effort, once section 1's
conditions hold. The evidence is in
[`evidence/cdda-early-sdk-pd107-round-3-spec/`](evidence/cdda-early-sdk-pd107-round-3-spec/README.md).
It follows the form of round 2's spec
([cdda-early-sdk-pd107-spec.md](cdda-early-sdk-pd107-spec.md)).

Tags: [program] read in the owner's programs, by hand (short quotes
only) or by the start-up model; [code] this repository's source at
`3ec361b0` (the tree at `94694d61` has the same source); [record];
[console]; [count] a host count; [estimate]; [inference]; [design] a
choice made here.

## In short

- **What it opens.** Five programs that K-UI refuses today with "ends
  past main RAM": Incoming (J), Puyo Puyo 4 (J, both pressings), Seventh
  Cross (J) and Tetris 4D (J). Four are soundtrack discs (10, 4, 23 and
  13 tracks); Tetris 4D has 2 [count]. With round 2's three PenPen
  programs, that makes 8 of the 10 pd 1.07 programs. Godzilla
  Generations and Monaco stay for round 4.
- **What the 32 bytes are.** The five's start-up code makes R4 + R5 =
  `8D000000`, the end of main RAM; 16 MB is written into the program.
  syMalloc 1.01 puts its first block header at R4 + 32 and keeps R5
  bytes, so its last 32-byte unit is `8D000000` to `8D00001F`, past RAM
  [program]. The console decodes that as the first 32 bytes of RAM,
  `8C000000` to `8C00001F` [inference]. It is the same in all five
  [program, count].
- **Who touches them.** Each game's first request is carved from the top
  of the pool. Its block ends at `8D000020`, and the bytes it asked for
  end 32 bytes past RAM (16 in Seventh Cross) [program]. Up to where the
  start-up model reaches, no game reads or writes there, and no
  allocator step does [program, count]. The game makes the same pool and
  the same top block on a plain boot, without K-UI [program].
- **The tolerance** [design]. For syMalloc 1.01 (family 7) only: a pool
  that ends exactly at `0D000020`, which is the same as R4 + R5 =
  `0D000000`. The call proof already holds R4 and R5 to 32-byte
  multiples with [R4, R4 + R5) in RAM, so this is the only end past RAM
  that 1.01 can be given. Nothing beyond 1.01's own 32 bytes is
  admitted. The reader checks such a pool up to the end of RAM and never
  reads or writes past it; the allocator keeps its R5. Every other
  pool's answer stays as it is.
- **The lease, the stage window and the read-ahead layout hold**
  [program, count, code]. The lease and its read-ahead slots sit at the
  pool's bottom, megabytes below the top. With the lease, every request
  the model reaches gets the same address as without it. The stage is
  done before the game allocates; the five do not write its window
  before the heap call. 161 of the 175 programs admitted today already
  have pools that end at `8D000000`, and 169 cover the stage's window.
- **Nothing else is missing.** Round 2 already gives the five their
  table route, family 5 and its layout, family 7's call proof and exit
  rule 21 on the host. The pool's span is the only gate they fail
  [count: round 2's check 6].
- **Both sides change, as one behaviour change.** The reader publishes a
  new bit (bit 27) and checks such a pool to the end of RAM. K-UI admits
  the pool only for a reader with that bit, with Virtual VMU Off. Every
  other reader keeps its bytes. K-UI can withdraw it with no new reader.
- **Delivery.** A new K-UI and a new CD music reader, together, in one
  manual-copy ZIP.
- **Room.** Stage about +0.1 to 0.3 KB, worker about +0.05 to 0.2 KB,
  K-UI about +0.1 to 0.3 KB [estimate].
- **The biggest risks.** A game that fills its top block writes the
  first 32 bytes of RAM; it does the same on a plain boot, and what the
  boot ROM leaves there is not known. Incoming has the least room: 1.75
  MB free with the lease after its first three requests, and its later
  requests are not known (step 0 looks further). Three things run on a
  console for the first time: Incoming's plain handler on the unrolled
  table, the version B wrapper (four of the five), and exit rule 21 by
  the island proof (Seventh Cross, Tetris 4D).
- **Console.** The five programs, and two controls: PenPen TriIcelon (J)
  and POD SpeedZone (US).
- **Estimate.** Step 0, one build and one console round, then 0 or 1
  fix round. No part needs the strongest model to build.

## 1. Baseline and scope

- **Round 2 is the base** [record: `accepted-progress.md`, 13
  December]. K-UI `3ec361b0fabb` (source `3ec361b0`; SHA-256
  `79bbe3793fe7c8f6c89deebf3278442710e726ff34028e0e6fdb120af1a14d24`,
  payload CRC32 `16658C6C`) with the CD music reader `372697beaff9`
  (source `372697be`; 368,328 bytes, SHA-256
  `df4e520a60e1f4ac12cb75713266a30a8663103894070774033c2fe1d65dbba5`,
  payload CRC32 `0FCE9C54`). It admitted PenPen 868, 869 and 870 with
  driver family 5, heap family 7 and exit rule 21. All three played with
  music; the controls Wetrix+ (U) and POD SpeedZone (US) played as
  before. The owner accepted it and asked for this spec.
- **The reader's recipe:** round 2's,
  `evidence/cdda-early-sdk-pd107-round-2/build.sh new` (the stream-ports
  recipe with `TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1
  TOY_PD107=1`), in a clean worktree. Both base modules are kept in that
  folder.
- **Kept as it is:** the CART lease reader `be05b52800ec`
  (`retail-native-cdda-cart.kui`, lease 0x37000, no `TOY_PD107`), for
  CART Flag to Flag (U) and Super Speed Racing (J) by their title route.
- **Read first:** `docs/accepted-progress.md`, as AGENTS.md asks.
- **Conditions before commit 1:**
  1. Verify remote Main's head and merge it if it moved; run
     `python3 tools/check_gui_lines.py` from the clean checkout and merge
     any line it names.
  2. Rebuild the base reader with its recipe and confirm its bytes
     (check 1).
  3. Step 0, the deeper memory check (section 5). If it finds a request
     that the lease starves, stop and ask before commit 1.
- **In scope:** the Games loading path for the CD music route: the
  reader's shared heap core, its stage placement check, its worker's
  release check and its entry record; K-UI's launch check; their tests.
- **Not in scope:** Godzilla's wrapper and Monaco's row (round 4); layout
  rule D2 for family 5; Dream Passport; the independent read's notes 1,
  2 and 4 from round 2 (owner decisions or a later round); menus,
  start-up, branding, the updater; every other reader and route.
- **By the owner's standing request of 5 December:** step 0 and the
  checks in section 5, and no more. No mutation testing. One
  independent read.

## 2. The behaviour change

| Program | Disc | Audio tracks | Call: R4 + R5 | 1.01's pool | The game's first request | Wrapper | Table handler | Exits |
|---|---|---|---|---|---|---|---|---|
| 583 | Incoming (J, T15001M V2.000) | 10 | `8CAF7D40` + `5082C0` | `8CAF7D60` to `8D000020` | 0x30D400, to `8D000020` | A | plain | family 21, plain scan |
| 940 | Puyo Puyo 4 (J, 6107109 V1.001) | 4 | `8C3041A0` + `CFBE60` | `8C3041C0` to `8D000020` | 0x4000, to `8D000020` | B | nesting | family 21, plain scan |
| 941 | Puyo Puyo 4 (J, HDR-0014 V1.005) | 23 | `8C397EC0` + `C68140` | `8C397EE0` to `8D000020` | 0x4000, to `8D000020` | B | nesting | family 21, plain scan |
| 1107 | Seventh Cross (J, T38802M V1.000) | 13 | `8C7C77C0` + `838840` | `8C7C77E0` to `8D000020` | 0x284B70, to `8D000010` | B | nesting | family 21, island proof |
| 1315 | Tetris 4D (J, T20801M V1.005) | 2 | `8C1E2DC0` + `E1D240` | `8C1E2DE0` to `8D000020` | 0x520960, to `8D000020` | B | nesting | family 21, island proof |

[count: `landing107.json`, `tally107.txt`, round 2's check 6; program:
this spec's `free.txt` and `inputs.txt`]. "To" is where the bytes the
game asked for end. The CRC-32 of each `1ST_READ.BIN`, as
`KUI/SURVEY/STREAM.TXT` names a program: 583 `FD435943`, 940
`A864D045`, 941 `8D92B768`, 1107 `461136BD`, 1315 `CFF58EE3`.

No other program of the 426 changes [count, design]:
- Only family 7 can be tolerated. Family 7 is in 11 programs: the ten
  and Dream Passport.
- PenPen's three pools end inside RAM (`8CE40020`, `8CE30020`).
- Dream Passport's pool also ends at `8D000020`, but K-UI refuses it
  earlier, at its driver ("SDK not recognized"); that stays.
- Godzilla and Monaco have no proved call; they stay refused as today.
- Check 4 proves it over the 426.

## 3. The rules

### 3.1 What the 32 bytes are [program]

- **The start-up arithmetic**, the same in all five (Incoming's routine
  at `8C0603C0`, the others' at `8C0101E0` or `8C010A40`). It reads the
  break cell and makes X = ([cell] | `80000000`) & ~31, then
  R4 = X + 32 and R5 = (([cell] & `E0000000`) | `0D000000`) − X − 32.
  In 940: `OR R1,R5` with R1 = `0D000000`, `SUB R0,R5`, `ADD #-32,R5`,
  and `ADD #32,R4` in the call's delay slot at `8C010220`. So R4 + R5 =
  `8D000000`.
- That is a pool that ends exactly at the end of RAM for an allocator
  whose pool begins at R4, as every other family's does. syMalloc 1.01
  begins 32 bytes higher.
- **1.01's initializer** (Incoming's at `8C0A9AF4`): the begin block's
  header at (R4 + 32) & ~31, which is R4 + 32; the bytes cell = R5; its
  size word = R5 / 32 units; then a branch into release's head links the
  whole block into the free list. So the free block spans
  [R4 + 32, R4 + 32 + R5). 1.01 keeps no end address: the end is only
  the size word.
- **Allocate** (+0xAA) takes ((size + 31) >> 5) + 1 units, header
  included. It walks next-fit from the cursor. An exact fit is unlinked;
  otherwise it carves from the top: the node's size goes down and the new
  header is at node + newsize × 32. A block carved at the top ends at
  `8D000020`. Its header is in RAM unless the block is one unit, which
  only allocate(0) makes. **Release** (+0x166, at 2 mod 4) coalesces by
  comparing addresses; it reads nothing at a block's end. release(0)
  returns at once.
- **The first request in each game is the top block** [program, count:
  `free.txt`]:
  - Incoming: 0x30D400 from `8C0605B8`, payload `8CCF2C20`, its bytes
    end at `8D000020`.
  - Puyo Puyo 4: 0x4000 from `8C010344` (940) and `8C010366` (941),
    payload `8CFFC020`, to `8D000020`.
  - Seventh Cross: 0x284B70 from Ninja's set-up at `8C133C0C`, payload
    `8CD7B4A0`, to `8D000010`.
  - Tetris 4D: 0x520960 from Ninja's set-up at `8C088D08`, payload
    `8CADF6C0`, to `8D000020`.
  So the last 16 or 32 bytes each game asked for lie past RAM.
- **Where they land.** Main RAM is 16 MB at `0C000000`. The start-up
  model maps `0D000000` and up onto RAM again, as the console's mirror
  [inference]; so the game's last unit is `8C000000` to `8C00001F`. On a
  plain boot of the disc, the game meets the same bytes.
- **Who touches them** [program, count: `model-runs.txt`]. In ten runs
  (each program with and without the 0x47000 lease), no read or write
  at physical `0D000000` to `0D00001F`, nor at `0C000000` to `0C00001F`,
  from the program's start to where the run ends. That covers the heap
  call, the stage's three calls, and 3 to 12 requests per program. No
  run reached a title screen.
- **The same overshoot, inside RAM, in PenPen** [program, record]. Its
  first top request (0x800 at `8CE3F820`) ends at `8CE40020`, 32 bytes
  into its fixed texture area at `8CE40000` (the PenPen memory check).
  PenPen played with music on the console.
- **The five differ only in their numbers.** Tetris 4D also keeps two
  words of its own made from R4 and R5 after the call (`8C15D460`,
  `8C15D464`); nothing of the reader's reads them.

### 3.2 The bound, and why [design]

**A family-7 pool is tolerated when its physical end, pool begin plus
R5, is exactly `0D000020`.** Equivalently, R4 + R5 = `0D000000` in an
allowed alias. No other end past RAM is admitted, for any family.

Why exactly this:
- The call proof (`call_expression()`, `vmu_native_heap.c:430-431`)
  admits a call only with R4 and R5 32-byte multiples and
  [R4, R4 + R5) in RAM. So R4 + R5 ≤ `0D000000`, a multiple of 32, and
  1.01's end, R4 + 32 + R5, is either in RAM or exactly `0D000020`.
- So the bound is the whole set 1.01 can be given past RAM, and no
  wider. A looser bound (any end up to `0D000020`, or a few units past)
  would admit nothing more today and would weaken the check for any
  later allocator.
- Every other family's pool begins at R4; under the call proof it
  never ends past RAM. Their answers do not change.
- The span the reader checks for such a pool is [begin, `0D000000`):
  R5 − 32 bytes. The allocator's bytes stay R5 everywhere they are
  compared with memory: the bytes cell, the begin block's size word, the
  units arithmetic, the walk's end.

### 3.3 The switches and the bit

| Switch | Default | Set for | What it does |
|---|---|---|---|
| `KUI_NATIVE_PD107_RAM_END` | 0 | the CD music reader's stage, worker and entry only (recipe flag `TOY_PD107_RAM_END=1`) | the reader's span rule (3.5), the release check's bounds (3.6) and bit 27 in its record |
| `KUI_NATIVE_PD107_RAM_END_ALLOWED` | 0 | `games_retail.o` only | K-UI's withdraw value |

- `KUI_NATIVE_PD107_RAM_END` requires `KUI_NATIVE_PD107`: a build
  without it is an `#error`. `TOY_PD107_RAM_END=1` requires
  `TOY_PD107=1` in `Makefile.vmu-native-toy-suite`, as round 2's flag
  requires its own.
- K-UI's side needs no new compile switch: it uses `KUI_NATIVE_PD107`,
  which every K-UI object already has, and the withdraw value.
- **The bit.** `KUI_NATIVE_PD107_RAM_END_BIT 0x08000000` in
  `include/kui/native_exit_rule_capability.h`, beside bits 31 to 28. Bit
  27 is unused today [code]. The reader's published word becomes
  `0xF80003FF` (today `0xF00003FF`).
- `kui_native_pd107_ram_end_allowed(module, bytes, dual)`, as
  `kui_native_pd107_allowed()`: `KUI_NATIVE_PD107_RAM_END_ALLOWED`, the
  combined reader, and bit 27 published.

### 3.4 K-UI: the launch check

In `src/apps/games_native_cache.inc`, under `NATIVE_REPEAT_PD107`:
1. **The flag**, beside round 2's `pd107` (line 397):
   `ram_end = kui_native_pd107_ram_end_allowed(...) && pd107`. So it
   needs bits 28 and 27, the combined reader and Virtual VMU Off.
2. **The refusal** (lines 751-761) stays where it is, after the family's
   log lines and before the overlap check. It now refuses a family-7
   pool that is not in RAM unless `ram_end` holds and the pool is the
   one 3.2 names. Such a pool goes on, with the log line
   "Native reader: SDK pool %08X+%u ends 32 bytes past main RAM
   (1.01's last unit)". Every other case keeps today's line and result
   (UNSUPPORTED, today's sentence).
3. **The pool helper.** In `include/kui/vmu_native_resolution_cache.h`,
   under `KUI_NATIVE_PD107`, beside `kui_vmu_native_pool_in_ram()`:
   `kui_vmu_native_pool_ram_end(r)`: heap family 7, an allowed alias,
   the pool's physical begin below `0D000000` and begin +
   `call.entry_bytes` = `0D000020`.
4. **The overlap check.** `kui_vmu_native_pool_overlaps_program()` today
   answers "no overlap" for any pool not wholly in RAM. For a pool that
   `kui_vmu_native_pool_ram_end()` names, it evaluates with the span to
   the end of RAM (entry bytes − 32). So such a pool that meets the
   program is refused as an overlap, not passed. Today no such pool
   reaches this check, so no other answer changes.
5. **What stays.** The quarter rule (`native_cache_pool_small()`) and
   the stage-window rule (`kui_vmu_native_pool_meets_stage()`) read R5
   and the pool's begin as today; the five pass both (3.8). The repeat
   key does not change: it already covers the reader's bytes, and the
   refusal runs at `admit:` for fresh and stored records alike. Such a
   record is never written to the `.nvr` cache, as round 2's.
6. **`Makefile.dc`:** one line,
   `build/dc/src/apps/games_retail.o: CPPFLAGS +=
   -DKUI_NATIVE_PD107_RAM_END_ALLOWED=1`, with its comment.
   `KUI_NATIVE_PD107_RAM_END` is never set in `Makefile.dc`.
7. **The witness test** gains one statement: the withdraw value only on
   `games_retail.o`, and no K-UI or loader makefile sets it elsewhere.

### 3.5 The reader: the stage

The rule, once, in `include/kui/vmu_native_heap.h` under
`KUI_NATIVE_PD107_RAM_END` [design]:
- `KUI_VMU_NATIVE_HEAP_RAM_END_POOL(family, begin, bytes)`: family 7
  (`KUI_VMU_NATIVE_HEAP_IS_V101`), bytes ≥ 64, the physical begin below
  `0D000000`, and begin + bytes = `0D000020`.
- At each site below, the file's own `span(begin, bytes)` becomes
  "`span(begin, bytes)`, or the rule holds and `span(begin, bytes − 32)`".
  Without the switch the macro at each site expands to the old
  expression exactly, as round 2's macros did.

The three sites, each on the path the five would take, and each refusing
them today:
1. `identity()` in `src/core/vmu_native_heap.c` (line 781,
   `span(l->begin,l->heap_bytes)`), with the owner's family. It is the
   root of `kui_vmu_native_heap_fresh()`, `bottom_fresh()`,
   `bottom_placeholder()`, `bottom_allocated()`, `lease_identity_valid()`
   and `lease_valid()`, in the stage and in the worker.
2. `kui_vmu_native_heap_fresh()` (line 823, `span(begin,bytes)` before
   it fills the geometry), with `l.owner.family`.
3. `kui_vmu_native_stage_bottom_allocation_safe()` in
   `src/core/vmu_native_stage_placement.c` (line 79,
   `span(arena_begin,arena_bytes)`), with `heap->family`. This is the
   stage's `allocation_safe()` on the CD music reader
   (`KUI_NATIVE_CURRENT_BOTTOM_HEAP`): the record replay's pre-check
   (`vmu_native_passive_stage.inc:352`) and the heap hook
   (`vmu_native_heap_probe_stage.c:880`).

What does not change in the stage [code]:
- The tail-lease placement, `kui_vmu_native_stage_allocation_safe()`:
  no reader with bit 27 uses it. A family-7 pool past RAM stays refused
  there.
- The hook's pool: R4 + 32 and `heap_bytes` = R5, as round 2 has it.
- The bottom transaction (`native_allocate_bottom()`):
  allocate(R5 − lease − 64), allocate(lease), release(the first). Its
  reads are the bytes cell, the begin block's words, the placeholder's
  header and the lease's header; all lie in RAM for the five [program:
  the placeholder headers at `8CB3ED80`, `8C34B1E0`, `8C3DEF00`,
  `8C80E800`, `8C229E00`]. The stage never writes the placeholder's
  payload, which reaches `8D000020`.
- `native_read()` already refuses any word at or above `0D000000`
  (`vmu_native_heap_probe_stage.c:416-421`).
- The owner-stack check, `NATIVE_CALL_POOL_BEGIN` and the game window
  (independent read note 3): see 3.7.

### 3.6 The reader: the worker and the entry

- **The identity and the lease check** take 3.5's rule through the
  shared core (`configure()`'s `lease_valid()`, `protect_sdk()`'s
  `kui_vmu_native_lifetime_prepare()`). The worker's reads go through
  `read_value()`, which refuses any word past RAM
  (`vmu_native_passive.c:562-576`).
- **`kui_vmu_native_heap_lease_valid_with_release()`** does not change:
  its node test `span(node,8u)` refuses a node at or past `0D000000`,
  and the released block's header goes through the bounded read.
- **The release check's inline body.** Two bounds, under the switch, in
  `kui_vmu_native_lifetime_release_prepared_inline()`
  (`include/kui/vmu_native_lifetime.h`) and word for word in its copy
  `heap_restart_free_body()` (`src/loader/native_heap_restart_free.inc`),
  the CD music reader's check of every release:
  - the released payload: also `at > 0D000000` refuses (line 91; copy
    line 26);
  - each free node: also `at ≥ 0D000000` refuses (line 109; copy line
    44).
  Why: these bodies read through `read_heap_proved()`, which does not
  bound the address. Their comment says "Alignment plus at<end<=RAM_END
  proves both node words fit RAM"; with `end` at `0D000020` that no
  longer holds. The two bounds give the same answers as the shared
  core's walk (`span(node,8u)`, bounded reads), and keep every reader
  read in RAM.
  - What they refuse: a free one-unit block at `8D000000`, or the
    release of one. Only allocate(0) can make that block. The shared
    core's walk already refuses such a free node at the worker's other
    lease checks, so the worker would stop on it either way. The model
    saw no allocate(0) in the five [program].
  - For every pool in RAM, `end` ≤ `0D000000`, so the existing
    `at > end` and `at ≥ end` already refuse these addresses. The
    answers do not change for any other game [code].
  - `tests/native_heap_restart/free_differential.c` keeps holding the
    copy to the body, with the switch on and off.
- **The entry.** `src/loader/retail_entry.S` (line 232): under the
  switch, the record's word adds `KUI_NATIVE_PD107_RAM_END_BIT`:
  `0xF80003FF`.
- **The recipe:** round 2's plus `TOY_PD107_RAM_END=1`. In
  `Makefile.vmu-native-toy-suite`: `TOY_PD107_RAM_END ?= 0`; the block
  after `TOY_PD107`'s sets `-DKUI_NATIVE_PD107_RAM_END=1` in `FLAGS` and
  `NATIVE_FLAGS`, makes `entry_asm.o` depend on the configuration file,
  and adds `TOY_PD107_RAM_END=1` to that file's line only when set.

### 3.7 What stays the same

[code]
- Every other reader and module keeps its bytes (switch off), the CART
  lease reader among them.
- In this reader, every pool that ends in RAM takes today's path: the
  rule is tried only where `span()` fails.
- The independent read's note 3: `native_cold_discovery.inc` and
  `native_game_window()` use the raw R4. For the five, R4 + R5 =
  `0D000000`, so `kui_native_game_stack_high()` passes its span and
  gives R4, 32 bytes below the pool: conservative. The stage cannot
  discover family 5 or 1.01 itself, so cold discovery does not reach
  them. Neither needs a change.
- `kui_native_owner_stack_ok()` takes the IP window first; the five
  call with SP `8C00F3A0` to `8C00F3D0`, inside it [program]. The top
  window's pool test is not reached.
- `native_budget_prepare()`: family 7 takes the empty plan, as round 2.
- Virtual VMU On: refused on this route, as round 2.
- K-UI's finder, menus, start-up, branding and the updater do not change.

### 3.8 The lease, the stage window and the read-ahead layout

[program, count, code]
- **The lease** is 0x47000 bytes with a 32-byte header at the pool's
  bottom. The stage's three calls land as designed in all five: the
  lease payloads at `8CAF7D80` (583), `8C3041E0` (940), `8C397F00`
  (941), `8C7C7800` (1107), `8C1E2E00` (1315). Each ends well below
  `8CE00000`, so none meets the stage's window. The quarter rule passes
  with room: the smallest pool is Incoming's, 5,276,352 bytes; a quarter
  is 1,319,088, against 290,848 for the lease and its header.
- **The game's requests** get the same addresses with the lease as
  without it, in every request the model reaches [count:
  `model-runs.txt`]. Free bytes after them, with the lease: 1,753,664
  (583), 5,107,136 (940), 7,768,704 (941), 5,579,360 (1107), 5,689,856
  (1315) [count: `free.txt`]. Incoming's room is the smallest; step 0
  looks further.
- **The stage's window.** The stage runs from `8CE00000` to `8CED6288`
  (round 2), with its stack below `8CFF0000`. All five pools cover it,
  as 169 of today's 175 admitted pools do; 161 of them end at
  `8D000000` [count: round 2's `check6-route-new.jsonl`, through this
  spec's `admitted.txt`]. The stage only
  has to last until its hook returns. None of the five writes
  `0CE00000` to `0CFF0000` before its heap call [program, count:
  `free.txt`]. K-UI's stage-window rule checks only the lease at the
  pool's bottom, and passes for all five.
- **The read-ahead layout** is inside the lease: its slots and the 32
  KiB ring keep their geometry and their place at the bottom. Nothing of
  the reader lies in the pool's last unit.
- **The first 32 bytes of RAM.** The reader keeps nothing there. In its
  sources `8C000000` appears as a range start (RAM bounds, a cache
  write-back) and as the GBR value it hands the game, as the boot ROM
  does [code]. The SCI reader's low resident is at `8C004000`; in the
  model the five did not write it before or after the heap call
  [program, count].

### 3.9 What each program needs beyond round 2

| Program | Table route (round 2's 3.1) | Family 5 and layout | Exit rule 21 | After this round |
|---|---|---|---|---|
| 583 Incoming | unrolled, **plain** handler (no routine rule needed) | passes; wrapper A | plain scan | READY |
| 940 Puyo Puyo 4 | unrolled, nesting, syInt 1.02/1.03's routine | passes; wrapper **B** | plain scan | READY |
| 941 Puyo Puyo 4 | the same | passes; wrapper **B** | plain scan | READY |
| 1107 Seventh Cross | the same | passes; wrapper **B** | **island proof** (a literal-pool word at `8C10CC84` decodes as a `BSR` into the first exit's window) | READY |
| 1315 Tetris 4D | the same | passes; wrapper **B** | **island proof** (words reach the submit window `8C02C790` and release's window) | READY |

[count: round 2's checks 2, 2b, 3 and 5; the study's 5 and 6]
- None of the five needs a rule round 2 did not build. The span is the
  only gate they fail today [count: round 2's check 6 log lines].
- **None of the five stays refused** after the tolerance, on the host
  [inference; check 4 confirms].
- What is new on a console, though built: Incoming is the first pd 1.07
  program on the plain handler with the unrolled table (PenPen took the
  nesting one). Four of the five have wrapper version B, which adds a
  write `A05F6920 |= 0x3000` after its call (PenPen has A). Seventh
  Cross and Tetris 4D are the first rule-21 programs whose exits pass by
  the island proof. 1107 and 1315 also log "Native reader: data-word
  proof", as today.
- **Still refused, of the ten:** Godzilla Generations (its call goes
  through a wrapper's tail jump) and Monaco GP RS2 (its call uses
  registers set before the window): round 4. Dream Passport, outside the
  ten, stays refused at its driver.

### 3.10 What a refusal does

- Every refusal before launch keeps today's sentence. The log names the
  check: "ends past main RAM" stays the line for a family-7 pool past
  RAM that the tolerance does not cover (no bit 27, the withdraw value
  0, or another end).
- A stage refusal is a page, as today: page 2 when the record does not
  replay, page 4 with the pool's begin when the hook's placement or
  identity fails.
- A worker refusal of a game's release stops with FAULT 0x30, AT the
  freed payload, as today.

### 3.11 Room

- **The stage:** three span sites with the family test, about +0.1 to
  0.3 KB of 171,384 bytes below `8CF00000` (stage end `8CED6288`)
  [estimate].
- **The worker:** the shared identity, two compares in the release
  check's body: about +0.05 to 0.2 KB of 3,684 free [estimate].
- **Stop rule:** if the stage grows by more than 1 KiB, or the worker by
  more than 512 bytes, stop and ask before going on.
- **K-UI:** the helper, the flag, the overlap arm and one log line:
  about +0.1 to 0.3 KB [estimate].

## 4. Commits

One behaviour change, in two source commits delivered only together,
then a record, as round 2:
1. **The reader's side:** 3.3's switch, bit and recipe flag; 3.5; 3.6;
   with host tests. Nothing admits a new pool yet: the base K-UI still
   refuses the five.
2. **K-UI's side:** 3.4, with host tests.
3. **The reader-inputs record** (`config/distribution.json`), after the
   comparisons. No source change.

Then step 0's and the build's evidence, and the delivery record, in
docs-only commits, and `docs/gui-lines.json`'s `installed` when it is
delivered.

## 5. Checks for the build

These and no more. No mutation testing. The originals are read in place.

**Step 0, the deeper memory check** (host only, before commit 1;
original-backed model). This spec's model
(`evidence/cdda-early-sdk-pd107-round-3-spec/`) reaches 3 to 12 requests
per program and no title screen. Extend it as the PenPen memory check
did: `EMU_FS` stand-ins for each game's file system and `EMU_SKIP` for
its set-up, run to the first branch on file data or the title screen,
with and without the 0x47000 lease, with `EMU_TOPWATCH`. Incoming first:
it has the least room.
- Report per program: the requests reached, same address with and
  without the lease, free bytes with the lease, any access to the top
  unit (address, program counter, step).
- **Stop rule:** a request that fails or moves only with the lease: stop
  and ask ([lease-starves-pool.md](lease-starves-pool.md)); that program
  does not go in this round.
- A top-unit access is the game's own, on a plain boot too: record it
  and go on.
- If the model cannot get further in a program within about an hour's
  work, record where it stops and go on.

1. **The base.** `372697beaff9` rebuilt by round 2's `build.sh new` in a
   clean worktree at `3ec361b0` has its recorded bytes
   (`df4e520a…d65dbba5`). K-UI `3ec361b0fabb` rebuilt by
   [docs/gui-lines.md](gui-lines.md)'s recipe at `3ec361b0` has its
   recorded bytes (`79bbe379…a1a14d24`).
2. **Switch off.** The new source without `TOY_PD107_RAM_END` (label
   `372697beaff9`) rebuilds byte-identical to `372697beaff9`. This is
   the deciding check. Beside it, preprocessed without the switch,
   `vmu_native_heap.c` and `vmu_native_stage_placement.c` equal
   `3ec361b0`'s (whitespace aside). (The stage also includes K-UI's
   header, whose new helper it never calls; its text may differ there.)
3. **Host cases** (authored models; named cases, no sweep), with the
   switch on and off:
   - `tests/test_vmu_native_heap_bottom.c` (or its pd 1.07 state in
     `Makefile.vmu-heap-test`), on a 1.01 pool with Incoming's numbers
     (R4 + 32 = `8CAF7D60`, R5 = `5082C0`): `bottom_fresh`, the
     placeholder, the lease, ready and `lease_valid` all pass with the
     switch; refused without it. The test's read callback fails the case
     on any address at or above `0D000000`.
   - Refused with the switch: the same pool shifted to end at
     `0D000040`; a pool ending at `0D000020` that is not 32-byte
     aligned; the same `0D000020` pool under families 1, 3 and 5
     (`TAIL32`, `DIRECT32`, 2.01). A 1.01 pool ending in RAM: the same
     answer as without the switch.
   - `tests/test_vmu_native_stage_placement.c`:
     `kui_vmu_native_stage_bottom_allocation_safe()` with the same
     cases; `kui_vmu_native_stage_allocation_safe()` (tail) refuses the
     `0D000020` pool with the switch on.
   - `tests/test_vmu_native_lifetime_prepared.c` on that pool: a release
     of the top block (header `8CFFC000`, 0x201 units, ending at
     `0D000020`) is admitted; a free one-unit node at `8D000000`, and the
     release of payload `8D000020`, are refused; no read at or above
     `0D000000`.
   - `tests/native_heap_restart/free_differential.c` passes with the
     switch on and off.
   - `tests/test_games_native_cache.c`: a family-7 record with R4 + R5 =
     `0D000000` is admitted with bits 28 and 27 and the withdraw value
     1, with the new log line; refused with today's line without bit
     27, with the withdraw value 0, with Virtual VMU On, and for a
     family-7 pool ending at `0D000040`; refused as an overlap when such
     a pool meets the program.
   - `tests/run_native_exit_rules.sh`: its seven states pass, and an
     eighth with the new switch.
4. **The launch check over the 426** (original-backed, production code;
   round 2's check 6 harness: `route426.sh`, `route426.c`,
   `check6_compare.py`, with this round's switches). Base K-UI
   `3ec361b0` against the new, with the admission on the packaged
   reader's bytes:
   - exactly 583, 940, 941, 1107 and 1315 go from UNSUPPORTED to READY
     (driver 5, heap 7/4, exit 21, replayed, stored), each with the new
     log line;
   - every other row equal, apart from the module word (`0xF00003FF` to
     `0xF80003FF`): 868 to 870 as before; Dream Passport, Godzilla and
     Monaco refused as before. READY goes from 175 to 180;
   - K-UI's production admission of the CART title route on
     `be05b52800ec`'s actual bytes passes as in round 2 (140 cases).
5. **Other modules** keep their bytes (round 2's `check8.sh`): the
   installed and test dual readers, the physical root, the 24 Windows CE
   recipes, and the CART lease reader rebuilt at the new commit equal to
   `be05b52800ec`'s packaged bytes.
6. **VGA and the catalog.** `make test-game-vga`;
   `tools/check_native_test_vga.py` on the new reader: the handoff, the
   catalog and the packaged boot stage (AGENTS.md).
7. **The witness test's pins**, as round 2's check 10 read them.
8. **Room** within 3.11's stop rule.

One independent read of the two source commits.

## 6. Delivery

A manual-copy ZIP, named in America/Chicago time with both builds:
`KUI-CD-Music-pd107r3-<DDMMMYYYY>-<HHMM>-CST-<K-UI build>-<reader build>.zip`.
It holds:
- `KUI/boot.kui` and `KUI/runtime.kui`, the new K-UI, identical;
- `KUI/apps/games/retail-native-cdda.kui`, the new reader;
- `KUI/SURVEY/STREAM.TXT`, blank (100 slots, a new ID);
- `CONTROL/KUI/boot.kui`, `CONTROL/KUI/runtime.kui` and
  `CONTROL/KUI/apps/games/retail-native-cdda.kui`: the accepted builds,
  to go back (K-UI `3ec361b0fabb`, reader `372697beaff9`);
- `README.txt`, `INVENTORY.json`, `SHA256SUMS.txt`.

Not in it: KUPs, banks, selection records, settings, cards, saves,
games, other modules (the CART lease reader stays on the card). The
README's first step: confirm that the Diagnostics page's first line
names the new K-UI build (no photo). Both halves must be copied. Before
packaging: `runtime_package verify` on the modules, `--verify-gui` of
the K-UI against the staged software, and `check_gui_lines.py`, as
round 2. Record the K-UI as `installed` in `docs/gui-lines.json`.

## 7. The console round

Background loading New (X), CD music On, Virtual VMU Off; a cold CD boot
from the copied root before each disc (not Restart K-UI). Bring back
`KUI/SURVEY/STREAM.TXT`.

| Run | Disc | Before | Look for |
|---|---|---|---|
| 1 | Incoming (J) | K-UI refused it | The game starts and the pad works; music in play, a few minutes, into a mission if it can. The plain handler's first pd 1.07 run |
| 2 | Puyo Puyo 4 (J), the pressing at hand | Refused | The same, into a match |
| 3 | The other Puyo Puyo 4 pressing, if at hand | Refused | The same |
| 4 | Seventh Cross (J) | Refused | The same; where the console goes at the end (exits by the island proof) |
| 5 | Tetris 4D (J) | Refused | The same, into a game (its two tracks) |
| C1 | PenPen TriIcelon (J), the pressing at hand | Plays (round 2) | As in round 2 |
| C2 | POD SpeedZone (US) | Plays | As before |

- **Why C1:** the changed span rule and release check sit on PenPen's
  path (family 7, a pool inside RAM). If one of the five stops and
  PenPen plays, the stop is in the tolerance's own arm or in that game.
- **Why C2:** the release check's two new bounds run on every game's
  release on this reader, and the reader is a new build. POD SpeedZone
  is an ordinary CD music game on another allocator (heap family 1)
  whose pool ends exactly at `8D000000` (`8C498580` + 11,958,912
  [count: `admitted.txt`]): the tolerance must leave it as it is.
- Not run: Wetrix+, KOF, Toy Commander, CART and Super Speed Racing.
  Host check 4 shows their routes and records unchanged; C2 stands for
  the new reader build on an ordinary game; CART and Super Speed Racing
  keep their reader's bytes (check 5).
- STREAM.TXT's CRC-32 settles which program ran (section 2).
- End each run as in earlier rounds and note where the console goes.

**The decision it answers:** does a syMalloc 1.01 pool whose last unit
lies past RAM hold in play with the CD music reader beside the game: the
lease at the bottom, the stage gone, the game owning its top block? If
yes, round 4 (Godzilla and Monaco) is next.

**Expected** [inference]: the five start and the pad works. Whether the
music is heard depends on each game's sound driver, which the study did
not read. The controls as before.

| Result | Meaning | Next |
|---|---|---|
| K-UI's refusal text before the bootstrap | No record admitted | Check the Diagnostics line and that the new reader is in place; then K-UI's log ("ends past main RAM" means the bit or the withdraw value) |
| "NO MATCHING NATIVE CACHE - SCANNING", then page 2 | The stage's replay refused the record: 3.5's site 3 | Check the reader in place (STREAM.TXT names it); then 3.5 |
| Page 4 with the pool's begin (R4 + 32) | The hook's placement or identity: 3.5's sites 1 to 3 | Diagnose 3.5 |
| Page 6 with 62 | The bottom transaction's ready or lease check | Diagnose 3.5 with the page's values |
| Page 10 with 6 or 7 | The table route (round 2's 3.1); for Incoming, the plain handler on the unrolled table | Stop; as round 2's table |
| Page 9 with 3 | The window check (round 2's 3.7) | As round 2 |
| A page from the transfer checks at the first controller read | Family 5's layout; wrapper B is new on a console | The page's code names the check |
| FAULT 0x30 during play | The release check refused a game's release (3.6); AT names the freed payload | Diagnose 3.6 with the report's values |
| A hang with no page | A lease that starves the game (step 0's numbers); or the game's top block over the first 32 bytes of RAM | [lease-starves-pool.md](lease-starves-pool.md) first; then the same disc with Background loading Off: if it fails there too, it is the game's own |
| The Dreamcast menu where K-UI is expected | The exit pair's hook; for 1107 and 1315 the island proof | Diagnose round 2's 3.5 |
| A control differs | The changed shared lines reached it | Stop. Run it on `CONTROL/` |

## 8. The estimate

- **This round:** step 0, one build and one console round; 0 or 1 fix
  round [estimate]. The change is small and the five pass every other
  gate on the host; the new things on the console are listed in 3.9.
- **Playable with CD music On after the round:** 5 more programs (4
  games, Puyo Puyo 4 in two pressings) if it holds; 8 of the 10 pd 1.07
  programs with round 2 [estimate].
- **After it** [design]: round 4, Godzilla's wrapper form and Monaco's
  row, with D2 for family 5: +2, a small study first. Then the pd 1.07
  work is done, if each round holds.

## 9. Model and effort

"The build model" is the one the owner uses for builds; "the strongest
model" is the one the owner keeps for hard work (AGENTS.md).

| Step | Model and effort | Ultracode |
|---|---|---|
| Step 0, the deeper memory check | The build model, high | off |
| The build from this spec (commits 1 to 3, checks 1 to 8) | The build model, high | off |
| The one independent read | The build model, high, as a separate agent | off |
| Packaging and records | medium | off |
| Reading a console result that is as expected | medium | off |
| Diagnosing a result that is not | The strongest model at max effort. That uses the owner's limited usage of it: ask the owner first | off |
| Round 4's study (Godzilla, Monaco) | The build model at max effort; the strongest model only with the owner's go-ahead | off |

## 10. Not established

- Nothing here was built or run on a console.
- Whether any of the five writes the last 16 or 32 bytes of its top
  block, and so the first 32 bytes of RAM. The model saw no access up to
  where its runs end; no run reached a title screen.
- What the boot ROM leaves in `8C000000` to `8C00001F`, and whether any
  of the five relies on it. After K-UI, those bytes may differ from a
  plain boot's.
- That the console mirrors `0D000000` onto `0C000000`. The model assumes
  it; on a plain boot the five meet whatever the console does there.
- Requests after where the model stops: menus, play and their loads.
  Incoming has the least room (1.75 MB with the lease after three
  requests). Step 0 looks further; it may not reach play.
- Requests sized from file data, and pool calls through pointers the
  model did not reach.
- Whether any of the five calls allocate(0) while the free block it
  takes from reaches the pool's end. That one-unit block would sit at
  `8D000000`; the worker's lease checks would refuse it, as the shared
  core's walk does today (3.6). The model saw no allocate(0).
- How the plain handler on the unrolled table, wrapper version B and the
  island-proof exits behave on a console. Each passes on the host.
- Whether the CD music reader plays these five games' sound drivers.
- What the console does at each game's exit.
- The room figures are estimates.

## 11. Working names

- The tolerance: a family-7 pool ending exactly at `0D000020`
  (R4 + R5 = `0D000000`).
- Capability bit 27: `KUI_NATIVE_PD107_RAM_END_BIT 0x08000000`; word
  `0xF80003FF`.
- Switches: `KUI_NATIVE_PD107_RAM_END` (reader),
  `KUI_NATIVE_PD107_RAM_END_ALLOWED` (K-UI's withdraw value); recipe
  flag `TOY_PD107_RAM_END`.
- Helpers: `kui_native_pd107_ram_end_allowed()`,
  `kui_vmu_native_pool_ram_end()`, `KUI_VMU_NATIVE_HEAP_RAM_END_POOL()`.
- The log line: "Native reader: SDK pool %08X+%u ends 32 bytes past main
  RAM (1.01's last unit)".
