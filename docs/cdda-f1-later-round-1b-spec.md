<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: F-1's later kinds, round 1b: Vigilante 8 as driver family 3 (the second start-up form)

Written 14 December 2026, 10:40 CST (brought up to round 2's delivery at
10:55 CST), from the diagnosis of Vigilante 8's
stop ([diagnosis](evidence/cdda-f1-later-round-1/console-2026-12-14/diagnosis.md):
9, option C; 10; 11) and the owner's choice of option C. The design study
and this spec are one step. **Not built. Not run on a console.** For a
build at high effort, once section 1's conditions hold. The evidence is in
[`evidence/cdda-f1-later-round-1b-spec/`](evidence/cdda-f1-later-round-1b-spec/README.md),
with the prototype as `proto.patch`. It follows round 1's form. The
study's base is round 1; the build stacks on the pair accepted when it
starts, round 2's if its console round accepts it (section 1).

The records named the strongest model for this study (the diagnosis, 12:
"C: the design study for a second family 3 start-up form"). This study was
made by the build model, as asked. Section 9 says what the owner may want
reviewed before the build.

Tags: [program] read in the owner's programs, by the start-up model or by
hand (addresses and short facts only); [code] this repository's source at
`e3690f64`, round 1's delivered source (this study's branch was at
`faa610f5`, with the same `src/`, `include/`, `tests/` and Makefiles,
until round 2's build reached it at 10:49 CST: section 1);
[record]; [console]; [count] a host count; [estimate]; [inference];
[design] a choice made here.

## In short

- **The cause, from the diagnosis** [record]. Vigilante 8: Second Offense
  (PAL T13002D, US T13002N) stopped on 14 December at its first controller
  (Maple) submission. The worker's proof found the P2 alias `AC0305FC` in
  the driver's lock cell `8C0305F8`, where K-UI's family 2 record expects
  the cached pointer `8C0305FC`. The game's own start-up stores the alias,
  as family 3's start-up does. K-UI knows only MDK2's start-up form for
  family 3, so it settled on family 2.
- **The second form** [program, design] (3.1, 3.2). Vigilante 8's start-up
  head (`8C05BA60`, 0x96 bytes, both pressings): 53 fixed instruction
  words, 13 literal checks and 9 code targets, from the prologue to the
  Maple call's delay slot. No branch, MOVA or RAM pointer may enter it.
  Its heap call is at +0x6A with its load 2 bytes before; its Maple call
  is at +0x92. Its anchors share no trigger opcode with MDK2's form, so
  the first form's scan is unchanged.
- **No false family 3** [count] (3.2). Over the 426, K-UI's driver census
  changes for exactly three programs:
  - 1399 and 1400 go from family 2 to family 3 (lock pointer `AC0305FC`);
  - 1398 (Vigilante 8: Second Battle, J) goes from family 2 to a discovery
    refusal: a pointer's low half decodes as a branch into its head. It is
    UNSUPPORTED on the CD music route before and after, with the same
    sentence.
  - Family 1 stays 218; family 2 goes from 130 to 127, family 3 from 2 to
    4, and no driver (refusals included) from 76 to 77.
- **The record** [design] (3.3, 3.4). The heap call's pool comes in closed
  form from the image's end cell. It equals round 1's: `8C34E1C0` +
  13,295,168 (PAL) and `8C34DEA0` + 13,295,968 (US), both ending at
  `8CFFC000`. Only the driver's family and its lock pointer change. The
  heap facts, the zero tail and the lease stay.
- **The change** [design]. One behaviour change, in two source commits
  delivered together:
  - **Shared code** (K-UI and the reader's stage): the second form in the
    driver discovery, and the resolution cache's schema and replay, under
    one switch.
  - **The reader:** the switch in its recipe, and capability bit 23
    (`0x00800000`), word `0xFC8003FF` (`0xFD8003FF` on round 2's base).
    The worker, the coherence gate and the low hook do not change.
  - **K-UI:** the switch on three objects. It admits a second-form record
    only for a combined reader that publishes bit 23, with a withdraw
    value, and logs a line.
- **The prototype** [count, program]:
  - Over the 426 (the CD music route, Virtual VMU Off, a first launch),
    with a reader word with bit 23: exactly 1399 and 1400 change, from
    family 2 to family 3, with new records. READY stays 188.
  - With round 1's word, or the withdraw value 0: both are refused before
    launch (READY 186). Round 1's K-UI with the new word: no row changes.
    The switch off: every row as today.
  - The reader's stage replays the two new records and passes the release
    head, the coherence check at the early wrapper, the placement and the
    stack rule with the reserve. All 188 READY records replay.
  - Round 1's stage refuses the new records. The new stage still replays
    round 1's family 2 records. So the two halves must go together.
- **The first-submission proof on the model's memory** (Q2) [program,
  code] (3.7). With the family 3 record the lock term holds (`AC0305FC`),
  and so do 24 of the 26 terms. The two that refuse are set by the
  submission itself (the source at manager+0x10B0, and the lock byte held
  at 0x80), which the model does not reach. At the gate's entry (the
  driver initializer `8C03BB9C`): IMASK 15, the lock cell holds the alias,
  and the lock byte is 0.
- **The gate beside the CD music reader** (Q3) (3.8):
  - The family 1 gate ran beside this reader on 14 December (Star Wars
    Demolition ×2) [console].
  - MDK2 (PAL) played with CD music on 9 December. That its family 3 gate
    ran is an inference.
  - This reader already has family 3's whole path. It lacks only the
    second form in its replay.
  - Vigilante 8 sets its cache up as Star Wars does not: P1 write-through
    (argument `0x121` against `0x125`). The model has no cache.
- **The lease** (Q5) (3.9): unchanged. Round 1's step 0 stands: 11 of 11;
  the game's 3 requests at the same addresses, none failed, 8.83 MB free
  at the peak. On 14 December both launches passed it.
- **The other P2-store programs** (Q4) (3.10). Of the 42 family 2 programs
  with a P2 store, 2 become family 3 and 1398 is refused. 39 stay family
  2: NBA Showtime (PAL, 780) READY, 19 POOL_OVERLAP and 19 UNSUPPORTED.
  Recommendation: option B (a K-UI refusal guard) as its own round, after
  this round's console result. On today's route it takes exactly 780.
- **The standing check** (Q6) (section 5). Step 0 runs the worker's
  first-submission proof on the model's memory just after the Maple
  initializer returns, reads the gate's words at its entry, and guards the
  census. Only terms the submission sets may refuse.
- **Room** [estimate] (3.13). The stage about +2.3 KB of about 170 KB free;
  the worker, the gate and the low hook 0; K-UI about +2.4 KB. Round 1's
  K-UI has 3,104 bytes free below `8C21E000`, so this round fits on it
  alone. Round 2's K-UI, delivered since, has 2,336: on it this round fits
  only reduced (target 1.5 KiB), and round 3 would then not fit as well.
  An owner decision.
- **The base** (section 1). The study ran on round 1's source. Round 2
  was built and delivered while it ran (K-UI `31305dc93085`, reader
  `76ed0379abc9`) and is not yet run on the console. The build waits for
  that result and stacks on the pair it leaves accepted; on round 2's,
  the prototype's patch needs one textual merge.
- **Console** (section 7): Vigilante 8 PAL and US, and two controls: MDK2
  (PAL), the changed family 3 path; and Star Wars Demolition (PAL), round
  1's accepted route with the same kind of start-up.
- **Estimate**: step 0 again with the standing check (host, about 1 to 2
  hours); one build (1 to 2 days); one console round; 0 or 1 fix round.
  Both pressings play with music after one round: about 2 in 3.

## 1. Baseline and scope

- **Round 1 is the study's base** [record:
  [cdda-f1-later-round-1-delivery.md](cdda-f1-later-round-1-delivery.md),
  `accepted-progress.md`]. K-UI `e3690f642191` (boot.kui and runtime.kui
  identical, 3,896,756 bytes, SHA-256
  `7b9b13107d360a658dfd2877d20dc227ca9e1db703ec14d7a1d1c30579598edf`,
  payload CRC32 `01F791B1`) with the CD music reader `005d600b1889`
  (369,500 bytes, SHA-256
  `d48d8fda3af5d052c8fe64bc5aa70a2a02bc2fb0ba7a3f0dbf664b28519d79a8`,
  payload CRC32 `C5D54454`, word `0xFC0003FF`, lease 0x47000). Accepted for
  Star Wars Demolition ×2 (commit `c46c020d`); Vigilante 8 under
  diagnosis. Below it is the accepted pair: K-UI `fb41effd8238` with the
  reader `36dda6dc085a`.
