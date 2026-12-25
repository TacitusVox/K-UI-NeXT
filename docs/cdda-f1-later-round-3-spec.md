<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: F-1's later kinds, round 3: the late route bind

Written 14 December 2026, 07:15 CST, from round 1's sketch of this
round ([cdda-f1-later-round-1-spec.md](cdda-f1-later-round-1-spec.md):
3.1 and 12), F-1's spec ([cdda-f1-pool-table.md](cdda-f1-pool-table.md):
6, the start order; 8, "The other 15"; 13) and the roadmap's step "F-1
later kinds" ([cdda-finish-roadmap.md](cdda-finish-roadmap.md)). The
design study of the five programs and this round's spec are one step.
**Not built. Not run on a console.** For a build at high effort, once
section 1's conditions hold. The evidence is in
[`evidence/cdda-f1-later-round-3-spec/`](evidence/cdda-f1-later-round-3-spec/README.md),
with the prototype as `proto.patch`. It follows round 1's form and
stacks on round 1 (section 1).

The records named the strongest model for this round's design study
(round 1's spec, 9; F-1's spec, 13). This study was made by the build
model, as asked. Section 9 says what the owner may want reviewed before
the build.

**Amended 14 December 2026** (section 0): the base is now round 1b's
pair, and step 0 runs the standing first-submission lock check. Where
section 0 and a later section differ, section 0 holds.

Tags: [program] read in the owner's programs, by the start-up model or
by hand (addresses and short facts only); [code] this repository's
source at `e3690f64`, round 1's delivered K-UI (the main branch's head
`64c21eba` has the same source; this study's branch, at `d3da5bab`, is
older than round 1's code commits); [record]; [console]; [count] a host
count; [estimate]; [inference]; [design] a choice made here.

## In short

- **The five programs** [record, program]: F1 Racing Championship (PAL,
  17706D-50), Suzuki Alstare Extreme Racing (PAL T17703D-50, US
  T17703N) and Dave Mirra Freestyle BMX (PAL T8120D-50, US T-8120N).
  Each calls its start-up heap initializer before its SDK has set its
  interrupt table up. The CD music reader's stage binds its serial (SCI)
  route at that call, into that table, so it finds the table empty and
  refuses. F1 Racing Championship, which K-UI admits, stopped there on 9
  December (page 0xA, detail 7) [console]. K-UI refuses the other four
  ("SDK not recognized") [count].
- **When each sets its route up** [program: the start-up model]. One
  set-up, 2,169 to 17,771 model steps after the heap call, by the SDK's
  install routine, which runs with interrupts blocked (SR.BL set) at the
  end of the game's hardware set-up. Nothing writes the table before
  the call, and the vector base (`8C00F400`) never moves. The game's
  first drive call (GD-ROM system call) comes 33.6 to 49.7 million steps
  after the set-up. At that first drive call the stage's own route
  discovery would admit, and the table is the one the image holds.
- **The change** [design]. One behaviour change, in two source commits
  delivered together:
  - **The stage** (3.4). For a listed program only, where today's bind
    refuses (−1), it writes nothing to the game. It proves the SDK's
    interrupt family in the image, leaves a record in the reader
    region's first eight words (the family's four roles and a mark of
    the vector's fixed words), and publishes its three saved words: the
    default, the vector base, the cookie last. The screen says "SDK SCI
    ROUTE WAITS / LEVEL 0".
  - **The front page** (3.5). The accepted re-bind routine runs at each
    stream's take-over, with interrupts blocked. It binds when both
    serial entries hold the saved default, as it does today. On such a
    launch it first runs the **late rule**: the live copied vector
    equals the image's word for word (its scratch word aside), its
    common word is one of the proved handlers, and its fixed words still
    give the mark. A refusal writes nothing and is tried again at the
    next take-over.
  - **The worker** (3.6): a report row `CD RL ST`, the record's state.
  - **The entry** (3.6): bit 25, word `0xFE0003FF`.
  - **K-UI** (3.2, 3.3): the late table (five images by size and
    SHA-256); start rows for Suzuki ×2 and Dave Mirra ×2 (Dave Mirra's
    are round 1's zero-tail rows); a launch check that admits a listed
    program only for a reader with bit 25, with a withdraw value.
- **The prototype** [count, program]:
  - Over the 426, with the prototype K-UI and a reader word with bit 25,
    exactly the five rows change. Suzuki ×2 and Dave Mirra ×2 go from
    UNSUPPORTED to READY (186 to 190); F1 Racing Championship stays
    READY, with the new log line. With round 1's word or the withdraw
    value 0, the four stay UNSUPPORTED and F1 Racing Championship is
    refused before launch (185). Round 1's K-UI with the new word: no
    row changes.
  - The late rule on the model's memory holds for all five at the first
    drive call, and refuses at the heap call (the live copy is empty).
  - The stage replays the five records and passes the release head, the
    coherence check, the placement and the stack rule. Over all 190
    READY records it gives the same answers at round 1's stage end and
    at the prototype's.
  - Room: stage +4,620 bytes; worker +96; front page +320 (2,236 of
    4,096); the low reader 0; K-UI about +1 KB.
- **The lease** [program, count]. In the model, every game request
  after the heap call, across the table set-up and on to where the
  model stops, gets the same address with and without the lease. None
  fails, none lands in the lease, and the model writes nothing into the
  lease's payload. 9.1 to 11.15 MB stay free beside the lease at the
  peak (3.9).
- **Reach** [count]: 5 programs, 3 games, 5 soundtrack discs. The other
  four programs with this start order (UEFA Dream Soccer, Who Wants to
  Be a Millionaire ×2, Redline Racer) stay refused by K-UI for other
  reasons (section 12).
- **What a console run would show** (section 7): "SDK SCI ROUTE WAITS /
  LEVEL 0" on the launch screen; the game starts; music once it plays a
  track; the report's `CD RL ST` row `00000001` (bound, no refusal) and
  the route's count at least 1.
- **The biggest risks**:
  - These games set up their hardware after the stage. On a console that
    is new (3.8).
  - Reads between the heap call and the first take-over go in the
    foreground, and no stream begins before the bind.
  - A later fill of the table in play is left to the re-bind, as for
    Monaco.
  - Dave Mirra rests on round 1's zero tail, whose console run is
    pending.
- **Console**: the five (the pressings at hand) and two controls:
  Monaco Grand Prix (US, 17701N) and POD SpeedZone (US).
- **Estimate**: step 0 again at the build (host), one build, one console
  round; 0 or 1 fix round. No part of the design is judged to need the
  strongest model (section 9).

## 0. Amendment, 14 December 2026: the base after rounds 2 and 1b, and step 0's lock check

Rounds 1, 2 and 1b were run and accepted after this spec was written
[record: `accepted-progress.md`]. This section updates the spec to the
new base. It changes no rule of section 3.

- **The base** (replaces section 1's first item and check 1's bytes).
  K-UI `8eec1e9b3db7` (boot.kui and runtime.kui identical, 3,897,416
  bytes, SHA-256
  `52ca41c5724d2ac09ba7fe2143361cd1b00cccafab85b3183350460c1c79038d`,
  payload CRC32 `D04F8233`) with the CD music reader `ccc4bb8af0f3`
  (371,516 bytes, SHA-256
  `815e1f0dd32e8cf3cf03a38c2682c1455c7bc9f2cdb19f4ad927011768ac5267`,
  payload CRC32 `2FDD2C84`, word `0xFD8003FF`, lease 0x47000), source
  `8eec1e9b`, accepted 14 December [record:
  [cdda-f1-later-round-1b-delivery.md](cdda-f1-later-round-1b-delivery.md)].
  Below it, round 2's accepted pair `31305dc93085` with `76ed0379abc9`.
- **The recipe** (replaces section 1's "how this round stacks"): round
  1b's reader recipe (round 2's with `TOY_EARLY_P2_FORM2=1`, `build.sh
  new`; [evidence](evidence/cdda-f1-later-round-1b/build.sh)) plus
  `TOY_LATE_ROUTE=1`. K-UI: round 1b's K-UI plus this round's table, rows
  and check. **The word** is `0xFD8003FF` plus bit 25: `0xFF8003FF`
  (section 3.6's `0xFE0003FF` was round 1's base plus bit 25).
- **Round 1's condition is met.** The zero tail held on the console:
  Star Wars Demolition ×2 and Vigilante 8: Second Offense ×2 play
  [console]. Dave Mirra stays in this round. Like round 1's zero-tail
  rows, Dave Mirra's records are not stored, so each launch hashes its
  prefix again; on the console that start is slower (round 1b's
  evidence) [console, inference].
- **Check 2** (switch off) compares against `ccc4bb8af0f3`'s bytes:
  the reader built by round 1b's recipe without `TOY_LATE_ROUTE` gives
  `815e1f0d…5267` exactly.
- **Check 4's counts.** With the new K-UI and the word `0xFF8003FF`,
  exactly 1284, 1285, 206 and 207 go from UNSUPPORTED to READY, and 425
  stays READY with the new log line. Round 1b's harness counted READY
  191 [count: its check 4]; after this round 195. With `0xFD8003FF` or
  the withdraw value 0, the four stay UNSUPPORTED and 425 is UNSUPPORTED
  (190). Every other row equals round 1b's, rounds 2's and 1b's rows
  among them.
- **Step 0 adds the standing lock check** (round 1b's spec, section 5,
  "The standing check: the first submission on the model"). Step 0 runs
  it for each of the five, and for the controls Monaco Grand Prix (US,
  17701N) and POD SpeedZone (US):
  1. The model runs to the Maple initializer's return (the record's
     Maple call + 4), with the lock cell and the lock byte watched. It
     takes a dump there, and one at the driver initializer's entry.
  2. The worker's proof and every term run on that dump with the
     round's record and the lease payload (round 1b's diagnosis
     `lockcheck.c` and `terms.c`).
  3. It passes when:
     - the lock cell holds the record family's lock pointer and the
       manager cell holds the record's initial manager;
     - the proof answers neither POINTER (−3) nor CONFLICT (−5);
     - every refusing term is one the submission sets (STATE is
       expected).
  4. A family 1 or 3 record also gets the gate's words at the
     initializer's entry.
  5. The census guard: over the 426, the round adds no READY record
     whose driver keeps a cached lock pointer while its program stores
     the P2 alias into that lock cell. After this round: 780 only, as
     after round 1b.
  **Stop rule:** as section 5's step 0: if the lock check refuses for a
  program, stop and ask; both pressings of a game wait together if the
  cause is shared. The late route bind (3.5) runs at the first
  take-over, after the Maple initializer, so this check does not depend
  on it [inference].
