<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: F-1's later kinds, round 2b: DIRECT32 heap restarts

Written 14 December 2026, about 18:00 CST, from round 2's sketch of this round
([cdda-f1-later-round-2-spec.md](cdda-f1-later-round-2-spec.md): 3.14
and 12), the H2 spec ([cdda-h2-spec.md](cdda-h2-spec.md): 4 and 5.10)
and the roadmap's step "F-1 later kinds"
([cdda-finish-roadmap.md](cdda-finish-roadmap.md)). The design study of
the four programs and this round's spec are one step. The owner asked
for it at max effort, "covering both Roadsters and Cool Boarders
Burrrn". **Not built. Not run on a console.** For a build
at high effort: section 0's amendment is made (A1's base; 14 December,
CST). The evidence is in
[`evidence/cdda-f1-later-round-2b-spec/`](evidence/cdda-f1-later-round-2b-spec/README.md),
with K-UI's prototype as `outputs/proto-kui.patch`. It follows round 3's
spec ([cdda-f1-later-round-3-spec.md](cdda-f1-later-round-3-spec.md)) in
form.

Tags: [program] read in the owner's programs, by the start-up model or
by hand (addresses and short facts only); [code] this repository's
source at `c656f666`, which is round 3's (nothing under `src/`,
`include/`, `tests/`, `tools/` or the Makefiles changed since its K-UI
commit `40a75f06`; its reader commit is `0bf09d3b`); [record];
[console]; [count] a host count;
[estimate]; [inference]; [design] a choice made here.

## In short

- **The four programs** [record, program]: Roadsters (PAL T22901D 50
  V1.010, 1018; US T22901N V1.007, 1019) and Cool Boarders Burrrn (J:
  6107174 V1.000, 169; T36901M V1.002, 170). Each uses the DIRECT32
  allocator (heap family 3, layout 2), driver family 2 and exit family 7.
  Each calls its heap initializer a second time. K-UI refuses all four
  today ("SDK not recognized") [count].
- **Two forms** [program]:
  - **Roadsters: one slot, loaded twice.** The SDK's start loads the slot
    and calls the initializer, once. A 21-instruction restart routine of
    the game's own loads the same slot and jumps through it. The game's
    mode function calls that routine from three places, whenever a flag
    is set. As read, the whole start never runs again; every later heap
    start is the routine's, in play.
  - **Cool Boarders Burrrn: two slots**, round 2's call form on DIRECT32.
    A routine loads the second slot and calls the initializer, once, from
    state 0 of the game's main loop, as Rippin' Riders does [inference:
    the same engine].
- **In the round: 1018, 1019 and 169.** **170 waits**: K-UI's exit
  discovery finds no exit pair in it, in any pass [count]. Its heap side
  is 169's.
- **The design** [design]: one DIRECT32 path in the accepted heap restart
  handler, for both forms.
  - **Reused:** Unreal Tournament's handler frame, steps 2 to 9 and the
    release exception (step 3a); H1's routine proof; H2-A's arrangement,
    where the startup slot itself points at the handler; round 2's call
    rows; the bottom transaction's word tables; the HEAP RESTARTS field.
  - **New:** the DIRECT32 replay (eight instructions and a branch back,
    behind a three-instruction test); a third return and a family word
    (the bytes cell) in the handler's block; a family-aware check of the
    initializer's six instructions; Roadsters' rows and their proofs
    (K-UI, and the stage's detail 0x5D); one call row for 169; the report
    row `CD HR N`; capability bit 22 with a withdraw value.
  - **Not needed**, by reading: new DIRECT32 word tables or a new step-3a
    exception (the H2 spec's 5.10 expected both). After the replay, both
    families leave the same heap words [code, program].
- **The prototype** [count]. K-UI's side was built and run. The reader's
  side was not.
  - Over the 426: with the prototype K-UI and the word `0xFFC003FF`,
    exactly 1018, 1019 and 169 go from UNSUPPORTED to READY (195 to 198),
    each stored. With round 3's word `0xFF8003FF`, or the withdraw value
    0, the three stay UNSUPPORTED, with the new line. Round 3's K-UI with
    the new word: no row changes.
  - Step 0: the stage's replay, release head, coherence, placement and
    stack rule hold for the three. The standing lock check passes for the
    three. The census guard finds nothing new.
- **The pool** [program, record]. Roadsters: 4.19 and 4.22 MB pools,
  4.10 and 4.13 MB free beside the lease, no request in the model's
  reach. 169: a 14.9 MB pool, 10.6 MB free at the model's peak.
- **The base** (section 0). Round 3 was accepted while this study ran,
  for Suzuki ×2 and F1 Racing Championship; Dave Mirra waits for fix A1.
  A1 is a reader-only round (no K-UI change, no bit, word `0xFF8003FF`).
  A1 is accepted (15 December), so this round stacks on K-UI
  `24e67e824a4c` with A1's reader `75805fbde542`, and remote Main merged.
  Section 0's amendment fills them in: word `0xFFC003FF` (bit 22 free),
  195 → 198 again, step 0 and the lock check pass, and Main's merge
  already crosses `8C21E000`, so this round needs no step of its own.
- **Dave Mirra's diagnosis** (committed `22df60af`; section 1.1). Its
  cause is in exit family 7's hooks, not in the heap. The three are exit
  family 7, but none names its disc check [count]. So the cause is not
  expected to stop them. A1 unhooks their exits too; the report is saved
  by the held-button gesture either way [code].
- **What a console run would show** (section 7): the game starts and
  plays; Roadsters goes through a race, back to the menus and into a
  second race; the report's `CD HR N` row counts the restarts (Roadsters
  at least 1; 169 exactly 1).
- **The biggest risks:**
  - A DIRECT32 restart on a console is new. The host runs the handler's
    new path on each game's own code (section 4); the console decides.
  - The model does not reach Roadsters' restart. When it comes, and its
    stack then, are read, not run.
  - Roadsters has the least room of these games beside the lease.
  - 169 has 1 to 3 audio tracks: music may not be heard.
- **Console:** Roadsters ×2 and Cool Boarders Burrrn 169 (the pressings
  at hand); two controls: Rippin' Riders (US) and Suzuki Alstare (PAL).
- **Estimate:** step 0 again (host), one build at high effort, one
  console round; 0 or 1 fix round. No part is judged to need the
  strongest model (section 9).

## 0. The base, and the amendment that rebases this spec

Amended 14 December 2026, about 19:10 CST (15 December UTC), after the
owner accepted A1 on 15 December. Host only; nothing was built for
delivery or packaged. The evidence is in
[`evidence/cdda-f1-later-round-2b-amend/`](evidence/cdda-f1-later-round-2b-amend/README.md).

- **What the study measured against** [record]: round 3's pair, K-UI
  `24e67e824a4c` with the CD music reader `40a75f064390` (word
  `0xFF8003FF`, stage end `8CED8148`) [record:
  [cdda-f1-later-round-3-delivery.md](cdda-f1-later-round-3-delivery.md)].
- **The base, now settled** [record]: K-UI `24e67e824a4c` with the CD
  music reader `75805fbde542`, A1's build. The owner accepted A1 on 15
  December for Dave Mirra ×2 ("Accept Dave Mirra"); its controls played as
  in round 3 [record: [cdda-disc-check-a1-delivery.md](cdda-disc-check-a1-delivery.md),
  `docs/accepted-progress.md`]. A1 changed no K-UI, so K-UI stays
  `24e67e824a4c`, plus remote Main (item 9).
- **The build's recipes** [design]: the reader is A1's recipe
  (`evidence/cdda-disc-check-a1/build.sh new`: round 3's recipe with
  `TOY_DISC_CHECK_PASS=1`) plus `TOY_HEAP_DIRECT=1`. K-UI is the base's
  source with remote Main merged, plus this round's K-UI commit.
- **The base's switches** (3.6's entry): the new first branch of the
  published word is round 3's branch (`KUI_NATIVE_PD107`,
  `KUI_NATIVE_PD107_RAM_END`, `KUI_NATIVE_ZERO_TAIL`,
  `KUI_NATIVE_EARLY_P2_FORM2`, `KUI_NATIVE_HEAP_RESTART_CALL`,
  `KUI_NATIVE_LATE_ROUTE`) with `KUI_NATIVE_HEAP_RESTART_DIRECT`. The
  `#error` asks for the same six. A1's `KUI_NATIVE_DISC_CHECK_PASS` is in
  the recipe but changes no word, and the design does not depend on it,
  so the `#error` does not ask for it [design].

The items [count unless marked; `outputs/` in the evidence]:

1. **The identities** (`items-1-2-3.txt`). A1's reader: build
   `75805fbde542`, 376,232 bytes, SHA-256
   `b284a4a39e9e2c6f3b46c17cdb4f6b5815bf21f8cbc3e691d3838bbd361443dd`,
   payload 376,168 bytes, CRC32 `F3DC12C1`, word `0xFF8003FF`, lease
   0x47000, stage end `8CED8188` (163,448 bytes below `8CF00000`). The
   file kept in A1's evidence verifies with these figures; the stage end
   is from the rebuild (item 6).
