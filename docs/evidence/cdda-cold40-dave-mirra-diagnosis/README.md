# Why Dave Mirra waits 18 s on "COLD 40 SDK ROUTE BIND BEGIN"

Diagnosis only: no source change, no delivered build, no console request.
Base: branch `claude/hopeful-franklin-iw92h9` at `98cae0f3`. The reader read
here is the delivered CD music reader `75805fbde542`, rebuilt byte for byte
(`docs/evidence/cdda-disc-check-a1/build.sh new 75805fbde542`;
`retail-toy-test-105.kui` SHA-256 `b284a4a3…61443dd`, equal to the delivered
file) so that its linked stage could be disassembled.

Tags: **[console]** read from the owner's 14 December videos (1 s frames,
±1 s); **[code]** read from source or the linked stage; **[program]** read
from the original game files or the start-up model run on them; **[count]**
host loop counts from the stage's own search code; **[estimate]** arithmetic
on counts with stated per-access costs; **[inference]** reasoning.

## 1. The answer

**Cause.** At Dave Mirra's heap call both SH-4 caches are off (CCR 0). The
CD music reader's late route runs its two whole-image searches at that call,
inside the game's suspended heap initializer, so about 254 million
instructions are fetched uncached and about 50 million image reads go
uncached. That takes 15 to 28 s by the uncached model and fits the
console's 18 s. The same searches with the caches on take 1.4 to 2.1 s, which
is what the earlier estimate assumed.

**Why the earlier estimate missed it.** The start-up model answers every CCR
read with `0x909`
(`docs/evidence/cdda-f1-study-2026-12-11/emu.c:86`). The game's first
instructions do a read-modify-write of CCR, so in the model they "write
0x909". The round 3 diagnosis read that as "the game sets CCR 0x909 at its
first instructions, so both caches are on here"
(`docs/evidence/cdda-f1-later-round-3/console-2026-12-14/diagnosis.md:280-283`).
The S4 spec carried that over. On the console the CCR read before that
instruction is 0, so the same instruction leaves both caches off.

**Why Vigilante 8 and Star Wars differ.** Both games turn their caches on
themselves (ending at CCR `0x929`) a few thousand instructions **before** their
heap call. Dave Mirra, Suzuki and F1 Racing Championship turn theirs on only
**after** it. Vigilante 8 also binds structurally, so it never runs the
second search. Star Wars has no late route.

**Top fix (F1).** Run the two image searches at the heap call inside a
guarded cached scope when the game's CCR reads exactly 0. This is the same
guard-and-restore machinery S1 and the standalone's cached finder already use,
admitted for one more CCR state. Expected: Dave Mirra's COLD 40 drops from
18 s to about 1.5 to 2.2 s, **saving about 16 s per launch on both
pressings** [estimate]. Only the reader stage changes. It supersedes S4 as
the first change; S4 adds only about 0.5 to 0.8 s after it.

## 2. Code path [code]

1. The owner's IP.BIN bootstrap 2 runs at `8C00E000`. Before it jumps to the
   executable entry `AC010000` it calls a routine at `8C00E0D0` that writes
   **CCR = 0**. The same bootstrap bytes (`a5d7a366…`) are on Dave Mirra PAL
   and US, Vigilante 8, Suzuki PAL and US, and F1 Racing Championship. Star
   Wars' bootstrap (`7ea4cb84…`) has the same routine. [program:
   `outputs/bootstrap2.txt`]
2. K-UI's trampoline at the entry reaches the relay `kui_retail_game_resume`.
   It saves the entry CCR in r9 (`src/loader/retail_stage.S:338`), runs the
   relay (including the zero-tail check) at `0x908` (`:356`, `:435`), then
   writes `r9 | 0x808` (`:387`, `:434`) and jumps to the game. With r9 = 0,
   both caches stay off.
3. The game's entry at `8C010018` writes CCR = (CCR & `0x89AF`) | `0x800`.
   With CCR reading 0 this is `0x800`: it invalidates the instruction cache
   and leaves both caches off. [program: the instruction; the model shows
   `0x909` there only because of its constant CCR read,
   `outputs/model-ccr.txt`]
4. Dave Mirra reaches its heap-initializer call `8C045F40` at model step
   2,737,404. Its cache enable `0x105` at `AC044ADE` comes at step 2,756,211,
   after the call. Its other write before that, at `8C0459B6`, only ORs in
   `0x800`. [program: `outputs/model-ccr.txt`]
5. The heap hook (`src/loader/vmu_maple_observe_boot.S`) masks SR (BL,
   IMASK 15), calls the original initializer, and jumps to the stage
   installer on the stage stack. It never touches CCR. The stage runs with
   the game's CCR 0 and the game stays suspended until the stage returns.
