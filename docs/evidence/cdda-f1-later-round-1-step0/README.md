<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: step 0 of the F-1 later kinds round 1 build (14 December 2026)

The rest of F-1's host review of a row, on the start-up model's memory,
before commit 1 ([the round 1 spec](../../cdda-f1-later-round-1-spec.md),
section 5, step 0; [F-1's spec](../../cdda-f1-pool-table.md), 5.2). Host
work only: no build for the console, no console run. This folder holds
scripts, addresses, flags, sizes and hashes. It holds no program bytes,
disc data, trace lines, memory dumps or saves.

## The question

The spec's study ran F-1's step 1 (the call), step 3 from the F-1
study's run, and most of step 2 (the replay over the prefix, the release
head, the lease's place, the stack rule with the reserve, the coherence
check, K-UI's admission). Do the rest hold for the four zero-tail
programs, Vigilante 8: Second Offense (PAL 1399, US 1400) and Star Wars
Demolition (PAL 1232, US 1233): step 2's budget plan, step 3 again with
this reader's switches (over the prefix), step 4 (the lease transaction
through the game's own allocator) and step 5 (the five live
comparisons)?

## The answer

**Every check passes for all four programs. The stop rule does not
fire.** [program] [count]

| Check | 1399 V8 (PAL) | 1400 V8 (US) | 1232 SW (PAL) | 1233 SW (US) |
|---|---|---|---|---|
| The record (the prototype's, `outputs/step0.txt`) | `f01b1d33…` | `c815e026…` | `77d6f4a2…` | `0d92cbb9…` |
| At the initializer's entry: model step; R4, R5, PR, SP (none marked) | 2,649,123; `8C34E1C0`, `00CADE40`, `8C05BACE`, `8CFFFF8C` | 2,649,123; `8C34DEA0`, `00CAE160`, `8C05BACE`, `8CFFFF90` | 4,391,477; `8C392BC0`, `00C69440`, `8C0C0890`, `8CFFFF78` | 4,391,605; `8C392F80`, `00C69080`, `8C0C0C30`, `8CFFFF78` |
| 2. The selection takes the prefix; the replay over it; entry phases; release head; placement (stage end `8CED6388`) | 3,400,128 of 3,531,172; all pass | 3,399,328 of 3,530,372; all pass | 3,681,216 of 3,812,260; all pass | 3,682,176 of 3,813,220; all pass |
| 2. The stack rule: today's owner rule / the reserve | refuses / passes | refuses / passes | refuses / passes | refuses / passes |
| 2. The coherence check | passes (driver 2: returns at once, cached lock) | the same | passes (driver 1: the check runs) | the same |
| 2. The budget plan | the empty plan (DIRECT32: metadata and slot hold) | the same | the empty plan (syMalloc 2.01) | the same |
| 3. The SCI route admission at the call, over the prefix | admitted (1, structurally); VBR `8C00F400` | the same | the same | the same |
| 3. The interrupt table before the call | table copy (VBR+0x600) and ERI slot (VBR+0x25C) each written once | the same | the same | the same |
| 4. The lease: F-1's 11 checks through the game's own allocator | 11 of 11; code unchanged at the return and after each call; lease `8C34E1C0` to `8C3951E0`, payload `8C34E1E0`; placeholder `8C395200`, 0xC66E00 bytes, released | 11 of 11; lease `8C34DEA0` to `8C394EC0`; placeholder `8C394EE0`, 0xC67120 | 11 of 11; lease `8C392BC0` to `8C3D9BE0`; placeholder `8C3D9C00`, 0xC22400 | 11 of 11; lease `8C392F80` to `8C3D9FA0`; placeholder `8C3D9FC0`, 0xC22040 |
| 4. Writes into the stage window `[0CE00000, 0CFF0000)` and the low reader area `[0C004000, 0C008000)`, from the start to the end of the three calls | none, none | none, none | none, none | none, none |
| 5. The five live comparisons, at the return and after the three calls | 5 of 5, both (code span 0x268) | 5 of 5, both | 5 of 5, both (code span 0x270) | 5 of 5, both |

In lease_at_return's line, `owner_stack` is the installer's whole stack
condition (today's rule or the reserve); `owner_stack_today` and
`reserve_stack` give its two terms. The model's values at the entry are
the rows' (spec 3.4) and the records'.

## The tools

Built from the spec's prototype tree (`80513522` by `git archive`, with
`../cdda-f1-later-round-1-spec/proto.patch`) with the CD music reader's
stage defines and the prototype's switch: `stage_defs_host.txt` is round
4's step-0 file (the `-D` flags of `36dda6dc085a`'s stage compile) with
`-DKUI_NATIVE_ZERO_TAIL=1` added.

| File | What it is |
|---|---|
| `stage_check.c` | Round 4's step-0 `stage_check.c` (F-1's `proto/stage_replay.c` with the reader's pd 1.07 arms), taught the prototype's selection (spec 3.6) and the reserve (3.7). With `STAGE_REPLAY_LIVE`, the five live comparisons |
| `lease_at_return.c` | Round 4's step-0 `lease_at_return.c`, taught the selection and the reserve |
| `route_at_call.c` | The F-1 study's `route_at_call.c`, taught the selection: the image and its digest are the prefix the record names, as the relay cuts `exec_bytes` before its hooks |
| `stage_defs_host.txt` | Above |
| `run.sh` | Builds the trees, the records and the tools, runs the model and the checks; removes the dumps |

Taking the zero tail and family 5 into the tools was within the spec's
hour: the selection is the prototype's `native_zero_tail_select()`
condition and the reserve its installer term; families 3 and 5 were
already in round 4's tools (the budget plan, the code spans).

**The records** are the prototype's: the spec's `dump_records.sh` with
the host-only bit-26 copy of `36dda6dc085a` (`module_bit26.py`,
`bd264550…`). Their SHA-256 values equal the spec's (first lines of
`outputs/step0.txt`).

**The memory** is the spec's `run_models.sh` model (`emu_r3s`, generated
source `8d184260…`, the same hardware words, no waits, skips or file
stand-ins), dumped at the initializer's entry, at the start-up call's
return, and after each of the stage's three calls (`EMU_DUMP`,
`EMU_CALL`), as F-1 and round 4 made their dumps.

## Running it again

From the repository root, with `B` the bundle's folder (the one with
`library.json` and `games/`) and `S` a scratch folder outside the
repository:

    B2_CORPUS=$B bash docs/evidence/cdda-f1-later-round-1-step0/run.sh $S

About half a minute. The scratch folder keeps the trees and the records;
the memory dumps are removed after each program.

## Limits

- Every value is from the computer, on the owner's programs. None is a
  console result.
- The model is not a console (F-1's README, Limits). The stage's own SH
  code was not executed: its checks ran as host builds of its source
  with the prototype applied.
- The stack rule is the owner rule or the reserve; the stage tries its
  game window first, which the four's stacks are not in.
- **Not run:** F-1's controls of the tools (round 4 ran them on its own
  programs). This spec's step 0 does not name them, and by the owner's
  standing request of 5 December no more was run. The selection's own
  refusals are commit 1's host cases.
- What the four do after the three calls is the spec's 3.8 and its
  limits (section 10), not this check's.
