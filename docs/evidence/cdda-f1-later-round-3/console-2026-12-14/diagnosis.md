# Round 3 console result: Dave Mirra's 0x100 page and the slow zero-tail launches (diagnosis, 14 December 2026)

Inputs: the owner's run of 14 December ([README.md](README.md)), K-UI
`24e67e824a4c`, CD music reader `40a75f064390`. The owner asked for this
diagnosis on Opus at max effort. Nothing was built or packaged. No console
test was run for it.

Tags: [console] the owner's run; [program] the original executables, read in
place; [code] this repository's source or the delivered reader's linked code;
[record] earlier records; [count] host counts of our own code on the
originals; [estimate] arithmetic on counts and stated rates; [inference] a
conclusion the evidence supports but does not show directly; [design] a
proposal.

The originals were read in place, with `python3 -I`, from the corpus folder
that round 3's step 0 scripts use (outside the repository). Only addresses,
digests and counts were kept. The scripts and their outputs are in
[diagnosis/](diagnosis/) (file list at the end).

## The answers in short

1. **Why Dave Mirra stops.** The stage hooks the game's disc check as if it
   were an exit. The game calls its disc check in its normal start-up (after
   it loads its sound driver), and the hook stops it with the 0x100 page.
   Both pressings are the same. Evidence: [console], [program] and [code].
   It is not the lease, the zero tail, the late route or the CRI text on the
   page.
2. **The slowness is ours, and it is not connected to the stop.** Three
   phases of our own work grow with the zero tail and with the image size:
   - K-UI rebuilds Dave Mirra's record at every launch: about 6.5 to 11.5 s
     more than a stored record of the same size would take [estimate];
   - the stage's zero-tail check runs with the operand cache off: about 3 to
     5 s [estimate];
   - COLD 40 to COLD 41 scans the whole 3.7 MB image ten times: about 1.3 to
     2.3 s, against 0.4 to 0.6 s for Suzuki [estimate].
3. **The fix.** Stop treating the disc check as an exit in the CD music
   reader. The reader's resident already answers it, "unchanged". Spec at
   High effort, build at High, packaging at Medium. The slow phases have
   separate fixes, one change per round.

## 1. Why Dave Mirra stops

### 1.1 What the page says