2. **The word.** The base's word uses bits 0 to 9 (exit-rule families 12
   to 21) and bits 23 to 31. **Bit 22 is free**: no define, entry or
   family names it. This round's word is `0xFF8003FF | 0x00400000 =
   0xFFC003FF`. 3.6's define stands.
3. **Check 2's bytes.** A1's recipe without `TOY_HEAP_DIRECT`, built in
   the merge of item 9, gives `b284a4a3…361443dd`, A1's bytes exactly.
   Main's change to the worker (`vmu_native_passive.c`: a compiler guard)
   changes no reader byte. **PASS.**
4. **Check 4's counts** (`compare-*.txt`; `route426-A.jsonl`,
   `route426-B.jsonl`). Round 1b's `route_run.sh` with `SDP=1` over the
   426, read in place, on the merge's K-UI source:
   - the base's K-UI with A1's actual reader: READY 195; every row equal,
     byte for byte, to A1's own check 4 rows;
   - the base's K-UI with A1's reader carrying bit 22: 0 rows change;
   - the prototype K-UI (the study's `make_proto_kui.py`, applied
     unchanged to the merge; the same changed lines as the study's
     patch) with bit 22: exactly 1018, 1019 and 169 go from UNSUPPORTED
     to READY, **195 → 198**, each stored, with the study's pools,
     families and record digests (`8aed6e06…`, `4a8c7aa6…`, `d0398620…`);
   - with A1's word, and with the withdraw value 0: the three stay
     UNSUPPORTED with the new line; READY 195. Every other row equals the
     base's. **PASS.** Each comparison's changed rows equal the study's.
5. **Step 0 again with the lock check** (`step0/`). On the merge and the
   prototype K-UI, with A1's reader carrying bit 22:
   - K-UI's own proofs (`heapcheck.c`, `exitcheck.c`, K-UI's defines for
     `vmu_native_heap.o`) on the four: output identical to the study's;
   - the stage (`stage_r2.sh`) for the three, with their stacks at the
     call: replay, release head, coherence, placement and stack rule all
     pass, at A1's stage end `8CED8188` and at `8CED8988` (the end at
     3.12's 2 KiB stop). The answers are identical at both and to the
     study's at `8CED8148`. The build's own stage end is not known until
     it is built; it falls between the two if the stage keeps within its
     stop rule, and section 5 runs step 0 there again;
   - the standing lock check (the study's `lock_r2b.sh`, its work folder
     on disk and A1's stage switch added): **PASS ×3**; every output
     identical to the study's (lock cells, managers, proof −4, terms 24 /
     2, the gate at the driver initializer). The census guard: none of
     the four stores the P2 alias into its lock cell. **PASS.**
6. **Room** (`room.txt`), from the base's reader and K-UI. 3.12's stop
   rules become, over A1's reader:
   - stage: 367,976 bytes, end `8CED8188`; stop at more than 370,024
     bytes (+2 KiB; the end then near `8CED8988`, 161,400 bytes below
     `8CF00000`);
   - worker: 52,992 bytes; stop at more than 53,184 (+192);
   - auxiliary 30,656, front page 2,236 of 4,096, low reader 15,868 (its
     label aside), low hook 320: any change is a stop.
   The reader's side is not prototyped (as in the study); its growth is
   measured at the build (check 9). K-UI: the prototype's code is +1,472
   bytes over the merge's K-UI (stop 2 KiB; +2,016 over `24e67e824a4c`,
   Main's 544 included); read-only and data +476; `runtime.kui` +348.
   Payload 3,906,488 (287,816 below 4 MiB); memory 8,274,244 (114,364
   below 8 MiB). The prototype has 170's rows; the build leaves them out.
   **PASS.**
7. **The crossing.** `24e67e824a4c`'s code ends at `8C21DFC0`. **Remote
   Main's merge already crosses `8C21E000`**: Main's K-UI change (the
   browser's export and asset paths, `browser_companion.c`) adds 544
   bytes of code, so the merge's K-UI code ends at `8C21E1E0`, `.init`
   moves to `8C220000`, one 8 KiB step, and the three LOAD segments keep
   their sections and order (`.text`; `.init .fini .rodata .eh_frame`;
   `.ctors .dtors .data .got .bss`). `runtime.kui` grows by 8,192 + 32
   bytes, as round 3's section 0 rule expects. So this round keeps that
   layout: the prototype's code ends at `8C21E7A0`, 6,240 bytes below
   `8C220000`, with `.init` still at `8C220000`. **No second step. PASS.**
   The crossed layout belongs to every K-UI built from Main from now on;
   it has not run on a console (3.12).
8. **The report** (`item8-report.txt`). Confirmed from A1's console
   record. Suzuki Alstare (US, slot 002) is exit family 7, as are both
   Dave Mirra programs (slots 000 and 001). F1 Racing Championship (slot
   003) is exit family 4, A1's family 4 control. All four reports were
   saved with the drive still playing and end with `CD RL ST 1`, the row
   after which `CD HR N` goes (3.6). Under A1 no exit of a family 7 game
   reaches the report: neither exit entry is patched and the worker
   witnesses no exit word. So the family 7 reports came by the owner's
   held-button gesture, through `toy_suite_finish_gesture()` (now
   `vmu_native_passive.c:1211`, called from the worker's controller hook
   at :2840 and :3100). `CD HR N` is read the same way. A game that exits
   by its own function 1 takes the resident's RET page and saves nothing,
   so the console round's README asks for the gesture before leaving a
   game (Roadsters: after its second race). **Confirmed.**
9. **Main and the GUI lines** (`item9-main-gui-lines.txt`). Remote Main
   moved: `2a1679b4` → `12bda8fa`, 8 commits (security fixes to the
   browser's exports and the theme packer, a shared SH compiler guard,
   test changes). The branch's base `3b6a3017` lacks them, and
   `check_gui_lines.py` there fails on Main only. Merged in a scratch
   tree (not committed): one conflict, `config/distribution.json`'s
   reader-inputs digest, resolved to the merge's own digest
   (`dd7f3196…4cdd`). On that merge `check_gui_lines.py` passes (the
   other K-UI line's code is contained; this line has two docs commits
   ahead, a warning only). **The build's first step merges `12bda8fa`
   (or Main's head then) the same way**, before commit 1.

**What the build must know from this amendment:**
- Merge remote Main first (item 9). After the merge the reader still
  rebuilds to A1's bytes (item 3). K-UI does not rebuild to
  `24e67e824a4c`'s bytes: Main changes its code. So check 1's K-UI half
  and the K-UI comparisons read against the merge's own K-UI (built from
  the merge commit by `tools/build_distribution_gui.sh --candidate`),
  whose layout item 7 records; A1's reader is checked against its bytes.
- The delivered K-UI carries Main's browser and theme fixes as well, and
  is the first crossed K-UI on a console (item 7).
- Run step 0 again at the build's real stage end (section 5).
- `gui-lines.json`: this line's head has moved since `3b6a3017` (docs
  only); run `check_gui_lines.py` again at the build.
- **If A1 is later withdrawn**, the owner picks the base. The amendment
  is the same.

## 1. Baseline and scope

- **Kept as it is:** the CART lease reader `be05b52800ec`, every other
  reader and module, A1's reader's bytes with the switch off.
- **Read first:** `docs/accepted-progress.md`, as AGENTS.md asks; and
  [lease-starves-pool.md](lease-starves-pool.md) before reading any hang.
- **Conditions before commit 1:**
  1. A1's console result is read and A1 accepted, or the owner says to go
     on. Section 0's amendment is made.
  2. Verify remote Main's head and merge it if it moved; run
     `check_gui_lines.py` and merge any line it names.
  3. Rebuild the base pair and confirm its bytes (check 1).
  4. Step 0 on the build's own tree (section 5). If a check refuses for a
     program, stop and ask; that program waits.
- **In scope:** the Games loading path for the CD music route: the
  reader's stage (rows, proofs, the block's fill), the worker (the
  handler's DIRECT32 path, its step checks, the report row), the entry
  word; K-UI's rows, Roadsters' routine proof, the record's branch and
  the launch check; their tests.
- **Not in scope:** 170 (section 12); Roadsters' whole start, if it ever
  came (section 12); A1's change and the slow phases S1 to S4; every
  other reader and route (the standalone New reader, Background New
  without CD music, Standard, WinCE, Smash); menus, start-up, branding,
  the updater.
- **By the owner's standing request of 5 December:** step 0 and the
  checks in section 5, and no more. No mutation testing beyond the named
  cases. One independent read.

### 1.1 The Dave Mirra diagnosis and this round

[record: [diagnosis.md](evidence/cdda-f1-later-round-3/console-2026-12-14/diagnosis.md),
committed `22df60af`; count: `outputs/fn2-r2b.jsonl`]
- **Its cause.** The stage patches every recorded exit entry. In exit
  family 7 the pair's second routine is the BIOS disc check (function 2).
  Dave Mirra calls it in its normal start-up, and the patch stops it on
  the 0x100 page. The fix A1 leaves that entry unpatched, and the family
  7 function 1 head with it; the reader's resident answers both.
- **DIRECT32 is not involved.** Dave Mirra is DIRECT32, but it stops in
  the exit hooks, at its start, before any heap restart. The diagnosis
  rules out the lease. A1 changes no heap code and no restart code.
- **The three here are exit family 7.** Their function 2 routines
  (`8C0B0BB4`, `8C0AA834`, `8C0A3A1C`) are named by no PC-relative load,
  no branch and no aligned word [count: the diagnosis's own scan,
  `fn2_reach.py`]. That is how Suzuki ×2 and F1 Racing Championship
  look, and they played. So the cause is not expected to stop them
  [count; a computed call is not seen].
- **After A1**, their own exits go through the BIOS vector: the
  resident's "RET" page, then a restart (A1's spec, 2). Roadsters' own
  exit is its main loop's call of `8C0B0BAC`, the pair's function 1
  [program]. The report is saved by the gesture, so reading `CD HR N` does
  not change (section 0, item 8).
  *Corrected 25 December 2026:* this does not hold on the CD music reader.
  There a game that quits by itself restarts at once, with no page
  ([study](cdda-sound-memory-games-study.md)).
- **So the base carries A1**, and A1's console result comes first.

## 2. The behaviour change

| Program | Disc | Audio tracks | Today | File | CRC-32 | Pool | Free beside the lease | The second start | After |
|---|---|---|---|---|---|---|---|---|---|
| 1018 | Roadsters (PAL, T22901D 50 V1.010) | 4 or more | UNSUPPORTED | 840,576 | `702D56A6` | `8CBD0020` + `42FFE0` | 4,100,032 | the restart routine, from three places, in play | READY, stored |
| 1019 | Roadsters (US, T22901N V1.007) | 4 or more | UNSUPPORTED | 815,104 | `F918AAE8` | `8CBC8620` + `4379E0` | 4,131,264 | the same | READY, stored |
| 169 | Cool Boarders Burrrn (J, 6107174 V1.000) | 1 to 3 | UNSUPPORTED | 1,232,256 | `85E4B587` | `8C1C3EA0` + `E3C160` | 10,634,976 at the model's peak | the second slot's call, once at boot [inference] | READY, stored |
| 170 | Cool Boarders Burrrn (J, T36901M V1.002) | 15 | UNSUPPORTED | 1,360,672 | `9807B549` | `8C1F1540` + `E0EAC0` | 10,446,912 at the model's peak | the same form | UNSUPPORTED: waits |

[count: `outputs/compare-proto-ffc.txt`, `outputs/stage-r2b.txt`,
`outputs/lease2b.jsonl`; record: round 1's `leasecmp.jsonl` for
Roadsters; the F-1 study's row table and round 2's spec, 12, for the
tracks]. Every pool ends at `8D000000`. "Today" is round 3's K-UI with
its reader: "SDK not recognized". All four: driver family 2, DIRECT32
(heap family 3, layout 2), exit family 7.

No other program of the 426 changes [count, design]:
- K-UI's rows list three images by size and SHA-256. The new proof and
  the new launch check act on those only (3.2, 3.3, 3.6).
- The reader's new rows are keyed the same way. The handler's new test
  runs on every heap restart, and takes the old path unless the block
  holds a bytes cell (3.5).
- Check 4 proves it over the 426, and check 6 over the stage's answers.

## 3. The rules

### 3.1 Each program's two starts

[program: `outputs/facts.txt`, `outputs/flow.txt`, `outputs/heapcheck.txt`,
`outputs/stores.txt`; the start-up model where it reaches]

**The allocator, all four.** The initializer's first six instructions
are `ADD #31,R4`; a long load of the copy cell into R3; `MOV #-32,R6`; a
load of the begin cell into R7; `AND R6,R4`; a load of the bytes cell
into R2. At +0x0C, `AND R6,R5`. It pushes R14 itself at +0x0E. It
stores the cells, sets the cursor and the sentinel, writes the pool's
size, in 32-byte units, at begin + 4, then `BRA`s to the release with
the payload (begin + 32) in R4. PR is kept, so the release returns to
the initializer's caller. The allocator carves from the pool's top
[program: 169's model, whose first request ends at `8D000000`]. The
allocator and the release store only into block headers (+0, +4), the
cursor cell and their own stack [program: `outputs/stores.txt`]. Both
mask interrupts around their list work.

| | 1018 | 1019 | 169 | 170 |
|---|---|---|---|---|
| Initializer | `8C0B168C` | `8C0AB30C` | `8C0A2188` | `8C0C1008` |
| Allocate, release | `8C0B173A`, `8C0B17EC` | `8C0AB3BA`, `8C0AB46C` | `8C0A2236`, `8C0A22E8` | `8C0C10B6`, `8C0C1168` |
| Begin, copy, bytes cells | `8CB7F4B8`, `8CB7F4C0`, `8CB7F4BC` | `8CB77AB8`, `8CB77AC0`, `8CB77ABC` | `8C16E528`, `8C16E530`, `8C16E52C` | `8C19BB68`, `8C19BB70`, `8C19BB6C` |
| Sentinel, cursor | `8CB7F494`, `8CB7F4B4` | `8CB77A94`, `8CB77AB4` | `8C16E504`, `8C16E524` | `8C19BB44`, `8C19BB64` |
| Driver: lock cell, driver initializer | `8C0D25EC`, `8C0D09A8` | `8C0CC26C`, `8C0CA628` | `8C0EB9EC`, `8C0E9DA8` | `8C10B7E4`, not read |
| Exits | family 7, two entries | family 7, two entries | family 7, two entries | none found |

**Roadsters PAL (1018).**
- **The slot** `8C0156B8` holds the initializer. No aligned word names it.
  Two PC-relative loads read it.
- **The start-up call**, in the SDK's start function `8C0155C0`: the load
  `8C0155F8` into R2, H2-A's R2 form between (`20E9 3508 6403 1F03
  75E0`), `JSR @R2` at `8C015604` with `ADD #32,R4` in its delay slot,
  return `8C015608`. Pool `8CBD0020` + `42FFE0` (4,390,880 bytes).
- **The restart routine** `8C015670`, 21 instructions. It reads the
  pool's word from the cell `8C0D3758` (`8CBD0000` in the file) and works
  out the same pool, as the start-up call does. Its 14th instruction
  (`8C01568A`) loads the slot into R3. It ends `JMP @R3` at `8C015696`
  with `ADD #4,R15` in the delay slot. So the initializer returns straight
  to the routine's caller.
- **The cell** is the program's end-of-image word. The start-up code
  reads it as the end of the area it zeroes; the start function and the
  routine read it twice each. No load of its address leads to a store
  [program: `outputs/loop.txt`]. So the routine's pool is the start-up
  call's.
- **Its caller**, the mode function `8C015B52`. It loads the routine into
  R13 (`8C015B62`), the start function into R10 (`8C015B66`) and the
  flag's address `8C094D64` into R11 (`8C015B68`). The flag is 0 in the
  file.
  - Flag set: `JSR @R13` at `8C015C2A`, `8C015C5C` and `8C015C7A`, each
    with a `NOP` in its delay slot. **Returns `8C015C2E`, `8C015C60`,
    `8C015C7E`.**
  - Flag clear: `JSR @R10` (the whole start) at `8C015C40` and
    `8C015C72`. That is the first start.
  - The mode function is named only in `8C02B420`, and `8C02B420` only
    at the main loop's top (`8C0157CC`) [count: `outputs/flow.txt`].
- **The main loop** [program, read by hand: `outputs/loop.txt`]. Each
  pass clears the flag at `8C0157E8` (the slot of a `BF/S` that is never
  taken) and sets it at `8C015808` from `8C02CC8C`'s result. Game code
  elsewhere also loads the flag's address (`8C0297E8`, `8C029F8C`,
  `8C02A1FA`, `8C02A23C`) [count: `outputs/flow.txt`]. Four branches go
  back to the loop's top:
  - `8C015818`, after `8C026BC0`, with the flag set;
  - `8C015B4E`, at each pass's end (`8C015B44`), with the flag set. On
    `8C02CC8C`'s nonzero path the game first releases three blocks
    (`8C015B20`);
  - `8C015822`, only if `8C020BC0` returns 0. That function has one `RTS`
    (`8C02225E`), and every branch into its epilogue passes `MOV #1,R0`
    (`8C022244`). Its jump tables were decoded only in part; their
    targets lie in the function;
  - `8C0157E6`, never taken: its test register is 0.