- **The source** [code]: round 1's delivered source at `e3690f64`. This
  study did not fetch the remote; round 3's spec recorded the main
  branch's head as `64c21eba`, with the same source.
- **How this round stacks on round 1** [design]:
  - **The reader:** round 1's recipe (pd 1.07 round 3's `build.sh new`
    with `TOY_ZERO_TAIL=1`) plus `TOY_EARLY_P2_FORM2=1`, which requires
    `TOY_ZERO_TAIL=1`. The word is round 1's `0xFC0003FF` plus bit 23.
  - **K-UI:** round 1's K-UI plus this round's switch, admission and log
    line. Vigilante 8's rows stay round 1's zero-tail rows, and its
    records stay not stored.
- **Round 2, built since** [record:
  [cdda-f1-later-round-2-delivery.md](cdda-f1-later-round-2-delivery.md)].
  K-UI `31305dc93085` (SHA-256
  `6949c3a186520843b8bcb189690fc00de294a3b837dc07d9b04f972b1f4adad4`, 2,336 bytes
  free below `8C21E000`) with the reader `76ed0379abc9` (SHA-256
  `931b27538297998d769f945ad4f717a0d1b2157cbdb8651555de729e8f1d8b8d`, word
  `0xFD0003FF`, bit 24; stage end `8CED68E8`). Packaged at 10:36 CST and
  merged into this branch at 10:49 CST, after this study's run. Not yet
  run on the console. Round 3 (bit 25) is not built.
- **The build's base** [design]. AGENTS.md asks for each behaviour
  change's console comparison before the next is stacked. So this build
  starts after round 2's console result, on the pair that result leaves
  accepted: round 2's if accepted, round 1's if round 2 is withdrawn.
  Below, "the base" is that pair.
  - On round 2's base the reader's recipe is round 2's (round 1's with
    `TOY_HEAP_CALL=1`) plus `TOY_EARLY_P2_FORM2=1`, and K-UI is round 2's
    plus this round's part.
  - Whichever round is built after another merges it: the entry's first
    branch publishes every built bit (with round 2 `0xFD8003FF`, with
    round 3 `0xFE8003FF`, with both `0xFF8003FF`), and one K-UI carries
    every built round (AGENTS.md: one K-UI for every thread).
  - `proto.patch` was made on round 1's source. On round 2's tree
    (`4fc9c955`) it applies to four of its five files. In
    `include/kui/native_exit_rule_capability.h` its second hunk fails
    where round 2's bit 24 function sits [count: `patch --dry-run`]; the
    build keeps both [design]. This study's counts are round 1's; the
    build reruns step 0 and checks 4, 6, 8 and 11 on its base.
- **Kept as it is:** the MDK2 and Toy Commander exact adapters, the CART
  lease reader `be05b52800ec`, and every other reader and module.
- **Read first:** `docs/accepted-progress.md`, as AGENTS.md asks; and
  [lease-starves-pool.md](lease-starves-pool.md) before reading any hang.
- **Conditions before commit 1:**
  1. Round 2's console result is in, and the owner names the base.
  2. The owner chooses this design and settles 3.13's room question (the
     reductions on round 2's K-UI, and the order against round 3).
  3. Verify remote Main's head and merge it if it moved; run
     `python3 tools/check_gui_lines.py` from the clean checkout and merge
     any line it names.
  4. Rebuild the base's reader and K-UI and confirm their bytes (check 1).
  5. Step 0 on the build's own tree, with the standing check (section 5).
     If a check refuses for a program, stop and ask before commit 1.
- **In scope:** the Games loading path for the CD music route: the shared
  driver discovery and resolution cache, the reader's recipe flag and
  entry word, K-UI's admission and log line; their tests.
- **Not in scope:**
  - NBA Showtime and the other P2-store programs (3.10; option B is its own
    round);
  - 1398, beyond its refusal;
  - every other route (each keeps its outcome: check 5);
  - rounds 2 and 3's own changes (merged as they are, never changed);
  - the worker, the gate's code and the low hook;
  - menus, start-up, branding, the updater.
- **By the owner's standing request of 5 December:** step 0 and the
  checks in section 5, and no more. No mutation testing beyond the named
  cases. One independent read.

## 2. The behaviour change

| Program | Disc | Today | File | Executable | Start-up head | Heap call: load, JSR | Maple call | Pool | After |
|---|---|---|---|---|---|---|---|---|---|
| 1399 | Vigilante 8: Second Offense (PAL, T13002D) | READY, family 2; stops at its first submission (fault code 5, 14 December) [console] | 3,531,172 | 3,400,128 (zero tail) | `8C05BA60` | `8C05BAC8`, `8C05BACA` | `8C05BAF2` | `8C34E1C0` + `CADE40` | READY, family 3, not stored |
| 1400 | Vigilante 8: Second Offense (US, T13002N) | The same | 3,530,372 | 3,399,328 (zero tail) | `8C05BA60` | `8C05BAC8`, `8C05BACA` | `8C05BAF2` | `8C34DEA0` + `CAE160` | READY, family 3, not stored |

[count: `outputs/compare-proto-bit23.txt`, `outputs/census.txt`; program:
`outputs/form2-pool.txt`, `outputs/head-entries.txt`,
`outputs/lock-1399-maple.json`; record: round 1's spec for the discs, 20
tracks each]
- Both pressings: heap family 3 (DIRECT32), layout 2; exit family 7; kind
  1; lease 0x47000; every pool ends at `8CFFC000`.
- The driver: lock cell `8C0305F8` (the file holds `8C0305FC`; the
  start-up stores `AC0305FC` at `8C05BA82`); wrapper `8C03A96C`;
  initializer `8C03BB9C`; submit `8C03C0D8`; manager cell `8C33475C` (PAL)
  and `8C33443C` (US), initial manager `8C333660` and `8C333340`.
- The records: 1399 `f01b1d33…` becomes
  `c8e5c30ac0a1945c59578569e353b285dc1d5f27792c523a233547f46a625702`; 1400
  `c815e026…` becomes
  `2010d0055bb8b8728c2904a270ca35b33fc368f358b37143d8b82c0f954843c1`.
- The CRC-32 of each `1ST_READ.BIN`, as `KUI/SURVEY/STREAM.TXT` names a
  program: 1399 `8B124A00`, 1400 `4553A3B1`.

No other program of the 426 changes on this route [count, design]:
- K-UI's census changes for 1398 as well, but 1398 is UNSUPPORTED before
  and after, with the same sentence (3.2).
- K-UI's new admission acts only on family 3 records of the second form
  (load 2 bytes before the call), and only the two have one.
- Check 4 proves it over the 426, and check 8 over the stage's answers.

## 3. The rules

### 3.1 The two start-up forms [program, code]

- **Family 3** [code: `include/kui/vmu_native_discovery.h`]: a pd 1.46
  driver whose start-up installs the P2 alias of its lock. Its lock
  pointer is `(lock_cell+4)|A0000000`. The reader puts the coherence gate
  (kind 0) at its early wrapper (the 22-word `early_uniform` form, with the
  slot at the wrapper's R3 literal, +34).
- **What discovery answers** [code: `startup_p2()` in
  `src/core/vmu_native_discovery.c`]:
  - 0, no start-up head: family 2;
  - 1, exactly one complete head: family 3;
  - −1, two of a form's three anchors hint a head that the whole form does
    not prove, or more than one head: the driver is refused (discovery
    −3).
- **The first form** (MDK2's, today's only) [code]:
  - the prologue `2fe6 2fd6 2fc6 2fb6 2fa6 2f96 4f22 7ff0` with `1f41`, or
    the deferred form with `2f42` at +16;
  - the lock store `6242 223b 2422` at +34;
  - the heap call's JSR at +82, its load 12 bytes before;
  - the Maple call at +108 (+126 deferred);
  - no entry into the head over 86 or 130 bytes, except the low half of a
    frame-pool word.
- **The second form** (Vigilante 8's) [program]:
  - the prologue `2f86 2f96 2fa6 2fb6 2fc6 2fd6 2fe6 4f22 7ffc`;
  - the lock store `6122 218b 2212` at +0x1C, +0x20 and +0x22, with R2 the
    lock cell and R8 `A0000000` (loaded at +0x1E);
  - the heap call's JSR at +0x6A, its load 2 bytes before;
  - the Maple call at +0x92; 0x96 bytes in all.
- **Why today's discovery says family 2** [code, count]: none of the first
  form's anchors matches the second form, so `startup_p2()` answers 0 (the
  diagnosis, 3).
- **Star Wars Demolition** [program: `outputs/cache-argument.txt`; count].
  Its start-up is of the same kind, laid out differently: its lock store
  at `8C0C083A` (PAL) and `8C0C0BDA` (US), its cache set-up's argument
  `0x125`. Its driver is pd 1.50 (family 1), which discovery decides
  before it asks for a start-up form. The census keeps family 1 at 218.

### 3.2 The second form, exactly (commit 1, shared) [design, program, count]

`startup_p2_form2_at()` (`proto.patch`) accepts a head at offset `s` only
if all of these hold:
1. **53 fixed instruction words** (the table in `proto.patch`):
   - the prologue; R4 to R6 saved in R10 to R12 (+0x12 to +0x16);
   - the lock store (+0x1C, +0x20, +0x22);
   - SR's IMASK set to 15 (`stc sr,r0` +0x24, `or #0xf0,r0` +0x28,
     `ldc r0,sr` +0x2A);
   - three calls through R1 (+0x2E, +0x34, +0x3A), each with a NOP;
   - R1 ORed with R8 and a call through P2 (+0x40, +0x44); `mov #-32,r8`
     (+0x46); CCR's 0x20 bit set (+0x48 to +0x4C);
   - the pool's sizing (+0x50 to +0x66);
   - the heap call, with `add #32,r4` in its delay slot (+0x6A, +0x6C);
   - four calls (+0x70 to +0x8A);
   - the Maple call, with `mov #0,r4` in its delay slot (+0x92, +0x94).
