<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: F-1's later kinds, round 2: the second heap calls

Written 14 December 2026, 09:50 CST, from round 1's sketch of this
round ([cdda-f1-later-round-1-spec.md](cdda-f1-later-round-1-spec.md):
3.1 and 12), F-1's spec ([cdda-f1-pool-table.md](cdda-f1-pool-table.md):
8, "The other 15"), Unreal Tournament's second heap start
([cdda-unreal-round-1.md](cdda-unreal-round-1.md),
[cdda-unreal-round-2.md](cdda-unreal-round-2.md)), the H2 spec's note on
DIRECT32 ([cdda-h2-spec.md](cdda-h2-spec.md): 5.10) and the roadmap's
step "F-1 later kinds" ([cdda-finish-roadmap.md](cdda-finish-roadmap.md)).
The study of the five restart-row programs and this round's spec are
one step. **Not built. Not run on a console.** For a build at high
effort, once section 1's conditions hold. The evidence is in
[`evidence/cdda-f1-later-round-2-spec/`](evidence/cdda-f1-later-round-2-spec/README.md),
with the prototype as `proto.patch`. It follows round 1's form and
stacks on round 1 (section 1).

Tags: [program] read in the owner's programs, by the start-up model or
by hand (addresses and short facts only); [code] this repository's
source at `c46c020d` (the source of round 1's delivered K-UI
`e3690f642191` and reader `005d600b1889`); [record]; [console]; [count]
a host count; [estimate]; [inference]; [design] a choice made here.

## In short

- **The five programs fall into two forms** [record, program]:
  - **Two slots, two calls: this round.** Rippin' Riders (US,
    MK-51010), Snow Surfers (PAL, MK-5101050) and Spec Ops II: Omega
    Squad (PAL, T45004D 50).
    - Each has one heap initializer (TAIL32) and two literal slots that
      hold it.
    - The SDK's start calls it through the first slot. A routine of the
      game's own calls it again, through the second slot, with the same
      pool.
    - K-UI's heap scan sees two slots and gives no answer (−2). So K-UI
      refuses all three today ("SDK not recognized") [count].
  - **One slot, loaded twice: round 2b** (3.14). Roadsters (PAL, US).
    - It uses the other allocator form, DIRECT32.
    - A restart routine loads the start-up slot again and jumps through
      it, from three places in play.
    - It needs a DIRECT32 restart handler. The records give that design
      to the strongest model.
- **When the second call comes** [program]:
  - **Rippin' Riders and Snow Surfers** are one game in two pressings.
    The second call comes once per launch, at boot, from state 0 of the
    game's main loop. That is as read: the model does not get that far.
  - **Spec Ops II:** at its intro, and before each mission, from its
    movie routine (as read). In the model the intro's call comes at step
    55.9 million, before the game's first request.
- **The change** [design]. One behaviour change, in two source commits
  delivered together. It reuses Unreal Tournament's (UT's) machinery
  whole:
  - **K-UI** (3.2 to 3.4). Three call rows in UT's reviewed second heap
    start, with no data word (UT's rows have one).
    - The proof is UT's: one TAIL32 allocator; exactly the two listed
      slots; each slot's call proved; both calls with the same pool.
    - The record takes the start-up call, as UT's does.
    - A launch check admits a listed program only with a reader that
      publishes bit 24. It has a withdraw value.
  - **The reader's stage** (3.5). For the three images only, it proves
    the second call in RAM before any patch (new detail 0x5C on page 9).
    Then it points the second slot at the existing heap restart
    handler, as it does for UT.
  - **The entry** (3.6): bit 24, word `0xFD0003FF`.
  - **The worker does not change.** Its handler, step checks and release
    exception are UT's. They are accepted on the console [record]:
    - UT;
    - Spec Ops (US) and Heisei Mahjong (fix H1);
    - Boku Doraemon's soft reset (fix H2-A).
- **The prototype** [count, program]:
  - **The 426.** With the prototype K-UI and a reader word with bit 24,
    exactly the three rows change: UNSUPPORTED to READY (186 to 189),
    each stored.
    - With round 1's word, or with the withdraw value 0, the three stay
      UNSUPPORTED, with the new log line.
    - Round 1's K-UI with the new word: no row changes.
  - **The stage.** The reader's stage check replays the three records.
    They pass the release head, the coherence check, the placement and
    the stack rule.
  - **The originals.** Every fact the new proof checks holds on them, and
    each second call names the record's pool.
  - **Room.** Stage +444 bytes. The worker, the auxiliary and the low
    reader do not change. K-UI about +0.9 KB. Built without the switch,
    the reader is round 1's, byte for byte.
- **The lease** [program, count]:
  - In the model, every game request gets the same address with and
    without the lease (32,766, 32,766 and 1 compared). None fails.
  - Spec Ops II's second start runs in the model. The handler's three
    calls there give the first install's placeholder and lease again.
  - 9.87 to 10.47 MB stay free beside the lease at the peak (3.9).
- **Reach** [count, record]: 3 programs, 2 games, 3 soundtrack discs
  (15, 15 and 8 audio tracks).
- **Vigilante 8** (3.13). No link to these three was found.
  - Its stop (fault code 5) is the worker's controller check, not the
    heap path.
  - Its families (driver 2, DIRECT32, exit 7) are not these three's
    (driver 1, TAIL32, exit 4).
  - Roadsters does share Vigilante 8's families. So its round waits for
    Vigilante 8's diagnosis.
- **One round or two: two.** This round for the three. Roadsters in
  round 2b, after a design study on the strongest model, which needs the
  owner's go-ahead.
  - Cool Boarders Burrrn ×2 (J), which F-1's spec lists with the
    two-slot form, is DIRECT32 as well. It cannot use this round's
    handler, and could go with round 2b (section 12).
- **Console**: the three (the pressings at hand) and two controls:
  Spec Ops: Omega Squad (US, T41704N) and POD SpeedZone (US).
- **Estimate**: step 0 again at the build (host), one build, one console
  round; 0 or 1 fix round. No part of this round is judged to need the
  strongest model (section 9).

## 1. Baseline and scope

- **Round 1 is the base** [record:
  [cdda-f1-later-round-1-delivery.md](cdda-f1-later-round-1-delivery.md)].
  - **K-UI `e3690f642191`:** boot.kui and runtime.kui identical,
    3,896,756 bytes, SHA-256
    `7b9b13107d360a658dfd2877d20dc227ca9e1db703ec14d7a1d1c30579598edf`,
    payload CRC32 `01F791B1`.
  - **The CD music reader `005d600b1889`:** 369,500 bytes, SHA-256
    `d48d8fda3af5d052c8fe64bc5aa70a2a02bc2fb0ba7a3f0dbf664b28519d79a8`,
    payload CRC32 `C5D54454`, word `0xFC0003FF`, lease 0x47000.
  - **Its console run, 14 December** [console]:
    - Star Wars Demolition (PAL, US) played with music and was accepted.
    - Vigilante 8: Second Offense (PAL, US) stopped with fault code 5.
      It is being diagnosed.
  - Below round 1 is the accepted pair: K-UI `fb41effd8238` with the
    reader `36dda6dc085a` [record: `accepted-progress.md`].
- **How this round stacks on round 1** [design]:
  - **The reader:** round 1's recipe plus `TOY_HEAP_CALL=1`. The new
    flag requires `TOY_HEAP_START=1` and `TOY_ZERO_TAIL=1`. The word is
    round 1's `0xFC0003FF` plus bit 24: `0xFD0003FF`.
  - **K-UI:** round 1's K-UI plus this round's rows and check.
  - **The three do not use what round 1 added.** Their stage answer has
    no zero tail, and their stack at the call is in the IP window
    (`outputs/stage-r2.txt`). Their pools end at `8D000000`. They need
    round 1 only as the base the two builds start from.
- **If round 1 is fixed**, because Vigilante 8's diagnosis leads to a
  change:
  - Build this round on the fixed pair. Check 1's base bytes become the
    fixed builds'.
  - The stop is in the worker's controller check (3.13), and this round
    does not change the worker. So the two changes should not meet.
  - If the fix changes the stage's restart bind, the entry's word or
    K-UI's admission, merge it first, then run checks 2 and 4 again.
  - A fix must not take bit 24 (this round) or bit 25 (round 3).
- **If round 1 is withdrawn**, build this round on the accepted pair
  (`fb41effd8238`, `36dda6dc085a`). Then:
  - `TOY_HEAP_CALL` requires `TOY_HEAP_START=1` and
    `TOY_PD107_RAM_END=1` in place of `TOY_ZERO_TAIL=1`.
  - The entry's new branch is built on pd 1.07's flags only, and the
    word is `0xF80003FF` plus bit 24: `0xF90003FF`.
  - K-UI's change applies to `fb41effd`'s files as it does to round 1's.
    Round 1 did not touch these lines [inference; not built].
  - Check 1 uses the accepted pair's bytes. Check 4's READY count would
    go from 182 to 185 [estimate; not measured].
  - This is an owner decision.
- **Round 3** (the late route bind, spec only) is independent of this
  round. Both stack on round 1. Whichever is built second merges:
  - the entry's word: one branch with both bits, `0xFF0003FF`;
  - the recipe flags and the toy-suite configuration line;
  - K-UI's two launch checks.
  Its checks 2 and 4 then run on the merged tree.
- **Kept as it is:** the CART lease reader `be05b52800ec`, and every
  other reader and module.
- **Read first:**
  - `docs/accepted-progress.md`, as AGENTS.md asks;
  - [lease-starves-pool.md](lease-starves-pool.md), before reading any
    hang.
- **Conditions before commit 1:**
  1. Vigilante 8's diagnosis has been read. The owner says which base to
     build on: round 1's pair, a fixed pair, or the accepted pair.
  2. Verify remote Main's head and merge it if it moved. Run
     `python3 tools/check_gui_lines.py` from the clean checkout and merge
     any line it names.
  3. Rebuild the base's reader and K-UI and confirm their bytes
     (check 1).
  4. Step 0 on the build's tree (section 5). If a check refuses for a
     program, stop and ask before commit 1.
- **In scope:** the Games loading path for the CD music route:
  - K-UI's reviewed rows, query and launch check;
  - the reader's stage (the call rows and their proof), the entry's word
    and the recipe flag;
  - their tests.
- **Not in scope:**
  - Roadsters (round 2b, 3.14) and Cool Boarders Burrrn (section 12);
  - round 3;
  - every other reader and route: the standalone New reader, Background
    New without CD music, Virtual VMU On, the WinCE and Smash routes;
  - menus, start-up, branding, the updater.
- **By the owner's standing request of 5 December:** step 0 and the
  checks in section 5, and no more. No mutation testing beyond the named
  cases. One independent read.

## 2. The behaviour change

| Program | Disc | Audio tracks | Today | File | When the second call comes | Pool | After |
|---|---|---|---|---|---|---|---|
| 1017 | Rippin' Riders (US, MK-51010 V1.001) | 15 | UNSUPPORTED | 1,395,392 | Once, at boot (as read) | `8C1EAB20` + `E154E0` | READY, stored |
| 1173 | Snow Surfers (PAL, MK-5101050 V1.001) | 15 | UNSUPPORTED | 1,396,352 | Once, at boot (as read) | `8C1EAEE0` + `E15120` | READY, stored |
| 1216 | Spec Ops II: Omega Squad (PAL, T45004D 50 V1.002) | 8 | UNSUPPORTED | 1,004,180 | At the intro (model step 55.9 million) and before each mission (as read) | `8C54FCA0` + `AB0360` | READY, stored |

Sources: [count: `outputs/compare-proto-bit24.txt`]; [program:
`outputs/calls.txt`, `outputs/lease2.jsonl`]; [record: the owner's
library].

- **Audio tracks** are the disc's high-density audio tracks (19, 19 and
  12 tracks in all).
