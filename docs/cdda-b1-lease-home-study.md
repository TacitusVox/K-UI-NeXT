<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Study: a home for the CD music reader's lease outside the game's pool (triage group B1)

Written 19 December 2026, about 13:40 CST. **Docs only. Nothing built,
nothing delivered, no console run asked.** The owner approved this study at
max effort. It ran on the session model, not the strongest model. No
independent review. The evidence is in
[`evidence/cdda-b1-lease-home-study/`](evidence/cdda-b1-lease-home-study/README.md).

> **Update, 24 December:** the build has
> [its own spec](cdda-b1-build-spec.md). Its section 3 corrects this study:
> TrickStyle moves its stack before the hook; the racers' soft reset does
> not repeat the hooked call and Fire Pro Wrestling D's does; Fire Pro's
> exit family is 13 with layout rule D1.

The question: can the CD music reader's lease, and whatever else it keeps
resident, live somewhere other than the bottom of the game's SDK pool, so
that the 13 soundtrack discs of group B1
([cdda-per-game-triage.md](cdda-per-game-triage.md), section 3) play with
CD music On (Background New)? Rogue Spear (EU) was added as a 14th disc
with its own row (section 8).

Tags:
- [code]: this repository at `c70cc7c6`, or one reading of a game's own
  program (said so);
- [count]: a host count from this study's runs;
- [record]: an earlier document;
- [console]: the owner's runs;
- [inference]; [estimate]; [design]: a choice made here.

Two notes on names:
- **"B1" here is the triage's group B1.** It is not design B1 of
  [cdda-sakatsuku-option-b.md](cdda-sakatsuku-option-b.md), the stage's
  live limit (`TOY_STAGE_LIVE_LIMIT`). This study does not use that one.
- **"Pull Shutokou out" (the owner, 19 December) is not about B1.** It
  pulled the Shutokou Battle *trial* disc (corpus 1146, 6107134 V1.002,
  CRC-32 `8001924A`) from the early SDK leftovers round. Its twin start-up
  row was turned off in `f38348df` [record: `7139fcba`]. The retail
  Shutokou Battle (1147, T30801M) is B1's, and it stays in.

## Owner decisions (read first)

1. **Approve the RAM-map round, with CD music Off** (section 6). Nine
   programs are needed: Shutokou Battle (J), Tokyo Xtreme Racer (U), Deep
   Fighter T17704D 05 and T17705N, TrickStyle (E) and (U), Test Drive
   V-Rally (U), V-Rally 2 EE (E) and Fire Pro Wrestling D (J). Four are
   optional: Tokyo Highway Challenge (E), Deep Fighter T17704D 09 and
   T17704D 18 (each a near copy of one measured), and Virtual-On (J), the
   lowest yield. Without them, those rows rest on a sibling's map
   [inference], or are left out.
2. **The map build.** Reuse the 7 December build `51494846b661` if
   today's K-UI admits it (step 0). If it does not, a rebuild at current
   source drops the same two stop-page rows (FN CMD, LBA COUNT DEST). The
   owner allowed that for the 7 December build only, so it needs the
   owner's OK again.
3. **One kind of home for all: K-UI's arena (kind 3).** The whole lease,
   pinned to each exact program, at an address a console RAM map showed
   unwritten. For the three Tokyo Xtreme Racer programs and Virtual-On,
   which have an SDK pool, this puts an arena beside a live pool. That is
   new (section 5).
4. **The arena rule pass.** Virtual-On and Fire Pro Wrestling D need a new
   pass in K-UI (exit rules on the arena path). In the first B1 build, or
   later, with those two left out at first?
5. **The placement rule** (section 6.5). Four or more unwritten pages in a
   row: a row with a guard page. Exactly three: the owner decides. Two:
   only the smaller 0x37000 lease would fit, a new combination, so later.
6. **Rogue Spear is a separate, later round** (section 8). It needs four
   things none of the 13 need.
7. **Controls for the B1 console round, after the build:** one, Re-Volt
   (US) on the standard reader, because K-UI changes. A second only if
   the trial table's form changes.
8. **A soft reset that restarts the Tokyo Xtreme Racer family in place**
   would stop the reader on its own page [code, inference; section 4].
   Accept it as a known limit, or ask for a fix spec after the console
   round shows it.

## In short

- **The list is right** [count]. With the standard reader, K-UI refuses
  all 13 the same way at first and repeat launch, and equal in every
  field to the installed K-UI `3b9385f0698b`'s own run:
  - "SDK pool 448 KiB cannot spare the 284 KiB lease": Shutokou Battle,
    Tokyo Highway Challenge, Tokyo Xtreme Racer;
  - Virtual-On: exit rule 18, layout rule D1, then "SDK pool 63 KiB
    cannot spare the 284 KiB lease";
  - "SDK not recognized; the stage would stop": the other nine. They link
    no SDK allocator, so they have no pool.
- **Yes, the lease can live elsewhere.** K-UI and the CD music reader's
  stage already carry the mechanism: the reviewed RAM arena (kind 3) of
  The House of the Dead 2 [code]. The arena is the whole lease, 290,816
  bytes. The stage installs it at the game's one call into the SDK's
  hardware init. That call passes K-UI's borrowed-call rules in all 13
  programs [count].
- **What is missing is the address.** Nothing in the programs proves RAM
  is free. Each candidate home rests on a console RAM map (section 3).
  The CD music reader has never run on an arena [record].