2. **The literals**, each by its register and its value:
   - +0x18 R9 = `FF00001C` (CCR); +0x1A R2 = the driver's lock cell;
     +0x1E R8 = `A0000000`;
   - +0x26 (MOV.W) R13 = `FF0F`; +0x42 (MOV.W) R4 = `0121`;
   - +0x4E R1 = the end cell: a word inside the image whose value is a RAM
     address;
   - +0x52 R4 = `80000000`; +0x58 R1 = `E0000000`; +0x5C R1 = `0D000000`;
     +0x64 (MOV.W) R1 = `C000`;
   - +0x68 R1 = code in the image (the heap initializer, through its slot);
   - +0x8C R5 and +0x8E R6: RAM addresses;
   - R1 = code in the image at +0x2C, +0x32, +0x38, +0x3E, +0x6E, +0x74,
     +0x80, +0x86 and +0x90 (the last is the Maple initializer).
3. **No entry into the head** (`startup_p2_form2_head()`). Over the whole
   image:
   - no halfword that decodes as BRA, BSR, BT, BF, BT/S, BF/S or MOVA has
     its target strictly inside (head, head+0x96);
   - no aligned word is a RAM address strictly inside it.
   Unlike the first form, there is no exception for a frame-pool word's low
   half [design: the stricter choice; it costs 1398 only].
4. **Anchors** (in `startup_p2()`):
   - the prologue's nine words; the lock store's three; six words of the
     pool's sizing and heap call (+0x5E to +0x6C);
   - a candidate is tried at the opcodes `2F86`, `6122` (at +0x1C) and
     `251B` (at +0x5E). None is a trigger of the first form, so the first
     form's candidates are tried as today;
   - two anchors of three make a candidate. It must then match the whole
     form, or `startup_p2()` answers −1;
   - more than one complete head, of either form, answers −1. One head
     reached through two anchors counts once.
5. Everything new is under `KUI_NATIVE_EARLY_P2_FORM2`. With the switch
   off, the compiled source is today's.

**On the originals** [program: `outputs/head-entries.txt`]:
- 1399 and 1400: one head at `8C05BA60`, with no entry.
- 1398 (Vigilante 8: Second Battle, J, T36501M): head `8C05B720`, one
  entry. The halfword at `8C05B564` decodes as BSR to head+0x80. It is the
  low half of the word `8C05B11C`, a RAM address below the head, which the
  MOV.L at `8C05B54C` loads: data, but the rule refuses it. So 1398's
  discovery refuses (−3).

**Over the 426** [count: `outputs/census.txt`]:

| Discovery (the diagnosis's `drivers426.c`) | Today | With the switch |
|---|---|---|
| Family 1 | 218 | 218 |
| Family 2 | 130 | 127 |
| Family 3 | 2 (MDK2 PAL, US) | 4 (MDK2 ×2, Vigilante 8 ×2) |
| No driver (0) | 73 | 73 |
| Refused (−3) | 3 | 4 (with 1398) |

- Exactly three programs differ: 1399 and 1400 (family 2 to 3, lock
  pointer `8C0305FC` to `AC0305FC`), and 1398 (family 2 to −3).
- Today's census equals the diagnosis's `drivers426.jsonl` byte for byte.
- This census runs discovery's first three families only. The pd 1.09 and
  pd 1.07 drivers (families 4 and 5) are among the 73 rows with no
  driver, unchanged.

### 3.3 The heap call in closed form, and the record's schema (commit 1, shared) [design, program, count]

- **The pool.** The second form sizes it from the end cell's word W:
  - R4 = (W | `80000000`) & ~31;
  - R5 = ((W & `E0000000`) | `0D000000`) − 32 − R4 + `FFFFC000`;
  - the delay slot adds 32 to R4. So the pool is R4+32, for R5 bytes.
- **On the originals** [program: `outputs/form2-pool.txt`]: 1399, W
  `8C34E1A0`: `8C34E1C0` + `CADE40`; 1400, W `8C34DE80`: `8C34DEA0` +
  `CAE160`; both end at `8CFFC000`. 1398: `8C354400` + `CA7C00` (not
  admitted). These equal round 1's records' pools, and R4 and R5 at the
  call in round 1's model [record: round 1's spec, `outputs/leasecmp.jsonl`].
- **`kui_vmu_native_early_p2_form2_call()`** (new, shared). For a family 3
  driver whose one start-up is the second form, it gives the slot (the
  literal the load at +0x68 reads), the slot's word, the load, the JSR,
  the pool's first byte and its size. It refuses unless:
  - the pool is RAM, 32-byte aligned, at least 64 bytes, and does not
    wrap;
  - the load is the slot's only PC-relative consumer in the image;
  - no aligned word of the image names the slot.
- **The record's schema** (`vmu_native_resolution_cache.c`), for family 3:
  - today: load = call − 12, call at least 82 bytes past the load address,
    return = call + 4, the Maple call 26 bytes after (or the deferred
    form);
  - with the switch, also: load = call − 2, call at least 0x6A bytes past
    the load address, return = call + 4, the Maple call 0x28 bytes after,
    inside the image.
- **`early_p2_form2_call_valid()`**: the record's slot, slot word, load,
  call, return and pool equal the closed form's. The cache's discovery
  asks it for a second-form record, and the replay asks it (3.4).
- Today's K-UI never builds a second-form record, and today's schema
  refuses one.

### 3.4 K-UI's record, its rows and the replay (commit 1, shared) [code, design, count]

- Round 1's Vigilante 8 records are zero-tail start-row records [record:
  round 1's spec, 3.4]. Today the start rows are not asked for a family 3
  record ("its replay proves the call again"): the first form's call is
  proved by its anchors at every replay.
- With the switch, the rows are asked for a family 3 record whose
  second-form call holds in closed form (`rows_asked`). The closed form
  proves the call again at every replay.