- **The families.** All three: TAIL32 (heap family 1, layout 1), driver
  1, exit family 4. Each pool ends at `8D000000`.
- **K-UI's log today:** "Native reader: SDK not recognized; the stage
  would stop".
- **The CRC-32 of each `1ST_READ.BIN`**, as `KUI/SURVEY/STREAM.TXT`
  names a program: 1017 `21E782DA`, 1173 `D3654606`, 1216 `FAE050B6`.

**No other program of the 426 changes** [count, design]:
- The rows list three images by size and SHA-256. K-UI's new check and
  the stage's new proof act on those only.
- Check 4 shows it over the 426: 3 rows of 426 change.

## 3. The rules

### 3.1 The patterns

[program: `outputs/calls.txt`, `outputs/pool2.txt`, `outputs/tail32.txt`;
the routines and their callers read by hand with `dis.py`]

**What all three share:**
- **One TAIL32 heap initializer.** Its first six instructions are
  `2FE6 6E53 741F D249 D347 E5E0`, the form the handler replays.
- **Its whole body** (initializer, allocate and release: 0x1D0 bytes) is
  the same, instruction for instruction, as these programs' [count:
  `outputs/tail32.txt`]:
  - Spec Ops (US);
  - Heisei Mahjong;
  - UT (PAL).
  Only data differs: the literal pool (+0x128 to +0x143) and, in
  Rippin' Riders and Snow Surfers, one halfword of padding before it
  (+0x126), which a branch steps over. Those three programs run with the
  handler on the console [record].
- **Two slots.** Exactly two aligned words hold the initializer: the
  start-up slot and the second slot.
  - Each is loaded once, by one long PC-relative load.
  - No aligned word names either slot.
- **The finish.** Before its second call, each routine calls the
  initializer's finish (initializer + 0x5A). It returns at once (`RTS`,
  `NOP`).
- **The pool.** Each routine works its pool out from one cell, which
  holds the program's end, as the start-up call does:
  - base = (word | `80000000`) & ~31;
  - end = (word & `E0000000`) | `0D000000`;
  - R4 = base + 32, and R5 = end − base − 32.
  The cell has three references: the start-up call, the second routine
  and the start code's bss clear. All three only read it. Worked out
  from the file, each second call names the record's pool
  (`outputs/pool2.txt`).
- **After the second call returns**, nothing reads R0, the
  initializer's result:
  - Rippin' Riders' and Snow Surfers' routines write R2 to R7 before
    they read them, clear two tables of 64 words and return. Their
    caller does not read R0.
  - Spec Ops II's routine returns at once, and its caller writes R0 and
    R2 first.
  - The handler returns with R0 = 0. R1 to R7 are the C convention's
    scratch registers, which no caller keeps across a call. UT's and
    H1's callers were read the same way
    ([cdda-unreal-round-2.md](cdda-unreal-round-2.md) 5.5;
    [cdda-d1-spec-s-h1.md](cdda-d1-spec-s-h1.md) 1.6).

**Per program:**

