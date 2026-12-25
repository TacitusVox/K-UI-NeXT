<!-- SPDX-License-Identifier: GPL-3.0-only -->
# The early SDK: the card-interrupt table and the pd 1.07 and 1.09 controller drivers (study)

Status: **written 12 December 2026 (CST). Host evidence only. Nothing was
built for a console and nothing was run on one.** Three host programs were
compiled from unchanged production sources to answer the questions (the
evidence README lists them). No independent review. Written on Opus at max
effort, ultracode off.

The question is row 7 of [the roadmap](cdda-finish-roadmap.md): group F,
the early SDK. 41 discs (23 with four or more CD tracks) use syInt 1.02 to
1.05 and pd 1.07, 1.09 or 1.09a. [The sizing study](cdda-ef-sizing-study.md)
said they need an early card-interrupt table rule and a controller driver
family for pd 1.07 and 1.09, which no one had read; and that about half
would then land in group E and wait for F-1's later kinds. The roadmap
sends the work to the strongest model only if the old drivers have no hook
of today's kind.

The spec this study leads to: [cdda-early-sdk-spec.md](cdda-early-sdk-spec.md).

Baseline:
- K-UI `70cec325e38a`, installed [record: `gui-lines.json`].
- CD music reader `87b0cf7e4123`, accepted 12 December, after this study
  was asked for. Its stage ends at `8CED55A8`; its worker has 4,612 bytes
  free below its stack [record: `accepted-progress.md`,
  `cdda-stream-ports-round-1-delivery.md`].
- Source: the working branch at `87157b67`.

Tags: [program] read in the owner's programs; [code] this repository's
source; [record] earlier documents; [count] a host count or run;
[estimate]; [inference]; [design] a choice made here.

Evidence: [`evidence/cdda-early-sdk-2026-12-12/`](evidence/cdda-early-sdk-2026-12-12/README.md).
The programs were read in place; no program bytes are in the repository.
The listings below are a few instructions with their addresses, from
Wetrix+ (E).

## In short

- **The 41.** Exactly 41 of the owner's 426 programs carry the early
  controller driver: the sizing study's F1 (1) and F2 (40) [count]. Their
  code comes in two builds: pd 1.07 (10 programs, with syInt 1.02 or 1.03
  and syMalloc 1.01) and pd 1.09 (31 programs, with syInt 1.05 and syMalloc
  1.05; the two pd 1.09a programs equal pd 1.09 in every part read)
  [program, count].
- **Question 1.** Today K-UI refuses all 41 before launch: its driver
  discovery finds no driver in any of them [count]. It does not check the
  card-interrupt table on the CD music route. The reader's stage needs
  both: the table, to bind its card-interrupt route; the driver, for its
  two patches, and the worker for every live check [code].
- **Question 2, the table.** All 41 have today's early interrupt stubs,
  common handler and default handler. Only the table's initializer
  differs, in two new shapes: a loop (syInt 1.05, 31 programs) and an
  unrolled form (syInt 1.02 and 1.03, 10 programs). Each writes the same
  default handler to the same table entries [program, count]. A rule of
  today's kind: one more reviewed fingerprint.
- **Question 2, the drivers.** Both builds have a hook of today's kind:
  one MDST start store in a 12-byte window, one consumer call through one
  literal slot, the same gate, ready, lock and buffer geometry [program].
  What differs: the window's words and alignment, the register that holds
  1 (R13 for R12), every manager field 8 bytes lower, no light-gun flag,
  a shorter server, and the layout's code. **No part needs the strongest
  model.**
- **Question 3.** With both families and today's other rules: **A 7, B 9,
  C 6, E 19** [count]. Of the 23 soundtrack discs: **4 in A** (two games:
  Super Speed Racing (J) with CART Flag to Flag (U), and Wetrix+ (E) and
  (U)); **4 in C**, out of reach (Star Gladiator 2 ×2 and Plasma Sword ×2,
  which K-UI cannot even hold); **15 in E**. The sizing study's "about
  half in E" holds: 15 of 23.
- **The design** ([spec](cdda-early-sdk-spec.md)). Round 1 takes syInt
  1.05 and pd 1.09 only (31 programs) and opens 7 of them, 4 soundtrack
  discs. pd 1.07 waits: it needs a third driver build and also syMalloc
  1.01, which K-UI does not know, so all 10 would still land in E. Round
  1 needs a new K-UI and a new CD music reader together.