- **The first step is a RAM-map round with CD music Off** (section 6).
  It needs no code change if today's K-UI admits the 7 December map
  build. It is a module-only ZIP, 9 to 13 launches, one each, a photo of
  the stop page at the end of each.
- **Then one build** (section 7): a B1 table of arena rows, a K-UI flag
  that asks for it, a trial reader with the rows, and trial rows. Five
  commits, one change each; only the last routes a disc.
- **Yield** [estimate]: about 3 of 13, range 0 to 10. Every disc rides on
  one new mechanism, so the results are lumpy.
- **Effort**: step 0 and the package at medium; the B1 spec and build at
  high; no step is judged to need the strongest model.

## 1. The list, confirmed [count]

`outputs/route-b1.tsv`: K-UI's production SDK check (`real_route_prod.sh`,
per-object switches, the standard reader `78b9fec622e6`, mask `0x37ff`).
`outputs/route-vs-installed.txt`: the same rows against the installed
K-UI's own run (`std-426.jsonl` at `5a1f8257`): 13 of 13 the same.

| Corpus id | Disc | CD tracks [record: triage] | Today |
|---|---|---:|---|
| 1147 | Shutokou Battle (J) T30801M V1.007 | 17 | POOL_SMALL (448 KiB pool) |
| 1322 | Tokyo Highway Challenge (E) T40201D 50 V1.001 | 17 | POOL_SMALL |
| 1324 | Tokyo Xtreme Racer (U) T40202N V1.001 | 17 | POOL_SMALL |
| 239 | Virtual-On Oratorio Tangram (J) HDR-0040 V1.012 | 54 | rule 18, D1, POOL_SMALL (63 KiB) |
| 226 | Deep Fighter (E) T17704D 05 V1.002 | 16 | UNSUPPORTED |
| 228 | Deep Fighter (E) T17704D 09 V1.002 | 16 | UNSUPPORTED |
| 230 | Deep Fighter (E) T17704D 18 V1.001 | 16 | UNSUPPORTED |
| 232 | Deep Fighter (U) T17705N V1.002 | 16 | UNSUPPORTED |
| 1358 | TrickStyle (E) T-8101D-50 V1.010 | 11 | UNSUPPORTED |
| 1359 | TrickStyle (U) T-8102N V1.000 | 11 | UNSUPPORTED |
| 1314 | Test Drive V-Rally (U) T15110N V1.001 | 6 | UNSUPPORTED |
| 1393 | V-Rally 2 Expert Edition (E) T15105D 50 V0.002 | 6 | UNSUPPORTED |
| 449 | Fire Pro Wrestling D (J) T18805M V1.002 | 46 | UNSUPPORTED |

Programs, sizes, CRC-32s and SHA-256s are in the evidence README.

- **Why the pool route cannot work for the three small pools** [record,
  code]: Tokyo Xtreme Racer asks its 448 KiB pool for 458,480 bytes at
  start-up and stays black once a 284 KiB lease is gone
  ([lease-starves-pool.md](lease-starves-pool.md); the comment on
  `native_cache_pool_small`). A smaller lease cannot help.
- **All 13 can still take the standalone New reader with CD music Off**
  [count: `sci-family.tsv`]: K-UI finds their SDK SCI family. That is
  what the RAM-map round uses.

## 2. What the reader keeps resident

### 2.1 In the lease [code, record]