| | Rippin' Riders (1017) | Snow Surfers (1173) | Spec Ops II (1216) |
|---|---|---|---|
| Initializer; allocate; release | `8C0C71F0`; `8C0C72D2`; `8C0C73A0` | `8C0C75B0`; `8C0C7692`; `8C0C7760` | `8C0CE18C`; `8C0CE26E`; `8C0CE33C` |
| Start-up slot (K-UI's record) | `8C081938` | `8C081C78` | `8C04F2F0` |
| Start-up call: load (register), JSR, return | `8C0818B2` (R3), `8C0818BC`, `8C0818C0` | `8C081BF2` (R3), `8C081BFC`, `8C081C00` | `8C04F21E` (R0), `8C04F220`, `8C04F224` |
| Second slot | `8C081A44` | `8C081D84` | `8C04F3F0` |
| Second routine | `8C0819C6` | `8C081D06` | `8C04F39C` |
| Second call: load (register), JSR, return | `8C0819E8` (R3), `8C0819F2`, `8C0819F6` | `8C081D28` (R3), `8C081D32`, `8C081D36` | `8C04F3CE` (R0), `8C04F3D0`, `8C04F3D4` |
| Between the load and the JSR | `3508 2F02 6403 75E0` | the same | none |
| Delay slot | `7420` (ADD #32,R4) | `7420` | `0009` (NOP) |
| Pool cell, and its word in the file | `8C15619C`, `8C1EAB00` | `8C15655C`, `8C1EAEC0` | `8C0F7D9C`, `8C54FC9C` |
| Pool, both calls | `8C1EAB20`, 14,767,328 bytes | `8C1EAEE0`, 14,766,368 | `8C54FCA0`, 11,207,520 |
| Who calls the second routine | State 0 of the main loop (handler `8C05D376`; load `8C05D480`) | The same (`8C05D636`; `8C05D740`) | The movie routine `8C067A58` (load `8C067CA0`) |
| Stack at the first call (model) | `8C00F3D0` | `8C00F3CC` | `8C00F37C` |
| Stack at the second call (model) | not reached | not reached | `8C00F39C` |

The four instructions between the R3 form's load and its JSR are
`SUB R0,R5; MOV.L R0,@R15; MOV R0,R4; ADD #-32,R5`. The start-up call
has the same form, with `MOV.L R0,@(12,R15)` (`1F03`) for the second.

**When the second call comes:**
- **Rippin' Riders and Snow Surfers** (one game: the same code at
  shifted addresses).
  - State 0 of the main loop waits for a call (`8C0C69D4`; Snow Surfers
    `8C0C6D94`) to return 0, then calls the second routine and goes on.
    The routine calls the finish, then the initializer through the
    second slot.
  - As read, state 0 runs once per launch, at boot. So the second start
    comes once, at boot, after the first loads.
  - **The model does not reach it** [program: `outputs/lease2.jsonl`].
    Its drive calls do no work, so the model stays in the boot's file
    reads to its step limit: a loop that takes and frees a 2 KB block
    (caller `8C082F06`; Snow Surfers `8C083246`). The peak live total,
    4,002,400 bytes, is the first 4 MB request and one such block. The
    model was set to return 0 at once from state 0's wait, and was never
    asked (skips 0).
- **Spec Ops II.**
  - The movie routine `8C067A58` calls the second routine. The movie
    routine is called from five places [program, as read]:
    - two at start-up (`8C04E3C0`, `8C04E3CA`);
    - three on the mission path (`8C066266`, `8C066334`, `8C066364`).
  - In the model the second call comes at step 55.9 million, at the
    intro, before the game's first request. Its R4 and R5 are the
    record's, and its stack is `8C00F39C` [program:
    `outputs/lease2.jsonl`].
  - So the second start comes at the intro and, as read, before each
    mission.
  - **Spec Ops: Omega Squad (US, T41704N) is the same game.** It starts
    its heap again through H1's routine row. On 8 December it played
    into missions with no page [record:
    [cdda-h1-result.md](cdda-h1-result.md)].

### 3.2 K-UI: the call rows (commit 1)

[code: `src/core/vmu_native_heap.c`,
`kui_vmu_native_heap_reviewed_reinit()` at line 1196; prototype]
1. **Three rows** in `reviewed_reinits[]`, under
   `KUI_NATIVE_HEAP_RESTART_CALL`:
   - the image's size and SHA-256;
   - `slot`: the start-up slot;
   - `again`: the second slot;
   - `data`, `again_data` and `data_value`: 0.
2. **`reviewed_slot()`.** With `data` 0, the slot must hold the
   initializer, and nothing is asked of the word below it. UT's rows
   keep their data-word test.
3. **Everything else is UT's reviewed proof:**
   - the plain discovery is ambiguous;
   - one TAIL32 allocator, found as the discovery finds it;
   - exactly the two listed pointer copies of the initializer;
   - `call_discover()` gives exactly one call for each slot, with no word
     excused;
   - both calls name the same pool.
   The record takes the start-up slot and its call.
4. **Where it runs.** Only where UT's does: the plain discovery is
   ambiguous, and the data-word proof is allowed beside a rule bit
   (`src/core/vmu_native_resolution_cache.c:336–343`). That is the CD
   music route with Virtual VMU Off. Elsewhere the three stay as today.
5. **The log.** `kui_vmu_native_heap_reviewed_image()` now lists the
   three too, so K-UI's log says "reviewed second heap start" for them.

### 3.3 K-UI: the query (commit 1)

`kui_vmu_native_heap_restart_call_image(sha256, bytes)`, declared in
`include/kui/vmu_native_heap.h` under the switch. It is true for a
listed row with no data word. Only the launch check asks it.

### 3.4 K-UI: the launch check (commit 1)

[code: `src/apps/games_native_cache.inc`; prototype]
1. **The bit and the withdraw value**, in
   `include/kui/native_exit_rule_capability.h`:
   - `KUI_NATIVE_HEAP_RESTART_CALL_BIT 0x01000000`;
   - `KUI_NATIVE_HEAP_RESTART_CALL_ALLOWED`, 0 by default (1 for
     `games_retail.o` only);
   - `kui_native_heap_restart_call_allowed(module, bytes, dual)`: the
     withdraw value is 1, the reader is the combined one, and it
     publishes bit 24.
2. **The check.** It sits after `admit:` (line 729) and the proof's log
   line (lines 752 to 755), before the layout rule's log. Fresh and
   stored records both pass here. It acts when the reader is the
   combined one and the record's image is a call row:
   - **Without bit 24, or with the withdraw value 0:**
     - the log line "Native reader: the game starts its heap again
       through a second call; this reader does not follow it";
     - the standalone answer (`native_cache_standalone()`);
     - UNSUPPORTED, `goto finished`.
     With CD music On the screen gives today's sentence for these three:
     "Only standalone New can take this game, but it has no CD music.
     Set CD music Off" ("… Set CD music Off and Background loading Off"
     where the standalone reader is not installed) [code:
     `native_cache_cdda_refusal()`; count: their `standalone` is true
     today and stays true]. The 426 harness records the plain refusal
     text, not the CD music one.
   - **With both:** the log line "Native reader: second heap call", and
     the launch goes on.
3. **Why a check.** A combined reader without the new proof leaves the
   second slot holding the initializer. The stage patches the
   initializer's entry to the low terminal. So the game would stop with
   the 0x100 page at its second start (at boot, for two of the three).
   The check turns that stop into a refusal before launch.
4. **The records** are written and stored as UT's are. The check runs
   on fresh and stored records alike, so a stored record never passes
   by it: an older reader still refuses the three on a repeat launch.
5. **`Makefile.dc`:**
   - `KUI_NATIVE_HEAP_RESTART_CALL=1` on `vmu_native_heap.o` and
     `games_retail.o`;
   - `KUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1` on `games_retail.o` only;
   - each with its comment.

### 3.5 The reader: the call rows and their proof (commit 1 for the rows, commit 2 for the stage)

[code: `src/loader/native_heap_restart_stage.inc`; prototype]
1. **The rows**, in `include/kui/native_heap_restart.h` under
   `KUI_NATIVE_HEAP_RESTART_CALL`. Commit 1 adds them beside K-UI's;
   only the stage reads them.
   - `struct kui_native_heap_call_row {bytes, sha256, startup_slot,
     slot, load, pr, reg, delay}`;
   - `kui_native_heap_call_rows[3]`, with 3.1's values: registers 3, 3
     and 0; delay words `7420`, `7420` and `0009`;
   - `kui_native_heap_call_r3[4] = {3508, 2F02, 6403, 75E0}`.
   A host test ties each row to K-UI's (section 4).
