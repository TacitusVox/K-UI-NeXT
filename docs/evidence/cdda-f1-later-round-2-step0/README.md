<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: step 0 of the F-1 later kinds round 2 build (14 December 2026)

F-1's host review of a row, on the start-up model's memory, before
commit 1 ([the round 2 spec](../../cdda-f1-later-round-2-spec.md),
section 5, step 0; [F-1's spec](../../cdda-f1-pool-table.md), 5.2), for
the three call-row programs: Rippin' Riders (US, 1017), Snow Surfers
(PAL, 1173) and Spec Ops II: Omega Squad (PAL, 1216). With it, the
first-submission controller-lock check that the round 1 console
diagnosis found missing from earlier rounds
([diagnosis](../cdda-f1-later-round-1/console-2026-12-14/diagnosis.md),
section 8). Host work only: no console run. This folder holds scripts,
addresses, flags, sizes and hashes. It holds no program bytes, disc
data, trace lines, memory dumps or saves.

## The answer

**Every check passes for all three programs. No program is refused and
the lock check does not answer POINTER: it answers STATE (-4) for all
three, as expected where the model makes no submission.** [program]
[count] (`outputs/step0.txt`)

| Check | 1017 Rippin' Riders (US) | 1173 Snow Surfers (PAL) | 1216 Spec Ops II (PAL) |
|---|---|---|---|
| The program (1ST_READ.BIN) | 1,395,392 bytes, `91526a90…` | 1,396,352, `96b6c798…` | 1,004,180, `c856462f…` |
| K-UI (the prototype tree with the bit-24 module copy) | READY; "reviewed second heap start", "second heap call"; record `fc81c21a…` | READY; the same; `77f05a19…` | READY; the same; `81a0cdf2…` |
| At the first initializer entry: step; R4, R5, PR, SP | 1,790,304; `8C1EAB20`, `00E154E0`, `8C0818C0`, `8C00F3D0` | 1,790,308; `8C1EAEE0`, `00E15120`, `8C081C00`, `8C00F3CC` | 7,248,853; `8C54FCA0`, `00AB0360`, `8C04F224`, `8C00F37C` |
| 2. Replay, entry phases, release head, placement, stack rule, coherence, budget plan | all pass; the empty plan | the same | the same |
| The call row's facts on the memory (spec 3.5, item 3) and `native_call_ok()` | both slots the row's; the second slot holds the initializer; the handler's window and cells; the long load of the second slot; true | the same; true | the same (R0, no gap); true |
| 4. The lease, F-1's 11 checks through the game's own allocator | 11 of 11; lease `8C1EAB20` to `8C231B40` | 11 of 11; `8C1EAEE0` to `8C231F00` | 11 of 11; `8C54FCA0` to `8C596CC0` |
| Writes into the stage window and the low reader area | none, none | none, none | none, none |
| 5. The five live comparisons, at the return and after the three calls | 5 of 5, both | 5 of 5, both | 5 of 5, both |
| The second entry (Spec Ops II only, EMU_LEASE2): PR, R4/R5, SP | | | `8C04F3D4` (the row's return), the record's pool, `8C00F39C` in the owner window |
| The lock check after the Maple initializer call: lock word, manager cell, answer | `AC11284C` matches the family; `8C1B89FC` matches; STATE (-4) | `AC112C0C`; `8C1B8DBC`; STATE (-4) | `AC0C93BC`; `8C4ED0D0`; STATE (-4) |

## How it was run

`run.sh`, from a clean worktree at `faa610f550af` with the round 2
spec's `proto.patch` applied (`20f9bccb…`):
- the tools: round 1's step-0 `stage_check.c` and `lease_at_return.c`,
  the round 1 diagnosis's `lockcheck.c`, and this folder's
  `call_at_entry.c` (the call row's facts and the delivered
  `native_call_ok()` on the dumped memory; it links `src/core/data.c`
  besides the files the spec names);
- the records by round 1's `dump_records.sh` harness with the round 2
  K-UI switches, and the host-only bit-24 copy of reader
  `005d600b1889` (`af98f233…`, the spec's `module_bit24.py`);
- the model: round 1's `emu_r3s` (generated source `8d184260…`), and
  for Spec Ops II's second entry the spec's `emu_r2` with
  `EMU_LEASE2` (`3dbfa5b3…`);
- the lock check: the model's dump just after the record's Maple
  initializer call returns, then the delivered
  `kui_vmu_native_live_prepare()` (and with it
  `kui_vmu_native_runtime_check()`) with the round's record.

The owner's programs were read only through `catfile.py` with
`python3 -I` into scratch copies; the copies and the dumps were deleted.