The CD music reader's lease is `0x47000` bytes
(`include/kui/native_readahead_layout.h`). By part, from its link maps
[record: [cdda-small-lease.md](cdda-small-lease.md), "What the lease holds
today"]:

| Part | Offset in the lease | Bytes |
|---|---|---:|
| Worker (code, constants, data and stack) | `0x00000`–`0x11000` | 69,632 (65,874 used) |
| Map page (the image's map, 160 slots, and the shared state) | `0x11000`–`0x12000` | 4,096 (2,172 + 1,888) |
| Auxiliary's front page | `0x12000`–`0x13000` | 4,096 (1,496 used) |
| Auxiliary (card stream, read-ahead window code, context, stack) | `0x13000`–`0x1a000` | 28,672 |
| Read-ahead buffer, 62 slots of 2,352 | from `0x1a000` | 145,824 |
| Card stream's state | after it | 5,720 |
| Card stream's ring | after it | 32,768 |
| **Total** | | **290,816** |

- **An arena has no header.** A pool lease adds a 32-byte allocator
  header (290,880). An arena lease is begin == payload, the whole arena
  [code: `arena_lease` in `src/core/vmu_native_heap.c`].
- **Nothing in it can be dropped for B1.** The worker, auxiliary, map,
  stream and ring are what the music needs. The read-ahead buffer could go
  (the small-lease design's home 2), but that is a new reader, not a new
  home [record: cdda-small-lease.md].

### 2.2 Outside the lease [code, record]

- **The low residents**, `8C004000`–`8C007E80`, as for every CD music
  game. They have 0 to 32 bytes spare [record]. B1 does not change them.
- **The stage**, at `8CE00000`, only during the load. It installs the
  worker at the game's hook, then the game owns its memory. K-UI keeps
  every lease and arena out of `8CE00000`–`8CF00000`. In
  `a33a7ad36e7e`'s build, the CD music stage's memory ended at `8CED3448`
  [record: [cdda-hook-putback.md](cdda-hook-putback.md)]. Its stack sits
  between `8CFE0000` and `8CFF0000` [code: the leftover clear's bound
  check in `retail_stage.c`].
- **The music's sound ring is in sound RAM**, not main RAM [code:
  `include/kui/toy_pilot_ring.h`].

### 2.3 Where an arena may go [code, design]

- 32-byte aligned, in main RAM, outside the program's image [code:
  `kui_vmu_native_heap_arena_plan`].
- Outside `8CE00000`–`8CF00000` [code: K-UI's stage check for an arena].
- Outside the stage's own image and BSS [code:
  `kui_vmu_native_stage_arena_safe`].
- **Added here:** it ends at or below `8CFE0000` [design]. The stage's
  stack is above that during the load, and the RAM map does not measure
  the last page.
- **Size in map pages.** The RAM map's pages are 128 KiB. The arena is
  2.22 pages, so it needs **three unwritten pages in a row** [code].

## 3. How each disc uses memory, and the candidate homes

From one static reading of each program [code, count:
`outputs/memory-facts.txt`]. **No candidate is proved.** Each says only
that no start-up code allocates there and no code loads an address
there. What a session leaves unwritten needs a console RAM map.

| Disc | Memory, from the program | Candidate homes [inference] | Static evidence |
|---|---|---|---|
| Shutokou Battle (J) 1147 | Own heap, first fit, from the BSS end (`8C241240`) + 32 to `8CDB0000`. Its init writes one 16-byte header at its start, at start-up and at each mode change [code: `8C010438`, `8C011520`]. SDK pool `8CDB0000` + `0x70000`, set up right after the hook. Fixed buffers: `8CE00000`, `8CE20000`–`8CE28000` and `8CEE0000` (inside the stage's window), then `8CF69000`, `8CFA6000`–`8CFAE000`, `8CFD0000`, `8CFD4000`, `8CFE0000`, `8CFE8000`, `8CFF8000` | (a) the own heap's top, `8CD59000`–`8CDA0000`; (b) `8CF00000`–`8CF60000`, between the window and the buffer at `8CF69000` | Weak. The buffer at `8CEE0000` has an unknown size |
| Tokyo Highway Challenge (E) 1322, Tokyo Xtreme Racer (U) 1324 | As 1147. BSS ends `8C22F1E0` / `8C22F180`. Fixed buffers `8CFA9000`–`8CFB1000`; none at `8CFE8000` or `8CFF8000` | As 1147 | Weak |
| Virtual-On (J) 239 | Program to `8C24CC2C`; a region at `8C270000` (two loads; perhaps an overlay). SDK pool `8CCE0020` + 63 KiB. Fixed buffers `8CCD8000`, `8CCF0000` (46 loads), `8CCFB000`, `8CD00000` (10), `8CE00000`, `8CE01000`, `8CFC0000` (12), and uncached `ACF00000`, `ACFBE000`. No allocator found for the 10.5 MiB below `8CCD8000` | None known. Only a map can show three pages below `8CCD8000` | None |
| Deep Fighter ×4: 226, 228, 230, 232 | A block heap from the BSS end (`8C4236A0`, `8C423A00`, `8C4236A0`, `8C4238C0`) + 32 to `8CFFFFE0`, set up before `main`. Its init writes one 16-byte header at the start, nothing else. Best fit, taken from the low end [code, one reading of 226]. No fixed address above the BSS end [count] | (c) the heap's top, `8CF99000`–`8CFE0000`; (d) below the window, `8CDB9000`–`8CE00000` | Weak to medium: the top is the last place such a heap reaches |
| TrickStyle (E) 1358, (U) 1359 | As Deep Fighter. BSS ends `8C235F60` / `8C235000` | (c), (d) | Weak to medium |
| Test Drive V-Rally (U) 1314, V-Rally 2 EE (E) 1393 | Heap from the BSS end (`8C35FA80` / `8C35F360`) + 32 to `8CFFDFE0`. Its bounds are stored after the hook. Its allocation order was not read. No fixed address [count]<br>*Corrected 25 December 2026:* the heap ends at `8CFFE000`. Its order is read now: smallest fit from the low end, "high" requests from the top ([study](cdda-v-rally-study.md)). | (c), (d) | Weak |
| Fire Pro Wrestling D (J) 449 | Heap from `8C2CC0A0` to `8CFFFFE0`. Its init writes a base and a tail header before the hook. One fixed address, `8CB39000`. Allocation order not read | (c), (d) | Weak |

- **(d) is The House of the Dead 2's own arena address**, `8CDB9000`,
  ending where the stage begins [code: `arena_plans`].
- **(b) and (c) lie above the stage's window.** Crazy Taxi 2's reviewed
  fixed arena (kind 2) is at `8CF00000` [code: `fixed_plans`].
- **Most programs also load `ACC00000` once.** Its use was not read.
- **Why the homes are only "weak"** [inference]:
  - The Tokyo Xtreme Racer family's own heap holds about 11.5 MiB. Nothing
    read says how much of it a race or a mode uses.
  - The other nine programs' heaps run to the top of RAM. A home there
    stays free only while the game never needs that much. This is the
    risk the Speed Devils study turned down for its channel 1 top
    [record: [cdda-speed-devils-ram-map.md](cdda-speed-devils-ram-map.md)].
    Here the heap is the program's own allocator, not a channel with a
    fixed role, and its top is the last place it reaches. If it ever
    reaches the arena, it writes the arena's start first. The worker
    checks its own header words there before every transfer and stops on
    its page [code: the arena identity, [native-zr-family.md](native-zr-family.md)].
    So that failure shows a page; it is not silent [inference].

## 4. The hook: the borrowed hardware-init call

### 4.1 Every program has one [count]

Each is a MOV.L/JSR/NOP of a literal that holds the hardware init's
address. Each literal has one consumer, and no word holds the literal's
address. These are K-UI's borrowed-call rules [code: `borrowed_call`].
Also, no BRA or BSR reaches the target [count]. "Callers" is the number
of places that call the routine holding the call (level 1 of
`outputs/start-paths.txt`, an exact count).

| Disc | Load | Literal | Target | Callers |
|---|---|---|---|---|
| 1147 | `8C0102E0` | `8C010384` | `8C09EC70` | 1 |
| 1322 | `8C0102E0` | `8C010384` | `8C09F190` | 1 |
| 1324 | `8C0102E0` | `8C010384` | `8C09F130` | 1 |
| 239, library site | `8C21E0CC` | `8C21E144` | `8C06B628` | 1, on the crt0 path |
| 239, other site | `8C022788` | `8C022808` | `8C06B628` | 2, from a disc and file library |
| 226, 230 | `8C13FF1C` | `8C13FFC8` | `8C186C8C` | 1 |
| 228 | `8C14025C` | `8C140308` | `8C186FCC` | 1 |
| 232 | `8C13FA9C` | `8C13FB48` | `8C186E8C` | 1 |
| 1358 | `8C0BD39C` | `8C0BD448` | `8C10320C` | 1 |
| 1359 | `8C0BC914` | `8C0BC984` | `8C0F852C` | 2 |
| 1314 | `8C0B32A2` | `8C0B3388` | `8C20C484` | 1 |
| 1393 | `8C0B2C72` | `8C0B2D58` | `8C20BE44` | 1 |
| 449 | `8C010DC0` | `8C010E88` | `8C15D2C8` | 1 |

So the nine programs with no SDK allocator still have a hook. It is the
same kind of hook The House of the Dead 2 uses. No new hook kind is
needed.

### 4.2 What happens at the call [code, record]

As for The House of the Dead 2 ([native-zr-family.md](native-zr-family.md);
`native_arm_fixed_call`, `kui_native_fixed_call_hook`):
1. Before the game starts, the stage puts its trampoline in the literal.
2. At the game's call, the trampoline writes the reader's heap hook into
   the literal, then makes the hardware-init call.
3. It then calls the put-back entry with the arena. The hook installs the
   worker into the arena.
4. From then on the worker checks that the literal holds its hook.

### 4.3 A second call through the literal [code, inference]

- The literal then holds the reader's hook, whose state is no longer
  ARMED. The hook takes its repeat path (error 11), and the reader stops
  on its own page [code: `vmu_maple_observe_boot.S`, `.Lrepeat`]. On the
  pool route a second initializer call stops too [record:
  [native-heap-poll-identity.md](native-heap-poll-identity.md), rule 4].
- **The Tokyo Xtreme Racer family** [code, one reading of 1147; count: the
  same chain in all three]:
  - `main` (`8C0104E0`) calls the start-up wrapper at its start
    (`8C0104F0`), and again on a restart path (`8C0107E0`, also reached by
    a BRA from `8C010752`). The wrapper reaches the routine with the hook.
  - The soft-reset buttons (mask `0x0606` at `8C010542`, or `8C01053E` in
    1322 and 1324) lead either to the console menu (`8C010408`, then
    `8C0A0508`) or to that restart.
  - So a soft reset that restarts in place would stop the reader on its
    page [inference]. Which way the game goes is not known.
- **TrickStyle (U)** reaches its routine from two places. Whether both run
  in one session is not known.
- **Virtual-On**: the plan hooks the library site, on the crt0 path. The
  other site has its own literal. Its routine is reached only from a disc
  and file library, perhaps on an error path [inference]. If it runs, it
  runs the hardware init again with nothing hooked. What that does to the
  running worker is not known.

### 4.4 The stage must stay whole until the hook [code, one reading]

- Tokyo Xtreme Racer family: the hook is the start-up routine's first
  call. The own heap and the SDK pool are set up after it, so the pool's
  writes into `8CE00000`–`8CE20000` come after the stage is done.
- Deep Fighter, TrickStyle: the heap is set up before `main`. Its init
  writes one header at the heap's start, below the window, and nothing at
  its end [code, one reading of 226]. The other Deep Fighters' and both
  TrickStyles' inits are the same 28 instructions [count,
  `heapinit-cmp.txt`].
- V-Rally: the heap's bounds are stored after the hook.
- Fire Pro Wrestling D: its heap init writes before the hook, at the
  heap's start and at `8CFFFFE0`. Nothing else before the hook writes the
  window.
- Routines not read were not checked for early writes into the window.

## 5. Designs, ranked

### 5.1 A: one arena per program, from a RAM map (recommended)

The CD music reader's whole lease as a K-UI arena (kind 3), pinned to the
exact program, placed from a console RAM map, hooked at the borrowed
hardware-init call, on its own trial reader.
- **Risk:** medium. **Rounds:** one map round, one build round, likely
  one fix round [estimate].
- **Accepted parts** [record, code]:
  - the arena kind and its proofs: The House of the Dead 2 on the compact
    Background module, console test 7c: the SDK SCI route bound and saves
    worked; one freeze with the card On;
  - the borrowed call and its rules;
  - the trial route and its reader pin (kits C, F, G, H, I and J);
  - the lease's layout, unchanged;
  - the RAM-map method: Speed Devils, 8 December, the card pull gave the
    stop page with its rows [console].
- **New parts:**
  - **The CD music reader on an arena.** Its stage has the code (the
    trampoline calls the put-back entry), but it has never run on a
    console [record: triage].
  - **An arena beside a live SDK pool** (the Tokyo Xtreme Racer family,
    Virtual-On). Today an arena goes only to a program without an
    allocator [code]. The small-lease design proposed this for Sakatsuku
    but it was not built [record: cdda-small-lease.md, home 1].
  - **An arena with rule-family exits** (Virtual-On, Fire Pro Wrestling
    D). K-UI's arena path runs only the first exit pass today [code].
  - **The ask.** K-UI offers B1 arena records only on their own trial
    route, because only the B1 reader can replay them [design].
  - **A kind-3 arena above the stage's window.** Kind 2 has one there
    (Crazy Taxi 2) [code].

### 5.2 A′: the 0x37000 lease as the arena, for two-page homes

- The CART and Expendable readers' smaller lease (`0x37000`, 225,280
  bytes) is accepted on the console [record: R3 merge]. It fits in two
  unwritten pages.