2. **The lookup.** `native_restart_bind()` runs after relocation and
   before any patch. When the image is not UT's, not a routine row and
   not a start row, it looks the image up by size and SHA-256 in the
   call rows. No match: it returns, as today. The lookup sits inside
   the start rows' switch (`KUI_NATIVE_HEAP_RESTART_START`), which the
   recipe requires (3.7).
   - **Why a call row and not H1's routine row.** H1's row proves a
     26-instruction routine that works out the pool. These routines are
     not that one: 9 of 26 instructions differ in Rippin' Riders and Snow
     Surfers, and 25 of 26 in Spec Ops II [record: F-1's spec, 8]. The
     call row proves only the call's own words. The pool is proved by
     K-UI (3.2) and checked by the handler when the call comes (item 6).
3. **The proof, `native_call_ok()`**, in RAM before any patch. A refusal
   is page 9 with detail 0x5C. It checks:
   - `native_restart_init_ok(start-up slot, second slot)`, shared with
     the other rows:
     - not an arena;
     - the record's start-up slot is the row's;
     - the second slot holds the initializer;
     - the initializer's six instructions (from the copy taken before
       any patch) are the handler's, and their two loads name the
       record's cells;
   - the register is 0 or 3;
   - the load is a long PC-relative load into it, and its literal is the
     second slot;
   - for R3, the four instructions between are `kui_native_heap_call_r3`;
     for R0 there are none, so the JSR follows the load;
   - `JSR @Rn` sits at the return − 4, with the row's word in its delay
     slot.
4. **Then as for UT** [code]:
   - slot = the second slot; pr = pr2 = the row's return;
   - the KHR1 descriptor behind the trace table (0x58);
   - the block: {slot, pr, the record's two cells, resume = initializer +
     12, allocate, release, count 0, armed 0, pr2};
   - after the release entry and the exits are patched,
     `native_restart_install()` writes the handler's entry into the
     second slot and reads it back through P2 (0x59).
5. **What the game then holds** [code]:
   - the start-up slot: the low heap hook, as for every game (the worker
     witnesses it);
   - the second slot: the handler (witnessed);
   - the initializer's entry: the low terminal. Any other entry to the
     initializer stops the game with the 0x100 page.
6. **The handler does not change** [code:
   `src/loader/vmu_native_passive_hooks.S:450–549`,
   `src/loader/native_heap_restart_worker.inc`].
   - **What it gets at the second call:** the game's R4 and R5 (the
     delay slot's ADD #32 done); PR, the row's return; SP, the caller's
     stack.
   - **Step 2 (fault 0x31)** checks:
     - PR is the row's return;
     - R4 and R5 are the record's pool;
     - the stack is one the first call's rule admits
       (`kui_native_owner_stack_ok()`): for these three, the owner
       window (`0C008100` to `0C00F400`), since the top window needs a
       pool that ends below the relay stack;
     - the worker is armed, and its hooks (the second slot's among
       them), its lease and its own stack are intact.
   - **Step 3:** with IMASK 15, it replays the six instructions and runs
     the rest of the game's initializer. The initializer's own release
     of the whole pool is the one-shot exception (step 3a, fault 0x32).
   - **Steps 4 to 8 (faults 0x33 to 0x36):**
     - the pool is one free block;
     - the placeholder and the lease are taken again with the game's
       allocator, and the placeholder is freed;
     - the heap is the first install's, word for word;
     - the count goes up by 1.
   - **Step 9:** R8 to R14, PR, GBR, MACH, MACL and SR are restored,
     and it returns to the game on the caller's stack.
   - **The release check.** For a game whose block the stage filled,
     the worker's release check skips the hook scan and the free-list
     walk, and checks the lease as the maple polls do
     ([cdda-unreal-round-3.md](cdda-unreal-round-3.md) 2.3) [code:
     `heap_restart_free_admitted()`]. These three take that path, as
     UT's, H1's and H2-A's games do.

### 3.6 The bit and the entry (commit 2)

- **The bit:** `KUI_NATIVE_HEAP_RESTART_CALL_BIT 0x01000000`, in
  `include/kui/native_exit_rule_capability.h` (commit 1, 3.4). It is not
  an exit family.
- **`src/loader/retail_entry.S`:**
  - an `#error` unless `KUI_NATIVE_PD107`, `KUI_NATIVE_PD107_RAM_END`
    and `KUI_NATIVE_ZERO_TAIL` are set with the switch;
  - a new first branch that publishes round 1's bits and bit 24:
    `0xFD0003FF`.
- **No report row and no screen line** [design].
  - The handler's count shows only on a stop page: HEAP RESTARTS
    (`src/loader/vmu_native_passive.c:1887`).
  - A launch that plays past its second start shows that the handler
    ran. Without it, the game stops at that start with the 0x100 page.
  - UT's, H1's and H2-A's rounds were read the same way.

### 3.7 The switch and the recipe

- **`Makefile.vmu-native-toy-suite`:** `TOY_HEAP_CALL ?= 0`. With 1:
  - it requires `TOY_HEAP_START=1` and `TOY_ZERO_TAIL=1`;
  - it adds `-DKUI_NATIVE_HEAP_RESTART_CALL=1` to the stage object and
    `entry_asm.o`;
  - it makes `entry_asm.o` depend on the configuration file, which
    records `TOY_HEAP_CALL=1`.
  Any other value is an error. The worker and the auxiliary are not
  built with it.
- **The reader's recipe:** round 1's plus `TOY_HEAP_CALL=1`. The command
  is in `outputs/room.txt`.
- **`Makefile.dc`:** 3.4, item 5.
- **The witness test** gains two statements (section 4).

### 3.8 Why it is sound, and what it does not prove

[design, inference; the evidence named in 3.1 and 3.9]
- **K-UI proves both calls.**
  - The two slots are the only pointer copies of the initializer, and
    each is loaded once.
  - K-UI's call proof proves each call with no word excused, and both
    name the same pool.
  - That is UT's review without its data word. UT needed the data word
    because a constant below each of its slots reads as a load of the
    slot. Here no aligned word names either slot.
- **The stage proves the second call where it runs.** In RAM, before
  any patch, the second slot holds the initializer and the call's own
  words are the row's. Only then does the stage point the slot at the
  handler.
- **The stage does not prove the second call's pool**, as H1's routine
  proof does. K-UI proves it from the file (both calls name the same
  pool), and the handler's step 2 checks R4 and R5 when the call comes,
  before anything is written. Worked out from each file, the second
  call names the record's pool (`outputs/pool2.txt`).
- **The handler is the accepted one, unchanged.**
  - It checks the call when it comes (step 2).
  - It replays the initializer's six instructions and runs the game's
    own initializer, allocator and release.
  - It checks afterwards that the heap is the first install's.
  - The worker's bytes are round 1's.
  - These three's TAIL32 code is the code UT (PAL), Spec Ops (US) and
    Heisei Mahjong run with it on the console (3.1) [record: UT's
    rounds; [cdda-h1-result.md](cdda-h1-result.md)].
- **The game sees what it saw before.** The initializer's work is the
  game's own. The lease is taken again at the pool's bottom, as at the
  first call. No caller reads R0 after the call, and R1 to R7 are
  scratch registers (3.1).
- **A refusal stops; it does not corrupt.**
  - 0x5C comes before any patch.
  - The handler's step 2 (0x31) runs before the initializer is
    replayed. A wrong return, pool or stack stops the game there, with
    nothing written.
  - A later step's stop (0x32 to 0x36) comes after the game's own
    initializer has run.
- **What it does not prove:**
  - **Rippin' Riders' and Snow Surfers' second call has not run in the
    model.** Its pool is worked out from the file
    (`outputs/pool2.txt`). Its stack is not known. When state 0 runs is
    read from the code. Step 2 checks all three on the console.
  - **Spec Ops II's later starts** (before each mission) are read from
    the code, not run.
  - **The game's own use, after its second start, of blocks it took
    before it.** That is the game's own behaviour. As far as the model
    reaches, it is the same with and without the reader (the same
    addresses).
  - **The lease past the model's reach** (3.9).
  - **Whether music is heard.** These games' sound drivers were not read.

### 3.9 The lease

[program, count: `outputs/lease2.jsonl`; record: round 1's
`outputs/leasecmp.jsonl`]