6. In the stage (`src/loader/vmu_native_passive_stage.inc:575`), the
   "RELOCATING PASSIVE MAPLE WORKER" screen draws COLD 32 to 37, then
   `native_dual_reader_bind` (`:769-781`) enters the SDK route bind:
   - `src/loader/vmu_native_sdk_sci_route_stage.inc:83` draws "COLD 40 SDK
     ROUTE BIND BEGIN";
   - `:136` `kui_native_sdk_sci_route_admit` returns 0 (an unknown program);
   - `:145` `kui_native_sdk_sci_route_discover`
     (`src/core/native_sdk_sci_route.c:141-268`) runs **search 1**: the
     vector-prefix scan (`:157`), the early family's stub scan and three
     halfword initializer scans (`native_sdk_sci_family.inc:293, 312, 322,
     333`), which together are 5 whole-image scans. It then refuses (-1),
     because the live table is not filled yet in a late program;
   - `:153` `kui_native_sdk_sci_late_waits` admits the late row, and
     `native_sdk_sci_route_wait` (`:69-78`) calls
     `kui_native_sdk_sci_family_find` (`src/core/native_sdk_sci_family.c`)
     for **search 2**: the vector scan (`:34`), the stub scan and one
     reviewed initializer scan, 3 more whole-image scans. It then draws
     "SDK SCI ROUTE WAITS / LEVEL 0" (`:77`) and, back in the bind, "COLD 41
     SDK ROUTE WAITS" (`:159`).
7. `retail_display_line` writes straight into VRAM
   (`src/loader/retail_display.c:148`), so each line shows on the next video
   frame. The video shows COLD 40 from frame 33 to frame 50, with no COLD 41
   or later line, then black at 51 [console]. The 18 s therefore falls
   between `:83` and `:77`, which is the two searches. The game cannot be
   loading behind the screen, because it is suspended inside its own heap
   call until the stage returns [code, inference].

## 3. Time accounting

### 3.1 Host counts [count]

`scripts/c40_counts.c` compiles the stage's own search files with the
delivered flags: the discovery has the two early shapes; the finder is a
separate stage source without them (S4 spec 5.2). It runs them on each
original executable with the live read answering 0, as for the unfilled
table at a late heap call. gcov counts every loop pass
(`outputs/counts-*.txt`). Each loop's per-pass cost on its common
(no-match) path was read from the linked stage (`outputs/loops.txt`).

| Program | What runs at COLD 40 | Instructions | Data reads | Writes |
|---|---|---:|---:|---:|
| Dave Mirra PAL (206) | discovery 5 scans + finder 3 scans | 254.3 M | 50.1 M | 0.93 M |
| Dave Mirra US (207) | same | 257.2 M | 50.7 M | 0.94 M |
| Suzuki PAL / US (1284/1285) | same, 1.03 MB image | 70.8 M | 13.9 M | 0.26 M |
| F1 Racing Championship (425) | discovery + finder, vector family (2 scans each) | 69.7 M | 14.5 M | 0.52 M |
| Vigilante 8 (1399) | discovery 5 scans (binds; no finder) | 146.2 M | 25.5 M | 0 |
| Star Wars (1232) | discovery, vector family (2 scans) | 59.8 M | 10.1 M | 0 |

For Dave Mirra PAL, the finder alone is 94.7 M instructions and 22.3 M reads.
The finder's per-pass cost is higher than the discovery's because it reloads
its bounds from the stack each pass.

### 3.2 Seconds under each cache state [estimate]

The CPU runs at 200 MHz. Cached: 0.7 to 1 instruction per cycle, plus 30 to
60 cycles per 32-byte line of the image. Operand cache off: add R per data
read, where R is 15 to 30 cycles. Both caches off: also add one uncached
32-bit fetch per two instructions, costed at R.
(`scripts/bounds_c40.py`, `outputs/bounds.txt`.)

| Program | Caches on | Operand cache off only | Both off | Console |
|---|---:|---:|---:|---:|
| Dave Mirra PAL | 1.41–2.09 s | 5.1–9.4 s | **14.6–28.5 s** | **18 s** |
| Dave Mirra US | 1.43–2.12 s | 5.1–9.5 s | **14.8–28.8 s** | **18 s** |
| Suzuki PAL / US | 0.39–0.58 s | 1.4–2.6 s | 4.1–7.9 s | not timed |
| F1 Racing Championship | 0.39–0.58 s | 1.5–2.7 s | 4.1–7.9 s | not timed |
| Vigilante 8 (caches on at its call) | **0.81–1.20 s** | 2.6–4.9 s | 8.1–15.8 s | **≤ 1 s** |
| Star Wars (caches on at its call) | **0.33–0.50 s** | 1.1–1.9 s | 3.3–6.4 s | **not on any frame** |