- **The replay** (the resolution cache's replay, K-UI's and the stage's):
  for a second-form record, after the family 3 call sites
  (`kui_vmu_native_early_p2_calls_valid()`: the heap call at +0x6A, the
  Maple call at +0x92), the call is proved by
  `early_p2_form2_call_valid()` in place of the generic heap-call
  discovery.
- **The records** [count: `outputs/records.txt`]: 1399 `c8e5c30a…`, 1400
  `2010d005…`. Kind 1, heap family 3 (layout 2), exit family 7, replayed
  over the prefix (3,400,128 and 3,399,328 bytes), not stored. Their logs
  are round 1's: "reviewed zero tail", then "data-word proof".

### 3.5 Bit 23, the entry and K-UI's admission (commits 1 and 2) [design]

- **Bit 23** (commit 1): `KUI_NATIVE_EARLY_P2_FORM2_BIT 0x00800000` in
  `include/kui/native_exit_rule_capability.h`. It says the reader replays
  a family 3 record of the second form. It is not an exit family. Rounds
  2 and 3 take bits 24 and 25.
- **The reader's entry** (commit 1, `src/loader/retail_entry.S`):
  - a new first branch, for `KUI_NATIVE_EARLY_P2_FORM2` with round 1's
    zero tail: round 1's bits and bit 23, word `0xFC8003FF` (on round 2's
    base, round 2's bits and bit 23: `0xFD8003FF`; section 1);
  - `#error` if `KUI_NATIVE_EARLY_P2_FORM2` is set without
    `KUI_NATIVE_ZERO_TAIL` (Vigilante 8's records are zero-tail records).
- **The recipe flag** (commit 1, `Makefile.vmu-native-toy-suite`):
  `TOY_EARLY_P2_FORM2 ?= 0`. At 1 it requires `TOY_ZERO_TAIL=1`, adds
  `-DKUI_NATIVE_EARLY_P2_FORM2=1` to `FLAGS` and `NATIVE_FLAGS`, and
  rebuilds `entry_asm.o` on the configuration. Any value other than 0 or
  1 is an error.
- **K-UI's switches** (commit 2, `Makefile.dc`):
  `KUI_NATIVE_EARLY_P2_FORM2=1` on `vmu_native_discovery.o`,
  `vmu_native_resolution_cache.o` and `games_retail.o`;
  `KUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1` on `games_retail.o` only.
- **The admission** (commit 2): `kui_native_reader_admits_sdk_proof()` in
  `include/kui/native_sdk_proof_capability.h`, which both the fresh path
  and the stored record's hint path call. A family 3 record whose load is
  2 bytes before its call, fresh or stored, is admitted only where
  `kui_native_early_p2_form2_allowed()` holds:
  - the withdraw value is 1;
  - the module is the combined reader (dual);
  - the module publishes bit 23.
- **Otherwise** the launch check answers READER_TOO_OLD. Vigilante 8 is a
  standalone candidate, so the CD music route refuses before the bootstrap
  with "Only standalone New can take this game, but it has no CD music.
  Set CD music Off" ("… Off and Background loading Off" where the
  standalone module is not installed) [code: `games_retail.c`,
  `games_native_cache.inc`; count: `outputs/compare-proto-round1-word.txt`].
- **The log line** (commit 2): "Native reader: controller start-up, second
  form", when such a record is admitted (after "data-word proof").
- **Withdraw:** K-UI built with the withdraw value 0 refuses the two
  before launch, with no new reader.

### 3.6 The reader: the stage's replay and the gate (commit 1) [code, count]

- **The stage replays K-UI's record** with the shared discovery and
  resolution cache, built with the switch. For Vigilante 8's family 3
  record [count: `outputs/stage426-proto-records.txt`]:
  - the zero tail's prefix and the replay, with the second form;
  - the release head;
  - the coherence check after the image proof: the early wrapper
    `8C03A96C` has the 22-word form, its slot's literal is the initializer
    `8C03BB9C`, the initializer has the uniform prefix and binds the
    manager cell and object, and the slot overlaps no retained field;
  - the placement, and the stack rule with round 1's reserve (the stack at
    the heap call `8CFFFF8C` PAL and `8CFFFF90` US: today's rule refuses,
    the reserve admits, as in round 1).
- **The gate's installation** (`native_sdk_coherence_install()`, unchanged)
  runs after the heap initializer's first return, with the lease
  allocated. For family 3 the heap slot must hold the low hook. The gate's
  state is the one prepared from the record. Then the wrapper's slot gets
  the gate's entry (kind 0). A failure shows page 9 with 0x47.
- **The gate** runs at the wrapper's call to the initializer (its JSR at
  `8C03A994`, return `8C03A998`). It checks, in order (each refusal is the
  page "VMU FAILURE / CACHE REFUSED" with that code): 1 SR's IMASK is 15;
  2 the state is ready; 3 the kind; 4 Maple DMA idle (`A05F6C18` = 0); 5
  the lock byte through P2 is 0; 6 the lock byte through P1 is 0; 7 the
  lock cell through P1 holds the alias. Then it purges both lines and
  checks 8 the cell in RAM holds the alias and 9 the byte in RAM is 0. It
  then replays the initializer's first 12 bytes and resumes at +12.
- **Unchanged in the reader:** the worker, its first-submission proof, the
  gate's code and the low hook. The stage's code changes only through the
  shared discovery and resolution cache.
- **Round 1's records still replay** on the new stage [count:
  `outputs/stage426-base-records.txt`: 0 of 188 differ]. So round 1's
  K-UI with the new reader stops Vigilante 8 as on 14 December.

### 3.7 The first-submission proof on the model (step 0's standing check) [program, code]

[program: `outputs/model-*.json`, `outputs/lock-1399-maple.json`,
`outputs/lock-1400-maple.json`, `outputs/terms-1399.txt`,
`outputs/terms-1400.txt`, `outputs/gate-entry.txt`]

The start-up model (round 1's, as step 0 and the diagnosis ran it), with
the lock cell and the lock byte watched:
- The lock cell is written once, at step 2,635,987, by `8C05BA82` (before
  the heap call at step 2,649,123). The lock byte is not written.
- **The driver initializer's entry** (`8C03BB9C`, where the gate runs):
  step 50,917,276; PR `8C03A998` (the wrapper's call); SR `600000F1`
  (IMASK 15). The cell holds `AC0305FC` through both views, and the byte
  is 0 through both. The model has no cache: both views read one RAM
  word.
- **The Maple initializer's return** (`8C05BAF6`): step 50,931,355.
- **The worker's proof** (the diagnosis's `lockcheck.c`, built from the
  prototype tree) on that memory, with the family 3 record and the lease
  payload (`8C34E1E0`, `8C34DEC0`): the replay holds; the lock term holds
  (`AC0305FC`); the manager term holds (`8C333660`, `8C333340`). Its
  answer is STATE (−4, `FFFFFFFC`) after 66 reads, at manager+0x10B0
  (`8C334710`, `8C3343F0`).
- **Every term** (`terms.c`, in `kui_vmu_native_runtime_check()`'s order),
  both pressings alike:

| Term | Set by | At the Maple return |
|---|---|---|
| Maple `A05F6C18`, `A05F6C10`, `A05F6C14`, `A05F6C04`; the source in TX bank 0 or 1 | the submission | hold, as the boundary gives them (an idle submission, phase 0, as `lockcheck.c`) |
| The manager cell holds the initial manager | the initializer | holds |
| The lock cell holds the family's pointer (`AC0305FC`) | the start-up | holds |
| manager+0xFC4 TX and +0xFC8 RX in P2; no overlaps | the initializer | hold |
| manager+0x10A8, +0x10AC: the TX banks | the initializer | hold |
| **manager+0x10B0: the source (P2)** | the submission | **refuses: 0, not `AC1927A0` (PAL) or `AC192480` (US)** |
| manager+0x10B4, +0x10B8 (bank ^ phase), +0xFC0 | the submission | hold for phase 0 |
| manager+0x10C4 = 0; +0x10F4 = `A05F6C00` | the initializer | hold |
| **The lock byte held at 0x80** | the submission | **refuses: 0** |
| The gun flag; the two timers' callbacks | the initializer | hold |
| The 48 RX slots; live preparation's TX and RX | the initializer | hold |

  24 terms hold and 2 refuse. Both refusals are terms the submission
  sets; none other refuses (`refused_not_set_by_submission` 0).
- **What it leaves for the console:**
  - the terms the submission sets, at a real submission (the source, the
    bank and phase words, the lock byte held, the Maple registers);
  - whatever the game does between the Maple initializer's return and its
    first submission (the model stops at the return);
  - the gate on the console (3.8).

### 3.8 The gate beside the CD music reader [console, code, program, inference]

- **Family 1** [console, record]: the same gate code (kind 0) ran beside
  this reader on 14 December. Star Wars Demolition ×2 played
  (`accepted-progress.md`).
- **Family 3** [console, record, inference]:
  - MDK2 (PAL, T12501D-50) played with CD music on 9 December under the
    test reader `116aa23527c4` ("Ran well", 29.1 s of music).
  - Today's launch check, with the real reader's records, makes MDK2 (PAL)
    family 3 (kind 5, stored) on the general CD music reader (below). So
    its family 3 gate most likely ran then [inference].
  - Not on record: no report row counts the gate's passes (its count is in
    the worker's state); that sitting's K-UI is not named; that reader's
    bytes are not in evidence.
- **The 14 December page** [console]: its VALUE `AC0305FC` shows that the
  cell held the alias at the first submission, on the console. Nothing
  writes the cell between the start-up's store and the Maple return
  [program]. This supports the gate's checks 7 and 8; it does not prove
  them.
- **Vigilante 8's cache set-up** [program: `outputs/cache-argument.txt`;
  read by hand]. After its lock store, the start-up calls a routine
  through P2 (`8C032654`, which writes CCR) with the argument `0x121`: the
  instruction and operand caches on, the operand cache's RAM half on, and
  P1 write-through (copy-back clear). Then it sets CCR's 0x20 bit itself.
  Star Wars passes `0x125` (P1 copy-back). The lock store comes before
  this set-up. The gate purges both lines before it reads RAM, so a line
  left dirty by the store is written back first. How the console's
  caches behave there, the model cannot show.
- **The reader has the code path** [code, count]. `005d600b1889` already
  has, for family 3: the stage's coherence check and installation at the
  early wrapper, the gate (kind 0), and the worker's family 3 hook. It
  replays MDK2's family 3 records today. It lacks only the second form
  (3.2 to 3.4) in its replay. The prototype's stage passes Vigilante 8's
  records through every step (3.6).
- **The room:** yes (3.13).
- **What changes in the reader:** only the shared discovery and resolution
  cache built with the switch, bit 23 and the recipe flag.
- **The harness's MDK2 rows** [count: `outputs/compare-harness-sdp.txt`,
  `outputs/mdk2-builder.jsonl`; code]. The route harness of round 1 and
  the diagnosis gave a reader module without the SDK proof record
  (KUISDP01). Every delivered CD music reader has one (`005d600b1889` at
  file 0x230: `outputs/reader-records.txt`). Without it, MDK2's two kind-5
  records read READER_TOO_OLD in the harness only. With it, both are READY
  family 3, stored: PAL exit family 10, pool `8C504300` + 11,517,184; US
  exit family 11. So:
  - round 1's check 4 counted 186 READY where K-UI admits 188;
  - the diagnosis's "Today's route sends both MDK2 rows standalone" is the
    same artifact.
  The US MDK2 on the owner's raw 31-track disc goes to its exact adapter
  (`accepted-progress.md`); the PAL MDK2 takes the general reader.