- **New:** that lease as an arena, and K-UI taking the title descriptor
  on a B1 route. Higher risk; one more reader. Only if a map shows
  exactly two pages for a disc worth it.

### 5.3 B: a memory-fit cut (the game's heap made smaller)

- The game's own heap end is lowered and the lease goes in the gap.
- Not accepted on a console. It changes the game's memory, not only the
  reader's. Rogue Spear may need it (section 8). Not for the 13.
  *Corrected 25 December 2026:* for V-Rally and V-Rally 2, two of the 13,
  such a cut is the answer ([study](cdda-v-rally-study.md)).

### 5.4 Rejected

- **C: a smaller lease in the pool.** The Tokyo Xtreme Racer family uses
  all but 272 bytes of its pool at start-up; Virtual-On's pool is 63 KiB;
  the other nine have no pool [record, count].
- **D: another memory** (sound RAM, video RAM). The worker's code and
  data run from main RAM, and both are the game's [inference].

## 6. The first step: a RAM-map round with CD music Off (spec)

No source change, if step 0 passes. One module-only ZIP.

### 6.1 Step 0 (host, medium effort)

1. **Identities.**
   - The installed K-UI is `3b9385f0698b` [record: `docs/gui-lines.json`,
     19 December].
   - The installed standalone New reader: `116aa23527c4`, payload CRC-32
     `BECA2782` [record: [source-inventory-2026-12-11.md](source-inventory-2026-12-11.md)].
     Confirm that no later delivery replaced it. The ZIP's CONTROL copy is
     that exact file, from its delivered package.