Only "both off" reaches the console's 18 s for Dave Mirra. "Operand cache
off only" (the relay's state) cannot reach it, even at R = 30. Vigilante 8's
≤ 1 s rules out its uncached columns and agrees with its model CCR `0x929`.

### 3.3 Calibration against the console [estimate]

The zero-tail check runs in the relay with the instruction cache on and the
operand cache off. It measured 3 to 4 s (S1 baseline M3 − M2) for the round
3 diagnosis's 132.7 M instructions, 27.97 M reads and 3.71 M writes on
program 206. That gives R ≈ 13.5 to 22 cycles per uncached read. Fitting
Dave Mirra's 17 to 19 s with that R gives **9 to 12 cycles per uncached
instruction fetch**, about one uncached bus read per 2-byte instruction pair.
That is the expected order for an SH-4 with the instruction cache off. With
the same fit, the 18 s splits into about **10.2 to 11.7 s for the discovery
and 6.6 to 7.5 s for the finder**.

## 4. Why the earlier estimates missed it [code, inference]

- The model's CCR read is a constant `0x909`
  (`docs/evidence/cdda-f1-study-2026-12-11/emu.c:86`, carried into
  `make_emu_late.py` and `make_emu_sound.py`). Every read-modify-write of
  CCR therefore looks like "both caches on" in `ccr_writes`. Bootstrap 2's
  `CCR = 0` is never modelled, because the model starts at the executable.
- The round 3 diagnosis (`diagnosis.md:280-287`, 1.3 to 2.3 s) and the S4
  spec (1.04 to 1.78 s cached, S4 saving 0.39 to 0.64 s) both used the
  cached column above. Their counts are right; the cache state is wrong.
- The zero-tail check's uncached cost was measured and modelled (S1), but
  only for the relay's state, where the instruction cache is on. No document
  asked what CCR the game had at the heap call on the console.
- For every row of `docs/evidence/cdda-f1-later-round-3-spec/outputs/late-points.jsonl`
  (F1 Racing Championship, Suzuki PAL and US, Dave Mirra PAL and US, and the
  other late rows there), the only CCR write before the heap call is the
  entry's read-modify-write at step 12. So **every late-route program runs
  COLD 40 with both caches off** [program, inference].

## 5. Why Vigilante 8 and Star Wars differ [program, console]

- **Vigilante 8** (`outputs/model-ccr.txt`): before its heap call at step
  2,649,121 it writes `0x105` (step 2,640,932) and `0x121` (2,649,080), then
  `0x929` at `8C05BAAC` (2,649,106). Its caches are on at the call. It binds
  structurally, so only the discovery runs: 0.8 to 1.2 s cached, against ≤ 1
  s on the video.
- **Star Wars**: it writes `0x105`, then `0x125`, then `0x929` at `8C0C086E`
  (step 4,391,460), before its heap call at 4,391,475. Its caches are on.
  It has no late route, and the vector-family discovery is 0.3 to 0.5 s
  cached. On the video the whole heap stage passes between two frames.