## 1. Question 1: what today's checks need

### 1.1 K-UI

- With CD music On, Background loading New and Virtual VMU Off, K-UI
  builds one record for the CD music reader: the driver (families 1 to
  3), its layout, the allocator, its start-up call and release, the exits,
  K-UI's three pool rules and the reader's published bits. Without a
  record it refuses the launch: "Native reader: SDK not recognized; the
  stage would stop" (`src/apps/games_native_cache.inc:590-595`) [code].
- K-UI does not check the card-interrupt table on that route. Its table
  finder, `kui_native_sdk_sci_family_find`
  (`src/core/native_sdk_sci_family.c:24`), runs only in
  `native_cache_standalone` (`games_native_cache.inc:113-119`), to decide
  whether standalone New may take a game [code].
- In the 41 today: driver discovery 0 (none found), the table finder −1
  (malformed) [count: `landing.json`]. So K-UI refuses all 41 at the
  driver. All 41 are in group F (63 programs at stage end `8CED55A8`, 24
  with four or more tracks). The other 22 of F are not this study's:
  Soul Reaver ×5 (a driver K-UI knows, a table its finder refuses), and 17
  where neither finder finds anything (Shenmue ×12, Floigan Bros ×2, Ooga
  Booga, Dream Passport, Ys) [count: `tally.txt` section 1, `rows-gates.json`].

### 1.2 The reader's stage

- **The table.** The stage binds its card-interrupt route at the game's
  start: `kui_native_sdk_sci_route_admit` by the image's identity, then
  `kui_native_sdk_sci_route_discover`; a refusal is page 10 with detail 6
  (none) or 7 (malformed or ambiguous)
  (`src/loader/vmu_native_sdk_sci_route_stage.inc:99-110`) [code].
  Without the full vector prefix the route uses the same early finder
  `early_family()` (`src/core/native_sdk_sci_family.inc:179`), then
  reads live: the INTEVT stub at VBR+0x600 equal to its template, the
  common and default handlers equal to the image, and the default handler
  at VBR+0x25C and VBR+0x260 (`src/core/native_sdk_sci_route.c:163-189`)
  [code].
- **The driver.** The stage replays K-UI's record by its digest and the
  image's SHA-256; it does not discover the driver again
  (`src/core/vmu_native_resolution_cache.c:497-511`). Its own scan
  (`src/loader/native_cold_discovery.inc`) runs only where no record
  matches [code]. At install (`src/loader/vmu_native_passive_stage.inc:584-631`):
  the completion slot holds the consumer (else page 9, 2); the six submit
  halfwords are pd 1.50's `9028 63E2 023E 12C6 9029 63E2` (else 9, 3);
  it writes `D001 402B 0009 0009 lo hi`, a jump through R0 whose literal
  sits where a 4-aligned window puts it, and verifies it (9, 4) [code].
- **The alignment.** Before that, the stage's arm refuses a submit that
  is not 4-aligned (page 8, 1: `vmu_native_passive_stage.inc:426-428`),
  and so does the worker (`src/loader/vmu_native_passive.c:1098`,
  `:2012`) [code].

### 1.3 The worker and the live checks

- **The submit hook** (`src/loader/vmu_native_passive_hooks.S:20-195`)
  replays the six instructions it replaced: register offset 0x10F4, R12
  into MDST, pending offset 0x0FD8, `MOV.L @R14,R3` [code].
- **Frame checks.** R12 is 1 at phase 0
  (`src/loader/vmu_native_passive.c:2357`, `:2720`;
  `src/loader/vmu_native_split_controller.inc:64`, `:143`). The SR mask is
  6 or 15 unless the driver's server is an early one (families 2 and 3):
  `passive.c:2352`, `split_controller.inc:64`,
  `src/core/vmu_native_runtime.c:62`, `src/core/vmu_native_live.c:64`
  [code].