2. **Admission of the map build.** The 7 December harness no longer links
   [count: `outputs/admission-attempt.txt`]. In the round's own evidence
   copy (not in `tests/`), add `static bool games_card_emulation_mode_lease(`
   from `src/apps/games_vmu_card.inc` to the extracted functions, before
   `games_card_emulation_mode(`, for K-UI `0bc8f83d42a4` and later. Run it
   with `--gui 3b9385f0698b` on the map build and on the CONTROL file.
   Both must be admitted on the standalone route, with the same answers.
3. **The track map** [code, record:
   [cdda-yamazaki-roguespear-off-refusal.md](cdda-yamazaki-roguespear-off-refusal.md)].
   - With CD music Off and New (X), K-UI maps the disc for the combined
     module first, then for the standalone. A module with a blank map
     record gets 64 slots (`native_map_capacity.h`). The 7 December
     admission gave the map build 128.
   - A disc needs its track count plus its data tracks' pieces on the
     card.
   - Twelve discs have 50 tracks or fewer in all [count: corpus
     record]. They fit 64 unless their data tracks are badly split.
   - Virtual-On has 58 (54 of them music). It fits 64 only with six
     data pieces or fewer. It may be refused here; it is optional anyway.
   - Report each disc's slots against its need.
4. **The route** [code: `native_cache_standalone`,
   `native_cache_refusal`]. With CD music Off, New (X) and Virtual VMU
   Off, the combined module gives POOL_SMALL (1147, 1322, 1324, 239) or
   UNSUPPORTED (the other nine). Both go on to the standalone, because it
   is installed and the SDK SCI family is found [count: `sci-family.tsv`].
   The corpus record's older route says "dual-seeded" for the three small
   pools. That was K-UI `4d4dcff77494` (20 November), before the quarter
   rule (`6a3aecb1`, 27 November) [record, code]. The admission harness
   checks the module, not each program's route; the route rests on this
   reading of the code.
5. **The K-UI line.** `python3 tools/check_gui_lines.py --installed-has`
   for the installed K-UI. The ZIP brings no K-UI.
6. **If step 2 refuses the map build,** stop and ask the owner (decision
   2). A rebuild is `Makefile.native-standalone-ram-map-low` at current
   source, with its host tests, the VGA checks and step 2 again. High
   effort.

### 6.2 The package

A module-only manual-copy ZIP, named with the CST date and time and the
build:
- `KUI/apps/games/retail-native-standalone.kui`: the map build
  `51494846b661` (74,192 bytes, CRC-32 `1ECE2350`).
- `CONTROL/KUI/apps/games/retail-native-standalone.kui`: the installed
  standalone (step 0.1), to copy back after the run.