- **The stage's window.** Round 1b's stage ends at `8CED6F08` [record].
  With this round's +4,620 bytes it would end near `8CED8114`
  [estimate]. That is above `8CED8000`, where this study's step 0 ran
  (3.9). So step 0 and check 6 must run at the build's real stage end,
  as section 5 already says. Check 6 compares round 1b's end with the
  new one over all READY records.
- **Room** (replaces 3.12's K-UI line and stop rule for K-UI). Round
  1b's K-UI has 160 bytes left in its first segment below `8C21E000`
  [record]. This round's K-UI part, about +1 KB, does not fit in that
  gap. The room study ([cdda-f1-later-round-3-room.md](cdda-f1-later-round-3-room.md))
  found the gap is alignment slack, not a limit. KOS's linker script
  puts ten empty 8 KiB-aligned sections after `.text`. When the first
  segment crosses `8C21E000`, every later section moves up by `0x2000`
  and `runtime.kui` grows by 8,192 bytes. Nothing in the repository
  depends on the old address. A padded build crossed the gap and passed
  `runtime_package.py verify`, `--verify-gui`, the CD music route test
  and `make test-game-vga` [count]. Not measured: a crossed K-UI on the
  console. **K-UI's stop rule** (replaces 3.12's): stop and ask before
  going on if K-UI's code grows by more than 2 KiB, or if `runtime.kui`'s
  payload passes 4 MiB or its memory passes 8 MiB (`tools/runtime_package.py`'s
  limits). The first segment may cross `8C21E000`. If it does:
  - the second segment must start at `8C220000`, one 8 KiB step;
  - the three LOAD segments must keep their sections and order;
  - `runtime.kui` must grow by 8,192 bytes plus the read-only and data
    growth.

  Anything else is a stop. Record the new segment addresses and the
  room left under both limits. After one crossing, about 112 KiB of
  memory is left. The stage, worker and front-page stop rules of 3.12
  stand, measured from round 1b's reader.
- **Section 1's conditions** become:
  1. done (rounds 1 and 1b accepted);
  2. as written;
  3. rebuild round 1b's pair and confirm the bytes above;
  4. step 0 with the lock check;
  5. room: settled (above).

## 1. Baseline and scope

- **Round 1 is the base** [record:
  [cdda-f1-later-round-1-delivery.md](cdda-f1-later-round-1-delivery.md),
  on the main branch]. K-UI `e3690f642191` (boot.kui and runtime.kui
  identical, 3,896,756 bytes, SHA-256
  `7b9b13107d360a658dfd2877d20dc227ca9e1db703ec14d7a1d1c30579598edf`,
  payload CRC32 `01F791B1`) with the CD music reader `005d600b1889`
  (369,500 bytes, SHA-256
  `d48d8fda3af5d052c8fe64bc5aa70a2a02bc2fb0ba7a3f0dbf664b28519d79a8`,
  payload CRC32 `C5D54454`, word `0xFC0003FF`, lease 0x47000), at the
  main branch's head `64c21eba`. It is delivered and awaits its console
  run. Below it is the accepted pair: K-UI `fb41effd8238` with the reader
  `36dda6dc085a` [record: `accepted-progress.md`].