- **Settled by the console run:** C1 (MDK2 PAL) runs the family 3 gate
  beside this reader on the first form, and Vigilante 8 on the second
  (section 7).

### 3.9 The lease, the stage's window and the start order [program, record, console]

- **The record's heap facts are round 1's** [count]: the same call, pool
  and lease (0x47000) in every route row. Only the driver's family and
  its lock pointer change.
- **So round 1's step 0 stands** [record:
  `docs/evidence/cdda-f1-later-round-1-step0/README.md`, round 1's spec
  `outputs/leasecmp.jsonl`]:
  - the lease: F-1's 11 checks through the game's own allocator, 11 of 11;
    1399 `8C34E1C0` to `8C3951E0`, payload `8C34E1E0`; 1400 `8C34DEA0` to
    `8C394EC0`;
  - the game's 3 requests in the model get the same addresses with and
    without the lease, from the pool's top down (`8CFF7FE0`, `8CFE7FA0`,
    `8CBFFF60`); none fails; 8,826,304 and 8,827,104 bytes stay free at
    the peak, beside the lease.
- **On 14 December** [console, code]: both launches passed the lease
  transaction (the worker is armed only after it). The stop came later, at
  the first submission.
- **The stage's window** [count]: no READY record's pool begins at or
  above `8CE00000`; the highest begins at `8CCDE420`. So the stage's end
  moving within its window changes no record's placement (as round 2's
  3.12).
- **The start order** is round 1's: the stage, the heap call (the lease),
  the gate's installation, the Maple initializer through the gate, the
  first submission under the worker's proof.

### 3.10 The other family 2 programs with a P2 store [count, inference]

[count: `outputs/p2join.txt`, from the diagnosis's `normalizers.jsonl` and
`startform.jsonl`]

| The 42 family 2 programs with a P2 store | Discovery with the switch | CD music route (today = with the switch) | Programs |
|---|---|---|---|
| Vigilante 8's form | family 3 | READY | 1399, 1400 |
| Vigilante 8's form | refused (−3) | UNSUPPORTED | 1398 |
| Other forms | family 2 | READY (stored) | 780, NBA Showtime (PAL) |
| Other forms | family 2 | POOL_OVERLAP | 19: Centipede, Walt Disney World Quest ×2, Evil Dead ×2, Gauntlet Legends ×2, Soul Reaver ×5, Namco Museum, Ready 2 Rumble ×6 |
| Other forms | family 2 | UNSUPPORTED | 12: Seventh Cross, South Park Rally ×2, Ecco ×3, NHL 2K ×2, Re-Volt ×4 |
| The reviewed family 3 prologue's words, a store 0x26 bytes in | family 2 | UNSUPPORTED | 7: WWF Attitude ×2, ECW ×5 |

- **Become family 3:** 1399 and 1400 only. **Stay family 2 with a P2
  store:** 39, of which only 780 is admitted.
- Roadsters, Suzuki Alstare and Dave Mirra are not among the 42: their
  drivers keep the cached pointer as far as the scan sees.
- **780** would most likely stop as Vigilante 8 did, at its first
  submission with CD music On [inference: the diagnosis, 6; not modelled,
  not run].
- **Recommendation: option B for the rest** (the diagnosis, 9), as its own
  K-UI-only round after this round's console result. A K-UI refusal of a
  native worker route for a cached-lock record whose program stores the
  P2 alias into that driver's lock cell. On today's route it takes exactly
  780; it guards any later round that would admit one of the other 38.
  Before it, optionally, 780's model check (minutes; ask first). A third
  start-up form for 780 is not recommended now.
- **Leaving them** costs nothing until 780 is launched with CD music On;
  then most likely a stop page.

### 3.11 What stays the same

- **Every other program's discovery, record and route** [count]: the
  census and the 426 route rows differ only as section 2 says.
- **MDK2's first form**: its census row and records are unchanged (its
  scan's triggers are untouched); the deferred start-up test on the US
  original runs with the switch off and on (check 10).
- **The worker, the gate's code, the low hook** [design]: not changed.
- **The zero tail and its rows** (round 1): unchanged; Vigilante 8's rows
  are asked for its family 3 record (3.4).
- **Other readers and modules** keep their bytes: none is built with the
  switch (check 7).
- **Other routes for the three programs** (CD music Off with Background
  New, Virtual VMU On, the standalone New reader). A second-form record is
  admitted only on the combined reader with bit 23. Today the two need
  round 1's bit 26 there, which only the CD music reader publishes. So
  elsewhere their records are refused today, and New falls back to the
  standalone reader where it is installed. That fallback depends on the
  game's SDK serial family, not on the driver's family
  (`native_cache_standalone()`). Each route should keep its outcome
  [code, inference; check 5].

### 3.12 What a refusal does

- **Before launch** (K-UI): with a reader that does not publish bit 23, or
  the withdraw value 0, the two are refused with the CD music sentence of
  3.5. 1398 keeps today's refusal: UNSUPPORTED, K-UI's log line "SDK not
  recognized; the stage would stop", and its standalone candidate, the
  same before and after [count].
- **The stage:** a record whose second-form proof fails does not replay:
  page 2, after "VERIFIED ZERO TAIL" (round 1's page). A coherence check
  that fails at the image: page 2 with 13. A failed installation: page 9
  with 0x47.
- **The gate:** "VMU FAILURE / CACHE REFUSED", PHASE 12 (hex), DETAIL
  `0002000n` with n the check (3.6), and CHECK, AT, VALUE, EXPECT; "NO
  TRANSFER". Terminal.
- **The worker:** a first-submission refusal is the NATIVE page with fault
  code 5, as on 14 December, with the term's AT, VALUE and RESULT.
- Every other refusal is as round 1's (round 1's spec, 3.10).

### 3.13 Room and the stop rule