- **So the whole start runs once**, at the first entry [program, as
  read]. Every later heap start is the routine's: a pass that ends with
  the flag set goes to the loop's top, and the mode function calls the
  routine. Probably at each change between the front end and a race
  [inference]. The model does not reach it.
- After each return, R0 is not read [program].
- **The stack at the restart**: about `8C00F308`, in the IP window
  [inference: the first start's `8C00F2E0` plus the start function's
  40-byte frame (five pushes and `ADD #-20,R15`); the routine gives its
  own 4 bytes back in its `JMP`'s slot].
- **The model** [record: round 1's `leasecmp.jsonl`]: the heap call at
  step 57,421,060 with SP `8C00F2E0`; no game request in 1.5 billion
  steps, with or without the lease.

**Roadsters US (1019).** The same code at other addresses: slot
`8C015538`; start-up load `8C015478`, `JSR @R2` at `8C015484`, return
`8C015488`; routine `8C0154F0` (cell `8C0CD3D8` holding `8CBC8600`; its
load of the slot `8C01550A`; `JMP @R3` at `8C015516`); mode function
`8C0159D2`, which loads the routine into R14 (`8C0159E2`) and the start
function `8C015440` into R10 (`8C0159E6`); **returns `8C015A8E`,
`8C015AA8`, `8C015AC6`** (`JSR @R14` at `8C015A8A`, `8C015AA4`,
`8C015AC2`, each with a `NOP`); one `JSR @R10` at `8C015ABA`; flag
`8C08FA0C`; loop top `8C015620`; `8C020E80` returns 1 on every path
(`MOV #1,R0` at `8C022124`, `RTS` at `8C02213E`). Pool `8CBC8620` +
`4379E0`. Model: the heap call at step 57,392,255, SP `8C00F2E8`; no
request.

**Cool Boarders Burrrn (169).**
- **The startup slot** `8C063298`: in `8C0631E0`, the load `8C063212`
  into R3, then `3508 1F03 6403 75E0`, `JSR @R3` at `8C06321C` with
  `ADD #32,R4` in its delay slot, return `8C063220`.
- **The second slot** `8C0633A4`: in the routine `8C063326`. The routine
  first calls the initializer's finish (initializer + 0x36: `RTS; NOP`).
  Then the load `8C063348` into R3, round 2's R3 form between (`3508
  2F02 6403 75E0`), `JSR @R3` at `8C063352` with `ADD #32,R4` in its
  delay slot. **Return `8C063356`.** R0 is not read after it.
- **The cell** `8C12E9B8` is read by the start-up code, the startup
  slot's function and the routine, as in Roadsters [program].
- **When**: the routine is named once, by the word `8C04898C`, loaded at
  `8C048936` in `8C048876`. That function is entry 0 of the state table at
  `8C09E4B0` and returns 2. So the second start comes once per launch, at
  boot [inference]. Rippin' Riders, the same engine, does the same
  [record: round 2's spec].
- Both calls pass the pool `8C1C3EA0` + `E3C160` (the cell `8C12E9B8`
  holds `8C1C3E80`).
- **The model** [count: `outputs/lease2b.jsonl`]: the heap call at step
  2,785,239, PR `8C063220`, SP `8C00F3CC`. 32,768 requests and 32,767
  releases in 1.5 billion steps. With the lease, every request compared
  (32,766) gets the same address, and none fails. The first request, 4 MB,
  lands at `8CC2F5A0` and ends at `8D000000`: the allocator carves from
  the top. The second call is not reached.

**Cool Boarders Burrrn (170).** The same heap form at other addresses:
slots `8C07BB58` (return `8C07BAE0`) and `8C07BC64` (return
`8C07BC16`, routine `8C07BBE6`); pool `8C1F1540` + `E0EAC0`; the heap call
at step 3,073,239. K-UI's exit discovery answers 0 for it in every pass:
plain, with the rule bits `0x3FF`, and through the proof pass with no
bit and with every bit [count: `outputs/exitcheck.txt`]. **It waits**
(section 12).

**The start-up model reaches** each heap call, the driver initializer's
entry and the Maple initializer's return (step 0's lock check). **It
stops** before either game's second start: its drive calls do no work,
so the games wait in their loading code. Nothing after that point was
run.

### 3.2 K-UI: the rows (commit 2)

[code; count: `outputs/proto-kui.patch`]
- `src/core/vmu_native_heap.c`, under `KUI_NATIVE_HEAP_RESTART_DIRECT`:
  - **169's call row** in the reviewed rows (`reviewed_reinits[]`), round
    2's form with no data word: the startup slot `8C063298`, the second
    slot `8C0633A4`.
  - **The DIRECT32 restart rows** (`direct_restart_rows[]`): size,
    SHA-256, slot, routine, the routine's load. 169: slot `8C063298`,
    routine 0 (a call row). 1018: `8C0156B8`, `8C015670`, `8C01568A`.
    1019: `8C015538`, `8C0154F0`, `8C01550A`.
  - **The reviewed proof's family rule**: it asks for one TAIL32 allocator
    today. Under the switch it also takes one DIRECT32 allocator, for a
    listed DIRECT32 row with routine 0 only.
  - `kui_vmu_native_heap_restart_direct_image()`: whether an image is a
    listed row.
- **The build leaves out 170's two rows.** The prototype has them; they
  change no answer, since K-UI refuses 170 at its exits [count].
- The SHA-256 of each row is in `outputs/inputs.txt`.

### 3.3 K-UI: Roadsters' routine proof (commit 2)

[code; program; count]

`kui_vmu_native_heap_restart_routine()`, in order:
1. A listed row with a routine; the record's one allocator is DIRECT32;
   its slot is the row's; the row's load is the routine + 26 (its 14th
   instruction).
2. The ordinary call proof finds no call (it answers 0: the slot has two
   loads).
3. The routine's 21 instructions, PC-relative loads by opcode and
   register.
4. Its literals: the 14th instruction's literal address is the slot; the
   2nd's and the 7th's literals hold the same word, an address in the
   image (the cell); the 3rd's, 5th's and 8th's hold `E0000000`,
   `80000000` and `0D000000`.
5. The ordinary proof with the routine's load excused (as UT's data word
   is) finds exactly one call: the start-up call.
6. The pool the routine works out from the cell's word in the file is
   that call's pool.

The record's call is the start-up call. The record counts as one made
through the proof pass. In `vmu_native_resolution_cache.c` it is tried
after the start rows, where the data-word proof may run beside a rule
bit, as UT's reviewed proof is. K-UI logs "data-word proof".

**Why this proves the second load is the routine's** [design]. The slot
has exactly two loads: with one excused, exactly one remains, and it is
a proved call. No aligned word names the slot. The excused load is the
14th instruction of a fixed 21-instruction routine that works out the
call's own pool and jumps through the slot. The routine's callers are
proved by the stage, in RAM, before any patch (3.4).

### 3.4 The reader: the stage (commit 1)

[code: `src/loader/native_heap_restart_stage.inc`,
`include/kui/native_heap_restart.h`; design]
- **The block** (`include/kui/native_heap_restart.h`). Under
  `KUI_NATIVE_HEAP_RESTART_DIRECT` (which needs
  `KUI_NATIVE_HEAP_RESTART_ROUTINE`): `BYTES_CELL` at 40, `PR3` at 44,
  48 bytes in all. The struct gains `bytes_cell` and `pr3` after `pr2`.
- **169's call row**: a fourth `kui_native_heap_call_rows[]` entry under
  the switch: size and SHA-256, startup slot `8C063298`, slot `8C0633A4`,
  load `8C063348`, return `8C063356`, R3, delay `7420`. The row count
  becomes a macro (3, or 4 with the switch); the bind's loop uses it.
- **Roadsters' rows**: `struct kui_native_heap_direct_row {bytes,
  sha256[32], slot, routine, cell, load, reg, pr[3]}` and
  `kui_native_heap_direct_ops[21]` (the routine's instructions, as K-UI's
  `direct_routine_ops`).
  - PAL: slot `8C0156B8`, routine `8C015670`, cell `8C0D3758`, load
    `8C015B62`, R13, returns `8C015C2E`, `8C015C60`, `8C015C7E`.
  - US: slot `8C015538`, routine `8C0154F0`, cell `8C0CD3D8`, load
    `8C0159E2`, R14, returns `8C015A8E`, `8C015AA8`, `8C015AC6`.
- **The initializer's check becomes family-aware.**
  `native_restart_init_holds()` keeps its first three tests (not an
  arena; the record's startup slot; the slot's word). Then, for a
  DIRECT32 record only: `741F`, `D3xx`, `E6E0`, `D7xx`, `2469`, `D2xx`,
  and the literals of the loads at +2, +6 and +10 name the record's copy,
  begin and bytes cells. Every other record: today's six-word TAIL32
  test, unchanged.
- **The direct row's proof** (new detail **0x5D** on page 9), in RAM
  before any patch, H1's `native_routine_ok()` in form:
  1. the record is DIRECT32, and `native_restart_init_holds(slot, slot,
     NATIVE_LOW_HEAP_HOOK)` holds (H2-A's: the startup slot holds the low
     heap hook at this point);
  2. the routine's 21 instructions;
  3. the 2nd's and 7th's literals hold the row's cell; the 3rd's, 5th's
     and 8th's hold `E0000000`, `80000000`, `0D000000`; the 14th's literal
     address is the row's slot;
  4. the pool worked out from the cell's word in RAM is the record's call
     (`native_call.entry_begin`, `entry_bytes`);
  5. the caller's load is a PC-relative long load into the row's
     register (`Dnxx`, n = reg) whose literal holds the routine;
  6. for each of the three returns: the halfword at return − 4 is `JSR
     @reg` and at return − 2 is `NOP`.
- **The bind** (`native_restart_bind()`): the direct rows are looked up
  last, for an image with no UT row, routine row, start row or call row.
  So every existing row selects as today. A direct row fills slot = the
  row's slot (the startup slot), pr, pr2, pr3 = its three returns. Every
  other row fills pr3 = pr.
- **The block's family word**: `bytes_cell` = the record's bytes cell for
  a DIRECT32 record, else 0. Both families' records carry a bytes cell
  [code], so it is chosen by family, not by presence.
- **The install** (`native_restart_install()`): as today. For a direct
  row it writes the handler into the startup slot, in place of the low
  heap hook, as H2-A's start rows do. The worker already witnesses the
  handler there when the block's slot is the startup slot [code:
  `vmu_native_passive.c:1127-1135`, `:1155-1157`]. For 169 it writes the
  second slot, as round 2's rows do.
- Page 9's existing details (0x57 to 0x5C) are unchanged.

### 3.5 The reader: the handler and the worker (commit 1)

[code: `src/loader/vmu_native_passive_hooks.S:447-550`,
`src/loader/native_heap_restart_worker.inc`; design]

**The handler.** After `mov.l .Lrestart_block,r1` and `mov r9,r4`, under
the switch:

    mov.l @(KUI_NATIVE_HEAP_RESTART_BYTES_CELL,r1),r2
    tst r2,r2
    bf .Lrestart_direct

The TAIL32 replay that follows is today's, word for word. The DIRECT32
path, placed after the handler's check routine:

    .Lrestart_direct:
        add #31,r4                                     ; R4 = R9 + 31
        mov.l @(KUI_NATIVE_HEAP_RESTART_COPY_CELL,r1),r3
        mov #-32,r6
        mov.l @(KUI_NATIVE_HEAP_RESTART_BEGIN_CELL,r1),r7
        and r6,r4
        mov.l @(KUI_NATIVE_HEAP_RESTART_RESUME,r1),r1  ; initializer + 12
        jsr @r1
        mov r10,r5                                     ; the call's R5
        .global C(kui_native_heap_restart_direct_return)
    C(kui_native_heap_restart_direct_return):
        bra C(kui_native_heap_restart_return)
        nop

- R2 already holds the bytes cell from the test. At the resume point the
  registers are those the six instructions leave: R2 to R4, R6, R7, and
  the call's R5, which `AND R6,R5` at +0x0C aligns.
- `.Lrestart_direct` goes after `.Lrestart_check`'s `RTS` and before the
  literal pool, about 130 bytes after the `BF`, inside its 254-byte reach.
  The pool moves by the inserted bytes, so the handler's PC-relative
  loads change their displacements, not their targets.
- No R14 push: DIRECT32's initializer pushes R14 itself (+0x0E). The
  TAIL32 replay pushes it because its first instruction does.
- The initializer's tail `BRA` to the release keeps PR, so the release
  hook sees PR = `kui_native_heap_restart_direct_return`. The release
  returns there, and the path joins steps 4 to 9.
- Step 4 reads only heap words, not the registers the release leaves
  [code: `kui_native_heap_restart_step`]. So the two families' releases
  may leave R5 to R7 differently.
- 26 bytes, with alignment about 28 [estimate]. With the switch off the
  handler is today's.

**Step 2** (the call). Under the switch:
- **Three returns.** PR may be pr, pr2 or pr3. A stop still names pr
  (0x31, AT the frame's PR word).
- **The family word** (new AT **0x15**): `bytes_cell` must equal the
  worker's own record's bytes cell for a DIRECT32 record, else 0. Stop
  0x31. It runs before any game code, so the handler never picks its
  replay from a word the worker's record does not back.
- The rest as today: R4 the lease's begin, R5 the heap's bytes, the stack
  in a window the first call would admit, armed, the hooks (the slot's
  handler word among them), the lease and the worker's stack.

**Step 3a** (the release exception): PR must be
`kui_native_heap_restart_direct_return` when `bytes_cell` is nonzero,
else `kui_native_heap_restart_return` (AT 0x14, stop 0x32). The rest as
today. The worker's comment lists AT 0x15.

**Steps 4 to 8: unchanged**, and family-generic [code: their tables
against `kui_vmu_native_heap_bottom_placeholder()`, `_allocated()` and
`_ready()`, `src/core/vmu_native_heap.c:984-1020`]:
- Step 4 (one free block: S→H, H→S, H+4 = N, C = S) is what DIRECT32's
  initializer and release leave: the cursor and the sentinel set, the
  size at begin + 4, the block linked [program: 3.1].
- Steps 5, 6 and 8 check the bottom transaction's words. The stage's
  first install checks the same words on every DIRECT32 program today,
  and Vigilante 8 ×2 and Suzuki ×2 pass them on the console [console:
  rounds 1b and 3].
- Step 3a's seven identity words come from the lifetime plan, which is
  built from the record's family [code].
- So the H2 spec's 5.10 estimate (DIRECT32 word tables and a DIRECT32
  step-3a exception) is not needed.

**The lease's payload during a restart.** The game's initializer,
allocator and release store only into headers, cells and their own
stack (3.1). The lease's header is the 32 bytes below its payload; the
next block's header lies past the lease block's end (3.9's table). So a
restart writes nothing into the lease's payload, where the reader keeps
its data [program, by hand; check: section 4's payload test].

### 3.6 The report row, the bit and K-UI's launch check

- **The report row** (commit 1; `src/loader/toy_suite_report_save.inc`,
  after round 3's `CD RL ST` row): under the switch, a row `CD HR N`
  with the handler's count, only when the block's slot is set. N counts
  the restarts that passed step 8. A launch with a TAIL32 restart row
  shows it too (C1). About 30 to 40 bytes [estimate].
- **The entry** (commit 1; `src/loader/retail_entry.S`, the published
  word): a new first branch for the base's switches plus
  `KUI_NATIVE_HEAP_RESTART_DIRECT`, which adds
  `KUI_NATIVE_HEAP_RESTART_DIRECT_BIT` (`0x00400000`, bit 22). On A1's
  reader the word is `0xFFC003FF`. An `#error` unless round 2's switch
  and the base's switches are set (section 0's amendment names them).
  Bit 22 is unused today [code].