- **The manager and the lock** (`passive.c:2368-2394`,
  `runtime.c:49-52`, `:86-126`): the cell is manager+0x10FC; tx and rx at
  +0xFC4 and +0xFC8; banks +0x10A8 and +0x10AC; source +0x10B0; toggles
  +0x10B4 and +0x10B8; +0x10C4 zero; +0xFC0 the phase word; +0x10F4 the
  register base `A05F6C00`; rx slots +0xFE8+4i. The lock cell holds
  `kui_vmu_native_lock_pointer` (cell+4 for family 2, its P2 alias
  otherwise) and the lock byte is 0x80 [code].
- **The layout** gives the light-gun flag (checked 0: `runtime.c:117`,
  `live.c:97`, `passive.c:2468`) and two TMU callbacks the game owns
  (`runtime.c:21-27`); the bind checks every span
  (`src/core/vmu_native_layout.c:811-957`) [code].
- **The early-server policy** (families 2 and 3): no mask demand; half the
  card window (`src/loader/vmu_native_reader_capture.inc:87`); one
  read-ahead block per visit (`reader_capture.inc:303`); the reader's
  services only on GETCOND completions (`passive.c:2627-2633`,
  `:2870-2884`). Family 2 has no coherence gate: its lock keeps the cached
  pointer, so there is no P2 alias to retire (`passive.c:1071`,
  `src/loader/vmu_native_sdk_coherence.c:40`) [code].

## 2. Question 2: the early card-interrupt table

`sci_survey.py` reads each part as `early_family()` does, with the
fingerprints read from the source [count: `sci.json`, `tally.txt` section 2]:

| Part | Today's check | In the 41 |
|---|---|---|
| INTEVT stub, 0x34 bytes | exactly one; fingerprint with three holes; event word right | 41 |
| EXPEVT stub before it | fingerprint | 40. PenPen TriIcelon (J, 870, syInt 1.02): the word at +0x12 is `EFFF` where the fingerprint has `E1FF` |
| Common handler, 0x14C bytes | fingerprint; event at +0x148 | 41 |
| Both stubs name the plain common handler | yes | 41 |
| Default handler, 0xC4 bytes | fingerprint and three event-relative words | 41, reached through each new initializer's literal |
| Table initializer, 0x2E bytes, head `9511 9411` | exactly one | **0** |

The two shapes [program, count]:
- **Loop** (syInt 1.05). 0x32 bytes. It starts `MOV.W @(disp,PC),R6`,
  `MOV #64,R5`; the `MOV.L @(disp,PC),R14` at +8 loads the default
  handler from +0x2E; one store per pass. SHA-256 with that literal zeroed
  `22307affcebea2887016c283e8eb84590825a5fe730eb081027d0a90c206e519`.
  **31 programs: every pd 1.09 and 1.09a program.**
- **Unrolled** (syInt 1.02 and 1.03). 0x5A bytes. `MOV #64,R6`,
  `MOV.W @(disp,PC),R4`; the `MOV.L` at +4 loads the default handler into
  R0 from +0x56; three stores per pass. SHA-256 `58a8629b…58e0` in 9
  programs and `d55fa601…0a905` in Monaco Grand Prix Racing Simulation 2
  (J, 753), where the pad halfword before the literal is `FFFF`, not
  `0000`; nothing reads a pad [inference]. **The 10 pd 1.07 programs.**
- Each shape writes its default handler to VBR+0x1C8 through VBR+0x2C0,
  step 4, as the reviewed initializer does. Every window starts at 2 mod 4.

No ambiguity [count]: the 129 programs that have one early stub and the
reviewed initializer hold no window of either shape. Outside the 41 the
loop shape occurs only in Soul Reaver ×5 (syInt 1.10, the full family, no
early stub: `early_family()` is never tried there) and the unrolled shape
only in Dream Passport (292, syInt 1.00, no early stub).

**Verdict.** The same table, the same default handler, the same entries;
only the loop that fills them differs. That is a rule of today's kind: one
more reviewed initializer fingerprint, counted with the reviewed one
("exactly one"). Round 1 needs only the loop shape. The unrolled shape and
PenPen's EXPEVT word belong to the pd 1.07 work.

## 3. Question 2: the controller drivers

### 3.1 Which programs

- `driver_survey.py` finds an early MDST start window in 41 programs and
  the early server's consumer call in 41; both in the same 41, exactly the
  sizing study's F1 and F2 [count].