| Program | Pool: begin, bytes | Lease: placeholder, lease | Initializer entries in the model: step, stack | Game requests compared | Failed | Free beside the lease at the peak | Where the model stops |
|---|---|---|---|---|---|---|---|
| 1017 | `8C1EAB20`, 14,767,328 | `8C231B60`, `8C1EAB40` | 1: 1,790,304, `8C00F3D0` | 32,766, the same | 0 | 10.47 MB | Its step limit (1.5 billion), in the boot's file reads |
| 1173 | `8C1EAEE0`, 14,766,368 | `8C231F20`, `8C1EAF00` | 1: 1,790,308, `8C00F3CC` | 32,766, the same | 0 | 10.47 MB | The same |
| 1216 | `8C54FCA0`, 11,207,520 | `8C596CE0`, `8C54FCC0` | 2: 7,248,853, `8C00F37C`; and 55,888,751 (55,888,910 with the lease), `8C00F39C` | 1, the same | 0 | 9.87 MB | Its step limit (1.5 billion), at `8C0675EE` |

- **"The same"** means every game request the two runs share gets the
  same address with and without the lease. The free bytes are what is
  left beside the lease and its header at the game's largest live total:
  an upper bound.
- **The second start with the lease (Spec Ops II).**
  - The model ran the stage's three lease calls at the first call's
    return. At the second call's return it ran the handler's three calls
    again (`EMU_LEASE2`).
  - They gave the same placeholder and lease as the first install.
  - The game's one request after it (1 MB, from `8C067894`) got
    `8CF00000` with and without the lease.
  - Its R4 and R5 at the second call were the record's.
- **Rippin' Riders and Snow Surfers.** 32,766 requests compared, the
  same. Their first is 0x3D0A60 bytes (at `8CC2F5A0`), then 2 KB blocks
  in a loop. Their second start is not reached.
- **The lease's size.** It is 0x47000 bytes with 0x40 of headers, at the
  pool's bottom: 2.0% (Rippin' Riders, Snow Surfers) and 2.6% (Spec Ops
  II) of the pool. The quarter rule passes [count].
- **Starving** ([lease-starves-pool.md](lease-starves-pool.md)). The
  lease comes off the pool's bottom, which a game that fills its pool
  bit by bit reaches last.
  - As far as the model reaches, these three keep 9.87 to 10.47 MB free
    beside it.
  - Runs and missions are not modelled.
- **The stage's answers** [count: `outputs/stage-r2.txt`]. Round 1's
  stage check was built from the prototype's tree with the reader's
  stage switches, and run on K-UI's records:
  - the three replay over the whole file;
  - they pass the release head, the coherence check and the placement at
    the prototype's stage end `8CED68E8`;
  - their stacks at the first call, from the model, pass today's stack
    rule (the IP window).
- **Step 0's other parts were not run here:** the budget plan, the lease
  transaction's 11 checks and the five live comparisons on the model's
  memory. Step 0 runs them at the build (section 5).

### 3.10 What stays the same

[code, count]
- **Every other reader and module** keeps its bytes. Built without the
  switch, the CD music reader is round 1's, byte for byte
  (`outputs/room.txt`).
- **In this reader,** the worker (52,864 bytes), the auxiliary and its
  front page, the low reader and the legacy reader are round 1's. Each
  is found verbatim in round 1's module.
- **The stage, for every other image,** does one more table search (three
  rows) and returns as today.
- **K-UI:** every record of the 426 other than the three is
  byte-identical (check 4). UT's rows keep their values and answers.
- K-UI's finder, menus, start-up, branding and the updater do not change.

### 3.11 What a refusal does

- **Before launch** (K-UI):
  - With a reader that does not publish bit 24, or the withdraw value 0,
    the three are UNSUPPORTED, with the new line and today's sentence
    (3.4).
  - With Virtual VMU On, or on any other route, they are as today.
- **In the stage:** page 9 with 0x5C, the call row's proof. 0x58 and
  0x59 are as today, and so is everything before them.
- **In the handler:** faults 0x31 to 0x36 on the worker's page, with
  HEAP RESTARTS (the count of second starts finished before the stop),
  as for UT.
- **Any other entry to the initializer:** the 0x100 page, as today.

### 3.12 Room

[count: `outputs/room.txt`: the prototype built clean by round 1's
recipe, with and without `TOY_HEAP_CALL`]

| Part | Round 1 | Prototype | Change |
|---|---|---|---|
| Stage (`stage.bin`) | 361,244 | 361,688 | +444 |
| Stage `.text` / `.rodata` | 144,432 / 137,976 | 144,688 / 138,164 | +256 / +188 |
| Stage end | `8CED6728` | `8CED68E8` | +448; 169,752 bytes stay below `8CF00000` |
| Worker (`native-worker.bin`) | 52,864 | 52,864 | 0 |
| Auxiliary (`native-ra-aux.bin`) | 30,656 | 30,656 | 0 |
| Low reader (`resident-sci.bin`) | 15,868 | 15,868 | 0 |
| Reader file | 369,500 | 369,944 | +444 |

- **Stage symbols:** `native_restart_bind` grows from 1,232 to 1,504
  bytes (+272: the lookup and the proof, inlined). The call rows take 180
  bytes, and the R3 table 8.
- **The stage's window.** No READY record's pool begins at or above
  `8CE00000`; the highest begins at `8CCDE420`. So the stage's end
  moving inside that window changes no record's placement [count:
  `outputs/pool-window.txt`].
- **K-UI** [estimate: the two objects compiled by each tree's
  `Makefile.dc` rules]: about +912 bytes (`vmu_native_heap.o` +564,
  `games_retail.o` +348). Round 1's K-UI has 3,104 bytes free below
  `8C21E000` [record]. About 2.2 KB would stay; about 1.2 KB with round
  3's K-UI part as well.
- **Stop rule.** Stop and ask before going on if:
  - the stage grows by more than 1 KiB over round 1's;
  - the worker, the auxiliary or the low reader changes at all;
  - K-UI grows by more than 1.5 KiB, or past its gap below `8C21E000`.

### 3.13 Vigilante 8 and this round

[record: the console result of 14 December; code]
- **Vigilante 8's page:** fault code 5 at `8C0305F8`, value `AC0305FC`,
  expected `FFFFFFFF`, result `FFFFFFFD` (−3); HEAP RESTARTS 0; frame
  zero.
- **Fault code 5** is raised by the worker's runtime boundary check at
  the game's controller (maple) submit [code:
  `src/loader/vmu_native_passive.c:2916`, `:2919`]. It is not the heap
  path or the restart path. HEAP RESTARTS 0 says the handler never ran.
- **The families differ.** Vigilante 8 is driver family 2, DIRECT32
  (heap family 3, layout 2), exit family 7. The three here are driver 1,
  TAIL32, exit family 4 [count]. On the same reader that day, Star Wars
  Demolition (driver 1, exit family 4) and POD SpeedZone played.
- **So no link was found** between Vigilante 8's stop and this round's
  programs [inference]. The diagnosis may still name a cause in shared
  code, so condition 1 reads it first.