[estimate: `outputs/room-delta.txt`, the two shared objects compiled with
the switch off and on by the repository's `sh-elf-gcc` 15.2.0, with the
stage's defines and with K-UI's]
- **The stage:** `vmu_native_discovery.o` +2,075 bytes (the matcher in
  `startup_p2` +1,200, `kui_vmu_native_early_p2_form2_call` 604, the word
  table 212); `vmu_native_resolution_cache.o` +232. About +2.3 KB of
  about 170 KB free below `8CF00000` (round 1's stage end `8CED6728`;
  round 2's `8CED68E8`) [record: their deliveries].
- **The worker, the gate and the low hook:** 0.
- **K-UI:** `vmu_native_discovery.o` +2,075, `vmu_native_resolution_cache.o`
  +264, and the admission and log line in `games_retail.o` (about 0.1 KB):
  about +2.4 KB. Round 1's K-UI has 3,104 bytes free below `8C21E000`
  [record]. About 0.7 KB would stay.
- **Beside rounds 2 and 3** [record: round 2's delivery; round 3's spec,
  3.12]: round 2's K-UI, as delivered, took 768 bytes of round 1's gap
  and leaves 2,336 bytes free below `8C21E000`; round 3's K-UI part is
  about +1 KB. On round 1's K-UI this round fits alone. On round 2's it
  needs the reductions below (about 0.8 KB would stay), and round 3 would
  then not fit as well: all three need about 3.3 KB even reduced.
  **An owner decision:** the order against round 3, and whether room is
  to be found in K-UI's first segment (outside every round's scope so
  far).
- **The build's reductions** [design; target: at most 1.5 KiB on each
  side]:
  - drive the literal checks from one table (offset, register, kind,
    value) in place of the unrolled checks;
  - share the head-entry scan with the first form's
    `startup_head_no_entries()` (one length, the exception off);
  - let the matcher give the closed form's inputs, so that
    `kui_vmu_native_early_p2_form2_call()` does not decode the head
    again.
  Each keeps every answer of checks 4, 6 and 8.
- **Stop rule.** Stop and ask before going on if:
  - the stage grows by more than 3 KiB over its base's;
  - the worker, the gate's code or the low hook changes at all;
  - K-UI grows by more than 2.5 KiB, or past its gap below `8C21E000`
    (3,104 bytes on round 1's K-UI, 2,336 on round 2's).

## 4. Commits

One behaviour change, in two source commits delivered only together,
then a record, as round 1:
1. **The shared code and the reader:** 3.2, 3.3 and 3.4 under
   `KUI_NATIVE_EARLY_P2_FORM2`; bit 23; the entry's branch and the recipe
   flag (3.5); with host tests. With today's K-UI nothing changes: K-UI
   still builds family 2 records for Vigilante 8, and the new stage
   replays them as round 1's.
2. **K-UI's side:** the switches in `Makefile.dc`, the admission, the
   withdraw value and the log line (3.5), with host tests.
3. **The reader-inputs record** (`config/distribution.json`), after the
   comparisons. No source change.

Then step 0's and the build's evidence, and the delivery record, in
docs-only commits, and `docs/gui-lines.json`'s `installed` when it is
delivered.

**Host tests, by commit** [design]:
- **Commit 1.**
  - **The second form** (a new `tests/test_native_early_p2_form2.c`,
    compiled with the switch and without), on authored images:
    - the exact form: family 3, with the heap call at +0x6A, the load 2
      bytes before, the Maple call at +0x92 and the closed-form pool;
    - each of the 53 words changed alone: no longer the form; with two
      anchors left the driver is refused (−1), with one it stays family 2;
    - each literal check broken alone (the CCR address, a lock cell other
      than the driver's, `A0000000`, `FF0F`, `0121`, an end cell outside
      the image or not naming RAM, `80000000`, `E0000000`, `0D000000`,
      `C000`, a heap target not code, R5 or R6 not RAM, each of the nine
      code targets not code): refused;
    - an entry: a BRA, BSR, BT, BF, BT/S, BF/S or MOVA target, or an
      aligned RAM word, strictly inside the head: refused; at the head
      itself or at head+0x96: accepted;
    - two complete heads, or one of each form: refused;
    - the closed form: a pool under 64 bytes, a slot named by a second
      word or loaded by a second MOV.L: refused;
    - with the switch off, each case gives today's answer.
  - **With the originals at hand** (original-backed): 1399 and 1400 give
    section 2's calls, slot and pool; 1398 is refused at `8C05B564`; MDK2
    PAL and US give today's records; `tests/test_native_deferred_maple_startup.py`
    on MDK2 US's original passes with the switch off and on.
  - **The resolution cache** (`tests/test_vmu_native_resolution_cache.c`):
    with the switch, the schema accepts the second form's shape, and a
    record whose slot, slot word, load, call, return or pool differs from
    the closed form is refused by the cache's discovery and by the replay;
    first-form and family 2 records as before; without the switch, a
    second-form record is refused.
  - **The stage** (this evidence's `stage_f2.sh` with round 1's
    `stage_check.c`, as a host case): the two family 3 records replay and
    pass the coherence check; round 1's family 2 records still replay.
  - **`tests/test_games_native_witness.py`.** The prototype's table named
    `w` fails its list of witness tables (it finds `w` twice). Rename the
    second form's table (for example `form2`), and extend the list with a
    statement that it belongs to `startup_p2_form2_at()`, which accepts no
    site. Its other pins unchanged.
  - `tests/run_native_exit_rules.sh`: its states pass, and one more with
    the new flag.
- **Commit 2.**
  - `tests/test_games_native_cache.c`, with an authored second-form image:
    - admitted with bit 23 and the withdraw value 1, with "controller
      start-up, second form", fresh and stored;
    - refused (READER_TOO_OLD) without bit 23, with the withdraw value 0,
      and on a module that is not the combined reader, fresh and stored;
    - a first-form record and a family 2 record: every case as before.
  - `tests/test_games_native_cache_hint.c`: the stored record's path gives
    the same admission.
  - `tests/test_games_native_witness.py`: two more statements:
    `KUI_NATIVE_EARLY_P2_FORM2_ALLOWED` only on `games_retail.o`;
    `KUI_NATIVE_EARLY_P2_FORM2` only on those three K-UI objects and in
    the reader's recipe flag.
  - `make test-shared-game-launch` passes.
- **Known failures at the base** (not this round's): those the base's
  delivery record names (round 1's: `test_native_stage_discovery_scope.py`,
  `toy-wire-linked-check` at `test_toy_cdda_page_relocate.c:135`,
  `route-rebind` at its default sizes, `make test-toy-test-switches`).
  They must fail the same way at each commit, and no other test may
  fail.

## 5. Checks for the build

These and no more. No mutation testing beyond the named cases. The
originals are read in place.

**Step 0 again, on the build's tree** (host only, before commit 1). This
study ran it on the prototype. Run this evidence's `run.sh` sections 3 to
9 with the merged head plus the build's sources, at the real stage end.
Report each check per program, with its values. **Stop rule:** if a check
refuses for a program, stop and ask; both pressings wait together if the
cause is shared.

**The standing check: the first submission on the model** (Q6). From this
round on, step 0 of any round that adds or changes a record on a native
worker route runs it for each such program and for each control:
1. **The model to the Maple initializer's return** (the record's Maple
   call + 4), with the lock cell and the lock byte watched; a dump there,
   and one at the driver initializer's entry.
2. **The worker's proof and every term** (the diagnosis's `lockcheck.c`,
   this evidence's `terms.c`) on that dump, with the round's record and
   the lease payload.
3. **It passes when:**
   - the lock cell holds `kui_vmu_native_lock_pointer()` of the record's
     family, and the manager cell holds the record's initial manager;
   - the proof does not answer POINTER (−3) or CONFLICT (−5);
   - every term that refuses is one the submission sets (STATE at the
     submission's own fields is expected while the model makes none).
4. **For a family 1 or 3 record, the gate's words at the initializer's
   entry:** IMASK 15; the lock cell holds the alias through both views,
   and the lock byte is 0 through both.
5. **The census guard:** over the 426, list every READY record whose
   driver keeps a cached lock pointer while its program stores the P2
   alias into that lock cell (the diagnosis's `normscan.py` and
   `startform.py`, as `p2join.py` joins them). The round must not add
   one. After this round: 780 only.
- For this round: 1399 and 1400, and the controls 681 (MDK2 PAL) and 1232
  (Star Wars Demolition PAL), whose records do not change. The controls
  cost minutes; they make a control's console result readable against
  the model.
- Where it lives for later rounds is an owner decision (section 12).

1. **The base.** The base's K-UI and reader, rebuilt from the merged head
   by their recipes, have their recorded bytes: round 1's `e3690f642191`
   and `005d600b1889` (`7b9b1310…79598edf`, `d48d8fda…28519d79a8`), or
   round 2's `31305dc93085` and `76ed0379abc9` (`6949c3a1…1f4adad4`,
   `931b2753…8f1d8b8d`).