- The libraries pair up without exception [count: `tally.txt` section 1]:

| syInt | pd | syMalloc | Shinobi | Programs |
|---|---|---|---|---|
| 1.02 | 1.07 | 1.01 | 1.08 | 1 |
| 1.03 | 1.07 | 1.01 | 1.09, 1.25, 1.27 | 9 |
| 1.05 | 1.09 | 1.05 | 1.34, 1.36 | 29 |
| 1.05 | 1.09a | 1.05 | 1.37 | 2 |

- Every hashed part (DMA start routine, server, gate, consumer, ready,
  server entry) is the same in all 31 pd 1.09 and 1.09a programs, and the
  same in all 10 pd 1.07 programs [count: `tally.txt` section 3].

### 3.2 The submit window

The six halfwords today's hook replaces, beside the early ones [code,
program, count]:

| Build | Words | What they do | Alignment |
|---|---|---|---|
| pd 1.50 and 1.46 (today) | `9028 63E2 023E 12C6 9029 63E2` | R0 = 0x10F4; R3 = @R14; R2 = @(R0,R3); **R12** → MDST; R0 = 0x0FD8; R3 = @R14 | 0 mod 4 |
| pd 1.09, 1.09a | `904E 63E2 023E 12D6 904F E500` | R0 = 0x10EC; R3 = @R14; R2 = @(R0,R3); **R13** → MDST; R0 = 0x0FD0; R5 = 0 | 2 mod 4 in all 31 |
| pd 1.07 | `63E2 9050 023E 12D6 E500 63E2` | the load of R3 first; R13 → MDST; R5 = 0; R3 = @R14 | 2 mod 4 in all 10 |

In Wetrix+ (E) [program]:

    8c039226:  904e  mov.w  @(0x8c0392c6),r0   ! 10ec
    8c039228:  63e2  mov.l  @r14,r3
    8c03922a:  023e  mov.l  @(r0,r3),r2
    8c03922c:  12d6  mov.l  r13,@(24,r2)
    8c03922e:  904f  mov.w  @(0x8c0392d0),r0   ! 0fd0
    8c039230:  e500  mov    #0,r5

- R0 is loaded by the window's first instruction, so it is free at the
  site, as today. A jump through R0 fits, with its literal where a window
  at 2 mod 4 puts it: the shared encoder already makes that form
  (`kui_vmu_native_patch_encode`, `src/core/vmu_native_patch.c:334`)
  [code]. The three alignment checks of section 1.2 refuse it today; for
  family 4 they take 2 mod 4 (spec 3.6 and 3.7).
- R13 is set to 1 once, `MOV #1,R13`, 0x70 bytes before the window in pd
  1.09 (0x74 in pd 1.07), and nothing writes it between [program, count].

### 3.3 The server, the gate and the consumer call

In all 41 the server calls the consumer with `4C11 8F46 ED00 D232 420B
0009` (`CMP/PZ R12`, `BF/S`, `MOV #0,R13`, `MOV.L` of the consumer, `JSR
@R2`, `NOP`), through one literal slot. The slot is loaded once; the
consumer's address is in one word of the image [program, count]. The
gate's and the ready's slots are at fixed distances from it, −12 and +16,
in all 41 [count].

The server, from 0x12 bytes after its entry at `8c031d54` (Wetrix+ (E),
shortened) [program]:

    8c031d66:  d237  mov.l  @(0x8c031e44),r2   ! flag word
    8c031d68:  d137  mov.l  @(0x8c031e48),r1   ! the gate, 8c0392b0
    8c031d6a:  410b  jsr    @r1
    8c031d6c:  2232  mov.l  r3,@r2             ! flag = 1
    8c031d6e:  88fe  cmp/eq #-2,r0             ! lock held: manager+0x10E0 = 1, out
    ...
    8c031d84:  4c11  cmp/pz r12
    8c031d86:  8f46  bf/s   0x8c031e16
    8c031d88:  ed00  mov    #0,r13
    8c031d8a:  d232  mov.l  @(0x8c031e54),r2   ! the consumer, 8c039330
    8c031d8c:  420b  jsr    @r2