- **The bit and the withdraw value** (commit 2;
  `include/kui/native_exit_rule_capability.h`):
  `KUI_NATIVE_HEAP_RESTART_DIRECT_BIT 0x00400000`;
  `KUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED` 0 by default, 1 for
  `games_retail.o` only; `kui_native_heap_restart_direct_allowed(module,
  bytes, dual)`: the withdraw value, the combined reader, and bit 22 in
  its word.
- **The launch check** (commit 2; `src/apps/games_native_cache.inc`,
  between round 2's call check and round 3's late check): for a listed
  image on the combined reader, fresh or stored:
  - without bit 22, or with the withdraw value 0: log "Native reader:
    the game starts its DIRECT32 heap again; this reader does not follow
    it", the standalone choice, UNSUPPORTED, with today's sentence;
  - otherwise: log "Native reader: second heap start, DIRECT32".
  - 169 is also a round 2 call row, so it needs bit 24 as well, and logs
    "second heap call" first.
- **Other routes**: the reviewed proof, the routine proof and the rows
  run only where the data-word proof may run (the CD music reader,
  Virtual VMU Off) [code: `vmu_native_resolution_cache.c:355-376`,
  `games_native_cache.inc:363-370`]. So no other route admits the three.

### 3.7 The switch and the recipe