- No K-UI, no CD music reader, no other file.
- The README names the Diagnostics line to confirm (K-UI
  `3b9385f0698b`). The owner checks it; no photo of it.

### 6.3 The run sheet

Settings for every launch: Background loading New (X), CD music Off,
Virtual VMU Off, RAM patches Off. A real VMU in port A if the game saves.
Cold boot from the K-UI CD before each game.

For each game, one launch:
1. Before the game, the stage screen must show `RAM MAP TEST - FREE
   PAGES MARKED`. Without it, it is not a map run: stop and note it.
2. Play about 10 to 15 minutes. Cover what the disc offers: the intro,
   the menus, each main mode once, the biggest track, level or match you
   can reach, and a save and load if the game has them.
3. Start a load (a race, a level, a match). While it loads, take the SD
   card out.
4. The reader should show GD STOP with a `RAM` row (and a `LOW` row, not
   used here). Photograph the whole page. If nothing shows within about
   30 seconds, note that.
5. Power off. Put the card back.

- **Order:** 1147, 1324, 226, 232, 1358, 1359, 1314, 1393, 449. Then the
  optional ones the owner chose: 1322, 228, 230, 239.
- **Do not end with a soft reset.** The Tokyo Xtreme Racer family may
  restart in place, and then no page shows.
- **No control** [design]. The round changes only the standalone file,
  for this run. The map build is the one Speed Devils used. Step 0 checks
  its admission.
- After the last game, copy the CONTROL file back.

### 6.4 What to bring back

- The photo of each stop page.
- For each game: what was played, and whether the RAM MAP line showed.
- Any game K-UI would not start, with its message.

### 6.5 How to read the result

Decode each `RAM` row with `tools/decode_native_ram_map.py`. List each
run of unwritten pages that lies outside `8CE00000`–`8CF00000` and ends
at or below `8CFE0000`.

| Unwritten pages in a row | Next |
|---|---|
| 4 or more | A B1 row. The arena goes at the top of the run; the pages below it are a guard. Where the run holds a candidate from section 3, prefer it |
| 3 | The arena fits with no guard page. The owner decides: a row, or not yet |
| 2 | Only the 0x37000 lease fits (design A′, a new combination). Later, if at all |
| Fewer | No home. CD music Off stays; K-UI's refusal stays as it is |
| No page shown | No rows from this run |

- **A sibling not measured** (1322, 228, 230) takes its sibling's row
  only if the owner accepts that inference.
- **The map keeps the deepest point of the whole session.** A scene not
  played may write more [record: Speed Devils].

### 6.6 Not measured by this round

- Scenes and modes not played.
- Whether a game uses more memory with CD music On than Off. The map is
  taken with Off.
- The stage's pages (`8CE00000` up to the stage's end) and the last page.
- Virtual-On, if the track map refuses it.

## 7. The B1 build, after the map (outline spec)

This is the shape. The exact rows come from the map. The full spec is
written then, at high effort.

### 7.1 Baseline

- K-UI: the installed `3b9385f0698b`'s source, or the branch head then,
  after `check_gui_lines.py`.
- The reader: the standard recipe (`78b9fec622e6`:
  `evidence/cdda-stream-ports-round-1/build.sh` with the E1b line,
  `TOY_EXIT_J=1`, `TOY_R3_ROWS=1`).

### 7.2 Commits (one behaviour each; docs and evidence apart)

1. **The table** (no behaviour change). In `src/core/vmu_native_heap.c`
   and `include/kui/vmu_native_heap.h`, under a new switch
   `KUI_NATIVE_B1_ARENA` (default 0):
   - `b1_arena_plans[]`, `struct fixed_plan` rows: image bytes, SHA-256,
     load, call, literal, raw target (`8Cxxxxxx`, the literal's own
     value), arena begin, `0x47000`. One row per disc with a home.
   - `kui_vmu_native_heap_b1_arena_plan()`: the checks of
     `kui_vmu_native_heap_arena_plan()`, over that table.
   - A host test on the owner's programs, read in place, in the form of
     `native-heap-arena-host-tests` with `HOTD2_STARTUP`.