The gate [program]: it reads manager+0xFB8 (busy: returns −3), then MDST
through manager+0x10EC (a transfer running: −1), then takes the lock:

    8c0392fc:  d339  mov.l  @(0x8c0393e4),r3   ! the lock cell, 8c1557a0
    8c0392fe:  6032  mov.l  @r3,r0
    8c039300:  401b  tas.b  @r0
    8c039302:  8906  bt     0x8c039312         ! free: returns 0; held: -2

- The entry does not touch SR before it calls the consumer: the server
  runs at its caller's interrupt level and holds the TAS lock, as pd
  1.46's does [program: this listing; the entry's hash is the same in all
  31].
- From the entry to the consumer call: 0x38 bytes in both builds (today
  0x4A, and 0x3A for pd 1.46) [count, code].
- Its callers [count: `driver.json`]: 27 BSR calls. 26 are the driver's
  API routines. One is an interrupt handler: it reads Holly's error status
  (`A05F6908`), calls the error callbacks with −2 to −5, clears the bits,
  calls the server, then calls the DMA start routine, the one that holds
  the submit window. No caller tests a flag and calls the server from the
  vertical-blank path: today's `gun()` finds no light-gun wrapper in any of
  the 41 [count: `layout.json`].

### 3.4 The roles, from the submit site S

[program, count: the same offsets in every program of a build]

| Role | pd 1.09, 1.09a | pd 1.07 |
|---|---|---|
| DMA start routine | S−0x8A | S−0x8E |
| Driver entry (stores the two buffers) | S−0x3D2 | S−0x3D2 |
| Gate | S+0x8A | S+0x90 |
| Ready | S+0xF4 | S+0xF8 |
| Consumer | S+0x10A | S+0x10E |
| Server entry to its consumer call | 0x38 | 0x38 |

Hashes of the code (SHA-256, first 16 hex digits; `driver.json`):
routine `4e6fd6ec7d44b475` (1.09) and `e42b2c799e5f51c9` (1.07); server
`40f706c5eaa75263` and `4d922385b2c45dd6`; server entry `3b06f42fa9f94912`
and `ba7800cc4e149534`; gate `9efbc067b9fbcc6c` and `fb1282ce6d991e77`;
consumer `a14822b62bcddc38` and `869f27a22ea63501`; ready
`b60dd1b4fe78be59` and `8521ba60133d6336`.

### 3.5 The manager: every field 8 bytes lower