- Code 0x100 with SP `AC007FB8` is a hooked game entry that reached the
  return hook [record: `docs/cdda-early-sdk-cart-exit-diagnosis.md`, "A
  real hooked exit arrives with SP AC007FB8"]. Both pages show that SP
  [console].
- The hook patch is a jump (`D001 402B 0009`, then the target), so PR is not
  changed. GAME PR is the return address of the game's own call to the
  patched routine [code: `readonly_patch_entry`,
  `src/loader/vmu_native_passive_stage.inc:191`].
- AT and VALUE are the block of the game's last free that the reader
  checked (its r4). EXPECT is the lease payload. Both are left over from
  that earlier check, which passed: a failed free check stops with code
  0x30, not 0x100 [code: `kui_vmu_native_readonly_release_check`,
  `src/loader/vmu_native_passive.c:2246`].
- HEAP RESTARTS 0 and RESULT 0: no restart and no reader fault [console].
- FROM and the byte rows use a formula written for Kanon: 128 bytes from
  R12 + 0x410, then a line named there [code:
  `src/loader/vmu_native_passive.c:1750`]. They do not describe this stop.
  - PAL: R12 = `8C087DA0`, so page 1 shows `8C0881B0`. All 32 words equal
    the program file's bytes there. Page 2's 12 words equal the program too
    [program: `outputs/pagebytes.txt`].
  - Page 2's text is the game's CRI middleware strings, unchanged. 78 of the
    79 transcribed bytes match the program in order. The photo's "mw@ng" is
    "mwMng" in the program, and the program spells "libarary" [program].
  - US: R12 = 0, so the page shows "R12 NOT IN RAM" and no bytes [console].

### 1.2 What the game was doing

Both programs on the card are the ones the round names [console + program:
`outputs/ids.txt`]:

| | PAL (206) | US (207) |
|---|---|---|
| File bytes, CRC-32 | 3,843,492, `94735121` | 3,886,244, `77D187B2` |
| BOOTCRC on the launch header | `94735121` | `77D187B2` |
| Prefix (zero tail cut) | 3,712,448 | 3,755,200 |
| Prefix SHA-256 | `1c4dbf14…`, as K-UI's row | `be0eb2e3…`, as K-UI's row |
| Exit family | 7 (the early pair) | 7 |

The exit pair is at the same address in both [program: `outputs/refs.txt`]:

- `8C04419C`, 8 bytes: jump through the BIOS vector cell `8C0000E0` with
  R4 = 1, leave to the menu. One routine loads its address (`8C0846FC`
  PAL, `8C087F3C` US). The start-up model reached it on its error path.
- `8C0441A4`: save PR, call `8C045268`, then jump through `8C0000E0` with
  R4 = 2. This is BIOS function 2, the disc check. It returns to the caller
  [code: `include/kui/retail_native_disc.h`, "BIOS system E0 function 2
  checks whether the boot disc is unchanged"].
- `8C045268` masks interrupts, runs from P2 and writes 0 to every operand
  cache address-array entry (`F4000000` to `F4003FE0`, or half of them in
  cache-RAM mode). That is a whole operand cache purge [program].

The page's PR is inside routine F [program]:

- F starts at `8C087DA0` (PAL) and `8C08BBA0` (US).
- F loads R9 = `8C035860` and R8 = `8C0441A4`, the disc check routine
  (loads at `8C087DC4` and `8C087DC6` PAL, `8C08BBC4` and `8C08BBC6` US).
- F then loops: `jsr @r9`, `jsr @r8`, `cmp/pz r0`, and back while the result
  is below 0. A result above 0 takes another branch. 0 goes on.
- The `jsr @r8` is at `8C087DD6` (PAL) and `8C08BBD6` (US). Its return
  address is `8C087DDA` and `8C08BBDA`: exactly the page's GAME PR in both
  pressings [console + program].
- The page's R8 is `8C0441A4` and R9 is `8C035860` in both [console].

Who calls F [program]:

- H starts at `8C0CFE80` (PAL). It loads the name "manatee2.drv" (the
  sound driver) into R4 at `8C0CFEBE`, calls `8C05EDA0` at `8C0CFF00`, then
  F through R12 (`8C0CFF06`). That is why the PAL page shows R12 =
  `8C087DA0`.
- The US H does the same (name at `8C0D529E`), but calls F through R2
  (`8C0D5306`, `8C0D53AE`), so the US R12 is 0.
- This is ordinary start-up: load the sound driver, then wait until the
  disc check is not busy. It is not an error path.

The loop's semantics match the Windows CE driver's use of function 2 that
this repository already answers [record: `docs/windows-ce-placement-test.md`,
"loops on BIOS system function 2 (`0x8c0000e0`, R4=2) until it is not
negative; 0 means the disc is present and unchanged"].

### 1.3 Why the stage stops it

- Every exit rule records the pair's second routine as the record's
  second entry [code: `src/core/vmu_native_exit.c`]. For the early pair the
  entries are pair and pair + 8 (`:711`); the rule's own comment says the
  second "calls the SDK cleanup routine, then jumps through the same cell
  with R4=2" (`:93`). The ordinary pair's second is at + 48, with
  `mov #2,r4` at + 58 (`:250`).
- After the first heap call, between COLD 36 and COLD 37, the stage patches
  every recorded exit entry with the return hook [code:
  `src/loader/vmu_native_passive_stage.inc:684-689`, under
  `KUI_VMU_NATIVE_PERSISTENT_PROBE`; the delivered reader was built with
  it, `docs/evidence/cdda-f1-later-round-3/outputs/gui/reader-build.log`].
  For family 7 it writes the second entry's 12-byte veneer, then the first
  entry's 8-byte head, which borrows that veneer's target word.
- So `8C0441A4` jumps to the return hook. The game's first disc check after
  the heap call ends in the 0x100 page [inference from code, console and
  program together].
- The reader's resident would have answered the call. Its vector hook at
  `8C0000E0` stops R4 = 1 and answers R4 = 2 with "unchanged" [code:
  `src/loader/retail_resident.S:626`, `kui_retail_menu_hook`; the combined
  reader's resident requires `KUI_RETAIL_NATIVE_DISC_CHECK`,
  `src/loader/vmu_native_background_resident.c:5`; the delivered reader
  was built with that resident and that flag, `reader-build.log`]. That
  answer is accepted behaviour [record:
  `docs/release-v2.0-accepted-fix-audit.md`, "Mounted-image BIOS disc
  check"; `docs/cdda-background-test-102.md`, "the disc check (function 2):
  answered by the reader, 'unchanged'"]. The stage's patch stops the call
  before it reaches the vector.
- The early pair was designed as "two adjacent BIOS exits" [record:
  `docs/native-zr-family.md`, "Exits"]. The second is not an exit. It
  returns to the game.

### 1.4 Both pressings

The cause is the same in both [program + console]: the same pair at the same
addresses, the same routine F (moved by `3E00` bytes in the US), the same
loop, the same R8 and R9, and the PR that matches F's call in each.

### 1.5 What it is not

- Not the lease or the pool: no free check failed (a failure would stop
  with 0x30) [code + console].
- Not the zero tail or the late route: both passed. The stop comes after
  COLD 37, at the game's own call [code + console].
- Not the CRI text: it is the program's static data, unchanged [program].
- Not timing: see 2.5.

### 1.6 Who else this would stop

On round 3's CD music route, K-UI admits 195 programs (`READY` in
`docs/evidence/cdda-f1-later-round-3/outputs/check4-route-E-new-new.jsonl`).
Each has exactly one R4 = 2 routine. Twelve name it in their code [count:
`outputs/fn2-reach.jsonl`, static scan]:

| Programs | Exit family | How the routine is named |
|---|---|---|
| Alone in the Dark 4 ×3 (040, 042, 046) | 4 | two PC-relative loads |
| Dave Mirra ×2 (206, 207) | 7 | two PC-relative loads |
| Dragonriders ×2 (283, 284) | 19 | one or two loads |
| Grandia II ×2 (512, 515) | 4 | one data word only |
| The Grinch ×2 (522, 523) | 4 | one load |
| NBA Showtime PAL (780) | 7 | one `bsr` |

Suzuki ×2 and F1 Racing Championship name theirs nowhere, which fits their
playing [count]. None of the other ten has a console record with CD music
[record: no match in `docs/accepted-progress.md`,
`docs/cdda-finish-roadmap.md` or the evidence folders]. The scan cannot see
computed calls, and a data word may never be called [count, limits].

## 2. The slowness

All three phases are our own code. They run before the game or inside the
stage's handling of the game's first heap call, while the game waits [code].
No console timing of Dave Mirra exists. The times below are bounds from host
counts and stated rates [estimate]; the arithmetic is
[diagnosis/bounds.py](diagnosis/bounds.py) and
[its output](diagnosis/outputs/bounds.txt).

Stated assumptions: SH-4 at 200 MHz; 15 to 30 cycles per uncached read
(`docs/cdda-unreal-round-2-delivery.md`, not measured on this console); 10
to 20 cycles per uncached write; 0.7 to 1 instruction per cycle; 30 to 60
cycles per operand-cache line fill.

### 2.1 K-UI's time to the bootstrap

The rates come from 46 console `launch-timing.txt` files of earlier K-UI
builds in this repository [record: `outputs/timing-rates.txt`]. Medians: read
1.23 ms per KiB, SHA-256 0.46, CRC-32 0.04, SDK discovery 1.19 (29 files).
The one discovery from 9 December (K-UI `2ef39f4e2f3c`) took 2.5 ms per KiB.

What every launch of a 3.8 MB executable pays [estimate]: read about 4.6 s,
SHA-256 about 1.7 s, CRC-32 about 0.14 s. The other K-UI work in those files
(metadata, track map, module load and check) took 2.6 to 5.7 s.

What Dave Mirra's zero-tail rows add on every launch [code:
`src/apps/games_native_cache.inc:612`, `:913`; `src/core/vmu_native_heap.c:1436`]:

| Work | Why | Time [estimate] |
|---|---|---|
| The zero-tail check | the row's cut, `kui_vmu_native_heap_start_row_extent` | about 0.7 s |
| A second SHA-256, of the 3.71 MB prefix | `start_row_extent` hashes the prefix afresh | about 1.7 s |
| Full SDK discovery | zero-tail records are not stored (round 1 spec 3.5), so no launch replays one | 4.3 s at the median rate, 9.1 s at 2.5 ms per KiB |
| **Together** | | **about 6.5 to 11.5 s** |

So K-UI spends about 16 to 24 s on a Dave Mirra launch, against about 9 to
12 s for a stored record of the same size [estimate]. The round 3 K-UI's own
discovery rate is not measured. It has more rules than the November builds.

### 2.2 The stage's zero-tail check (before "VERIFIED ZERO TAIL")

- The relay runs with the instruction cache on and the operand cache off
  (CCR `0x908`) [code: `src/loader/retail_stage.S:334-356`, `.Lscan_ccr`;
  `docs/shared-native-cold-cache.md`].
- The CRC, extent, discovery and replay proofs each run in a guarded cached
  scope [code: `src/loader/native_proof_cache_scope.inc`]. The zero-tail
  check does not: `native_zero_tail_select` calls
  `kui_vmu_native_program_zero_tail` directly [code:
  `src/loader/vmu_native_passive_stage.inc:321`].
- So every data access in it is uncached, including the stage's own
  literals and stack.
- Loop passes on 206 [count: `outputs/q2-counts.txt`]: 131,041 tail bytes,
  928,113 words, 1,856,225 halfwords. 207 is about 1 % more.
- The delivered reader's loops [code: `outputs/linked-reader.txt`, payload
  run at `8CDFE000`, `outputs/linked-base.txt`]:
  - tail byte: 7 instructions, 1 uncached read;
  - word: 36 instructions, 8 uncached reads (the word, three literals in
    `direct()`, four stack reloads) and 4 uncached stack writes;
  - halfword: 53 instructions, 11 uncached reads (two bytes, seven literals,
    two stack words).
- Time: **about 3 to 5 s** with the operand cache off; about 0.7 s if it
  were on [estimate].
- This is the one stage pass that only zero-tail launches run [code].

What every replayed launch also pays here, in proportion to its size: the
load of the executable from the card ("LOADING OWNER IP AND EXECUTABLE"),
and the replay's SHA-256 of the executable, about 1.7 s for Dave Mirra's
prefix (in a cached scope) [code; estimate].

### 2.3 COLD 40 to COLD 41

What runs [code: `src/loader/vmu_native_sdk_sci_route_stage.inc:69-160`]:

1. `kui_native_sdk_sci_route_admit`: a SHA-256 compare against the known
   owners. Cheap.
2. `kui_native_sdk_sci_route_discover`: whole-image scans, then the live
   table, which a late program has not filled yet. It refuses (-1).
3. `kui_native_sdk_sci_late_waits`: the late table check. Cheap.
4. `native_sdk_sci_route_wait` calls `kui_native_sdk_sci_family_find`,
   which repeats the same whole-image scans.

For the early family each proof is five scans of the image: the vector
prefix (4-byte steps), the stubs (4-byte steps), and three initializer
shapes (2-byte steps) [code: `src/core/native_sdk_sci_family.inc:287-345`].
The stage keeps the game's CCR at the heap call [code:
`kui_native_passive_publish`, "Preserve the owner's CCR";
`src/loader/vmu_maple_observe_boot.S:22`]. In the start-up model the game
sets CCR `0x909` at its first instructions, so both caches are on here
[program: `outputs/model-206.err`, `ccr_writes`].