- `Makefile.vmu-native-toy-suite`: `TOY_HEAP_DIRECT ?= 0`. With 1 it
  requires `TOY_HEAP_CALL=1`, adds `-DKUI_NATIVE_HEAP_RESTART_DIRECT=1`
  to the stage's flags, to `NATIVE_FLAGS` (the worker's C and the
  handler) and to `entry_asm.o`, and makes `entry_asm.o` depend on the
  configuration file. It joins the configuration stamp's line. Any other
  value is an error.
- The reader's recipe: the base's (A1's) plus `TOY_HEAP_DIRECT=1`.
- `Makefile.dc` (commit 2): `GUI_RESTART_DIRECT_OBJECTS`
  (`vmu_native_heap.o`, `vmu_native_resolution_cache.o`,
  `games_retail.o`) get `-DKUI_NATIVE_HEAP_RESTART_DIRECT=1`;
  `games_retail.o` also gets `_ALLOWED=1`.
- The witness test gains two statements (section 4).

### 3.8 Why it is sound, and what it does not prove

[design, inference; the evidence named in 3.1 and 3.5]
- **Nothing is written to the game before the proofs.** The bind runs in
  RAM before any patch. A refusal stops the launch on page 9 (0x5C or
  0x5D) before the game runs again.
- **The replay is the initializer's own.** Its six instructions are
  proved in RAM, family by family, and their literals name the record's
  cells. Then the game's own initializer runs from +0x0C. This is the
  accepted TAIL32 replay with DIRECT32's registers.
- **The returns are proved.** Each is a `JSR` through a register its
  caller loaded with the routine (Roadsters) or the second slot (169).
  The worker takes no other return.
- **The heap words are the accepted ones.** Steps 4 to 8 check the bottom
  transaction's words, which DIRECT32's first install passes on the
  console today.
- **The handler picks its replay from a checked word.** Step 2 checks the
  block's family word against the worker's own record first.
- **Interrupts**: IMASK 15 from step 1 to step 9, as today.
- **What it does not prove:**
  - **A DIRECT32 restart on a console.** The host test runs the linked
    path on each game's own code in the SH model (section 4). The console
    decides.
  - **When Roadsters' restart comes, how often, and its stack then.** The
    model does not reach it. Step 2 stops with AT 15 if the stack is
    outside the windows.
  - **169's second start at boot**: inferred from the code and from
    Rippin' Riders.
  - **Roadsters' whole start again**: read as never. If it came, the
    handler would see the start-up return and stop (0x31, AT the PR
    word): a page, as a stop at the patched initializer gives today. The
    H2 spec gives driver family 2's whole start no cover (its 4).
  - **Roadsters' room in play** (3.9).
  - **Music**: whether the games play their tracks through the drive was
    not read.

### 3.9 The lease, the pool and the stage's window

[program, count, record; the evidence named in 3.1]

| Program | Pool: begin, bytes | The lease's block, from the pool's begin to the next block | Lease payload | Share | Free beside the lease | Model |
|---|---|---|---|---|---|---|
| 1018 | `8CBD0020`, 4,390,880 | to `8CC17060` | `8CBD0040` | 6.6% | 4,100,032 | no request in 1.5 billion steps |
| 1019 | `8CBC8620`, 4,422,112 | to `8CC0F660` | `8CBC8640` | 6.6% | 4,131,264 | the same |
| 169 | `8C1C3EA0`, 14,926,176 | to `8C20AEE0` | `8C1C3EC0` | 1.9% | 10,634,976 at the peak (4,000,352 live) | 32,766 requests compared, none failed |

- The quarter rule passes for all three [count].
- **A restart puts the lease back where the first install left it**,
  checked at step 8. The free room beside it is the same after every
  restart.
- **Starving** ([lease-starves-pool.md](lease-starves-pool.md)). The lease
  comes off the pool's bottom, and the allocator carves from the top, so
  a game reaches the lease last. Roadsters keeps 4.10 MB beside it. How
  much it asks for in races and menus is not modelled: the model makes no
  request at all. If Roadsters hangs with no page, read that document
  first.
- **The stage's window** [count: `outputs/stage-r2b.txt`]. At round 3's
  stage end `8CED8148` the three replay and pass the release head, the
  coherence check, the placement and the stack rule. Their stacks at the
  call (`8C00F2E0`, `8C00F2E8`, `8C00F3CC`) are in the IP window. Step 0
  runs again at the build's real stage end.

### 3.10 What stays the same

[code, count]
- Every other reader and module keeps its bytes (switch off), the CART
  lease reader among them.
- In this reader, a launch with no restart row is as today: the bind
  finds no row and returns; the handler is never entered; no report row.
- A launch with a TAIL32 restart row (UT, H1's, H2-A's, round 2's) runs
  the handler's new test (three instructions) and today's replay; step 2
  takes pr3 = pr and checks the family word 0; its report gains `CD HR
  N`. Those rows' proofs and words are unchanged.
- K-UI: every record of the 426 other than the three is byte-identical
  [count: check 4].
- The front page, the auxiliary, the low reader and the low hook: 0
  bytes.
- K-UI's finder, menus, start-up, branding and the updater do not change.

### 3.11 What a refusal does

- **Before launch** (K-UI). With a reader without bit 22, or with the
  withdraw value 0, the three are UNSUPPORTED with the new log line and
  today's sentence [count: `outputs/compare-proto-ff8.txt`,
  `outputs/compare-proto-withdrawn.txt`].
- **In the stage**: page 9 with 0x5D (a Roadsters row's proof) or 0x5C
  (169's call row, now with the DIRECT32 words); 0x58 or 0x59 as today.
- **In the worker**: its page with HEAP RESTARTS N and the code:
  - 0x31: step 2. AT the frame's PR word (another return), 4 or 5 (the
    pool is not the lease's), 15 (the stack), 0x10 to 0x13 (armed, hooks,
    lease, stack), 0x15 (the family word);
  - 0x32: step 3a. AT 0x14 (the release's caller), 0x10, 4, 0x11 or
    0x13 as today, or an identity or heap word;
  - 0x33 to 0x36: steps 4 to 8, the word that differed.
- **A call of the initializer by any other route** reaches its patched
  head and the 0x100 page, as today.

### 3.12 Room

[count: round 3's `outputs/check9-room.txt` and this study's
`outputs/kui-objects.txt`; estimate for the reader]

| Part | Round 3 | Change | Stop rule (over the base) |
|---|---|---|---|
| Stage (`stage.bin`) | 367,912; ends `8CED8148`, 163,512 bytes below `8CF00000` | +0.6 to 1.3 KB [estimate]: the rows (about 0.2 KB), the 21 instructions, the 0x5D proof, the family-aware check | +2 KiB |
| Worker (`native-worker.bin`) | 52,960 | +90 to 130 bytes, +8 of block [estimate] | +192 bytes |
| Auxiliary and front page (2,236 of 4,096) | 30,656 | 0 | any change |
| Low reader (`resident-sci.bin`), low hook | 15,868 | 0 | any change |
| K-UI code | `.text` ends `8C21DFC0`, 64 bytes below `8C21E000` | about +1,430 [count: the prototype's objects] | +2 KiB |
| K-UI read-only | | about +390 without 170's rows (+478 with them) [count, estimate] | |

A1 added 64 bytes to the stage and 32 to the worker [record]. Section
0's amendment (item 6) gives the stop rules over A1's reader: stage at
most 370,024 bytes, worker at most 53,184.

**K-UI crosses `8C21E000`** under round 3's section 0 rule. Section 0's
amendment (item 7) found that remote Main's merge already crosses it
(code to `8C21E1E0`, `.init` at `8C220000`, the rule's layout); this
round then keeps that layout and must not need a second step (the
prototype ends 6,240 bytes below `8C220000`). The rule:
- the second segment must start at `8C220000`, one 8 KiB step;
- the three LOAD segments keep their sections and order;
- `runtime.kui` grows by 8,192 bytes plus the read-only and data growth
  (about 8.6 KB in all);
- the payload stays under 4 MiB (about 287 KB left) and the memory under
  8 MiB (about 114 KB left) [estimate from round 3's figures].
Anything else is a stop. Record the new segment addresses and the room
left. Not measured: a crossed K-UI on the console (round 3's room study,
[cdda-f1-later-round-3-room.md](cdda-f1-later-round-3-room.md)).

## 4. Commits

One behaviour change, in two source commits delivered only together,
then a record, as rounds 2 and 3:
1. **The reader's side:** the header (block fields, 169's call row,
   Roadsters' rows and instructions), 3.4, 3.5, 3.6's report row and
   entry, the recipe flag (3.7); with host tests. With the base's K-UI it
   changes no admission: K-UI still refuses the three.
2. **K-UI's side:** 3.2, 3.3, 3.6's bit, withdraw value and launch
   check, `Makefile.dc`; with host tests.
3. **The reader-inputs record** (`config/distribution.json`), after the
   comparisons. No source change.

Then step 0's and the build's evidence, and the delivery record, in
docs-only commits, and `docs/gui-lines.json`'s `installed` when it is
delivered.

**Host tests, by commit** [design]:
- **Commit 1.**
  - **A new `tests/test_native_heap_direct.py`**, in
    `tests/test_native_heap_call.py`'s form, on the SH model of
    `tests/test_native_heap_restart.py`: the supplied originals (1018,
    1019, 169, by environment variables), a `TOY_HEAP_DIRECT=1` build's
    linked handler and release hook, and the production C:
    - `test_rows`: the reader's rows against the originals: sizes,
      SHA-256s, the slots holding the initializer, the routine's load at
      routine + 26, each return after `JSR @reg`; and against K-UI's rows
      once commit 2 is in;
    - `test_stage`: each image binds; the block's slot (Roadsters: the
      startup slot; 169: the second slot), its three returns and its
      family word (the record's bytes cell). Refusals: for Roadsters
      0x95D on a changed routine instruction, each literal (the cell
      twice, the three constants, the slot's address), the pool, the
      caller's load, and each of the three `JSR`s; for 169, 0x95C on each
      of the six DIRECT32 words and each of the three cell literals.
      Another image binds no row and changes nothing;
    - `test_restarts`: each program's heap restart through the handler,
      from its own routine (Roadsters with each of the three returns in
      turn; 169 from its routine's entry), several in a row with game
      allocations between, at game IMASK 0 and 15. After each: the heap
      as the first install left it, the count up by one, **and the
      lease's payload, filled with a pattern before the restart,
      unchanged**;
    - `test_other_return`: Roadsters' start-up return (`8C015608`,
      `8C015488`) stops at step 2 (0x31, AT the PR word), before any game
      code runs;
    - `test_family_word`: a block whose family word disagrees with the
      record (0 on a DIRECT32 record; a cell on a TAIL32 one) stops at
      step 2 with AT 0x15;
    - `test_release_return`: on a DIRECT32 block, a release whose PR is
      the TAIL32 return stops at step 3a (0x32, AT 0x14), and the reverse.
    Without the originals or the build, the tests that need them are
    skipped and say so.
  - `tests/test_native_heap_restart.py`, `tests/test_native_heap_routine.py`
    and `tests/test_native_heap_call.py`: their cases pass unchanged on a
    `TOY_HEAP_DIRECT=1` build. They read the build's configuration (as
    they do for its other switches) and use the 12-word block. The
    TAIL32 replay's linked words equal the base's.
  - `tests/native_heap_restart/harness.c`: the direct return
    (`HEAP_RESTART_DIRECT_RETURN`) and the block's new fields.
  - `tests/run_native_exit_rules.sh`: its states pass, and one more with
    the new flag.
- **Commit 2.**
  - `tests/test_native_heap_direct.py`, `test_proof`: K-UI's routine
    proof passes on each Roadsters original. It refuses on edited copies:
    a changed routine instruction; a third load of the slot; an aligned
    word naming the slot; a cell word giving another pool; a row whose
    load is not the routine + 26. The reviewed proof passes on 169 with
    DIRECT32, and refuses DIRECT32 for an image that is not listed.
  - `tests/test_games_native_cache.c`, through a host-only seam that lists
    an authored image, as round 3's: a listed image is admitted with bit
    22 and the withdraw value 1, with "second heap start, DIRECT32",
    fresh and stored; refused with the new line without bit 22, and with
    the withdraw value 0, fresh and stored; an unlisted image: every case
    as before.
  - `tests/test_native_heap_call.py`: the three TAIL32 call rows' answers
    unchanged with 169's row present.
  - `tests/test_games_native_witness.py`: its pins unchanged, plus two
    statements: `KUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED` only on
    `games_retail.o`; `KUI_NATIVE_HEAP_RESTART_DIRECT` only on those
    three K-UI objects and in the reader's recipe flag.
- **Known failures at the base** (not this round's): those the base's
  delivery records name. They must fail the same way at each commit, and
  no other test may fail.

## 5. Checks for the build

These and no more. No mutation testing beyond the named cases. The
originals are read in place.

**Step 0 again, on the build's tree** (host only, before commit 1). This
study ran it on round 3's sources with the prototype K-UI (3.1, 3.9).
Run again with the merged head plus the build's sources:
- K-UI's records for the four (`heapcheck.c`, `exitcheck.c`, and the
  426 run of check 4);
- the stage over the three records (round 2's `stage_r2.sh`), at the real
  stage end, with their stacks at the call;
- **the standing lock check** (round 1b's spec, section 5; round 3's
  section 0), this evidence's `lock_r2b.sh`:
  1. the model runs to the Maple initializer's return, with the lock cell
     and the lock byte watched, and dumps there and at the driver
     initializer's entry;
  2. the worker's first-submission proof and every term run on that dump
     with the record and the lease payload;
  3. it passes when the lock cell holds the family's lock pointer and the
     manager cell its initial manager, the proof answers neither POINTER
     (−3) nor CONFLICT (−5), and every refusing term is one the
     submission sets;
  4. the gate's words at the driver initializer's entry;
  5. the census guard: no new READY record whose driver keeps a cached
     lock pointer while its program stores the P2 alias into that cell.
- The model's lease runs are not repeated: the first install does not
  change, and the model does not reach the restarts.
- **Stop rule:** if a check refuses for a program, stop and ask. That
  program waits (both pressings of a game wait together if the cause is
  shared).

**This study's step 0** [count: `outputs/stage-r2b.txt`,
`outputs/lock/lock-summary.txt`, `outputs/lock/gate-entry.txt`]:

| Program | K-UI | Stage | Lock cell = expected | Manager = initial | Proof | Terms held / refused (both set by the submission) | Gate at the driver initializer | Verdict |
|---|---|---|---|---|---|---|---|---|
| 1018 | READY | all pass | `8C0D25F0` | `8CBBABAC` | −4 | 24 / 2 | step 91,023,972; IMASK 15; lock byte 00 | PASS |
| 1019 | READY | all pass | `8C0CC270` | `8CBB31AC` | −4 | 24 / 2 | step 90,995,167; IMASK 15; lock byte 00 | PASS |
| 169 | READY | all pass | `8C0EB9F0` | `8C180478` | −4 | 24 / 2 | step 36,393,708; IMASK 15; lock byte 00 | PASS |
| 170 | refused at its exits | not run | not run | | | | | waits |

The two refused terms are manager + 0x10B0 = source (the P2 alias) and
the lock byte 0x80; the submission sets both. The census guard: none of
the four stores the P2 alias into its lock cell [record: the Vigilante 8
diagnosis's `normalizers.jsonl`]. After this round the guard's list
stays 780 only.

1. **The base.** K-UI `24e67e824a4c` and A1's reader, rebuilt from the
   merged head by their recipes, have their recorded bytes. Since Main
   changes K-UI's code (section 0, items 7 and 9), K-UI's half is the
   merge's own K-UI, built from the merge commit, with the layout item 7
   records; A1's reader keeps its bytes.
2. **Switch off** (the deciding check). At each new commit, the reader
   built by the base's recipe without `TOY_HEAP_DIRECT` gives the base
   reader's bytes exactly. Beside it, `vmu_native_heap.c`,
   `vmu_native_resolution_cache.c` and `games_native_cache.inc`,
   preprocessed without `KUI_NATIVE_HEAP_RESTART_DIRECT`, equal the
   base's (whitespace aside).
3. **Host cases:** section 4's, by commit.
4. **The launch check over the 426** (original-backed, production code;
   round 3's `check4.sh` form: round 1b's `route_run.sh` with `SDP=1`,
   round 1's `compare426.py`):
   - after commit 1, the base's K-UI with the new reader: every row
     equal, the module word aside (as `outputs/compare-base-ffc.txt`);
   - after commit 2, with the new reader: exactly 1018, 1019 and 169 go
     from UNSUPPORTED to READY with section 2's pools and families, each
     stored; READY from 195 to 198; each record equals the prototype's
     (`8aed6e06…`, `4a8c7aa6…`, `d0398620…`, full digests in
     `outputs/compare-proto-ffc.txt`); every other row equal;
   - with the base's reader, and with the withdraw value 0: the three
     stay UNSUPPORTED with the new line (195);
   - K-UI's production admission of the CART title route on
     `be05b52800ec`'s actual bytes, and of the new reader on the CD music
     route, passes as before (round 3: 140 cases).
5. **Other modules** keep their bytes (round 3's `check5.sh`): the
   installed dual, the Test 84 dual, the physical root, the 24 Windows CE
   recipes and the CART lease reader.
6. **The stage over the records.** `stage_r2.sh` for the three at the new
   stage end, with their stacks, as `outputs/stage-r2b.txt`; and round
   3's `stage426_end.sh` at the base's stage end and the new one: all 198
   READY records give the same answers at both.
7. **VGA and the catalog.** `make test-game-vga`;
   `tools/check_native_test_vga.py` on the new reader: the handoff, the
   catalog and the packaged boot stage (AGENTS.md).
8. **The handler, linked.** On the built worker: from the entry to the
   test, and from the test's end to the TAIL32 `jsr`, the base's
   instructions (PC-relative displacements aside); the test and the
   DIRECT32 path as 3.5 gives them; its `jsr` returning
   at `kui_native_heap_restart_direct_return`, which branches to
   `kui_native_heap_restart_return`; the block's symbol 48 bytes, inside
   the worker's data; the stage's block size 48.
9. **Room** within 3.12's stop rules, K-UI's crossing included.
10. **One writer of the block** (a source check). In the reader built with
    the flag, the block's words from `slot` to `pr3` are written only by
    the stage's bind, once, before arm; `count` and `armed` only by the
    worker's steps. Every other reader on the route is built without the
    flag.

One independent read of the two source commits.

## 6. Delivery

A manual-copy ZIP, named in America/Chicago time with both builds:
`KUI-CD-Music-f1later2b-<DDMMMYYYY>-<HHMM>-CST-<K-UI build>-<reader build>.zip`.
It holds:
- `KUI/boot.kui` and `KUI/runtime.kui`: the new K-UI, identical;
- `KUI/apps/games/retail-native-cdda.kui`: the new reader;
- `KUI/SURVEY/STREAM.TXT`: blank (100 slots, a new ID);
- `CONTROL/KUI/boot.kui`, `CONTROL/KUI/runtime.kui` and
  `CONTROL/KUI/apps/games/retail-native-cdda.kui`: the base pair
  (`24e67e824a4c` and A1's reader), to go back;
- `README.txt`, `INVENTORY.json`, `SHA256SUMS.txt`.

Not in it: KUPs, banks, selection records, settings, cards, saves,
games, other modules (the CART lease reader stays on the card). The
README's first step: confirm that the Diagnostics page's first line
names the new K-UI build (no photo). Both halves must be copied: a new
K-UI with the base's reader refuses the three before launch, and the new
reader with the base's K-UI admits none of them. Before packaging:
`runtime_package verify` on the modules, `--verify-gui` of the K-UI
against the staged software, and `check_gui_lines.py`. Record the K-UI
as `installed` in `docs/gui-lines.json`.

## 7. The console round

Background loading New (X), CD music On, Virtual VMU Off; a cold CD boot
from the copied root before each disc (not Restart K-UI). End each run
with the report gesture, as in earlier rounds. Bring back
`KUI/SURVEY/STREAM.TXT`.

| Run | Disc | `1ST_READ.BIN` CRC-32 | Before | Look for |
|---|---|---|---|---|
| 1 | Roadsters (PAL, T22901D 50) | `702D56A6` | K-UI refused it | The game starts and the pad works; a race to its end, back to the menus, a second race; music in the races; `CD HR N` at least 1 |
| 2 | Roadsters (US, T22901N), if at hand | `F918AAE8` | Refused | The same |
| 3 | Cool Boarders Burrrn (J, 6107174) | `85E4B587` | Refused | Past its boot to the title; into a run; `CD HR N` 1 |
| C1 | Rippin' Riders (US, MK-51010) | `21E782DA` | Played, 80.5 s, past its second heap start (round 2) | As before; `CD HR N` 1 |
| C2 | Suzuki Alstare Extreme Racing (PAL, T17703D 50) | `5EF8662C` | Played, 50.1 s (round 3); A1's first control | As on A1's round; no `CD HR N` row |

- **The discs.** The owner's library holds all four programs [record:
  the corpus]. Run the ones at hand; a disc not at hand is not run, and
  the record says so. 170 is not run: K-UI refuses it.
- **Why C1:** every heap restart of every restart row now runs the
  handler's new test, step 2's new checks, the 48-byte block and the
  report row, and every call row is proved by the family-aware check.
  Rippin' Riders is a TAIL32 call row, on the same engine and call form
  as 169. Its second start comes at boot, so every run passes through
  the changed handler. It must play as before, with `CD HR N` 1. If the
  three fail while C1 plays, the fault is in the DIRECT32 path or in
  those games.
- **Why C2:** the reader is a new build: the stage and the worker grow,
  and every launch runs them. Suzuki Alstare (PAL) is DIRECT32, driver
  family 2 and exit family 7, like the three, with no restart row. It
  shows the new build's ordinary DIRECT32 launch unchanged. It is A1's
  family 7 control, so its result on the base is known.
- **Not run:** the other CD music games. Check 4 shows their routes and
  records unchanged, check 6 the stage's answers, check 5 the other
  modules' bytes.
- STREAM.TXT's CRC-32 settles which program ran; its build line which
  reader.
- **Record per run:** music taken and rings run dry
  (`tools/toy_cdda_report.py`), `CD HR N`, any page with its fields, the
  K-UI build the owner's Diagnostics check names, and the reader's path,
  build and payload CRC.

**The decision it answers:** can the CD music reader follow a DIRECT32
game's second heap start, and put its lease back each time? If yes,
Roadsters ×2 and Cool Boarders Burrrn (169) play with CD music On, and
F-1's restart rows are done but for 170.

**Expected** [inference]: the three start and the pad works. Roadsters'
`CD HR N` is at least 1 after a race and back to the menus; 169's is 1.
Music is heard where each game plays its tracks through the drive, which
this study did not read; 169 has 1 to 3 tracks.

| Result | Meaning | Next |
|---|---|---|
| K-UI's refusal before the bootstrap, with "this reader does not follow it" in its log | The reader in place does not publish bit 22 | Check the Diagnostics line and that the new reader is in place |
| "SDK not recognized" | A row did not hold | Compare the disc's CRC-32 with section 2's |
| Page 9 with 0x5D or 0x5C | The stage's proof refused in RAM | The image in RAM is not the file's: a diagnosis (high: the page names the check) |
| Page 9 with 0x58 or 0x59 | The block's place, or the install's read-back | A build defect: checks 8 and 10 |
| The worker's page, 0x31, AT the PR word | The slot was called from another return (Roadsters: its whole start, which reading says never comes) | Note VALUE; a diagnosis (high) |
| 0x31 with AT 4, 5 or 15 | The restart's pool or its stack | Note the values; a diagnosis (high) |
| 0x31 with AT 0x15 | The block's family word | A build defect |
| 0x32, or 0x33 to 0x36 | The release's caller, or a heap word after the replay | Note AT, VALUE, EXPECT and HEAP RESTARTS; a diagnosis (high) |
| A hang with no page | A lease that starves the game; or the game | [lease-starves-pool.md](lease-starves-pool.md) first; then the same disc with Background loading Off |
| The 0x100 page in play | The initializer was called another way | Note the page's values; the same disc with CD music Off |
| The resident's RET page | The game's own exit (A1) | Expected when the game is left; if it comes alone, note FN CMD |
| Plays, no `CD HR N` row (Roadsters or 169) | No restart row bound | Check the reader in place, then the launch screen |
| Plays, `CD HR N` 0 (Roadsters) | No restart in the run | Play to a race's end and back to the menus |
| Plays, no music, `CD HR N` as expected | The restart held; the silence is elsewhere | The decoded report's music taken and rings run dry (`tools/toy_cdda_report.py`), as earlier rounds |
| A control differs | The changed shared lines reached it | Stop. Run it on `CONTROL/` |

## 8. The estimate

- **This round:** step 0 again (host, about an hour), one build and one
  console round; 0 or 1 fix round [estimate]. K-UI's side is prototyped
  and measured. The reader's new code is small and mirrors accepted code.
  The largest piece is the new host test.
- **Playable with CD music On after the round:** 3 programs (2 games) if
  it holds; about 2 or 3 of the 3 [estimate; base rates: round 2, 3 of 3
  through the TAIL32 handler; DIRECT32 first installs, 4 of 4 on the
  console (Vigilante 8 ×2, Suzuki ×2)]. Music on Roadsters' discs (4 or
  more tracks) if it plays them through the drive.
- **After it** [design]: section 12.

## 9. Model and effort

"The build model" is the one the owner uses for builds; "the strongest
model" is the one the owner keeps for hard work (AGENTS.md). Efforts
follow AGENTS.md's rule of 14 December.

| Step | Model and effort | Ultracode |
|---|---|---|
| Section 0's amendment, after A1's console result | The build model, medium | off |
| Step 0 again, on the build's tree (with the amendment or the build) | The build model, medium | off |
| The build from this spec (commits 1 to 3, checks 1 to 10) | The build model, high | off |
| The one independent read | The build model, high, as a separate agent | off |
| Packaging and records | The build model, medium | off |
| Reading a console result that is as expected | The build model, medium | off |
| Diagnosing a page that names its check (0x5C, 0x5D, 0x31 with its AT, 0x32 to 0x36) | The build model, high | off |
| Diagnosing a stop whose cause the page does not show (a hang, a page with no restart code) | The build model, max; the strongest model only with the owner's go-ahead, after max has tried | off |
| 170's exits (section 12), if the owner wants it | The build model, high (max only if it needs a new mechanism) | off |

- **This study's judgement:** no part of the design needs the strongest
  model. The DIRECT32 path is eight instructions, and a branch back, that
  mirror the accepted TAIL32 replay. Everything else reuses accepted
  machinery, and every new check holds on the host for the three or
  stops on a named page.
- **Where a wrong conclusion would cost a console round:** when
  Roadsters' restart comes and on what stack, and its room in play.
  Neither the host nor a review settles them; the console run does.

## 10. Not established

- Nothing here was built for delivery or run on a console. K-UI's side
  was prototyped and run over the 426 on the host. The reader's side
  (rows, proofs, the handler's path, the worker's checks, the report
  row, the entry) was not prototyped. Its sizes are estimates.
- A DIRECT32 restart on a console.
- When Roadsters' restart comes, how often, and its stack then: the
  model makes no request in 1.5 billion steps.
- Roadsters' whole start running again: read as never; the jump tables
  were decoded only in part.
- 169's second start at boot: inferred.
- Roadsters' heap needs in races and menus: not modelled.
- That DIRECT32's allocator and release leave the lease's payload alone
  is read by hand (3.1, 3.5); section 4's test runs it.
- Whether the games play their tracks through the drive; 169 has 1 to 3
  tracks.
- 170's exits: why K-UI finds none was not looked at.
- A crossed K-UI on a console.
- The reader's side of this round on A1's reader: not prototyped
  (section 0, item 6); its room is measured at the build.
- The three on other routes (Background New without CD music,
  Standard): not admitted by code (3.6); not counted over the 426 on
  those routes.
- Whether the owner has each disc at hand.
- Repeat launches: the records are stored; K-UI-to-bootstrap time is not
  measured.

## 11. Working names

- **The DIRECT32 path:** the handler's replay for a DIRECT32 initializer,
  behind the test of the block's family word.
- **The family word:** the block's `bytes_cell` (offset 40): the record's
  bytes cell for DIRECT32, else 0.
- **The third return:** the block's `pr3` (offset 44).
- **The direct rows:** the reader's `kui_native_heap_direct_rows[]`
  (Roadsters) with `kui_native_heap_direct_ops[21]`, proved by
  `native_direct_ok()` (detail 0x5D); K-UI's `direct_restart_rows[]`,
  `direct_routine_ops[21]`, `kui_vmu_native_heap_restart_direct_image()`
  and `kui_vmu_native_heap_restart_routine()`.
- **Capability bit 22:** `KUI_NATIVE_HEAP_RESTART_DIRECT_BIT 0x00400000`;
  word `0xFFC003FF` on A1's reader.
- **Switches:** `KUI_NATIVE_HEAP_RESTART_DIRECT` (the stage, the worker,
  the handler, the entry; three K-UI objects),
  `KUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED` (K-UI's withdraw value);
  recipe flag `TOY_HEAP_DIRECT`.
- **Labels:** `kui_native_heap_restart_direct_return`; worker AT 0x15.
- **The lines:** K-UI's "Native reader: second heap start, DIRECT32" and
  "Native reader: the game starts its DIRECT32 heap again; this reader
  does not follow it"; the report's `CD HR N`.

## 12. Later

- **170, Cool Boarders Burrrn (T36901M)**, a soundtrack disc (15
  tracks). Its heap side is 169's, and this round's rows would take it.
  K-UI finds no exits in it. A study of its exit form first, if the owner
  wants it; then its two rows. 1 program, 1 soundtrack disc.
- **Roadsters' whole start**, if it ever came: driver family 2's whole
  start has no cover (the H2 spec, 4). Reading says it does not come.
- **A1's other findings and the slow phases** (S1 to S4): their own
  rounds, as the diagnosis orders them.
- **The whole step** [estimate]: F-1's later kinds end with this round,
  but for 170. The roadmap's count moves by 3 programs (2 games) if the
  round holds.