- **Roadsters shares Vigilante 8's families.** The F-1 study's row table
  gives it "fam d2 h3", as it gives Vigilante 8, whose record is driver
  2, heap family 3 [record: `cdda-f1-study-2026-12-11/tables.txt`,
  section 4]. So the diagnosis bears on round 2b. It bears on round 3's
  Suzuki Alstare and Dave Mirra (driver 2, DIRECT32, exit 7) as well
  [record: round 3's spec, 2].

### 3.14 Roadsters: round 2b, and why not now

[program; record: F-1's spec, 8; [cdda-h2-spec.md](cdda-h2-spec.md) 5.10]
- **The pattern** (Roadsters: PAL T22901D 50 V1.010, 1018; US T22901N
  V1.007, 1019). DIRECT32 (heap
  family 3, layout 2) and one slot (PAL `8C0156B8`, US `8C015538`).
  - **The start-up call.** The SDK's start loads the slot into R2 and
    calls the initializer (PAL: load `8C0155F8`, JSR `8C015604`, return
    `8C015608`; US: load `8C015478`).
  - **The restart routine** (PAL `8C015670`, US `8C0154F0`) loads the
    same slot into R3 (PAL `8C01568A`, US `8C01550A`). It pops its own
    frame and jumps through the slot (PAL `JMP @R3` at `8C015696`). So
    the initializer returns straight to the routine's caller.
  - **That caller** (PAL `8C015B52`) calls the routine from three places
    when a flag is set (PAL flag `8C094D64`, US `8C08FA0C`):
    - PAL returns `8C015C2E`, `8C015C60`, `8C015C7E`;
    - US call sites `8C015A8A`, `8C015AA4`, `8C015AC2`.
  - **The flag** is set by the game's outer loop (PAL `8C0157E8`,
    `8C015808`). So the second start comes in play.
- **What it needs that this round does not give** [design]:
  1. **A DIRECT32 handler.** It needs its own replay of the
     initializer's first instructions, its own step-3a exception for
     DIRECT32's branch to release, DIRECT32 word tables for steps 4 to 8,
     and worker room. The H2 spec (5.10) gives that to a study and design
     on the strongest model, then a build at high effort.
  2. **Three restart returns for one handler.** The block has two (pr,
     pr2).
  3. **One slot for both starts**, as H2-A's start rows have. Pointing
     that slot at the handler after the first install also catches any
     later start of the SDK.
  4. **A K-UI form for a slot with a second load.** F-1's row review
     refuses at its line 7 today. The form must prove that the second
     load is the restart routine's and nothing else.
  5. **Its pool.** It has the least room of the five: 4.10 MB (PAL) and
     4.13 MB (US) free beside the lease, with no request in the model's
     reach [record: round 1's spec, 3.1].
- **Its families are Vigilante 8's** (3.13). Read Vigilante 8's
  diagnosis before the design study.
- **Cool Boarders Burrrn ×2 (J)** has this round's two-slot form, but
  on DIRECT32 (section 12). A DIRECT32 handler would serve it too, so
  round 2b's study could cover both forms, if the owner wants it.
- **So:** round 2b, after Vigilante 8's diagnosis, starting with a
  design study on the strongest model. That uses the owner's limited
  usage of it, so ask the owner first.

## 4. Commits

One behaviour change, in two source commits delivered only together,
then a record:
1. **K-UI's side, with the rows:** 3.2, 3.3, 3.4 and the call rows'
   header (3.5, item 1), with host tests. With round 1's reader, or any
   reader without bit 24, K-UI still refuses the three, with the new log
   line. Nothing else changes.
2. **The reader's side:** 3.5 (items 2 to 6), 3.6 and the recipe flag
   (3.7), with host tests. With round 1's K-UI nothing changes: that
   K-UI refuses the three.
3. **The reader-inputs record** (`config/distribution.json`), after the
   comparisons. No source change.

The order differs from round 1's, which put the reader's side first
[design]. Here the tests that tie the stage's rows to the originals and
to K-UI need K-UI's rows and K-UI's record first. Either order leaves
each commit's builds safe: neither half admits the three alone.

Then step 0's and the build's evidence and the delivery record go in
docs-only commits. Record `docs/gui-lines.json`'s `installed` when the
K-UI is delivered.

**Host tests, by commit** [design]:
- **Commit 1.**
  - **A new `tests/test_native_heap_call.py`**, in the form of
    `tests/test_native_heap_start.py`.
    - The originals are given by `KUI_RIPPIN_STARTUP`,
      `KUI_SNOW_STARTUP` and `KUI_SPECOPS2_STARTUP`. Without them its
      tests are skipped, and say so.
    - Its harness (`tests/native_heap_restart/harness.c`) is compiled
      with `KUI_NATIVE_HEAP_RESTART_CALL`.
    - `test_rows` checks:
      - each stage row is K-UI's row for the same image: the start-up
        slot and the second slot, with no data word;
      - against the originals: the size and SHA-256;
      - K-UI's reviewed proof gives the record with the start-up slot,
        and both calls with the same pool (`harness_kui_calls`);
      - the second slot holds K-UI's initializer;
      - the row's load is the only PC-relative load (or MOVA) of the
        second slot;
      - the call's form (3.5, item 3);
      - in the SH model of `tests/test_native_heap_restart.py`, the
        second routine runs from its entry to its JSR (the finish
        included). R4 and R5 there equal K-UI's first call's pool, with
        the delay slot's ADD #32 counted for R3.
  - **The reviewed proof with call rows, on an authored image** (beside
    the existing cases of the harness, or in a new C case).
    - It passes with two slots and two calls.
    - Each of these refuses: a third pointer copy; a slot that does not
      hold the initializer; a second load of a slot; a second call with
      another pool.
    - UT's rows: as before.
  - **`tests/test_games_native_cache.c`**, through a test seam that
    lists an authored image as a call row (host builds only):
    - a listed record is admitted with bit 24 and the withdraw value 1,
      with "second heap call", fresh and stored;
    - it is refused with the new line without bit 24, and with the
      withdraw value 0, fresh and stored;
    - an unlisted record: every case as before.
  - **`tests/test_games_native_witness.py`:** its pins unchanged, plus
    two statements:
    - `KUI_NATIVE_HEAP_RESTART_CALL_ALLOWED` only on `games_retail.o`;
    - `KUI_NATIVE_HEAP_RESTART_CALL` only on those two K-UI objects and
      in the reader's recipe flag.
- **Commit 2.**
  - **`tests/test_native_heap_call.py`**, with a `TOY_HEAP_CALL=1`
    build (`KUI_HEAP_RESTART_BUILD`). The harness reads the build's
    `toy-suite-config`, as it does for `TOY_HEAP_START`.
    - `test_stage`: each image binds. The block's slot is the second
      slot, and both returns are the row's. Each of these refuses with
      0x95C:
      - a changed JSR;
      - a load that names another literal;
      - a changed delay word;
      - one of the R3 form's four words changed (Rippin' Riders);
      - the record's start-up slot moved;
      - the second slot not holding the initializer.
      Another image binds no row and changes nothing.
    - `test_calls`, as `test_starts`. Each program's second call runs
      from its routine's entry, through the handler, several times in a
      row, with allocations between, at game IMASK 0 and 15. After each:
      - the heap is the first install's, word for word;
      - the count rises by one;
      - R8 to R14, SR, GBR, MACH and MACL are restored;
      - nothing writes the worker's bytes.
    - `test_other_return`: the start-up call's return as PR stops with
      0x31.
  - **`tests/test_native_heap_restart.py`,
    `tests/test_native_heap_routine.py` and
    `tests/test_native_heap_start.py`** on the new build: as before.
    Their rows bind, and their starts run as before.
  - **`tests/run_native_exit_rules.sh`:** its states pass, and one more
    with the new flag.
- **Known failures at the base** (not this round's): those round 1's
  delivery record names:
  - `test_native_stage_discovery_scope.py`;
  - `toy-wire-linked-check` at `test_toy_cdda_page_relocate.c:135`;
  - `route-rebind` at its default sizes;
  - `make test-toy-test-switches`.
  They must fail the same way at each commit, and no other test may
  fail.

## 5. Checks for the build

These and no more. No mutation testing beyond the named cases. The
originals are read in place, only through `python3 -I`, as this
evidence's scripts do.

**Step 0 again, on the build's tree** (host only, before commit 1).
F-1's review ([cdda-f1-pool-table.md](cdda-f1-pool-table.md) 5.2) for
the three, on the model's memory, with the build's reader switches. This
study ran part of it (3.9; `outputs/stage-r2.txt`, `outputs/calls.txt`,
`outputs/pool2.txt`). Run:
- **At the first initializer entry** (the model's dumps, as round 1's
  step 0 made them):
  - the stage's replay, the budget plan, the release head, the
    placement, the stack rule and the coherence check;
  - the call row's facts (3.5, item 3), on the memory rather than the
    file.
- **At the call's return, and after each of the stage's three calls:**
  the lease transaction's 11 checks through the game's own allocator,
  and the five live comparisons.
- **Spec Ops II, at its second call in the model:** step 2's facts (PR,
  R4, R5, the stack in the owner window).
- **The tools:** the F-1 study's `proto/stage_replay.c`, round 1's
  step-0 tools (`docs/evidence/cdda-f1-later-round-1-step0/`), built
  with this reader's switches, with the programs fed through
  `python3 -I`.
- **Report** each check per program, with its values.
- **Stop rule:** if a check refuses for a program, stop and ask. That
  program waits. Rippin' Riders and Snow Surfers wait together if the
  cause is shared.

1. **The base.** The chosen base's K-UI and reader (round 1's:
   `e3690f642191`, `005d600b1889`), rebuilt from the merged head by
   their recipes, have their recorded bytes (`7b9b1310…79598edf`,
   `d48d8fda…28519d79a8`).