2. **The B1 reader.** `TOY_B1_ARENA=1` in `Makefile.vmu-native-toy-suite`
   adds `-DKUI_NATIVE_B1_ARENA=1` to every stage object that compiles
   `vmu_native_heap.c` or `vmu_native_heap_probe_stage.c`. In
   `native_arena_plan_bind()`, when the plain plan misses, the switch
   tries the B1 plan. The reader is the standard recipe plus
   `TOY_B1_ARENA=1`. It publishes the standard word, `0xFFA407FF`: all 32
   bits are in use, so K-UI pins it by its trial row, not by a bit [code].
   The stage's cold path stays as it is: K-UI starts a trial only with a
   READY record [code: `games_retail.c`, "C-L trial SDK check
   incomplete"], so the B1 reader always replays one.
3. **K-UI asks for a B1 arena** (no behaviour change until commit 5).
   - A resolution flag `KUI_VMU_NATIVE_RESOLUTION_B1_ARENA`, not a rule
     bit, taken off first like the other flags (`0x02000000` if still
     free).
   - With the flag, the resolution builder tries the B1 plan before heap
     discovery. On a match it returns the arena record (driver, layout,
     plan, exits by the submit window alone). On a miss it goes on as
     today. So the Tokyo Xtreme Racer family and Virtual-On take the
     arena though they have a pool.
4. **The arena rule pass** (if the owner takes decision 4 now). Only with
   the flag: on the arena path, when the first exit pass fails and rule
   bits are given, the second pass with the submit window alone, as on
   the pool path, and never for the deferred controller start-up form.
5. **The route.**
   - `games_cdda_trials.inc`: `trial_b1`
     (`0:/KUI/apps/games/retail-native-cdda-b1.kui`, its build, bytes and
     CRC-32), and one trial row per disc with a home: product, version and
     region from the corpus record; size, CRC-32 and SHA-256 from the
     evidence.
   - `games_retail.c`: when the trial's reader is `trial_b1`, set
     `native_cache_b1_route`. Clear it where the CART and Expendable flags
     are cleared.
   - The builder's rules word adds the flag when that route is set.
   - The repeat key adds "B1 arena route 1".

### 7.3 Host checks

1. **Reader bytes.** With the switch off, the standard recipe gives
   `78b9fec622e6` byte for byte. Expendable `1ad3ccc4bb61` and CART
   `be05b52800ec` likewise. The kit files are unchanged. The dual,
   compact and standalone modules set no switch. If
   `config/distribution.json`'s reader-inputs hash moves, show every
   accepted reader rebuilds to its delivered bytes.
2. **The B1 reader against the standard**, built with the same label:
   only `stage.bin` differs. Otherwise stop and report.
3. **The stage object switch check.** `make -n` for the B1 reader: every
   object that compiles those two files carries the switch. Kit L failed
   on one object that missed a switch [record].
4. **The stage on each B1 record.** The arena route test
   (`tests/test_vmu_native_arena_route.c`'s form) with the CD music
   stage's switches and the B1 table, on each owner's program read in
   place: extent, driver and digest, plan, placement with the linked
   stage's end, lease, exits, the protected spans outside the arena, and
   the replay through `native_arena_plan_bind(true)`. Each arena is also
   checked against the program's own fixed addresses
   (`outputs/memory-facts.txt`).
5. **Step 0 over the 426** (`real_route_prod.sh`, the new make log):
   - the standard reader: every row equal to the installed K-UI's;
   - routed (kit readers for their rows, B1 for its rows): only the B1
     programs move, to READY.
6. **The launcher path with the packaged files.**
   `evidence/cdda-cl-batch2-failure/trial_route.py` over every trial row,
   with the packaged B1 file at its card path: run A stops at the SHA-256
   pin; run B prepares and stages the B1 reader; run C refuses another
   file at its path. The earlier rows answer as before.
7. **VGA.** After merging current Main, `make test-game-vga`, and
   `tools/check_native_test_vga.py` on the B1 reader.
8. **K-UI.** Only the route, cache and label objects differ.
   `verify-gui`, `make test-shared-game-launch`,
   `tests/test_games_native_witness.py` and `python3
   tools/check_gui_lines.py` pass. The K-UI is recorded `installed` on
   delivery.

### 7.4 The console round

One launch per disc with a row. Background New (X), CD music On, Virtual
VMU Off, RAM patches Off.

| Look for | Why |
|---|---|
| The stage line `RAM ARENA LEASE FROM REVIEWED RAM MAP` | The arena route ran |
| Music in the menus and in play, through the scenes of the map session | The lease and the game live side by side |
| No stop page | The arena stayed whole |
| Tokyo Xtreme Racer family only, at the end: the soft reset, and what follows | Section 4.3 |

- **Control: one, Re-Volt (US) on the standard reader** [design]. K-UI's
  shared route code changes, so one accepted standard-reader game shows
  the ordinary route still works. A second control (one accepted trial
  kit game) only if the trial table's form changes.
- Bring back `launch-timing.txt` and `KUI/SURVEY/STREAM.TXT`.

| Result | Reading |
|---|---|
| Music, no stop | Accept the row |
| A reader page naming a check | A diagnosis at high |
| Error 11 after a soft reset | Section 4.3: a known limit; a fix needs its own spec |
| A stop or freeze with no page | A diagnosis at max (the session model). The map may have missed a scene |
| Black before the game | The bind or the route: check the route line and the reader build |

## 8. Rogue Spear (EU), the 14th disc

Disc T45002D-05 V1.001: 98 tracks, 94 of them CD audio. The launcher
`1ST_READ.BIN` (169,120 bytes, CRC-32 `6FD4BAEC`) hands over to
`RELEASE.BIN` (3,215,524 bytes, CRC-32 `CDA7D79C`) by Unreal Tournament's
method [record]. With CD music On, the copy lands on the launcher's lease
and the console reboots [console, record: kit D diagnosis].

The A1 spec (`c68496fc`) stopped here [record:
[cdda-a1-direct-start-spec.md](cdda-a1-direct-start-spec.md), on the
branch head]:
- K-UI refuses `RELEASE.BIN` on every CD music reader: "SDK not
  recognized". The program carries no `syMalloc` library, so K-UI finds
  no allocator and no start-up call.
- Its direct-start row and trial pairing are designed there, not built.
- It recommended folding Rogue Spear into B1 as a later title, not the
  first.

**What its program shows** [code, one reading; count]:
- The image runs `8C010000`–`8C3210A4`; its BSS ends at `8C3D94E0`.
- Its heap starts after the BSS and grows by `sbrk` up to the end of RAM.
  When it runs short, `sbrk` calls low-memory handlers that seem to shrink
  the game's caches [inference] (`outputs/rs-heap.txt`).
- So the game is built to use all free RAM. A home exists only if it
  never grows that far, and only a map of `RELEASE.BIN` itself can show
  that.
- Its borrowed call passes K-UI's rules: `8C212A98`, literal `8C212BAC`,
  target `8C2F90A4`. `main` calls its routine from one of two
  alternatives (if/else).
- Its exits on an arena need the rule bits (family 20).
- So B1's arena is the mechanism that could make `RELEASE.BIN` admissible
  at all [inference].

**What it needs that none of the 13 need:**
1. **The direct start of `RELEASE.BIN`**, and its trial row's pairing
   (the launcher's size check against the target's). Today the trial
   route sends the launcher to kit D.
2. **A bigger track map.** About 212 slots: 98 tracks plus 114 pieces
   [record]. The standard reader has 160; kit D's has 224. So its B1
   reader is kit D's map plus the B1 table, or a B1 reader with 224 slots.
3. **A map route of its own.** With CD music Off and New (X), K-UI
   refuses it at the 64-slot map [record:
   [cdda-yamazaki-roguespear-off-refusal.md](cdda-yamazaki-roguespear-off-refusal.md)].
   Even past that, the launcher stages `RELEASE.BIN` just below
   `8CFE0000` before its copy [record: A1 spec], so a map of a launcher
   session would show the top 3 MiB written [inference]. A map of
   `RELEASE.BIN` needs a module with more slots and the direct start, or
   another route.
4. **Possibly design B** (a memory-fit cut), if its map shows no free
   pages, since its heap is meant to fill RAM.

It shares the arena table and the rule pass with the 13 (the rule pass
with Virtual-On and Fire Pro Wrestling D). **Verdict: not in this round.**
Its round comes after B1's first build is accepted: a map route for
`RELEASE.BIN`, then its direct-start row, trial pairing and arena row
together. Yield about 0.1 [estimate].

*Corrected 25 December 2026:* no map of `RELEASE.BIN` and no map route are
needed, because the start of the game's memory can be moved. The top of RAM
is no place for the reader. The odds of 0.1 are out of date: the menus with
music about 0.7 once round B1's form has worked, and a mission with music
about 0.4 [estimate] ([study](cdda-rogue-spear-study.md)).

## 9. Yield per disc [estimate]

| Disc | Odds | Why |
|---|---:|---|
| Shutokou Battle, Tokyo Highway Challenge, Tokyo Xtreme Racer | 0.25 each | Two candidate homes; the restart in place; they rise and fall together |
| Deep Fighter ×4 | 0.28 each | A heap whose top is used last; no fixed buffers |
| TrickStyle ×2 | 0.3 each | As Deep Fighter |
| Test Drive V-Rally, V-Rally 2 EE | 0.25 each | Allocation order not read<br>*Corrected 25 December 2026:* it is read now ([study](cdda-v-rally-study.md)). |
| Fire Pro Wrestling D | 0.2 | Needs the arena rule pass and layout D1 |
| Virtual-On | 0.1 | No known home; two hook sites; rules; near the 64-slot map |
| **Total** | **about 3 of 13** | Range 0 to 10 |

- **Lumpy.** The CD music reader's first arena is shared by all. About
  0.7 that it works at its first console round. If it does not, every
  disc waits a fix round.
- **After the map round,** about 6 to 9 discs may show a home of three
  pages or more.
- The triage put B1 at 3 to 8.
- Rogue Spear: about 0.1, in its own later round.

## 10. Not established

- No console run of anything here. The CD music reader has never run on
  an arena. Its later features (late route bind, zero tail, early SDK,
  top stack) have not run with an arena record.
- Whether today's K-UI admits the map build, and how many map slots it
  gives it (step 0).
- Every memory statement past the routines read: one static reading of
  each program, no execution.
- Whether a game writes the stage's window before its hook, beyond the
  routines read.
- Which way the Tokyo Xtreme Racer family's soft reset goes, and what the
  reader then shows.
- Whether TrickStyle (U)'s two callers both run, and what Virtual-On's
  second site does.
- Whether a game uses more memory with CD music On than Off.
- The games' sound RAM use against the reader's sound ring: not checked
  here. It is the same contract as for every CD music game.
- V-Rally's and Fire Pro Wrestling D's allocation order.
  *Corrected 25 December 2026:* V-Rally's is read now
  ([study](cdda-v-rally-study.md)).
- `start_paths.py` past level 1: a heuristic.
- Group B2's seven discs (B1 plus a layout rule each) would reuse this
  machinery. Not looked at.

## 11. Model and effort, per step

| Step | Effort | Ultracode | Why |
|---|---|---|---|
| Map round step 0 (the admission fix and run, slots, identities) | medium | off | step 0 |
| Map round package and README | medium | off | packaging |
| Rebuilding the map build, if step 0 refuses it (owner's OK first) | high | off | a build from an existing recipe |
| Reading the map photos and choosing each arena | medium | off | reading clear results with the decoder |
| The B1 spec | high | off | It extends accepted machinery: the arena, the borrowed call, the trial route. Max only if the owner wants it, since the CD music reader has not run an arena |
| The B1 build and its host checks | high | off | a build from a spec |
| The independent read of the build | high | off | |
| The console result and record | medium | off | recording |
| A stop whose cause the page does not show | max | off | The strongest model only with the owner's go-ahead, after max on the session model |
| Rogue Spear, after A1 | high (its own spec) | off | |
| Commits and evidence copies | low | off | housekeeping |

No step here is judged to need the strongest model.