2. **Switch off** (the deciding check). At each new commit, the reader
   built by the base's recipe without `TOY_EARLY_P2_FORM2` (the base
   reader's label) gives the base reader's bytes exactly. Beside it,
   `vmu_native_discovery.c`, `vmu_native_resolution_cache.c` and
   `games_native_cache.inc`, preprocessed without the switch, equal the
   base's (whitespace aside). This study measured it only as the route
   rows (`outputs/compare-proto-switch-off.txt`: no row differs).
3. **Host cases:** section 4's, by commit.
4. **The launch check over the 426** (original-backed, production code;
   this evidence's `route_run.sh` with `SDP=1`, the module copies made by
   `run.sh`). Against the base K-UI with the base word (the counts below
   are round 1's; on round 2's base its three READY rows stay as they
   are):
   - after commit 1, the base K-UI with the new word: every row equal,
     the module word aside (as `outputs/compare-base-kui-bit23.txt`);
   - after commit 2, with the new word: exactly 1399 and 1400 change, from
     family 2 to family 3, with the new log line, and each record equals
     the prototype's (full digests in `outputs/compare-proto-bit23.txt`);
     READY stays the base's (188 on round 1's); every other row equal;
   - with the base word, and with the withdraw value 0: the two are
     READER_TOO_OLD with the standalone candidate (READY 186 on round
     1's), as
     `outputs/compare-proto-round1-word.txt`;
   - **the production admission on the actual reader bytes** (AGENTS.md):
     the same run with the built reader file as the module gives the new
     word's rows.
5. **The three programs' other routes.** K-UI's launch check for 1398,
   1399 and 1400 on each other route it offers them (Background New with
   CD music Off; Virtual VMU On; the standalone New reader), with today's
   K-UI and with the new one: each outcome as today (a refusal stays a
   refusal; the standalone candidate as today). Any other change: stop and
   ask.
6. **The census.** The diagnosis's `drivers426.c` from the build's tree,
   with the switch: exactly the three programs differ, as
   `outputs/census.txt`.
7. **Other modules keep their bytes** (pd 1.07 round 3's `check8.sh`): the
   installed and test dual readers, the physical root, the 24 Windows CE
   recipes, the CART lease reader, and the MDK2 and Toy Commander exact
   adapters.
8. **The stage over the records.** This evidence's `stage_f2.sh` at the
   base's stage end and at the new one, built from the new reader's sources
   with its switches, with the stacks at the call: the two pass (as
   `outputs/stage426-proto-records.txt`), and all 188 records give the same
   answers at both ends.
9. **VGA and the catalog.** `make test-game-vga`;
   `tools/check_native_test_vga.py` on the new reader: the handoff, the
   catalog and the packaged boot stage (AGENTS.md).
10. **MDK2's deferred start-up**: `tests/test_native_deferred_maple_startup.py`
    on MDK2 US's original, the switch off and on.
11. **Room** within 3.13's stop rule.
12. **The gateway pin.** `tools/check_vmu_native_cache_gateway.py` pins
    the SHA-256 of `vmu_native_resolution_cache.c`
    (`32dd8684…3d093`), and asks for a re-proof when the file changes.
    The base's file already differs (`96b4cefe…14c8ff2`, since `8f841f10`,
    pd 1.07 round 4). Report whether the tests that import the tool pass
    or fail as at the base. Do not change the pin in this round (section
    12).

One independent read of the two source commits.

## 6. Delivery

A manual-copy ZIP, named in America/Chicago time with both builds:
`KUI-CD-Music-f1form1b-<DDMMMYYYY>-<HHMM>-CST-<K-UI build>-<reader build>.zip`.
It holds:
- `KUI/boot.kui` and `KUI/runtime.kui`: the new K-UI, identical;
- `KUI/apps/games/retail-native-cdda.kui`: the new reader;
- `KUI/SURVEY/STREAM.TXT`: blank (100 slots, a new ID);
- `CONTROL/KUI/boot.kui`, `CONTROL/KUI/runtime.kui` and
  `CONTROL/KUI/apps/games/retail-native-cdda.kui`: the base pair
  (round 2's `31305dc93085` and `76ed0379abc9`, or round 1's
  `e3690f642191` and `005d600b1889`), to go back;
- `README.txt`, `INVENTORY.json`, `SHA256SUMS.txt`.

Not in it: KUPs, banks, selection records, settings, cards, saves, games,
other modules. The README's first step: confirm that the Diagnostics
page's first line names the new K-UI build (no photo). Both halves must be
copied:
- a new K-UI with the base reader refuses Vigilante 8 before launch
  ("Only standalone New can take this game…");
- the base K-UI with the new reader stops Vigilante 8 as on 14 December.

Before packaging: `runtime_package verify` on the modules, `--verify-gui`
of the K-UI against the staged software, and `check_gui_lines.py`, as
round 1. Record the K-UI as `installed` in `docs/gui-lines.json`.

## 7. The console round

Background loading New (X), CD music On, Virtual VMU Off; a cold CD boot
from the copied root before each disc (not Restart K-UI). Bring back
`KUI/SURVEY/STREAM.TXT`.

| Run | Disc | `1ST_READ.BIN` CRC-32 | Before | Look for |
|---|---|---|---|---|
| 1 | Vigilante 8: Second Offense (PAL, T13002D) | `8B124A00` | Stopped at its first submission: fault code 5 at `8C0305F8`, `AC0305FC`, `FFFFFFFD` (14 December) | "VERIFIED ZERO TAIL"; no page; the title screen and the pad work; a match with music for a few minutes |
| 2 | Vigilante 8: Second Offense (US, T13002N) | `4553A3B1` | The same | The same |
| C1 | MDK2 (PAL, T12501D-50) | `E1852F48` | Ran well with CD music (9 December, test reader `116aa23527c4`) | Plays with music, as then; no page |
| C2 | Star Wars Demolition (PAL, T13010D-05) | `ED2B99ED` | Played with CD music (14 December, round 1: 72.2 s, 12 rings dry) | As then |

- **Why C1:** the round changes the family 3 code that MDK2 (PAL) runs:
  `startup_p2()`, the call sites, the schema and the replay, in K-UI and
  in the stage. MDK2 (PAL) is the one other family 3 program on this
  route (the US pressing goes to its exact adapter). It must keep its
  record and play. It also runs the family 3 gate beside this reader on
  the first form, which 3.8 leaves to the console. If Vigilante 8 fails
  at the gate while C1 plays, the cause is in the second form or in
  Vigilante 8's cache set-up.
- **Why C2:** the reader is a new build, and every CD music launch runs
  its stage's changed discovery and replay. Star Wars Demolition has the
  same kind of start-up as Vigilante 8 and runs the same gate (kind 0),
  with P1 copy-back. It is round 1's accepted route and must play as
  before. If Vigilante 8 fails at the gate while C2 plays, the difference
  in cache set-up is the first suspect.
- **Not run:** the other CD music games. Check 4 shows their routes and
  records unchanged; check 8 the stage's answers; check 7 the other
  modules' bytes.
- STREAM.TXT's CRC-32 settles which program ran.
- End each run as in earlier rounds, and note where the console goes.

**The decision it answers:** can K-UI and the CD music reader run
Vigilante 8 as family 3, its start-up's P2 alias guarded by the coherence
gate, past the first submission and into play with music? If yes, the
two join the CD music route, the 14 December stop is closed, and the
family 3 gate is proved beside the CD music reader on both forms.

**Expected** [inference]: both pressings show "VERIFIED ZERO TAIL", start
with no page, and the pad works. Music where the game plays its tracks,
which this study did not read. C1 and C2 play as before.

| Result | Meaning | Next |
|---|---|---|
| K-UI's refusal before the bootstrap ("Only standalone New can take this game…") | The reader in place does not publish bit 23, or the withdraw value is 0 | Check the Diagnostics line and that the new reader is in place; then K-UI's log |
| Vigilante 8: fault code 5 at `8C0305F8`, `AC0305FC`, `FFFFFFFD` | K-UI made a family 2 record: the base K-UI ran | Check the Diagnostics line; copy both halves |
| "VMU FAILURE / CACHE REFUSED", DETAIL `0002000n` | The gate refused at the driver's initializer: n 1 IMASK; 2 not ready; 3 kind; 4 Maple DMA busy; 5, 6 a lock byte not 0 (P2, P1); 7 the P1 cell not the alias; 8 the RAM cell not the alias after the purge; 9 the RAM byte not 0 | Note CHECK, AT, VALUE, EXPECT. A diagnosis for the strongest model (ask first). With C1 and C2 playing: Vigilante 8's cache set-up first (3.8) |
| Page 9 with 0x47 | The stage could not install the gate | A build defect or another image: compare the CRC-32; a diagnosis (ask first) |
| Page 2 after "VERIFIED ZERO TAIL", or page 2 with 13 | The stage did not replay the record, or its coherence check refused at the image | K-UI and the reader differ: check both builds against the record |
| Fault code 5 with `FFFFFFFC` (STATE) or another AT | A later term of the first-submission proof refused | The AT names the term (3.7's table: `8C334710` or `8C3343F0` the source, `AC0305FC` the lock byte). A diagnosis (ask first) |
| Fault code 5 with `FFFFFFFB` (CONFLICT) | The banks overlap a retained field | A diagnosis (ask first) |
| Plays; no music | The worker holds; the silence is elsewhere | The card's and the output's rows (`CD C`, `CD O`), as earlier rounds |
| A hang with no page | A lease that starves the game; or the game | [lease-starves-pool.md](lease-starves-pool.md) first; then the same disc with Background loading Off: if it fails there too, it is the game's own |
| The 0x100 page in play | The game left, or started its heap again | Note the page's values; the same disc with CD music Off |
| FAULT 0x30 in play | The release check refused a game's release | As round 1 |
| The Dreamcast menu where K-UI is expected | Exit family 7's hook | Diagnose the exit family |
| A control differs | The changed shared lines reached it | Stop. Run it on `CONTROL/` |

## 8. The estimate

- **This round:** step 0 again with the standing check (host, about 1 to
  2 hours); one build of about 1 to 2 days, the reductions included; one
  console round; 0 or 1 fix round [estimate].
- **Playable with CD music On after the round:** 2 programs (1 game) if
  it holds. About 2 in 3 that both pressings play past the first
  submission with music [estimate; base rates: the same gate with the
  same kind of start-up, Star Wars Demolition, 2 of 2 on 14 December;
  MDK2 (PAL), 1 of 1 on 9 December; against: the cache set-up and the
  submission's terms, which only the console shows].
- **After it** [estimate]: option B for 780 and the rest, about half a day
  to a day (the diagnosis, 9).

## 9. Model and effort

"The build model" is the one the owner uses for builds; "the strongest
model" is the one the owner keeps for hard work (AGENTS.md).

| Step | Model and effort | Ultracode |
|---|---|---|
| A review of 3.2, 3.3 and 3.8 before the build, if the owner wants one | The strongest model, max. It uses the owner's usage of it: ask the owner first | off |
| Step 0 again, on the build's tree, with the standing check | The build model, high | off |
| The build from this spec (commits 1 to 3, checks 1 to 12) | The build model, high | off |
| The one independent read | The build model, high, as a separate agent | off |
| Packaging and records | medium | off |
| Reading a console result that is as expected | medium | off |
| Diagnosing a result that is not (a CACHE REFUSED page, fault code 5 at another term, a hang) | The strongest model, max. It uses the owner's usage of it: ask the owner first | off |
| 780's model check (optional; ask first) | The build model, low | off |
| Option B: the guard's spec and build | The build model, high | off |

- **This study's judgement:** no part of the design needs the strongest
  model to be built. The form is exact (53 fixed words, 13 literals, 9
  code targets, no entry). It is proved on both pressings' originals.
  The census shows no false family 3 over the 426. Every new step either
  holds on the host for the two or refuses. The gate, the worker and the
  low hook do not change.
- **What the owner may want reviewed:** 3.2 (whether the form and its
  entry rule can admit a start-up that is not the one proved), 3.3 (the
  closed form and the schema) and 3.8 (the gate under Vigilante 8's cache
  set-up). Only 3.8's question costs a console round if wrong, and
  neither the host nor a review settles it: the console run does. That is
  why the review is offered, not required.

## 10. Not established

- **Round 2's source.** The counts, the prototype and the room are on
  round 1's source. Round 2's build reached this branch after the
  study's run; nothing here ran on its tree beyond the patch's dry run
  (section 1). The build's step 0 and checks 4, 6, 8 and 11 run on its
  base.
- Nothing here was built for delivery or run on a console. The prototype
  was compiled on the host only (the route harness, the census, the stage
  check, the model tools, the room objects): never linked into a reader
  or a K-UI image, never packaged.
- The switch-off identity of the reader (`TOY_EARLY_P2_FORM2=0` giving
  `005d600b1889`'s bytes): no reader was built. The prototype tree with
  the switch off gives today's route rows exactly. Check 2 measures it.
- The host tests of section 4: not written.
- **The console's caches at the gate** under Vigilante 8's cache set-up
  (3.8). The model has no cache.
- The terms the submission sets, and the Maple registers at a submission:
  the model makes none.
- Anything between the Maple initializer's return and the first
  submission.
- Maple DMA idle at the gate, on the console.
- That MDK2's family 3 gate ran on 9 December (an inference: no report row,
  that sitting's K-UI not named, its reader's bytes not in evidence).
- 1398: refused by the stricter entry rule; not modelled; why K-UI
  refuses it on the CD music route was not studied.
- Whether Vigilante 8 plays its tracks through the drive, and so whether
  music is heard; its sound driver was not read.
- Play past the model; the game's exit; saves.
- Repeat launches: the records are not stored (round 1's zero tail), so
  they are built again at each launch. K-UI-to-bootstrap time is not
  measured.
- 780: not modelled, not run.
- The three programs' other routes: not run here (check 5).
- The P2-store scan covers discovery's families 1 to 3; the pd 1.09 and
  pd 1.07 records (17 READY) were not scanned.
- Room: estimates from objects compiled on the host, not linked images.
- Whether the owner still has both Vigilante 8 discs and MDK2 (PAL) at
  hand: all three ran in December [record].

## 11. Working names

- **The first form, the second form:** MDK2's and Vigilante 8's family 3
  start-ups.
- **Functions:** `startup_p2_form2_at()`, `startup_p2_form2_head()`, the
  anchors `form2_prologue`, `form2_anchor_lock()`, `form2_anchor_heap()`;
  `kui_vmu_native_early_p2_form2_call()` (out[6]: slot, slot word, load,
  JSR, pool's first byte, its size); the cache's
  `early_p2_form2_call_valid()`; K-UI's `kui_native_early_p2_form2_allowed()`.
- **Capability bit 23:** `KUI_NATIVE_EARLY_P2_FORM2_BIT 0x00800000`; word
  `0xFC8003FF`.
- **Switches:** `KUI_NATIVE_EARLY_P2_FORM2` (the shared discovery and
  resolution cache; the reader's recipe; three K-UI objects),
  `KUI_NATIVE_EARLY_P2_FORM2_ALLOWED` (K-UI's withdraw value,
  `games_retail.o` only); the recipe flag `TOY_EARLY_P2_FORM2`.
- **The line:** K-UI's "Native reader: controller start-up, second form".
- **The standing check:** the first submission on the model (section 5).

## 12. What's next

**The owner's decisions:**
1. **This design:** go ahead as written (bit 23; the stricter entry rule
   that refuses 1398), or have the strongest model review 3.2, 3.3 and
   3.8 first (ask first).
2. **Base, room and order** (section 1, 3.13): the build waits for round
   2's console result and stacks on the pair it leaves accepted. On
   round 2's K-UI (2,336 bytes free) this round needs the reductions; on
   round 1's it fits alone. All three rounds do not fit at today's
   estimates. Which goes before round 3, and whether room is to be found
   in K-UI's first segment.
3. **NBA Showtime (780) and the other 38** (3.10): option B as its own
   K-UI-only round after this round's console result (recommended), with
   780's model check first if wanted (minutes; ask first); or leave them.
4. **Where to record the harness's MDK2 rows** (3.8): round 1's check 4
   counted 186 READY where K-UI admits 188, and the diagnosis's "Today's
   route sends both MDK2 rows standalone" is the same artifact. Round 2's
   delivery counts "READY 186 → 189", which reads as the same harness
   [inference]. This spec does not edit `accepted-progress.md`, the
   delivery records or the diagnosis.
5. **The standing check's home** for later rounds (for example
   `docs/shared-loader-vmu-regressions.md`), and whether round 3 carries
   it at its step 0 (its spec lacks it: the diagnosis, 8). Round 2's step
   0 ran a first-submission lock check (its delivery: STATE for its three
   programs, never POINTER).
6. **The gateway pin** (check 12): leave it as it stands, or have it
   re-proved and updated in its own step.

**Later** [design]:
- 1398 (Vigilante 8: Second Battle): if K-UI's other refusals of it are
  ever lifted, the entry rule's frame-pool exception is its own question.
- 780's third form: not recommended while option B covers it.