2. **Switch off** (the deciding check).
   - At each new commit, the reader built by the base's recipe without
     `TOY_HEAP_CALL` (label `005d600b1889`) gives `d48d8fda…28519d79a8`
     exactly.
   - Beside it, `vmu_native_heap.c` and `games_native_cache.inc`,
     preprocessed without `KUI_NATIVE_HEAP_RESTART_CALL`, equal the
     base's (whitespace aside).
   - This study measured the reader's half on the prototype
     (`outputs/room.txt`), not the preprocessed K-UI half.
3. **Host cases:** section 4's, by commit.
4. **The launch check over the 426.** It is original-backed and runs
   production code: this evidence's `route426r2.sh` (it feeds the
   programs through `python3 -I`), round 1's `compare426.py` and this
   evidence's module copies. Against the base K-UI with the base's word:
   - **After commit 1, with round 1's word:** exactly the three stay
     UNSUPPORTED, now with "reviewed second heap start" and the new
     refusal line in place of "SDK not recognized". Every other row is
     equal (as `outputs/compare-proto-round1-word.txt`). The same with
     the withdraw value 0 and the new word (as
     `outputs/compare-proto-withdrawn-bit24.txt`).
   - **After commit 2, with the new reader's word:**
     - exactly 1017, 1173 and 1216 go from UNSUPPORTED to READY, with
       section 2's pools and families, stored;
     - each record equals the prototype's (full digests in
       `outputs/compare-proto-bit24.txt`);
     - READY goes from 186 to 189;
     - every other row is equal.
   - **The base K-UI with the new word:** no row changes (as
     `outputs/compare-base-kui-bit24.txt`).
   - **K-UI's production admission of the CART title route** on
     `be05b52800ec`'s actual bytes passes as in pd 1.07 round 3 (140
     cases).