| Program | Scans of the image | Loop passes [count] | Time [estimate] |
|---|---|---|---|
| Dave Mirra PAL | 10 of 3.71 MB | 1.86 M vector, 1.86 M stub, 11.1 M halfword | 1.3 to 2.3 s |
| Dave Mirra US | 10 of 3.76 MB | about 1 % more | 1.3 to 2.3 s |
| Suzuki PAL, US | 10 of 1.03 MB | 0.52 M, 0.52 M, 3.1 M | 0.4 to 0.6 s |
| F1 Racing Championship | 4 of 2.06 MB (vector family) | 1.03 M vector, 2.06 M initializer | 0.3 to 0.5 s |

The vector scan costs 29 instructions a pass in the linked reader [code].
The other scans are taken as 12 to 20 [estimate]. Half of each time is the
second, repeated proof [code + count].

If the owner saw COLD 40 last several seconds on Suzuki too, this bound is
wrong, most likely because the operand cache was off there. A stopwatch on
Suzuki would show it (section 4).

### 2.4 Where the owner's three observations fall

| The owner's words | The phase | Zero-tail or late-route only | Time [estimate] |
|---|---|---|---|
| "entering the bootstrap to begin with" | K-UI's record rebuild | the zero tail | +6.5 to 11.5 s |
| "the zero tail", "a while for the bootstrap to complete" | the stage's uncached zero-tail check | the zero tail | 3 to 5 s |
| "Cold 40 sdk route bind begin takes forever" | two whole-image family proofs | the late route; Dave Mirra's early family is the largest | 1.3 to 2.3 s |

