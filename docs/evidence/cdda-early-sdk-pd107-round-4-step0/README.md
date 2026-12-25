<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: step 0 of the pd 1.07 round 4 build (14 December 2026)

F-1's host review of a row, on the start-up model's memory, before
commit 1 ([the round 4 spec](../../cdda-early-sdk-pd107-round-4-spec.md),
section 5, step 0; [F-1's spec](../../cdda-f1-pool-table.md), 5.2). Host
work only: no build for the console, no console run. This folder holds
scripts, addresses, flags, sizes and hashes. It holds no program bytes,
disc data, trace lines, memory dumps or saves.

## The question

F-1 adds a row only when five checks hold on the computer. The spec's
study ran the first, the call (the model's call equals the record in the
base run and six seeds, unmarked). Do checks 2 to 5 hold for Godzilla
Generations (502), whose call reaches the hook through a tail jump, and
for Monaco Grand Prix Racing Simulation 2 (J, 753), whose row is new?

## The answer

**All four checks pass for both programs. The stop rule does not fire.**
[program] [count]

| Check | 502 Godzilla Generations | 753 Monaco GP Racing Simulation 2 (J) |
|---|---|---|
| The record (the prototype's) | `1b872102…48361444` | `943ba477…21be17561` |
| 2. Replay; entry phases; release head (1.01's `0x6503`); placement against the stage end `8CED6388`; stack rule; budget plan | all pass; pool `8C3BE080`+0xC41FA0; empty plan (1.01); not a tail call | all pass; pool `8C4A2880`+0xB5D7A0; empty plan; not a tail call |
| 2. The coherence check | passes; returns at once for driver family 5 (the lock keeps its cached pointer, as for families 2 and 4) | the same |
| 2. K-UI's admission for the packaged reader `36dda6dc085a` | admitted as the combined reader | admitted as the combined reader |
| 3. The start order: the stage's SCI route admission on the model's memory at the initializer's entry | admitted (1, structurally); VBR `8C00F400`; the table copy and the ERI slot each written once before the call | admitted (1, structurally); the same VBR; the same writes |
| 4. The lease: F-1's 11 checks through the game's own allocator | 11 of 11; the allocator's code unchanged at the return and after each call; lease `8C3BE080` to `8C4050A0`, payload `8C3BE0A0`; placeholder `8C4050C0`, 0xBFAF60 bytes, released | 11 of 11; code unchanged; lease `8C4A2880` to `8C4E98A0`, payload `8C4A28A0`; placeholder `8C4E98C0`, 0xB16760 bytes, released |
| 4. Writes into the stage window `[0CE00000, 0CFF0000)` and the low reader area `[0C004000, 0C008000)`, from the start to the end of the three calls | none, none | none, none |
| 5. The five live comparisons, at the return and after the three calls | 5 of 5, both times | 5 of 5, both times |

At the initializer's entry the model gives R4 `8C3BE060`, R5 `00C41FA0`,
PR `8C010222`, SP `8C00F3B8` (502) and R4 `8C4A2860`, R5 `00B5D7A0`, PR
`8C0F4820`, SP `8C00F3B4` (753), none marked: the records' values. The
full output is `outputs/step0.txt`.

**Controls of the tools,** on 502, as F-1's: the pool 32 bytes short
refuses `bottom_fresh`; one changed byte in the allocator's live code
refuses the live comparison and the lease tool's code test; the record
with one bit changed, and the record on 753's program, refuse the
replay; a stack at `8C7FF000` refuses the stack rule; a stage end moved
above the pool's begin refuses the placement. F-1's wrapper-shift
control is not run: the coherence check returns at once for family 5,
so it cannot show anything.

## The tools

Built from `98e7183e` (`git archive`) with the CD music reader
`36dda6dc085a`'s stage defines: `stage_defs_host.txt`, the `-D` flags of
that reader's stage compile of `src/core/vmu_native_resolution_cache.c`
(check 1's rebuild at `98e7183e`, which equals its recorded bytes),
without the build ID and the seven defines that name linked files.
`KUI_NATIVE_PD107=1` and `KUI_NATIVE_PD107_RAM_END=1` are among them.

| File | What it is |
|---|---|
| `stage_check.c` | F-1's `proto/stage_replay.c` with the pd 1.07 arms the reader's stage has at `98e7183e`: the entry phases (release at 2 mod 4 for 1.01), 1.01's release head (`0x6503`), the pool at R4 + 32 for the placement and the stack rule, 1.01's empty budget plan, 1.01's code span (0x268 bytes), pd 1.07's submit window and its two `MOV.W` literals. With `STAGE_REPLAY_LIVE`, the five live comparisons |
| `lease_at_return.c` | F-1's `lease_at_return.c`, with the heap and the call from K-UI's record as the stage replays it (the reader does not scan for 1.01 itself), the pool at R4 + 32, the placement first, the stack rule on that pool, and the installer's allocator-code test at the return and after each call (reported beside the 11). `POOL_SHORT` is the tool's control |
| F-1's `route_at_call.c` | Unchanged: `src/core/native_sdk_sci_route.c` on the model's memory at the initializer's entry |
| F-1's `proto/admits.c` | Unchanged, compiled with K-UI `98e7183e1f40`'s `games_retail.o` switches (`kui_games_retail_defs.txt`, from its compile line) |
| `run.sh` | Builds the trees, the records and the tools, runs the model and the checks, then the controls; removes the dumps |

Taking family 5 and syMalloc 1.01 into F-1's tools was within the
spec's hour: every change mirrors a pd 1.07 arm of the stage source at
`98e7183e` (named in each file's head).

**The records** are the prototype's: the spec's `make_r4_proto.py` on
`98e7183e`, through round 3's `route426.c` with the packaged reader's
bytes, as the spec's `stage_replay.sh` writes them. Their SHA-256 values
equal the spec's (`outputs/step0.txt`, first lines).

**The memory** is the spec's `step0-run.sh` model (round 3's step-0
model, `emu_r3s`, with the CART study's fixed hardware answers, each
game's waits skipped and its file system's stand-ins), dumped at the
initializer's entry, at the call's return, and after each of the stage's
three calls (`EMU_DUMP`, `EMU_CALL`), as F-1 made its dumps.

## Running it again

From the repository root, with `B` the bundle's folder (the one with
`library.json` and `games/`) and `S` a scratch folder outside the
repository:

    B2_CORPUS=$B bash docs/evidence/cdda-early-sdk-pd107-round-4-step0/run.sh $S

About two minutes. The scratch folder keeps the trees and the records;
the memory dumps are removed at the end.

## Limits

- Every value is from the computer, on the owner's programs. None is a
  console result.
- The model is not a console (F-1's README, Limits). The stage's own SH
  code was not executed: its checks ran as host builds of its source.
- The stack rule is the owner rule; the stage tries its game window
  first. Both stacks pass the owner rule, so the game window was not
  evaluated.
- The live comparisons ran on the memory at the return and after the
  three calls; on a console the stage makes them after it arms its
  worker, later in the same installation.
- What either game does after the three calls is the spec's 3.8 and its
  limits (section 10), not this check's.