5. **Other modules** keep their bytes (pd 1.07 round 3's `check8.sh`):
   the installed and test dual readers, the physical root, the 24
   Windows CE recipes and the CART lease reader.
6. **The stage over the records.**
   - This evidence's `stage_r2.sh` for the three, with their stacks at
     the call, at the new stage end, built from the new reader's
     sources: as `outputs/stage-r2.txt`.
   - This evidence's `pool_window.py` on check 4's READY rows: no pool
     begins at or above `8CE00000`.
7. **VGA and the catalog.** `make test-game-vga`;
   `tools/check_native_test_vga.py` on the new reader: the handoff, the
   catalog and the packaged boot stage (AGENTS.md).
8. **The witness test's pins**, as round 1 read them.
9. **Room**, within 3.12's stop rule.

One independent read of the two source commits.

## 6. Delivery

A manual-copy ZIP, named in America/Chicago time with both builds:
`KUI-CD-Music-f1call2-<DDMMMYYYY>-<HHMM>-CST-<K-UI build>-<reader build>.zip`.
It holds:
- `KUI/boot.kui` and `KUI/runtime.kui`: the new K-UI, identical;
- `KUI/apps/games/retail-native-cdda.kui`: the new reader;
- `KUI/SURVEY/STREAM.TXT`: blank (100 slots, a new ID);
- `CONTROL/KUI/boot.kui`, `CONTROL/KUI/runtime.kui` and
  `CONTROL/KUI/apps/games/retail-native-cdda.kui`: the base builds, to
  go back (round 1's `e3690f642191` and `005d600b1889`, unless
  condition 1 chose another base);
- `README.txt`, `INVENTORY.json`, `SHA256SUMS.txt`.

Not in it: KUPs, banks, selection records, settings, cards, saves,
games, other modules. The CART lease reader stays on the card.

- **The README's first step:** confirm that the Diagnostics page's first
  line names the new K-UI build (no photo).
- **Both halves must be copied.** A new K-UI with an older reader
  refuses the three before launch. The new reader with an older K-UI
  does too, because that K-UI has no record for them.
- **Before packaging:** `runtime_package verify` on the modules,
  `--verify-gui` of the K-UI against the staged software, and
  `check_gui_lines.py`, as round 1.
- Record the K-UI as `installed` in `docs/gui-lines.json`.

## 7. The console round

Background loading New (X), CD music On, Virtual VMU Off. A cold CD boot
from the copied root before each disc (not Restart K-UI). Bring back
`KUI/SURVEY/STREAM.TXT`.

| Run | Disc | `1ST_READ.BIN` CRC-32 | Before | Look for |
|---|---|---|---|---|
| 1 | Rippin' Riders (US, MK-51010) | `21E782DA` | K-UI refused it | The game gets past its boot (its second start comes there) to the title; the pad works; music in a run for a few minutes |
| 2 | Snow Surfers (PAL, MK-5101050) | `D3654606` | Refused | The same |
| 3 | Spec Ops II: Omega Squad (PAL, T45004D 50) | `FAE050B6` | Refused | The intro (its second start comes there), the menu, a mission, and a second mission if it can; music where it plays |
| C1 | Spec Ops: Omega Squad (US, T41704N) | `EF3E33EA` | Played into missions with no page, 8 December (fix H1) | As before: a mission, and a second one; no page |
| C2 | POD SpeedZone (US) | `E41C2053` | Played, 14 December (round 1's C2) | As before |

- **The discs.** Whether the owner has Rippin' Riders, Snow Surfers and
  Spec Ops II is not known. Run the ones at hand. A disc not at hand is
  not run, and the record says so. The two controls were run on 8 and 14
  December [record].
- **Why C1.** The stage's restart bind changed. Its new lookup runs only
  after the routine-row lookup finds nothing. Spec Ops (US) has a routine
  row (fix H1), and it starts its heap again at its intro and missions
  through the same handler, now on the new stage. So it must play as
  before. If Spec Ops II fails where C1 plays, the fault is in the call
  row's path or in that game.
- **Why C2.** The reader is a new build: the stage grew by 444 bytes,
  and every CD music launch runs the bind's new search. POD SpeedZone is
  an ordinary CD music game with no restart row (heap family 1, driver 1,
  exit family 3, pool to `8D000000`) [count]. It must play as before.
- **Not run:** the other CD music games. Check 4 shows their routes and
  records unchanged, and check 5 the other modules' bytes. The worker and
  the auxiliary are round 1's bytes.
- STREAM.TXT's CRC-32 settles which program ran.
- End each run as in earlier rounds, and note where the console goes.

**The decision it answers:** can the CD music reader follow a game that
starts its heap again through a second call of its own, with the call
proved by K-UI and the stage, and UT's handler? If yes, the three play
with music, and Roadsters' round 2b is what remains of the restart rows.

**Expected** [inference]: the three start, pass their second start (at
boot, and at Spec Ops II's intro), and the pad works, with no page.
Music is heard where each game plays its tracks through the drive,
which this study did not read.
- **Spec Ops' music volume.** Spec Ops (US) plays its music at a very
  low default Music Volume; raising it in the pause menu made it heard
  [record: [cdda-fix-a-result.md](cdda-fix-a-result.md), 9 December].
  Spec Ops II is the same game, so the README asks for the same before
  the music is judged, in run 3 and in C1 [inference].

| Result | Meaning | Next |
|---|---|---|
| K-UI's refusal before the bootstrap ("Only standalone New can take this game…") | The reader in place does not publish bit 24, or the K-UI is not the new one | Check the Diagnostics line and that the new reader is in place; then K-UI's log |
| Page 9 with 0x5C | The second call in RAM is not the row's | Compare the disc's CRC-32 with section 2's; then a diagnosis (ask first) |
| Page 9 with 0x58 or 0x59 | The handler's descriptor, or the slot's read-back | A build or memory defect, read as for UT |
| The 0x100 page at boot (Rippin' Riders, Snow Surfers) or at the intro (Spec Ops II) | The game entered its initializer by a way the stage did not point at the handler | Check the reader in place (STREAM.TXT names it); note the page's GAME PR |
| FAULT 0x31, HEAP RESTARTS 0 | Step 2 refused the call. AT names the word: the frame's PR word (the return), 4 (R4), 5 (R5), 15 (the stack), 0x10 to 0x13 (the worker's state) | The page's values against 3.1's table. A diagnosis for the strongest model (ask first) |
| FAULT 0x32 to 0x36 | The release exception (0x32), or the heap after the restart (0x33 to 0x36) | As for UT; a diagnosis (ask first) |
| A hang with no page | A lease that starves the game; or the game | [lease-starves-pool.md](lease-starves-pool.md) first; then the same disc with Background loading Off: if it fails there too, it is the game's own |
| FAULT 0x30 in play | The release check refused a game's release | As round 1 |
| The Dreamcast menu where K-UI is expected | The exit pair's hook (exit family 4) | Diagnose the exit family |
| A control differs | The changed shared lines reached it | Stop. Run it on `CONTROL/` |

## 8. The estimate

- **This round:** step 0 again (host, about 1 hour's work), one build
  and one console round; 0 or 1 fix round [estimate]. Each side's change
  is small, the worker does not change, and the three pass every host
  gate this study ran.
- **Playable with CD music On after the round:** 3 programs (2 games)
  if it holds. About 2 or 3 of the 3 start and play, with music in 1 or
  2 of the 2 games [estimate; base rates: fix H1, 2 of 2 played; fix
  H2-A, 2 of 3 played, the third's stop not H2-A's].
- **After it** [design]: section 12.

## 9. Model and effort

"The build model" is the one the owner uses for builds; "the strongest
model" is the one the owner keeps for hard work (AGENTS.md).

| Step | Model and effort | Ultracode |
|---|---|---|
| Step 0 again, on the build's tree | The build model, high | off |
| The build from this spec (commits 1 to 3, checks 1 to 9) | The build model, high | off |
| The one independent read | The build model, high, as a separate agent | off |
| Packaging and records | medium | off |
| Reading a console result that is as expected | medium | off |
| Diagnosing a result that is not (a 0x5C page, a fault 0x31 to 0x36, the 0x100 page at a second start, a hang) | The strongest model, max. It uses the owner's usage of it: ask the owner first | off |
| Round 2b's design study (Roadsters: the DIRECT32 handler and the shared slot; Cool Boarders Burrrn ×2 too, if the owner wants it), after Vigilante 8's diagnosis | The strongest model, max, as the H2 spec (5.10) says. It uses the owner's usage of it: ask the owner first | off |
| Round 2b's spec and build, after the study | The build model: max for the spec, high for the build | off |

- **This study's judgement:** no part of this round needs the strongest
  model to be built.
  - It uses UT's accepted handler unchanged, and K-UI's reviewed form
    without its data word.
  - Every new check either holds on the host for the three, or refuses
    with a page before anything is written.
- **Where a wrong conclusion would cost a console round:** Rippin'
  Riders' and Snow Surfers' second call, which the model does not reach
  (3.8). The handler's step 2 checks it on the console; the host cannot.
- **What does need the strongest model:** round 2b's design (3.14). This
  study stops there, as asked.

## 10. Not established

- **Nothing here was built for delivery or run on a console.** The
  prototype reader was built once with its switch and once without, for
  its room and its switch-off identity. The recipe's own VGA check
  (`tools/check_native_test_vga.py`) passed on both builds; `make
  test-game-vga` was not run (check 7). It was never packaged and never
  run.
- **The K-UI half of check 2** (the preprocessed files without the
  switch): not measured. K-UI was compiled only as two objects, for
  their sizes.
- **The host tests of section 4:** not written. The call row's facts were
  checked on the files by `calls.py`. The stage's new proof and the
  bind's branch ran only as compiled code in the room build.
- **Rippin' Riders' and Snow Surfers' second call** has not run in the
  model: its stack, and the heap after it, are not known (3.8). When
  state 0 runs is read from the code.
- **Spec Ops II's later starts** (before missions): read, not run.
- **Step 0's other parts** (3.9): the budget plan, the lease
  transaction's 11 checks and the five live comparisons, all on the
  model's memory.
- **The model past its reach:** runs, races and missions are not
  modelled, nor are their requests.
- **Whether these games play their tracks through the drive**, and so
  whether music is heard: their sound drivers were not read.
- **Repeat launches.** The records are stored; the second launch reads
  them. K-UI-to-bootstrap time is not measured.
- **What the console does at each game's exit** (exit family 4).
- **Whether the owner has the three discs.**
- **Vigilante 8's cause:** being diagnosed elsewhere. This spec only
  says that no link to these three was found (3.13).
- **Cool Boarders Burrrn and Roadsters:** everything beyond 3.14's and
  section 12's facts.

## 11. Working names

- **The call rows:** K-UI's reviewed rows with no data word
  (`reviewed_reinits[]`), and the stage's `kui_native_heap_call_rows[]`
  with `kui_native_heap_call_r3[]`, in
  `include/kui/native_heap_restart.h`.
- **The proof:** `native_call_ok()`, detail 0x5C on page 9.
- **Capability bit 24:** `KUI_NATIVE_HEAP_RESTART_CALL_BIT 0x01000000`;
  word `0xFD0003FF`.
- **Switches:**
  - `KUI_NATIVE_HEAP_RESTART_CALL`: the reader's stage and entry, and two
    K-UI objects;
  - `KUI_NATIVE_HEAP_RESTART_CALL_ALLOWED`: K-UI's withdraw value;
  - the recipe flag `TOY_HEAP_CALL`.
- **Functions:** K-UI's `kui_vmu_native_heap_restart_call_image()` and
  `kui_native_heap_restart_call_allowed()`.
- **The lines:** K-UI's "Native reader: second heap call" and "Native
  reader: the game starts its heap again through a second call; this
  reader does not follow it".
- **The ZIP's tag:** `f1call2`.

## 12. Later

- **Round 2b: Roadsters (PAL, US)** (3.14). A design study on the
  strongest model, after Vigilante 8's diagnosis and the owner's
  go-ahead; then a spec and a build. 2 programs, 2 soundtrack discs.
- **Cool Boarders Burrrn (J), two programs** [record: the F-1 study's
  `model-base.jsonl` and `tables.txt`; the E/F sizing study's
  `tally.txt` and `after-call.json`; the owner's library; count].
  - By its title, the Japanese release of Rippin' Riders and Snow
    Surfers [inference]. Its code uses the other allocator form,
    DIRECT32.
  - **169** (6107174 V1.000, 1,232,256 bytes, 1 high-density audio
    track): initializer `8C0A2188`; two calls (JSR at `8C06321C` and
    `8C063352`) with one pool, `8C1C3EA0` + `E3C160`. The F-1 study
    lists it with the two-slot form.
  - **170** (T36901M V1.002, 1,360,672 bytes, 15 high-density audio
    tracks): initializer `8C0C1008`; two calls (`8C07BADC`, `8C07BC12`)
    with one pool, `8C1F1540` + `E0EAC0`. The F-1 study's row table
    does not list it. The sizing study's after-call check gives it
    `exits 0` (169: `exits 1`). What that means for it was not looked
    at.
  - K-UI refuses both today ("SDK not recognized"), and both stay so in
    every run here.
  - **This round cannot take them.** K-UI's reviewed proof asks for one
    TAIL32 allocator, and the handler replays TAIL32's six instructions.
    With a DIRECT32 handler (round 2b), they would need call rows of
    this round's form, and 170 its exits.
  - **An owner decision**, with round 2b's study. 170 is a soundtrack
    disc.
- **Round 3, the late route bind** (spec written): independent of this
  round (section 1).
- **The whole step** [estimate]:
  - rounds 1, 2 and 3, then 2b after its study: 4 builds and console
    runs, and 0 to 3 fix rounds;
  - the roadmap counts 9 to 12 of the 14 programs playable.