### 2.5 No connection with the stop

- The hook that stops the game is written at COLD 36 to 37. The game
  calls its disc check after the stage returns, after all three phases have
  ended [code].
- No fault, no restart, and the PR is the game's own call [console].
- A faster launch would reach the same call and stop the same way
  [inference].

## 3. What would fix it, and at what cost

### 3.1 The stop

**Option A (recommended): do not hook the disc check where the resident
answers it** [design].

- Drop the function 2 entry (the pair's second routine) from the exits
  that the CD music reader patches. The game's routine then purges its
  operand cache and calls the vector. The resident answers "unchanged" (0),
  as it already does for any game that calls the vector directly.
- Family 7 needs a choice, because the function 1 head borrows the second
  entry's veneer word:
  - **A1 (recommended):** leave the early pair's 8-byte function 1 exit
    unpatched too. It only jumps through the vector with R4 = 1, which the
    resident already stops (its page, then a restart) [code:
    `kui_retail_menu_hook`; record: `docs/cdda-background-test-102.md`].
    This uses accepted machinery only.
  - A2: a new head form, or a shared target that tells R4 = 1 from 2. This
    is a new mechanism. Not needed.
- The worker witnesses every exit patch at each game free
  (`prepare_installed_hooks` and `installed_hooks_valid`,
  `src/loader/vmu_native_passive.c:1138`, `:1161`). The stage's patches and
  the worker's witnesses must drop the same entries. Otherwise the next
  free stops with code 0x30 [code]. If the entries are dropped from the
  record itself, its shape checks (`kui_vmu_native_exit_shape_valid`) must
  allow it. The spec decides where they are dropped.
- Keep it to readers whose resident answers function 2. A reader that
  forwards function 2 to the BIOS would let the BIOS look at the physical
  drive, which holds K-UI's disc or none. Windows CE reset that way
  [record: `docs/HANDOFF.md`, "the reset is CE's disc check reaching the
  real BIOS"].
- The game's purge is safe to let run [inference]:
  - with CCR `0x909` the P1 area is write-through, so the purge has no dirty
    P1 lines to lose [the SH-4's CCR.CB bit; program: the model's CCR];
  - in this very start-up the model makes 1,536 operand-cache address-array
    writes just after the heap call, three purges' worth. The first comes
    from the purge routine's own loop (`AC0452D8`, the P2 alias of an
    address inside `8C045268`). On the console that happens with the reader
    live, before the game reaches F [program: `outputs/model-206.err`;
    console: the PR is in F].
- What it changes: only a game that calls an unpatched routine sees a
  difference. Its disc check now returns. A family 7 menu exit shows the
  resident's page instead of the 0x100 page. On round 3's route, 12 of 195
  admitted programs name their disc check (1.6) [count].
- Console: Dave Mirra ×2, plus at most two controls chosen for the changed
  install. Suzuki PAL for family 7 (both early entries now unpatched) and
  F1 Racing Championship for family 4 (the second entry unpatched). Both
  played in this round, so each is a direct comparison.
- Not settled by this: whether Dave Mirra plays past its disc check. The
  model cannot reach that far (section 4).
- **Effort:** spec at **High** (it extends an existing rule with accepted
  machinery, the resident's function 1 and 2 answers); build at **High**;
  the independent read at **High**; packaging at **Medium**. Not Max, not
  Fable. Ultracode off. A2 would be Max; it is not recommended.

Other options [design]:

- B: the same change for Dave Mirra's two rows only. Leaves the other ten
  programs to stop the same way later. Not cheaper to build.
- C: withdraw Dave Mirra's rows in K-UI. K-UI only and cheapest, but Dave
  Mirra gets no music and the ten others stay exposed.
- D: patch the second entry with a target that answers the disc check
  itself, skipping the game's purge. For family 7 the head would need R4 in
  its delay slot and a target that dispatches on it: a new mechanism (Max).
  It gains nothing over A1.

### 3.2 The slow phases

Each is one behaviour change and needs its own console comparison
(AGENTS.md, one change per source commit). None is needed for the stop.

| | Change [design] | Saves [estimate] | Effort |
|---|---|---|---|
| S1 | Run the stage's zero-tail check in a guarded cached scope, as the extent and replay proofs already run | about 2 to 4.5 s per zero-tail launch | High (extends the cold cache rule to one more pure proof) |
| S2 | K-UI: take the prefix's SHA-256 from the pass that hashes the whole file. Both prefixes are a multiple of 64 bytes (58,007 and 58,675 blocks) | about 1.7 s per zero-tail launch | High |
| S3 | K-UI: store zero-tail records under a key the next launch asks for. Round 1 left this out on purpose (spec 3.5); the spec must give the key and show that an older K-UI cannot replay it wrongly | 4 to 9 s on every repeat launch | High |
| S4 | The stage's waiting route: reuse the first proof's family instead of a second `family_find` | about half of COLD 40: 0.6 to 1.1 s for Dave Mirra, 0.2 to 0.3 s for Suzuki | High |

Recommended order: A1 first, alone. Then S1, the largest stage saving with
an accepted precedent. Then S3 and S2 for K-UI. S4 last; it saves the least.

## 4. What this does not settle

- **Every time above is an estimate.** No Dave Mirra phase was timed on the
  console. The uncached read cost is assumed. The round 3 K-UI's discovery
  rate is not measured.
- **Which phase the owner's "forever" is, in seconds.**
- **What Dave Mirra does after its disc check.** The start-up model stops
  at 148,109,261 steps on an instruction it does not know (`8C125BA2`).
  Its drive calls do nothing, so the game took its fatal path at step
  52,474,304 (R4 = 1 through `8C04419C`, from `8C084714`). It never reached
  H or F [program: `outputs/model-206.out`, `model-206.err`]. A later stop
  after the fix is possible.
- **Whether the ten other programs call their disc check in play.** The
  count is static.
- **The purge's write-back behaviour on hardware.** Inferred from the CCR
  bits, not measured.

Console measurements that would settle the timing questions (not
requested here, so not asked for):

- K-UI's phase: one Dave Mirra launch, then copy
  `KUI/apps/games/launch-timing.txt` before any other launch. The round 3
  K-UI writes it [code: the path is in `kui-runtime-24e67e824a4c.kui`]. The
  file on the card now is the run's last launch, not Dave Mirra's.
- The stage's phases: a stopwatch or phone video from "COLD 05" to
  "VERIFIED ZERO TAIL", and from "COLD 40" to "COLD 41", on Dave Mirra and
  on Suzuki PAL.

## Files

Scripts in [diagnosis/](diagnosis/). Game files are read in place with
`python3 -I`; temporary trees go under `/dev/shm` and are removed with
`rm -rf "${P:?}/${d:?}"`.

| Script | What it does |
|---|---|
| `ids.py` | Sizes, CRC-32 and SHA-256 of both programs and their prefixes; the zero tail up to `DEADDEAD` |
| `pagebytes.py` | Compares the PAL page's byte rows and text with the program |
| `dis.py`, `words.py`, `refs.py` | Read a window, words, or what names an address. `dis.py` and `words.py` wrote to a temporary tree, since removed; the record keeps addresses only |
| `fn2_reach.py` | The static count of section 1.6 |
| `model.sh` | Round 3 step 0's start-up model (`emu_late`, sources pinned by SHA-256) on 206 with marks on H, F and the exit pair |
| `q2_counts.c`, `feed.py`, `q2_run.sh` | The stage's own C on each program, built with `--coverage`: loop passes of the zero-tail check and the route proofs |
| `linked.py` | The delivered reader's run base check and its linked loops |
| `timing_rates.py` | K-UI's rates from the console `launch-timing.txt` files in this repository |
| `bounds.py` | The arithmetic of section 2 |

Outputs in [diagnosis/outputs/](diagnosis/outputs/): `ids.txt`,
`pagebytes.txt`, `refs.txt`, `fn2-reach.jsonl`, `model-206.out`,
`model-206.err`, `q2-counts.txt`, `linked-base.txt`, `linked-reader.txt`,
`timing-rates.txt`, `bounds.txt`.

`model.sh` was run twice; both runs gave identical logs. `q2_run.sh` was run
twice; both gave identical counts.