- **Dave Mirra**: its caches are off at the call, the route is late (both
  searches run), and its image is the largest of the late rows (3.7 MB, with
  the early family's three halfword shapes). That combination gives the 18 s.

## 6. Fix candidates

Savings are for one Dave Mirra launch [estimate]. Suzuki and F1 Racing
Championship would gain the same way, from 4 to 8 s down to about 0.5 s,
but their COLD 40 has not been timed.

| | Change | Saving | Module | Risk | Relation to S4 |
|---|---|---|---|---|---|
| **F1** | A guarded cached scope around the two searches at the heap call, admitted only when CCR reads exactly 0. | **≈ 16 s** (18 s → 1.5–2.2 s, both pressings) | reader stage only | moderate: a new admitted CCR state for existing machinery | supersedes S4 as the first change; S4 after F1 adds 0.5–0.8 s |
| F2 | S4 as specified (reuse the discovery's family result, drop the finder). | 6.6–7.5 s (18 s → about 10.5–11.5 s) | reader stage only | low; spec already written | it is S4 |
| F1+S4 | both, one behaviour change per commit and per console round | ≈ 16.5–17 s (18 s → 0.9–1.4 s) | reader stage | as F1, then S4 | combined, F1 first |
| F3 | K-UI resolves the roles before launch and passes offsets for the stage to prove in place. | up to ≈ 17.5 s | K-UI and reader stage | high: a new hand-off mechanism | supersedes S4 |
| F4 | Make the shared scans cheaper: inline `_u32`, aligned word loads, one pass for the three halfword shapes. | perhaps 30–50 % of the 18 s; not counted | shared core used by every native route | wide: every route's admission code | independent |
| F5 | Do the proofs in the relay (instruction cache on) and reuse them at the heap call. | ≈ 9–13 s (the relay runs them with only the operand cache off: 5–9 s) | relay and stage | conflicts with the rule that a proof is not reused across restoration | supersedes S4 |

### F1 details

- **Existing machinery.** `src/loader/native_proof_cache_scope.inc` is S1's
  guarded scope. Its guard admits CCR reading `0x100`, then enables `0x909`
  through P2, purges, and restores. `src/loader/native_sdk_cache_scope.inc`
  holds `kui_native_stage_cached_sdk_family`, the standalone relay's cached
  finder with the same guard and a bounded 16-byte output. It is enabled by
  `KUI_NATIVE_COLD_SDK_CACHE` (`src/loader/native_cold_cache_policy.h:15`)
  only for the standalone structural reader. The heap-call bind in
  `vmu_native_sdk_sci_route_stage.inc` calls both searches uncached.
- **What F1 adds.** A guard that admits CCR reading exactly `0x000` at the
  heap-call stage. It must leave every other value unchanged and call the
  original leaf: Vigilante 8's and Star Wars' `0x121` (`0x929` reads that
  way) must not enter, because enabling `0x909` would turn off their
  operand-cache RAM area. Then: enable `0x909` from P2, run the pure search,
  purge the operand cache, and write back the entry CCR `| 0x808` (both
  invalidates), as the relay's own exit does (`retail_stage.S:387, 434`).
  This exit matters: the game later enables its caches with `0x105` at
  `AC044ADE`, which carries no instruction-cache invalidate, so it must find
  no stale stage lines.
- **Design point for the spec.** The discovery takes a live-read callback.
  The existing scope's contract keeps live slots outside. The spec must
  either cache only the image-scan part, or show that the live read reads
  only RAM, which the scope's entry invalidation makes coherent while BL is
  set and the game is suspended.
- **Scope.** The reader stage of the CD music reader (and any reader that
  shares this heap-call bind). K-UI is unchanged.

## 7. The single settling measurement (for the owner to decide; not requested)

One build of F1 whose COLD 40 line also prints the CCR it read, e.g. "COLD 40
SDK ROUTE BIND BEGIN CCR 00000000". One launch per game:

- **Dave Mirra PAL** (target). Prediction: the line shows `00000000` and COLD
  40 to black takes about 2 to 3 s (against 18 s on the 14 December
  baseline video, so no new baseline run is needed).
- **Vigilante 8** (control): its CCR read must show `00000121`, so the guard
  leaves it alone; COLD 40 must stay at ≤ 1 s and the game must start as
  before. This control shows that the new guard admits only the
  caches-off state.

If the owner wants the cause confirmed before any fix, the same CCR print
without F1, on Dave Mirra alone, settles it. A reading of `00000000` confirms
the cause; `00000100` or `00000121` would refute it.

## 8. Not measured

- The CCR at the heap call has never been read on the console. Both-caches-off
  is shown from the original code (bootstrap 2, the relay, the game's own
  writes) and fits the 18 s, but no console line has printed it.
- The uncached fetch and read costs are assumed (R = 15 to 30) and
  calibrated against one other console phase. They were not measured
  directly.
- Suzuki and F1 Racing Championship's COLD 40 time was never timed.
- How long the stage takes between the bind's return and the black screen
  (≤ 1 s on the video, not split).
- No video exists with CD music Off for these games.
- The video marks have ±1 s resolution.
- F1's purge cost and stack fit are not counted (expected to be small; the
  spec must count them).

## 9. Next step: recommended effort

- Write the F1 spec: **high effort**. It extends accepted guarded-scope
  machinery to one more CCR state and call site.
- Build from that spec: high effort.
- Recording the console result: medium effort.

## Files

- `scripts/c40_counts.c`, `scripts/c40_run.sh`: the host counts.
  `REPO=<checkout> CORPUS=<corpus> scripts/c40_run.sh <work> "206 3712448 f"
  "207 3755200 f" "1399 3400128" "1232 3681216"`, and
  `"1284 1033152 f" "1285 1032768 f" "425 2064580 f"`.
- `scripts/feed.py`: a copy of the round 3 diagnosis's `feed.py`.
  `scripts/feedfile.py` pipes one file to the start-up model. Both are run
  with `python3 -I` and open game files only for reading.
- `scripts/boot2.py`: bootstrap 2 digest, CCR=0 routine and entry
  (`outputs/bootstrap2.txt`).
- `scripts/bounds_c40.py`: the arithmetic in section 3
  (`outputs/bounds.txt`).
- `outputs/loops.txt`: per-pass costs from the linked stage.
- `outputs/model-ccr.txt`: CCR writes and heap-call steps from the start-up
  model (`docs/evidence/cdda-f1-later-round-3-spec/make_emu_late.py` output,
  run with `EMU_LATE=1` up to the heap call).

No game executable, disc data or save is in this folder. The outputs hold
only counts, digests, addresses and step numbers.