- **How this round stacks on round 1** [design]:
  - **The reader:** round 1's recipe (pd 1.07 round 3's `build.sh new`
    with `TOY_ZERO_TAIL=1`) plus `TOY_LATE_ROUTE=1`. The new flag
    requires `TOY_ZERO_TAIL=1` and `TOY_ROUTE_REBIND=1`. The word is
    round 1's `0xFC0003FF` plus bit 25.
  - **K-UI:** round 1's K-UI plus this round's table, rows and check.
    Dave Mirra's rows are zero-tail rows. They use round 1's `whole`
    field, its cut to the prefix and its stage selection ("VERIFIED ZERO
    TAIL"). Like round 1's, their records are not stored.
  - **Dave Mirra needs round 1's zero tail to hold on a console.** Suzuki
    and F1 Racing Championship do not use it, but the reader is built on
    round 1's.
  - So round 1's console result is read first. If round 1's zero tail
    fails on the console, Dave Mirra waits: its rows and its two late
    rows are left out. If round 1 is withdrawn as a whole, this round is
    rebuilt on the accepted pair (`fb41effd8238`, `36dda6dc085a`) for
    Suzuki and F1 Racing Championship only. Either is an owner decision.
- **Kept as it is:** the CART lease reader `be05b52800ec`, and every other
  reader and module.
- **Read first:** `docs/accepted-progress.md`, as AGENTS.md asks; and
  [lease-starves-pool.md](lease-starves-pool.md) before reading any hang.
- **Conditions before commit 1:**
  1. Round 1's console result is read and round 1 accepted, or the owner
     says to go on.
  2. Verify remote Main's head and merge it if it moved; run
     `python3 tools/check_gui_lines.py` from the clean checkout and merge
     any line it names.
  3. Rebuild round 1's reader and K-UI and confirm their bytes (check 1).
  4. Step 0 on the build's own tree (section 5). If a check refuses for
     a program, stop and ask before commit 1.
- **In scope:** the Games loading path for the CD music route: the
  reader's stage (the waiting route), the auxiliary's front page (the
  late rule in the re-bind routine), the worker's report row, the entry
  word; K-UI's late table, start rows and launch check; their tests.
- **Not in scope:** the other four programs with this start order
  (section 12); the restart rows (round 2); storing Dave Mirra's
  records; every other reader and route (the standalone New reader,
  Background New without CD music, the WinCE and Smash routes); menus,
  start-up, branding, the updater.
- **By the owner's standing request of 5 December:** step 0 and the
  checks in section 5, and no more. No mutation testing beyond the named
  cases. One independent read.

## 2. The behaviour change

| Program | Disc | Audio tracks | Today | File | Executable | Table set up, steps after the call | Family | Pool | After |
|---|---|---|---|---|---|---|---|---|---|
| 425 | F1 Racing Championship (PAL, 17706D-50 V1.001) | 8 | READY; stops at the stage's route bind (page 0xA, detail 7) [console, 9 December] | 2,064,580 | the file | 2,169 | full | `8C4DBF00` + `B24100` | READY; binds at the first take-over |
| 1284 | Suzuki Alstare Extreme Racing (PAL, T17703D-50 V1.000) | 11 | UNSUPPORTED | 1,033,152 | the file | 17,319 | early | `8C23F500` + `DC0B00` | READY, stored |
| 1285 | Suzuki Alstare Extreme Racing (US, T17703N V1.000) | 11 | UNSUPPORTED | 1,032,768 | the file | 17,313 | early | `8C23F3E0` + `DC0C20` | READY, stored |
| 206 | Dave Mirra Freestyle BMX (PAL, T8120D-50 V1.001) | 10 | UNSUPPORTED | 3,843,492 | 3,712,448 (zero tail) | 14,606 | early | `8C39A5C0` + `C65A40` | READY, not stored |
| 207 | Dave Mirra Freestyle BMX (US, T-8120N V1.001) | 10 | UNSUPPORTED | 3,886,244 | 3,755,200 (zero tail) | 17,771 | early | `8C3A4CC0` + `C5B340` | READY, not stored |

[count: `outputs/compare-proto-bit25.txt`, `outputs/stage-late.txt`;
program: `outputs/late-points.jsonl`; record: the owner's library for
the discs and their tracks]. Audio tracks are the disc's high-density
audio tracks (12, 15 and 14 tracks in all). Every pool ends at
`8D000000`. Suzuki and Dave Mirra: DIRECT32 (heap family 3, layout 2),
driver 2, exit family 7. F1 Racing Championship: heap family 1, layout
1, driver 1, exit family 4. The CRC-32 of each `1ST_READ.BIN`, as
`KUI/SURVEY/STREAM.TXT` names a program: 425 `69A8D955`, 1284
`5EF8662C`, 1285 `3F0D3574`, 206 `94735121`, 207 `77D187B2`.

No other program of the 426 changes [count, design]:
- The late table lists five images by size and SHA-256 (Dave Mirra's
  prefixes). K-UI's new check and the stage's waiting route act on
  those only (3.3, 3.4).
- The re-bind routine's new step runs only when the stage left a record
  (3.5).
- Check 4 proves it over the 426, and check 6 over the stage's answers.

## 3. The rules

### 3.1 When each program sets its route up

[program: `outputs/start-order.txt`, `outputs/late-points.jsonl`,
`outputs/step0-late.txt`; record: F-1's spec, 6]

The stage binds at the heap call because its hook is there. Every
program it admits today has set its interrupt table up by then: 312
programs in F-1's count. These five call their heap initializer first
and set their hardware up afterwards:

| Program | Heap call: site, step | Then | The install routine: address (argument), step | The set-up: steps (writes) | First drive call: step |
|---|---|---|---|---|---|
| 425 | `8C0CCF66`, 5,488,079 | `8C0CD020` (r4 1) → `8C1917E0` → | `8C1BA878` (`0x80000000`: nesting), 5,490,106 | 5,490,248 to 5,491,362 (117) | 39,115,634 |
| 1284 | `8C0AA8C0`, 6,302,905 | a dispatcher `8C0A7320`, 7 calls (r4 4, 0, B, D, 5, 10, 2), → `8C081548` → `8C0F5164` → | `8C100DCC` (0: plain), 6,320,185 | 6,320,224 to 6,321,258 (105) | 42,274,950 |
| 1285 | `8C0AAAA0`, 6,303,385 | `8C0A7540`, 7 calls, → `8C0817A0` → `8C0F534C` → | `8C100C94` (0), 6,320,659 | 6,320,698 to 6,321,732 (105) | 42,274,818 |
| 206 | `8C1417D4`, 2,737,404 | `8C13F580`, 4 calls (r4 4, 0, B, 2), → `8C1456E8` → `8C04585C` → | `8C045994` (`0x80000000`), 2,751,970 | 2,752,010 to 2,753,044 (105) | 52,409,922 |
| 207 | `8C147914`, 2,737,402 | `8C1456C0`, 4 calls, → `8C14B828` → `8C04585C` → | `8C045994` (`0x80000000`), 2,755,133 | 2,755,173 to 2,756,207 (105) | 52,413,061 |

- **How the table is set up** [program]. The install routine is entered
  with SR `700000F1` (block bit set, interrupt mask 15) in all five. It
  writes CCR `0x909` at its entry. It writes the common word (the plain
  or the nesting handler, by its argument) into the image's vector, then
  copies the vector templates to VBR+0x100, +0x400 and +0x600. It fills
  the handler table at VBR+0x200 with the default handler; both serial
  entries (ERI at VBR+0x25C, RXI at VBR+0x260) are among them. It
  purges its writes with `ocbp` and flushes the operand cache through
  its address array from P2. Each set-up is one episode of 105 or 117
  writes, from VBR+0x100 to VBR+0x660.
- **Before the call:** no write to the table, to its copy at VBR+0x600
  or to the ERI entry (step 0). VBR is `8C00F400` from the start to
  where the model stops [program, count].
- **Between the heap call and the first drive call** [program]: each
  game writes CCN (CCR among them), the DMA controller (F1 Racing
  Championship and Suzuki), INTC (4 writes), the timers and the system
  chip's interrupt masks, and no SCI or SCIF register. After its set-up
  it also sets a few other table entries (VBR+0x224 to VBR+0x230);
  neither serial entry.
- **The families** [program: the image-only family proof]:

| Program | Family | Vector | Plain | Nesting | Default | Common word at the first drive call | Template words the install changed |
|---|---|---|---|---|---|---|---|
| 425 | full: 24 words; scratch 20, common 22 | `8C1DA1D4` | `8C1DA260` | `8C1DA3C8` | `8C1DA0A4` | nesting | word 22 |
| 1284 | early: 13 words; scratch 11, common 12 | `8C100FA0` | `8C100FD4` | `8C101120` | `8C1012B4` | plain | none |
| 1285 | early | `8C100E68` | `8C100E9C` | `8C100FE8` | `8C10117C` | plain | none |
| 206, 207 | early | `8C045B68` | `8C045B9C` | `8C045CE8` | `8C045E7C` | nesting | word 12 |

- **At the heap call** [count: the late probe on the model's memory].
  The exact owners do not know these images (0). The structural
  discovery refuses (−1): the copied vector at VBR+0x600 is zeros, and
  both entries are 0. That is the stage's page 0xA, detail 7.
- **At the first drive call:**
  - the structural discovery admits (1), with the default as the
    previous entry;
  - both entries hold the default;
  - the late rule holds (0). The live copy equals the image (the
    scratch word aside), its common word is the handler the install
    chose, and the mark of its fixed words equals the mark taken at the
    heap call: 425 `1C2170D1`, 1284 `02BEC91E`, 1285 `02BECAC6`, 206 and
    207 `02AA85C6`.
- **After the first drive call the model is not trusted:** its drive
  calls do no work. Suzuki shows a second fill 36,800 steps after its
  first drive call (107 writes, both entries the default again). F1
  Racing Championship shows 688 writes over the table, with garbage in
  both entries, 2.0 million steps after it [program]. A real second
  fill is the re-bind's, as Monaco's was (3.5). The garbage is taken for
  an artefact of the model [inference]: no game runs with such entries.
  Were it real, the front page would refuse (OTHER) and write nothing.

### 3.2 The late table and the rows (commits 1 and 2)

[design; prototype: `include/kui/native_sdk_sci_late.h`,
`src/core/vmu_native_heap.c`]
- **The late table.** A new header, `include/kui/native_sdk_sci_late.h`,
  shared by the stage, the front page, the worker, K-UI and the host
  tests. Five rows `{bytes, sha256[32]}`, keyed as K-UI's reviewed rows
  are: by the executable's size and SHA-256 (for a zero-tail row, the
  prefix's). `kui_native_sdk_sci_late_row(sha256, bytes)` answers
  whether an image is listed.

| Program | Executable bytes | SHA-256 |
|---|---|---|
| 425 | 2,064,580 | `cf06ad94dd54ca6dec5e6c4161cf58594bec1cb6fe31c8ae9b34cf3a5131511d` |
| 1284 | 1,033,152 | `35d305714769c50fd22ac3077e7650c3c57c84a40c65166085e2fc6c71bfe48a` |
| 1285 | 1,032,768 | `41d5fbc3fcb4ac619a79670e1f0d269e3e4e6736a7a178f1c7f844747c2b9ecd` |
| 206 | 3,712,448 (the prefix) | `1c4dbf145e15af17207d8696dc77f3a8dec19af10f37b01f4ba95a1174c51d17` |
| 207 | 3,755,200 (the prefix) | `be0eb2e3689da922bf01514d960ffea305689aa6bd6721ab775139e9907806a0` |

- **The start rows** (K-UI only), in `start_rows[]`
  (`src/core/vmu_native_heap.c`, line 1261), under
  `KUI_NATIVE_LATE_ROUTE`, each also listed in the late table. Fields:
  bytes, SHA-256, the load of the initializer's slot, the call, the
  pool's begin, its bytes, and (with the zero tail) the whole file:

| Program | Load | Call | Pool | Bytes | Whole |
|---|---|---|---|---|---|
| 1284 | `8C0AA8B8` | `8C0AA8C0` | `8C23F500` | `00DC0B00` | 0 |
| 1285 | `8C0AAA98` | `8C0AAAA0` | `8C23F3E0` | `00DC0C20` | 0 |
| 206 | `8C1417CC` | `8C1417D4` | `8C39A5C0` | `00C65A40` | 3,843,492 (also under `KUI_NATIVE_ZERO_TAIL`) |
| 207 | `8C14790C` | `8C147914` | `8C3A4CC0` | `00C5B340` | 3,886,244 (also under `KUI_NATIVE_ZERO_TAIL`) |

  - F1 Racing Championship needs no row: K-UI admits it today by
    layout rule D4.
  - The rows' values are the start-up model's call (`outputs/step0-late.txt`:
    R4, R5 and PR at the initializer's entry). Their review steps (F-1's
    spec, 5.2) hold: step 0 for all four; round 1's lease comparison
    [record: round 1's `outputs/leasecmp.jsonl`].
  - The stored-record key's row text needs no change: adding a row
    needs none [code: `games_native_repeat.inc`, line 120].

### 3.3 K-UI: the launch check (commit 2)

[code: `src/apps/games_native_cache.inc`; prototype]
1. **The bit and the withdraw value**, in
   `include/kui/native_exit_rule_capability.h`:
   `KUI_NATIVE_LATE_ROUTE_BIT 0x02000000`;
   `KUI_NATIVE_LATE_ROUTE_ALLOWED`, 0 by default (1 for
   `games_retail.o` only); `kui_native_late_route_allowed(module, bytes,
   dual)`: the withdraw value 1, the combined reader, bit 25 published.
2. **The check**, after `admit:` (line 729) and the start-row log (line
   752), before the layout rule's log. Fresh and stored records both
   pass here (the stored path's `goto admit`, line 579). When the reader
   is the combined one and the record's image is listed:
   - without bit 25 or with the withdraw value 0: the log line "Native
     reader: the game sets its interrupt table up after its start; this
     reader binds its serial route at the start only", the standalone
     answer (`native_cache_standalone()`), UNSUPPORTED, `goto finished`.
     With CD music On the screen gives today's sentence, "Only standalone
     New can take this game, but it has no CD music. Set CD music Off"
     [code: `native_cache_cdda_refusal()`];
   - with both: the log line "Native reader: late serial route", and
     the launch goes on.
3. **The records.** Suzuki's are built and admitted through the rows as
   F-1's are, and stored. The harness logs "data-word proof" before the
   new line, from its own fixture's row lookup; the real K-UI logs
   "reviewed start-up pool" [code: `tests/test_games_native_cache.c`, as
   round 1's spec, 3.5, notes]. Dave Mirra's go through round 1's cut
   ("reviewed zero tail; executable N of M bytes") and are not stored.
   F1 Racing Championship's record is today's.
4. **What this changes for F1 Racing Championship.** With any reader
   without bit 25, K-UI now refuses it before launch, where today the
   stage stops at page 0xA. With the new reader it is admitted as today.
5. **`Makefile.dc`:** `KUI_NATIVE_LATE_ROUTE=1` on `vmu_native_heap.o`
   and `games_retail.o`; `KUI_NATIVE_LATE_ROUTE_ALLOWED=1` on
   `games_retail.o` only, each with its comment.

### 3.4 The reader: the waiting route (the stage, commit 1)

[code: `src/loader/vmu_native_sdk_sci_route_stage.inc`,
`native_sdk_sci_route_bind()`, line 45; prototype]
- **Where:** in `native_sdk_sci_route_bind()`, after the exact owners'
  admission and the structural discovery, before today's
  `if(admitted!=1) native_report(10, admitted==0 ? 6 : 7)`. The dual
  reader's bind runs at the heap call, between the loader timeline's
  bind and the read-ahead's [code: `vmu_native_passive_stage.inc`, line
  139].
- **When:** all of these hold; otherwise the launch takes today's path,
  with today's detail:
  1. the reader is built with `KUI_NATIVE_LATE_ROUTE`;
  2. the exact owners did not know the identity (0 before the
     discovery), and the structural discovery refused (−1);
  3. the replayed record's image is the executable
     (`native_driver.image_bytes == exec_bytes`: for Dave Mirra, the
     prefix the zero-tail selection took) and is listed in the late
     table, by `native_driver.image_sha256`, which the replay compared
     with the image's own digest [code: `vmu_native_resolution_cache.c`,
     line 590];
  4. the live vector base passes `kui_native_sdk_sci_vbr_address()`, and
     SR has MD set and the interrupt mask at 15.
  Today's checks before it still run: the descriptor and the region
  (details 1 to 4), the region's state (5, which also asks that the
  three saved words are zero) and the live table's place (0x0B).
- **What it does,** in this order; each failure is a stage page with
  phase 0xA:
  1. `kui_native_sdk_sci_family_find(image, exec_bytes, load, &f)` gives
     1. The vector is 4-byte aligned, with its 96 bytes (24 words)
     inside the image; the default is nonzero and even; for the early family
     (whose plain handler is 0x34 bytes past its vector) the vector is
     at least 0x34 bytes past the load address. Else detail **0x0D**.
  2. The region's first eight words (`vector100`, which the SDK route
     leaves unused [code: `retail_async.c`, `kui_retail_async_init()`,
     line 267]) are all zero. Else detail **0x0E**.
  3. It writes the record: the vector, the plain and nesting handlers,
     the default, the magic `0x4C525431`, the mark, the state 0 and a
     spare 0. It purges the line (`ocbp`) and reads all eight words back
     through the uncached view. Else detail **0x0F**.
  4. It writes the saved default (the family's default, `f.original`) and
     the vector base, purges, and reads both back uncached. Else detail
     **8**, as today.
  5. It writes the cookie last, purges, and reads it back. Else detail
     **9**, as today.
  6. It shows "SDK SCI ROUTE WAITS / LEVEL 0" (with cold progress also
     "COLD 41 SDK ROUTE WAITS") and returns.
- **It writes nothing to the game's memory:** no entry, no table word,
  no vector base. The record and the saved words are in the reader's
  region, inside the lease.
- **The three words, as a re-bind finds them.** After the wait the region
  holds what it holds when a bound game has filled its table again: the
  cookie, the default, the vector base. So:
  - the low reader's readiness test (`sdk_sci_ready()`, `retail_async.c`
    line 283) fails, since the entries do not hold the callback; `hook()`
    leaves the SCI's level unarmed; reads run in the foreground; no
    stream begins;
  - the read-ahead's bind (page 11) and the auxiliary's exports ask for
    the cookie only, so they install as today [code:
    `vmu_native_readahead_stage.inc` line 84;
    `vmu_native_reader_capture.inc` line 60].
- **The mark** [design]: `kui_native_sdk_sci_late_mark(vector, early)`.
  Start from the magic; for each word of the image's vector but the
  scratch and common words, rotate left by 5 and exclusive-or the word.
  It ties the live copy to the vector the stage proved, not to whatever
  the image's words hold when the bind comes.
- **The finder in the stage.** The stage did not link
  `src/core/native_sdk_sci_family.c` before; the recipe adds it to the
  stage's sources under the flag (2,588 bytes). The discovery holds the
  same proof, but returns no roles when its live half refuses. Changing
  that shared source to save room was not chosen [design].
- **Guards:**
  - `#error` unless `KUI_NATIVE_SDK_SCI_STRUCTURAL` and
    `KUI_TOY_ROUTE_REBIND` (prototype).
  - A static assertion that `vector100` is the region's first eight
    words (prototype).
  - **New against the prototype:** an `#error` if `KUI_NATIVE_LATE_ROUTE`
    and `KUI_NATIVE_STANDALONE_READER` are both set. The standalone
    reader keeps its source record in the same words
    (`include/kui/native_standalone_reader.h`). The late record keeps
    that record's four roles in its first four words, with another
    magic.

### 3.5 The reader: the late bind (the front page, commit 1)

[code: `src/loader/toy_wire_stream.c`, `kui_wire_route_hook()`, line
880, accepted in `e6a7c70c3103`
([cdda-sci-route-rebind-spec.md](cdda-sci-route-rebind-spec.md));
prototype]
- **Where it runs, unchanged.** At each stream's take-over: the music's
  (`toy_cdda_take_over()`, `toy_cdda_aux_card.inc` line 147) and the
  read-ahead's (`toy_wire_take_over()`, `toy_wire_ahead.inc` line 545).
  That is in the auxiliary's foreground visit, with SR.BL set and the
  interrupt mask at 15 [code: `native_readahead_aux_entry.S`, lines 63
  to 67], before the low reader's `hook()` and before the stream
  starts. No stream runs then.
- **When the first take-over comes** [code, inference]. A take-over needs
  a stream, and a stream needs a drive request (a read, or a CD play).
  So the first comes at or after the game's first drive call, which is
  after the table's set-up in all five (3.1). Were one to come earlier,
  both entries would be zero: OTHER, nothing written, tried again.
- **Its rows today**, in order:
  1. a stop (cause VERIFY or FULL) stays;
  2. WORDS (5): the cookie, the default nonzero, the vector base valid;
  3. BASE (1): the live vector base is the saved one;
  4. RESIDENT (4): the low reader's descriptor;
  5. the entries. Both the callback: nothing. Both the saved default:
     the re-bind. It writes the callback into ERI, then RXI, publishes
     each and reads both back uncached. If they hold, the count goes up
     by 1. If not, both go back to the default, with VERIFY (6), or FULL
     (7) at 2,047 binds. One the default: HALF (3). Else OTHER (2).
  Causes 1 to 5 are first refusals, recorded and tried again; 6 and 7
  stop. Then `hook()`, always, last. On 11 December Monaco Grand Prix
  (US) bound again 3 times and Monaco GP RS2 (PAL, 17701D) 2 times, with
  no refusal [console].
- **The change,** in the "both the saved default" branch only, under
  `KUI_NATIVE_LATE_ROUTE`:
  - `waiting` = the region's record has the magic.
  - If waiting, the late rule runs first:
    `kui_native_sdk_sci_late_rule(record, vbr, default,
    KUI_RETAIL_EXEC_ADDRESS, KUI_RETAIL_EXEC_MAX_BYTES)`.
  - If it refuses: the first refusal is kept in the record's state word,
    and later ones change nothing. Nothing is written to the game. The
    cause and the count do not change. `hook()` runs as always, and the
    next take-over tries again.
  - If it holds, or the launch is not waiting: today's re-bind. On a
    waiting launch, a read-back that holds also sets the state's bit 0
    (BOUND).
  - So on a waiting launch a later fill of the table is bound again
    under the same rule. On any other launch the branch is today's, with
    one more word read.
- **The late rule** [design: `include/kui/native_sdk_sci_late.h`]. The
  caller has proved the saved words, the vector base and both entries.
  It returns 0 when it holds; else:
  1. **ROLES** (1): the magic; the spare word 0; the default nonzero and
     equal to the record's; the vector aligned and inside the program's
     bounds; for the early family the vector at least 0x34 past the load
     address.
  2. For each word of the live copy at VBR+0x600 (24 words, or 13 for
     the early family), the scratch word skipped:
     - the common word: live and image each the record's plain or
       nesting handler; for the early family also the live word equal to
       the image's, and the image's word just before the vector (its
       exception stub's common word) equal to it. Else **COMMON** (3);
     - every other word: live equal to the image's word, else **STUB**
       (2), with the word's index; then mixed into the mark.
  3. The mark equals the record's, else **MARK_LOST** (4).
  This is the comparison the standalone New reader makes before its first
  bind (`native_standalone_reader.inc`, `kui_native_standalone_bind()`),
  with the mark added. Its linked host tests run it over the original
  install routines of EGG, House of the Dead 2 and Time Stalkers
  (`docs/shared-game-launch-performance.md`). Those three games and Sonic
  Adventure play on that reader on the console, but the record says those
  play reports do not show that its callbacks bound
  (`docs/native-zr-family.md`) [record]. So the comparison is proved on
  the host, not on the console.
- **Reads.** The front page reads through the cached view: P1 is
  write-through under these games' CCR `0x909` [program], and the
  install routine purges its writes and flushes the operand cache. The
  bind is published and read back uncached, as today.
- **The state word:** bit 0 BOUND; bits 8 to 10 the first refusal; bits
  16 to 20 its word, for STUB. Written only by the front page, and only
  on a waiting launch. A host seam, `kui_wire_test_late_offset()`, gives
  the host test the record's place in its region.

### 3.6 The report row and the bit (commit 1)

- **The worker's report** (`src/loader/toy_suite_report_save.inc`, after
  "CD TF A B", line 443): a row `CD RL ST` with the state word, only when
  the region's record has the magic. Every other launch's report is as
  today. The worker grows by 96 bytes.
- **The entry** (`src/loader/retail_entry.S`, the published word, line
  237): under `KUI_NATIVE_LATE_ROUTE` the word adds
  `KUI_NATIVE_LATE_ROUTE_BIT` (`0x02000000`): `0xFE0003FF`. An `#error`
  unless pd 1.07 round 3's two switches and the zero tail are set. Bit
  25 is unused today. Round 1's K-UI reads the new word and gives the
  same answer for every program [count:
  `outputs/compare-base-kui-bit25.txt`].

### 3.7 The switch and the recipe

- `Makefile.vmu-native-toy-suite`: `TOY_LATE_ROUTE ?= 0`. With 1 it
  requires `TOY_ZERO_TAIL=1` and `TOY_ROUTE_REBIND=1`, adds
  `-DKUI_NATIVE_LATE_ROUTE=1` to `FLAGS` and `NATIVE_FLAGS`, makes
  `entry_asm.o` depend on the configuration file, and adds
  `src/core/native_sdk_sci_family.c` to the stage's sources. Any other
  value is an error.
- The reader's recipe: round 1's plus `TOY_LATE_ROUTE=1` (the command is
  in `outputs/room.txt`).
- `Makefile.dc`: 3.3, item 5.
- The witness test gains two statements (section 4).

### 3.8 Why it is sound, and what it does not prove

[design, inference; the evidence named in 3.1 and 3.9]
- **Nothing is written to the game before the proof.** The wait writes
  only the reader's region. The bind writes the two serial entries only
  when all of these hold:
  - the vector base is the saved one;
  - both entries hold the proved default;
  - the live vector is the one the stage proved in the image, word for
    word, and its common word is a proved handler;
  - the mark ties it to the image at the heap call.
  These are the live checks the image-only proof says must come before
  any publication (`include/kui/native_sdk_sci_family.h`): the
  standalone reader's, plus the mark.
- **No interleaving.** The bind runs with SR.BL set and the mask at 15.
  The install routine runs with SR.BL set (3.1). So a take-over sees the
  table either before or after a whole set-up episode.
- **A refusal is today's lost route.** It leaves the game's table as the
  game wrote it and the low reader unarmed (no SCI delivery). Reads run
  in the foreground and the music is silent. Monaco Grand Prix (US) ran
  that way on 11 December before the re-bind: it started and saved its
  report, silent, with 2,337 streams not begun
  (`docs/cdda-f1-f2-round-1-delivery.md`) [record]. The game itself is
  untouched.
- **What it does not prove:**
  - **The handlers' code at the bind.** The plain, nesting and default
    handlers are proved in the image at the heap call, not again at the
    bind. The standalone reader has the same limit.
  - **The rest of the table** (other entries; the +0x100 and +0x400
    vectors). The route does not use them.
  - **The mark** is a check against an accidental change, not a
    cryptographic one.
  - **The game's hardware set-up after the stage** [inference]. Every
    program bound at the call today had set its hardware up before the
    stage ran. These five set CCR, the DMA controller, the interrupt
    priorities, the timers and the system chip's masks after it. Why that
    should not hurt:
    - P1 stays write-through (CCR `0x909`), and the stage purged and read
      back everything it wrote.
    - The low reader arms the SCI's priority in `hook()`, at the
      take-over, after the game's INTC writes (all before its first drive
      call). Monaco's set-up clears the priorities before filling its
      table again, and the re-bind's `hook()` armed them after it on 11
      December [record: the re-bind spec, 1.1].
    - The stream chooses its timer at each take-over [code: Test 81,
      `toy_wire_ahead.inc`].
    - The stream's DMA uses channel 1. F1 Racing Championship and Suzuki
      write DMAOR `0x8201` and channel 2 only; Dave Mirra writes no DMA
      register before its first drive call [program].
    - The games write no SCI or SCIF register before their first drive
      call [program].
    - The reader's TMU2 reset runs before the game starts, so the order
      does not touch it.
    This is the first thing the console run decides.
- **A second set-up in play is the re-bind's.** The rule runs again; if
  the SDK wrote the same vector, the route binds again (the count goes up
  by 1). Monaco's double set-up showed the re-bind on the console.

### 3.9 The lease, the stage's window and the start order

[program, count: `outputs/lease-guard.jsonl`, `outputs/step0-late.txt`,
`outputs/stage-late.txt`, `outputs/stage426-end.txt`; record: round 1's
`outputs/leasecmp.jsonl`]

| Program | Pool: begin, bytes | Lease: begin to end | Game requests: before the set-up / set-up to first drive call / after | Releases | Game writes into the lease | Free beside the lease at the peak | Where the model stops |
|---|---|---|---|---|---|---|---|
| 425 | `8C4DBF00`, 11,682,048 | `8C4DBF00` to `8C522F20` | 0 / 0 / 9 | 1 | 0 | 9.10 MB | its step limit (200 million here; 1.5 billion in round 1's) |
| 1284 | `8C23F500`, 14,420,736 | `8C23F500` to `8C286520` | 10 / 78 / 79 | 159 | 0 | 11.15 MB | its program counter leaves the program, about 78.4 million |
| 1285 | `8C23F3E0`, 14,421,024 | `8C23F3E0` to `8C286400` | 10 / 78 / 79 | 159 | 0 | 11.15 MB | the same |
| 206 | `8C39A5C0`, 12,999,232 | `8C39A5C0` to `8C3E15E0` | 9 / 36 / 22 | 39 | 0 | 9.99 MB | an instruction the model does not know, about 148 million |
| 207 | `8C3A4CC0`, 12,956,480 | `8C3A4CC0` to `8C3EBCE0` | 9 / 36 / 22 | 39 | 0 | 9.95 MB | the same, about 150 million |

- No game request fails, and none lands inside the lease. Every request
  the two runs share gets the same address with and without the lease
  (round 1's comparison: 9, 167, 167, 67 and 67 compared).
- The lease is 0x47000 bytes, with 0x40 of headers, at the pool's
  bottom: 2.0 to 2.5% of these pools. The quarter rule passes [count].
- **Starving** ([lease-starves-pool.md](lease-starves-pool.md)). The
  lease comes off the pool's bottom, which a game that fills its pool
  bit by bit reaches last. As far as the model reaches, these five keep
  9.1 to 11.15 MB free beside it. Past that (menus, races, sessions) is
  not modelled.
- **Step 0** [count: `outputs/step0-late.txt`]. F-1's review of a row,
  on the model's memory, with the prototype's reader switches, for all
  five:
  - at the initializer's entry: the route admission is −1, and no table
    write came before it;
  - the record and the budget plan hold: replay, entry phases, release
    head, placement, stack rule, coherence;
  - at the call's return, and after each of the stage's three calls: the
    lease's 11 checks and the five live comparisons hold.
  The stage end there was `8CED8000`, above the prototype's `8CED7948`:
  a stricter test.
- **The stage's window** [count: `outputs/stage-late.txt`,
  `outputs/stage426-end.txt`]. At the prototype's stage end `8CED7948`
  the five replay and pass the release head, the coherence check, the
  placement and the stack rule. Their stacks at the call (`8C00F3E0`,
  `8C00F330`, `8C00F3EC`) are in the IP window. Over all 190 READY
  records of the 426, the stage gives the same answers at `8CED6728`
  and at `8CED7948`; no pool begins at or above `8CE00000`.

### 3.10 What stays the same

[code, count]
- Every other reader and module keeps its bytes (switch off), the CART
  lease reader among them.
- In this reader, every launch whose route binds at the call is as
  today: the wait's condition is false; the front page's new branch
  reads one word and finds no record; the worker writes no new row.
- K-UI: every record of the 426 other than the five is byte-identical,
  and F-1's rows, round 4's and round 1's keep their values and answers
  [count: check 4].
- The low reader: unchanged, 0 bytes.
- K-UI's finder, menus, start-up, branding and the updater do not change.

### 3.11 What a refusal does

- **Before launch** (K-UI). With a reader that does not publish bit 25,
  or with the withdraw value 0, the five are UNSUPPORTED, with the new
  log line and today's CD music sentence on the screen (3.3). For F1
  Racing Championship this replaces today's stop at the stage's page
  with a refusal before launch [count:
  `outputs/compare-proto-round1-word.txt`].
- **In the stage:** page 0xA with 0x0D (no family in the image), 0x0E
  (the region's first words are not zero), 0x0F (the record's
  read-back), or 8 or 9 (the saved words' read-back). Everything before
  it (details 1 to 5, and 0x0B) is as today.
- **In the front page:** a refusal writes nothing and stops nothing. The
  route stays unbound until a later take-over binds it; the report row
  keeps the first refusal. VERIFY and FULL stop the re-binds, as today.
- Every other refusal is as today.

### 3.12 Room

[count: `outputs/room.txt`: round 1's reader and the prototype, built
clean by the same recipe]

| Part | Round 1 | Prototype | Change |
|---|---|---|---|
| Stage (`stage.bin`) | 361,244 | 365,864 | +4,620 |
| Stage end | `8CED6728` | `8CED7948` | +4,640; 165,560 bytes stay below `8CF00000` |
| Worker (`native-worker.bin`) | 52,864 | 52,960 | +96 |
| Auxiliary (`native-ra-aux.bin`) | 30,656 | 30,656 | 0 |
| Its front page, of 4,096 | 1,916 | 2,236 | +320 |
| Low reader (`resident-sci.bin`) | 15,868 | 15,868 | 0 |
| Reader file | 369,500 | 374,120 | +4,620 |

- Stage functions: `kui_native_sdk_sci_family_find` 2,588 bytes (new in
  the stage), `native_sdk_sci_route_wait` 432, `native_sdk_sci_route_bind`
  +112. Front page: `kui_wire_route_hook` from 400 to 720 bytes.
- **K-UI** [estimate: objects compiled by the prototype's rules]: about
  +1 KB (the check and its strings, the late table's 180 bytes, the four
  start rows' 224). Round 1's K-UI has 3,104 bytes free below `8C21E000`
  [record]; about 2.1 KB would stay.
- **Stop rule:** stop and ask before going on if the stage grows by more
  than 5 KiB over round 1's, the worker by more than 128 bytes, the front
  page by more than 512 bytes or past its 4,096, the low reader at all,
  or K-UI by more than 2 KiB or past its gap below `8C21E000`.

## 4. Commits

One behaviour change, in two source commits delivered only together,
then a record, as round 1:
1. **The reader's side:** the late table's header, 3.4, 3.5, 3.6 and the
   recipe flag (3.7); with host tests. With today's K-UI it changes only
   F1 Racing Championship's launch: K-UI still refuses the four.
2. **K-UI's side:** the rows (3.2) and 3.3, with host tests.
3. **The reader-inputs record** (`config/distribution.json`), after the
   comparisons. No source change.

Then step 0's and the build's evidence, and the delivery record, in
docs-only commits, and `docs/gui-lines.json`'s `installed` when it is
delivered.

**Host tests, by commit** [design]:
- **Commit 1.**
  - **The late rule and the mark** (a new `tests/test_native_sdk_sci_late.c`,
    beside `tests/test_native_sdk_sci_early_family.c`), on authored
    images of both families:
    - the rule holds on a copy equal to the image, with the common word
      the plain or the nesting handler, and with any scratch word;
    - ROLES: the magic, the spare word, a zero default, a default other
      than the record's, an unaligned vector, a vector past the bounds,
      an early vector less than 0x34 past the load address;
    - STUB for each fixed word alone, with its index in bits 8 up (and in
      bits 16 to 20 once shifted into the state word);
    - COMMON: the live word neither handler; the image's word neither;
      early: live other than the image's; early: the word before the
      vector other than live;
    - MARK_LOST: the image and the copy changed alike in one fixed word
      after the mark was taken.
    - With the originals at hand (original-backed): the finder on each
      file gives 3.1's roles, and the mark of each file's vector gives
      3.1's marks (the vector's words are the file's at the heap call:
      `outputs/late-points.jsonl`, "template_words_changed_mask" 0).
  - **The re-bind** (`tests/test_toy_wire_stream.c`, the
    `KUI_TOY_ROUTE_REBIND` scenarios near line 1505, with the flag):
    - waiting, the live copy equal to the image: the bind, count 1, the
      state 1;
    - waiting, each refusal (ROLES, STUB, COMMON, MARK_LOST): no write,
      the cause and the count unchanged, `hook()` once, the state's
      refusal the first one; a second, other refusal keeps the first;
      then a good table binds and sets bit 0 beside it;
    - waiting, a second fill after the bind: bound again under the rule,
      count 2;
    - waiting, the entries HALF or OTHER: today's causes; the rule not
      run; the state unchanged;
    - not waiting (no record): every existing scenario unchanged, and the
      record's words untouched.
  - **The wait** (the stage): a host case for `native_sdk_sci_route_wait()`
    and its condition in the form of this evidence's `stage_check.c`, or
    with the wait's body moved into the late header so that the host can
    run it (the build's choice):
    - it writes the record, then the default and the vector base, then
      the cookie, in that order, and nothing else;
    - 0x0D with no family; 0x0E with a nonzero word in the region's first
      eight;
    - the condition: a listed image with the discovery at −1 waits; an
      unlisted image, a known owner's refusal, a bad vector base and an
      SR without the mask at 15 each keep today's detail.
  - `tests/test_toy_route_rebind_linked.py` on the built reader: its
    checks, with the new sizes (section 5, check 8).
  - `tests/run_native_exit_rules.sh`: its states pass, and one more with
    the new flag.
- **Commit 2.**
  - `tests/test_vmu_native_heap_start_row.c`: the four new rows pass
    lines 1 to 8 with the originals at hand; Dave Mirra's as zero-tail
    rows (round 1's form); the existing rows as before.
  - `tests/test_games_native_cache.c`, through a test seam that lists an
    authored image (host builds only):
    - a listed record is admitted with bit 25 and the withdraw value 1,
      with "late serial route", fresh and stored;
    - it is refused with the new line and the CD music sentence without
      bit 25, and with the withdraw value 0, fresh and stored;
    - an unlisted record: every case as before.
  - `tests/test_games_native_witness.py`: its pins unchanged, plus two
    statements: `KUI_NATIVE_LATE_ROUTE_ALLOWED` only on `games_retail.o`;
    `KUI_NATIVE_LATE_ROUTE` only on those two K-UI objects and in the
    reader's recipe flag.
- **Known failures at the base** (not this round's): those round 1's
  delivery record names (`test_native_stage_discovery_scope.py`,
  `toy-wire-linked-check` at `test_toy_cdda_page_relocate.c:135`,
  `route-rebind` at its default sizes, `make test-toy-test-switches`).
  They must fail the same way at each commit, and no other test may
  fail.

## 5. Checks for the build

These and no more. No mutation testing beyond the named cases. The
originals are read in place.

**Step 0 again, on the build's tree** (host only, before commit 1). This
study ran it on the prototype (3.9). Run this evidence's
`step0_late.sh`, `late_points.py` and `lease_guard.py` again with the
merged head plus the build's sources, at the real stage end. Report each
check per program, with its values. **Stop rule:** if a check refuses
for a program, stop and ask; that program waits (both pressings of a
game wait together if the cause is shared).

1. **The base.** Round 1's K-UI `e3690f642191` and reader `005d600b1889`,
   rebuilt from the merged head by their recipes, have their recorded
   bytes (`7b9b1310…79598edf`, `d48d8fda…28519d79a8`).
2. **Switch off** (the deciding check). At each new commit, the reader
   built by round 1's recipe without `TOY_LATE_ROUTE` (label
   `005d600b1889`) gives `d48d8fda…28519d79a8` exactly. Beside it,
   `vmu_native_heap.c` and `games_native_cache.inc`, preprocessed without
   `KUI_NATIVE_LATE_ROUTE`, equal the base's (whitespace aside). This
   study did not measure it on the final prototype (section 10).
3. **Host cases:** section 4's, by commit.
4. **The launch check over the 426** (original-backed, production code;
   round 1's `route426zt.sh` and `compare426.py`, this evidence's module
   copies). Against round 1's K-UI with round 1's word:
   - after commit 1, round 1's K-UI with the new word: every row equal,
     the module word aside (as `outputs/compare-base-kui-bit25.txt`);
   - after commit 2, with the new word: exactly 1284, 1285, 206 and 207
     go from UNSUPPORTED to READY, with section 2's pools and families
     (Dave Mirra's with `replayed_prefix` and not stored); 425 stays
     READY with "late serial route" before "layout rule D4"; READY goes
     from 186 to 190; each record equals the prototype's (full digests in
     `outputs/compare-proto-bit25.txt`); every other row equal;
   - with round 1's word, and with the withdraw value 0: the four stay
     UNSUPPORTED with the new line, and 425 is UNSUPPORTED (185), as
     `outputs/compare-proto-round1-word.txt`;
   - K-UI's production admission of the CART title route on
     `be05b52800ec`'s actual bytes passes as in pd 1.07 round 3 (140
     cases).
5. **Other modules** keep their bytes (pd 1.07 round 3's `check8.sh`):
   the installed and test dual readers, the physical root, the 24 Windows
   CE recipes and the CART lease reader.
6. **The stage over the records.** This evidence's `stage_late.sh` for
   the five, with their stacks at the call, and `stage426_end.sh` at
   round 1's stage end and at the new one, built from the new reader's
   sources with its switches: the five pass (as `outputs/stage-late.txt`),
   and all 190 records give the same answers at both ends.
7. **VGA and the catalog.** `make test-game-vga`;
   `tools/check_native_test_vga.py` on the new reader: the handoff, the
   catalog and the packaged boot stage (AGENTS.md).
8. **The front page, linked.** `tests/test_toy_route_rebind_linked.py`
   on the built reader, given its actual sizes: the front page within
   its 4,096 bytes, one relocation entry, the two call sites, no `ldc`
   and one `stc vbr`. The witness test's pins, as round 1 read them.
9. **Room** within 3.12's stop rule.
10. **One writer of the record** (a source check). In the reader built
    with the flag, the only stores into the region's first eight words
    are the stage's wait (the record, once) and the front page's state
    word. Every other reader on the route is built without the flag.

One independent read of the two source commits.

## 6. Delivery

A manual-copy ZIP, named in America/Chicago time with both builds:
`KUI-CD-Music-f1late3-<DDMMMYYYY>-<HHMM>-CST-<K-UI build>-<reader build>.zip`.
It holds:
- `KUI/boot.kui` and `KUI/runtime.kui`: the new K-UI, identical;
- `KUI/apps/games/retail-native-cdda.kui`: the new reader;
- `KUI/SURVEY/STREAM.TXT`: blank (100 slots, a new ID);
- `CONTROL/KUI/boot.kui`, `CONTROL/KUI/runtime.kui` and
  `CONTROL/KUI/apps/games/retail-native-cdda.kui`: the accepted builds,
  to go back (round 1's, `e3690f642191` and `005d600b1889`, once its
  console run accepts them; else `fb41effd8238` and `36dda6dc085a`);
- `README.txt`, `INVENTORY.json`, `SHA256SUMS.txt`.

Not in it: KUPs, banks, selection records, settings, cards, saves,
games, other modules (the CART lease reader stays on the card). The
README's first step: confirm that the Diagnostics page's first line
names the new K-UI build (no photo). Both halves must be copied: a new
K-UI with an older reader refuses F1 Racing Championship before launch,
and the new reader with round 1's K-UI admits only F1 Racing
Championship of the five. Before packaging: `runtime_package verify` on
the modules, `--verify-gui` of the K-UI against the staged software, and
`check_gui_lines.py`, as round 1. Record the K-UI as `installed` in
`docs/gui-lines.json`.

## 7. The console round

Background loading New (X), CD music On, Virtual VMU Off; a cold CD boot
from the copied root before each disc (not Restart K-UI). Bring back
`KUI/SURVEY/STREAM.TXT`.

| Run | Disc | `1ST_READ.BIN` CRC-32 | Before | Look for |
|---|---|---|---|---|
| 1 | F1 Racing Championship (PAL, 17706D-50) | `69A8D955` | Stopped at page 0xA, detail 7 (9 December) | "SDK SCI ROUTE WAITS / LEVEL 0" on the launch screen; the game starts and the pad works; music in a race for a few minutes |
| 2 | Suzuki Alstare Extreme Racing, the pressing at hand | `5EF8662C` (PAL), `3F0D3574` (US) | K-UI refused it | The same, into a race |
| 3 | The other Suzuki pressing, if at hand | | Refused | The same |
| 4 | Dave Mirra Freestyle BMX, the pressing at hand | `94735121` (PAL), `77D187B2` (US) | Refused | "VERIFIED ZERO TAIL", then the same, into a session |
| 5 | The other Dave Mirra pressing, if at hand | | Refused | The same |
| C1 | Monaco Grand Prix (US, 17701N) | | Plays with music; the route bound again 3 times (11 December) | As before: music; the route bound again at least once, no refusal; no `CD RL ST` row |
| C2 | POD SpeedZone (US) | | Plays | As before; no `CD RL ST` row |

- **The discs.** F1 Racing Championship was run on 9 December, so it is
  at hand [record]. Whether the owner has Suzuki Alstare and Dave Mirra
  is not known. Run the ones at hand; a disc not at hand is not run, and
  the record says so.
- **Why C1:** the re-bind routine's changed branch runs on every re-bind
  of every CD music launch. Monaco Grand Prix (US) sets its table up
  twice and re-binds on every run, with no record (not waiting). So it
  must re-bind and play as before. If the five fail while C1 plays, the
  fault is in the waiting route or in those games.
- **Why C2:** the reader is a new build: the stage's bind function
  changed, the stage grew by 4.6 KB and the worker by 96 bytes, and every
  CD music launch runs them. POD SpeedZone is an ordinary CD music game
  that binds at the call (heap family 1, pool to `8D000000`): it must
  play as before.
- **Not run:** the other CD music games. Check 4 shows their routes and
  records unchanged; check 6 the stage's answers; check 5 the other
  modules' bytes.
- STREAM.TXT's CRC-32 settles which program ran.
- End each run as in earlier rounds, and note where the console goes.

**The decision it answers:** can the CD music reader bind its serial
route after the heap call, while the game runs, for games that set their
interrupt table up late? If yes, the five play with music, F1 Racing
Championship's stop is closed, and section 12's other four could follow
the same road.

**Expected** [inference]: the five start and the pad works. The report's
`CD RL ST` row reads `00000001` (bound, no refusal), and the route's
count is at least 1 with no refusal. Music is heard where each game
plays its tracks through the drive, which this study did not read.

| Result | Meaning | Next |
|---|---|---|
| K-UI's refusal before the bootstrap ("Only standalone New can take this game…") | The reader in place does not publish bit 25 | Check the Diagnostics line and that the new reader is in place; then K-UI's log |
| "SDK not recognized" (Suzuki or Dave Mirra) | A row or the cut did not hold | Compare the disc's CRC-32 with section 2's |
| Page 0xA with 7 | The stage's wait did not run: another reader | STREAM.TXT names the reader that ran |
| Page 0xA with 0x0D | No SDK family in the image at the call | The image in RAM is not the file's. A diagnosis for the strongest model (ask first) |
| Page 0xA with 0x0E | The region's first words were not zero: another writer | A build defect: check 10 |
| Page 0xA with 0x0F, 8 or 9 | A read-back of the region failed | Memory or cache at the call: a diagnosis (ask first) |
| "SDK SCI ROUTE WAITS"; the game plays without music; `CD RL ST` without bit 0, with a refusal in bits 8 to 10 | The late rule refused at every take-over | The code says which: 1 a record word; 2 a vector word (its index in bits 16 to 20); 3 the common word; 4 the mark. A diagnosis for the strongest model (ask first) |
| "SDK SCI ROUTE WAITS"; no music; `CD RL ST` `00000000`; the route's first refusal OTHER or HALF | The two entries never both held the default at a take-over | The game put its own entries in: note the report; a diagnosis (ask first) |
| No music; `CD RL ST` `00000001`; streams begun | The route bound; the silence is elsewhere | The card's and the output's rows (`CD C`, `CD O`), as earlier rounds |
| No `CD RL ST` row on one of the five | The stage left no record | Check the reader in place; then the launch screen's line |
| A hang with no page | A lease that starves the game; or the game | [lease-starves-pool.md](lease-starves-pool.md) first; then the same disc with Background loading Off: if it fails there too, it is the game's own |
| The 0x100 page in play | The game left, or started its heap again | Note the page's values; the same disc with CD music Off |
| FAULT 0x30 in play | The release check refused a game's release | As round 1 |
| The Dreamcast menu where K-UI is expected | The exit pair's hook (exit family 7 in Suzuki and Dave Mirra, 4 in F1 Racing Championship) | Diagnose the exit family |
| A control differs | The changed shared lines reached it | Stop. Run it on `CONTROL/` |

## 8. The estimate

- **This round:** step 0 again (host, about 1 hour's work), one build
  and one console round; 0 or 1 fix round [estimate]. Each side's change
  is small, and the five pass every host gate.
- **Playable with CD music On after the round:** 5 programs (3 games) if
  it holds; about 4 of the 5 start and play, with music heard in 2 or 3
  of the 3 games [estimate; base rate: the re-bind round, 2 of 2 with
  music; pd 1.07 round 3, 5 of 5 played, music in 4].
- **After it** [design]: section 12.

## 9. Model and effort

"The build model" is the one the owner uses for builds; "the strongest
model" is the one the owner keeps for hard work (AGENTS.md).

| Step | Model and effort | Ultracode |
|---|---|---|
| A review of 3.4 to 3.8 before the build, if the owner wants one | The strongest model, max. It uses the owner's usage of it: ask the owner first | off |
| Step 0 again, on the build's tree | The build model, high | off |
| The build from this spec (commits 1 to 3, checks 1 to 10) | The build model, high | off |
| The one independent read | The build model, high, as a separate agent | off |
| Packaging and records | medium | off |
| Reading a console result that is as expected | medium | off |
| Diagnosing a result that is not (a late-rule refusal, a new page, a hang) | The strongest model, max. It uses the owner's usage of it: ask the owner first | off |
| Round 2's spec (the restart rows) | The build model, max | off |
| Section 12's other four: a study, after this round's console result | The build model, max | off |

- **This study's judgement:** no part of the design needs the strongest
  model to be built. It joins the re-bind from the three saved words
  after a game fills its table again, which the console has proved
  (Monaco, 11 December), with the standalone reader's comparison before
  its first bind, which is proved on the host against original install
  routines (3.5). Every new step either holds on the host for the five
  or refuses by writing nothing.
- **Where a wrong conclusion would cost a console round:** 3.8's last
  item, the games' hardware set-up after the stage. Neither the host
  nor a review settles it; the console run does. That is why the
  optional review is listed, not required.

## 10. Not established

- Nothing here was built for delivery or run on a console. The
  prototype reader was built once, clean, for its room; never packaged,
  never run.
- The switch-off identity of the final prototype (`TOY_LATE_ROUTE=0`
  giving round 1's bytes): an earlier build of the prototype gave them,
  but before the stage's last edit. Check 2 measures it.
- The host tests of section 4: not written. The prototype's rule ran on
  the model's memory (the late probe); the stage's wait and the front
  page's new branch ran only as compiled code in the room build.
- **The games' hardware set-up after the stage, on a console** (3.8).
- **The model past the first drive call:** its drive calls do no work,
  so the later table episodes (Suzuki's second fill, F1 Racing
  Championship's garbage) are not trusted, and requests in menus, races
  and sessions are not modelled.
- How long reads run in the foreground before the first take-over, and
  whether a game's first track plays late. Not measured.
- The handlers' code at the bind (3.8).
- Whether these games play their tracks through the drive, and so
  whether music is heard; this study did not read their sound drivers.
- Dave Mirra: round 1's zero tail on a console (its run is pending).
- Repeat launches: Suzuki's records are stored; Dave Mirra's are built
  again at each launch (round 1's limit). K-UI-to-bootstrap time is not
  measured.
- What the console does at each game's exit.
- Whether the owner has the Suzuki Alstare and Dave Mirra discs.
- Section 12's four: everything beyond the host facts there.

## 11. Working names

- **The waiting route:** the stage's answer for a listed late program:
  the record and the three saved words, no write to the game.
- **The record:** the region's first eight words (`vector100`): vector,
  plain, nesting, default, magic `0x4C525431`, mark, state, spare.
- **The late rule:** `kui_native_sdk_sci_late_rule()`; refusals ROLES 1,
  STUB 2, COMMON 3, MARK_LOST 4. **The mark:**
  `kui_native_sdk_sci_late_mark()`.
- **The late table:** `kui_native_sdk_sci_late_rows[]` and
  `kui_native_sdk_sci_late_row()`, in `include/kui/native_sdk_sci_late.h`.
- **Capability bit 25:** `KUI_NATIVE_LATE_ROUTE_BIT 0x02000000`; word
  `0xFE0003FF`.
- **Switches:** `KUI_NATIVE_LATE_ROUTE` (the reader's stage, front page,
  worker and entry; two K-UI objects), `KUI_NATIVE_LATE_ROUTE_ALLOWED`
  (K-UI's withdraw value); recipe flag `TOY_LATE_ROUTE`.
- **Functions:** the stage's `native_sdk_sci_route_wait()`; K-UI's
  `kui_native_late_route_allowed()`; the host seam
  `kui_wire_test_late_offset()`.
- **The lines:** the stage's "SDK SCI ROUTE WAITS / LEVEL 0"; K-UI's
  "Native reader: late serial route" and "Native reader: the game sets
  its interrupt table up after its start; this reader binds its serial
  route at the start only"; the report's `CD RL ST`.

## 12. Later

- **The other four with this start order** [record: F-1's spec, 6;
  count; program: `outputs/late-points.jsonl`]: UEFA Dream Soccer (1370),
  Who Wants to Be a Millionaire (1446 and 946, two discs) and Redline
  Racer (987). K-UI refuses all four today ("SDK not recognized"), and
  they stay so in every run here. What K-UI lacks for each was not
  looked at.
  - The late rule holds for 1370, 1446 and 946 at their first drive call
    in the model (marks `343D60D1`, `4AF930D1`, `7501B0D1`; full family).
  - Redline Racer reaches no drive call within 200 million steps in the
    model.
  - Each needs, first, what K-UI lacks for it (a call proof or a row),
    then a place in the late table. A study after this round's console
    result: the build model, max.
- **Round 2, the restart rows** (round 1's spec, 12): independent of this
  round.
- **The whole step** [estimate]: this round plus round 2 brings F-1's
  later kinds to their end: 3 rounds, 3 or 4 builds and console runs,
  and 0 to 2 fix rounds. The roadmap counts 9 to 12 of the 14 playable.