| Field | pd 1.50 (today's checks) | pd 1.09 and 1.07 | How it was read |
|---|---|---|---|
| Busy (the phase word) | +0xFC0 | +0xFB8 | the gate's read [program]; read in all 41 [count] |
| tx and rx raw buffers | +0xFC4, +0xFC8 | +0xFBC, +0xFC0 | the driver entry's stores: one routine in each of the 41 [count] |
| Pending | +0xFD8 | +0xFD0 | the window's literal [program] |
| rx slots | +0xFE8+4i | +0xFE0+4i | the 8-byte shift [inference] |
| Banks | +0x10A8, +0x10AC | +0x10A0, +0x10A4 | the shift [inference] |
| Source | +0x10B0 | +0x10A8 | the shift [inference] |
| Toggles | +0x10B4, +0x10B8 | +0x10AC, +0x10B0 | the shift [inference] |
| The zero word | +0x10C4 | +0x10BC | its uses match [count; meaning inference] |
| Lock-held flag (pd 1.46: +0x10E8) | — | +0x10E0 | the server's −2 path [program] |
| Register base `A05F6C00` | +0x10F4 | +0x10EC | the window's and the gate's literal [program] |
| The cell, from the static manager | +0x10FC | +0x10F4 | the entry search, one in each [count] |

The zero word: `field_uses.py` compares the three instructions after each
`MOV.W` of the offset near the submit site. pd 1.09 has 11 uses of 0x10BC;
102 Dalmatians (pd 1.50) has 11 of 0x10C4; 10 of the 11 are the same
classes [count]. pd 1.07's pattern differs more. That the field means the
same is an inference.

### 3.6 The lock cell

Every word holding the lock cell's address, every load of it, and whether
a store through the loaded register follows: 11 words, 56 loads, 0 stores,
in every program of all three versions [count: `field_uses.txt`]. No
start-up normalizer writes it, so it keeps the image's cached pointer,
lock cell + 4, as pd 1.46's family 2 does (`include/kui/vmu_native_discovery.h:59-62`)
[count, code]. The survey's lock cell holds cell + 4 in all 41 [count].

### 3.7 The buffers: the layout's input

The chain [program, count]: the game calls the driver's API with R4 = 0,
R5 and R6 the two raw buffers; the API (which, like pd 1.50's, passes
0x4E0 in R6 to one of its calls) calls the initializer's wrapper; the
wrapper calls the driver entry with the capacity 0xC000 in R7, as pd
1.50's does; the entry stores the buffers aligned to 32 with the P2 bits
set. The same constants give today's geometry: the reader's 48-byte rx
slots and two tx banks [inference].

- The game's call: literal R5 and R6 in 38 programs, R6 − R5 = ±0xC020;
  all 38 pairs are 4-aligned. Computed in 3: Airforce Delta (J, U) and
  Deadly Skies (E). Shutokou Battle (J) makes the call twice with the same
  buffers [count: `driver.json`].
- Today's layout parts on the 41 [count: `tally.txt` section 3b]: the
  initializer (both of today's forms), the wrapper (both), the API's
  witness and the light-gun wrapper match none. The TMU dispatchers match
  in all 31 pd 1.09 programs and in none of the 10 pd 1.07. Given the
  API's address, today's first root form matches exactly one call in 33
  programs and two calls with the same buffers in Shutokou Battle; Hydro
  Thunder (U) matches only today's reviewed R5 root form; 6 match no root
  form (Airforce Delta ×2, Deadly Skies, the Browser ×2, Monaco Grand Prix
  Racing Simulation 2).

### 3.8 Verdict: a hook of today's kind

| What today's hook needs (section 1) | pd 1.09 | pd 1.07 |
|---|---|---|
| A 12-byte window with one MDST start store, R0 free | yes, at 2 mod 4 | yes, at 2 mod 4, another order |
| The consumer called through one literal slot | yes | yes |
| Gate and ready at fixed places | yes | yes |
| The server holds the TAS lock; the cell keeps lock+4 | yes | yes |
| The value written to MDST is 1 at phase 0 | R13, set once | R13, set once |
| The manager's fields | all 8 bytes lower | all 8 bytes lower |
| The light-gun flag | none | none |
| The TMU callbacks | today's dispatchers | not found |
| The layout: initializer, wrapper, API | new witnesses | new witnesses |
| The layout: the game's call | today's root forms (in 25 of 31) | today's first root form (in 9 of 10) |
| The table initializer | the loop shape | the unrolled shape (and PenPen's EXPEVT word) |

Both builds keep every attach point and role of today's hook. What
differs is constants, witness lists and one alignment. **That is an Opus
design, not a Fable one.** The design for pd 1.09 is in the spec. For pd
1.07 the design stops here: it is the same kind of work, but its programs
also need syMalloc 1.01 (section 4), so it waits.

## 4. Question 3: where the 41 land

### 4.1 Method

- `g3_rows` gives today's launch check for all 426, from K-UI
  `70cec325e38a`'s production code, at stage end `8CED55A8` [count].
- `landing.c` runs today's production gates on each of the 41, with the
  early driver's submit window given: the allocator scans (the reviewed
  one, then 2.01), the start-up call proof and the release head; the exit
  check with the three windows the reader patches; K-UI's three pool
  rules; the stage's placement. Where K-UI cannot prove the start-up call,
  the F-1 study's model pool (`model-base.jsonl`) is tried instead and
  marked as an F-1 row [count].
- The table rule, the driver family and its layout are assumed as
  designed: a program counts as A when every gate that exists today passes
  and its call has a literal layout input that one of today's root forms
  matches.
- The same groups at stage end `8CED5228`, the reader's before
  `87b0cf7e4123`: the same `landing.json`, byte for byte [count].

### 4.2 Counts

| Group | All 41 | 4+ tracks | What it means |
|---|---|---|---|
| A | 7 | 4 | Every gate passes. Exits: family 7 (5), family 10 (1), family 8 through the data-word proof (1) |
| B | 9 | 0 | No exit of a reviewed family is found |
| C | 6 | 4 | A pool rule refuses: overlap (4), small (2) |
| E | 19 | 15 | No allocator K-UI knows (10), no single proved start-up call (2), the start-up call not proved (7) |

### 4.3 The 23 soundtrack discs

| # | Disc | Audio tracks | pd | Lands | What it waits for |
|---|---|---|---|---|---|
| 1280 | Super Speed Racing (J) | 20 | 1.09 | **A** | Round 1. The same game and call as CART Flag to Flag |
| 455 | CART Flag to Flag (U; "CART RACING" in the corpus) | 20 | 1.09 | **A** | Round 1 |
| 1443 | Wetrix+ (E) | 9 | 1.09 | **A** | Round 1 |
| 1444 | Wetrix+ (U) | 9 | 1.09 | **A** | Round 1 |
| 1230 | Star Gladiator 2 (J, 6107181) | 62 | 1.09 | C | Out of reach: its pool overlaps the program, and K-UI cannot hold its 9.07 MiB program [record: `accepted-progress.md`, "A program too large for K-UI to hold"] |
| 1231 | Star Gladiator 2 (J, T1204M) | 62 | 1.09 | C | Out of reach, as 1230 |
| 890 | Plasma Sword (E) | 62 | 1.09 | C | Out of reach, as 1230 |
| 891 | Plasma Sword (U) | 62 | 1.09 | C | Out of reach, as 1230 |
| 032 | Airforce Delta (J) | 26 | 1.09 | E | An F-1 pool row (model pool `8C988A00`+`677600`) and a rule for its computed layout input |
| 033 | Airforce Delta (U) | 26 | 1.09 | E | As 032 (`8C986F00`+`679100`) |
| 220 | Deadly Skies (E) | 26 | 1.09 | E | As 032 (`8C9B4FA0`+`64B060`) |
| 573 | Hydro Thunder (U) | 33 | 1.09 | E | An F-1 pool row (`8C3F1D00`+`C0E300`); its layout through today's reviewed R5 root form. Its PAL disc stops on every reader, a read into sound memory [record: roadmap row 8] |
| 987 | Redline Racer (J) | 7 | 1.09 | E | F-1's late route bind: the model sets its interrupt table after the allocator's start-up call (`8C221FA0`+`DDE060`) |
| 1146 | Shutokou Battle (J, 6107134) | 13 | 1.09a | E | Its allocator start-up is named by more than one word (heap −2); it also calls the driver twice with the same buffers |
| 1107 | Seventh Cross (J) | 13 | 1.07 | E | The pd 1.07 work and syMalloc 1.01 |
| 502 | Godzilla Generations (J) | 20 | 1.07 | E | As 1107 |
| 583 | Incoming (J) | 10 | 1.07 | E | As 1107 |
| 753 | Monaco Grand Prix Racing Simulation 2 (J) | 18 | 1.07 | E | As 1107, and a root form for its call |
| 868 | PenPen TriIcelon (J) | 44 | 1.07 | E | As 1107 |
| 869 | PenPen TriIcelon trial version (J) | 44 | 1.07 | E | As 1107 |
| 870 | PenPen TriIcelon (J) | 44 | 1.07 | E | As 1107, and its EXPEVT stub's word |
| 940 | Puyo Puyo 4 (J, 6107109) | 4 | 1.07 | E | As 1107 |
| 941 | Puyo Puyo 4 (J, HDR-0014) | 23 | 1.07 | E | As 1107 |

[count: `tally.txt` section 4; tracks from the corpus list]

### 4.4 The other 18

| Lands | Programs |
|---|---|
| A 3 | Demolition Racer: No Exit, free demo (U, 235; exits family 10); Pro Yakyuu Team de Asobou Tokubetsuban (J, 923; family 7); Pro Yakyuu Team wo Tsukurou (J, 927; family 8 through the data-word proof) |
| B 9 | Sydney 2000 ×8 (1289-1296, one code); Pro Yakyuu Team wo Tsukurou (J, 928) |
| C 2 | Pro Yakyuu Team de Asobou (J, 922 and 924): K-UI's small-pool rule refuses |
| E 4 | Tetris 4D (J, 1315; pd 1.07); My Trackman (J, 243; heap −2); Sega Dreamcast Browser ×2 (1436, 1437; the F-1 model did not reach the call, and no root form matches) |

[count]

### 4.5 Against the sizing study

The sizing study expected about half to land in E and wait for F-1's later
kinds [record]. 15 of the 23 soundtrack discs and 19 of the 41 land in E
[count]. But only 5 of the 15 wait for F-1's kinds (four pool rows, one
late route bind) and one for the allocator's two words; the other 9 wait
for pd 1.07 and syMalloc 1.01, work no other group needs [count, inference].

## 5. The design, in one paragraph

Round 1 teaches the CD music reader's stage the loop initializer, and
teaches K-UI and the reader a fourth driver family for pd 1.09, with its
layout from literal inputs and today's root forms. K-UI tries it only for
a reader that publishes a new bit, only with Virtual VMU Off, and only
where today's discovery finds no driver. It opens 7 programs: 4 soundtrack
discs of two games, and three short discs. It needs a new K-UI and a new
CD music reader together: the installed K-UI finds no driver in these
programs and would ignore the new bit [code]. Estimated rounds: one build
and console run, and 0 or 1 fix round [estimate]. The details are in
[the spec](cdda-early-sdk-spec.md).

## 6. Not established

- Nothing was built or run. Whether pd 1.09's driver behaves under the
  reader as the reading says is for the console.
- Five of the manager's shifted fields (rx slots, banks, source, toggles)
  are placed by the uniform 8-byte shift, not read one by one; the zero
  word's meaning is an inference from its uses.
- The Maple error interrupt: its handler calls the server and then
  restarts the DMA through the submit window, from an interrupt. Whether
  the reader's frame checks take that entry, and how pd 1.50 handles the
  same error, were not read. It runs only on a Maple bus error.
- The pd 1.07 driver was read only for its roles; its allocator syMalloc
  1.01, its unrolled initializer rule, PenPen's EXPEVT word, its timers
  and Monaco's call were not studied.
- Sydney 2000's and Pro Yakyuu 928's exits: no reviewed family is found;
  their code was not read.
- The computed layout input of Airforce Delta ×2 and Deadly Skies was not
  read.
- The driver entry, its wrapper and the API were found by their calls;
  their code was not hashed, so whether one witness list each fits all
  31 is for the build.
- The F-1 pools and start order are the F-1 study's model, read as given.
- Super Speed Racing and CART embed their sound driver in `SOUND.BIN`
  with MANATEE 1.01.3b's build text; its bytes were not compared with
  `MANATEE.DRV` 1.01.3b, which Wetrix+ and KOF Dream Match 1999 ship
  [count: corpus list].
- No independent review of this study.

## 7. Worth doing later (not done)

Each would be asked for first, by the owner's standing request of
5 December.

| Work | What it answers | Cost |
|---|---|---|
| Round 1, by the spec | Whether the hook holds on pd 1.09 in play; music for Super Speed Racing/CART and Wetrix+ | A build session (Opus, high) and one console round |
| A pd 1.07 study | Whether the 10 (9 soundtrack discs) can be reached: the third driver build, syMalloc 1.01, the unrolled table, PenPen's word, the timers, Monaco's call | One Opus max study, about this one's size |
| Airforce Delta and Deadly Skies' computed layout | Whether 3 soundtrack discs can join F-1's pool rows | A short read (Opus, high), after F-1's rows exist for them |
| The Maple error path | Whether a bus error under the reader stops a pd 1.09 game, and how pd 1.50 compares | A short host read (Opus, high) |
| Sydney 2000's exits | Whether 9 short discs can reach A | A short read (Opus, high) |
| One independent review of this study and the spec | Whether a reading here is wrong before a build | Opus, high, one pass |
| The witness test's repair | `tests/test_games_native_witness.py` fails at the base at line 121, so its pins do not run; the repair makes it guard again | One test-only commit (Opus, high) |

## 8. Model and effort for the next steps

| Step | Model and effort | Ultracode |
|---|---|---|
| The build from the spec | Opus, high | off |
| Packaging and records | medium | off |
| Reading a console result that is as expected | medium | off |
| Diagnosing a result that is not | The strongest model at max effort. That step would run on Fable and use the owner's Fable usage: ask the owner first | off |
| The pd 1.07 study | Opus, max | off |
