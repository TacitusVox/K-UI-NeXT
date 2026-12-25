<!-- SPDX-License-Identifier: GPL-3.0-only -->
# F-1 later kinds round 2b: the independent read

Written 15 December 2026 (CST). The one independent read that
[the spec](../../cdda-f1-later-round-2b-spec.md) (section 5) names, of
the round's two source commits:

- `18320d3c` the CD music reader's side (stage, worker, handler, entry,
  report row, recipe flag `TOY_HEAP_DIRECT`);
- `9d30e915` K-UI's side (rows, Roadsters' routine proof, the withdraw
  value and the launch check).

Each diff was read against its own parent and against the code it
touches, and against the spec and its amendment
([`../cdda-f1-later-round-2b-amend/`](../cdda-f1-later-round-2b-amend/README.md)).
The builder's conclusions were not taken as given.

**What this read did.** Read the source; disassembled, in place and
read-only, the three supplied originals (1018, 1019, 169) with a stock
SH-4 `objdump` run from outside the game folders, to check the code
the handler's replay and the stage's proofs rely on. Sizes and SHA-256
were taken of the same three files. No build, no host test run, no
module rebuilt, no source changed. Console behaviour is not
established by anything here.

**Verdict.** No high or medium finding. Five low findings, none of
which would make a console launch misbehave as the round is delivered.
The handler's DIRECT32 replay, the step 2 and step 3a changes, the
block's fill and lifetime, the entry word and K-UI's admission all match
the spec and the games' own code as read.

## Findings

| # | Class | Where | Finding |
|---|---|---|---|
| L1 | low | `src/loader/native_heap_restart_worker.inc:158`, `src/loader/vmu_native_passive.c:658` | The release check's walk-free admission and the poll-style lease check now cover two DIRECT32 programs. |
| L2 | low | `src/apps/games_native_repeat.inc:72-80`; spec section 6 (line 1048) | A record stored by the new K-UI can be read by the base K-UI with the new reader. |
| L3 | low | `include/kui/native_heap_restart.h:24`; `src/loader/native_heap_restart_stage.inc:54`, `:240` | The header's `#error` names only the routine switch. The code also needs the start and call switches. |
| L4 | low | `Makefile.vmu-native-toy-suite:1449` | `NATIVE_FLAGS` carries the define to 51 objects, not only the worker and the handler. |
| L5 | low (record) | `docs/evidence/cdda-f1-later-round-2b/outputs/check3-heap-commit*.txt` | The TAIL32 replay through the new handler is exercised by the call, start and routine tests only, not by UT's level-change cases. |

**L1. Walk-free release admission reaches DIRECT32.**
`heap_restart_free_admitted()` drops the free-list walk and the hook
scan whenever `kui_native_heap_restart_block.slot` is set (`:158`).
`lease_valid()` then uses `poll_lease_valid()` once the worker is armed
(`vmu_native_passive.c:658`). Round 3 of UT argued this for UT's TAIL32
layout, and round 2's call rows inherited it. With this round, 169 and
both Roadsters get it for the whole launch, from the first install on,
including every ordinary game free. Neither the spec nor the delivery
record mentions it.
- *Console effect:* none expected. Both changes only relax the check.
  The freed block's own checks still refuse any block that overlaps the
  lease (`native_heap_restart_free.inc`, the guard test). DIRECT32 carves
  from the pool's top, so the lease is reached last.
- *What is lost:* the walk's detection of a corrupt free list in these
  three programs. A fault the walk would have stopped as 0x30 now runs
  on.
- *Coverage:* `test_restarts` ran game allocations and frees between
  restarts on this path, on the games' own allocator and release.
- *Action:* record it, no change needed.

**L2. A stored record crosses the pair.** The stored-record key names
the reader's package (payload, memory, CRC32) and the data-word proof
text. It names no K-UI build and no DIRECT32 rule. A Roadsters or 169
record stored by the new K-UI with the new reader therefore has the same
key for the base K-UI `24e67e824a4c` with the new reader. That K-UI has
no bit 22 check, and does not list 169 as a call image, so it would admit
all three from the stored record. Section 6 says "the new reader with
the base's K-UI admits none of them". That holds only on a card where
the new K-UI has not stored these records.
- *Console effect:* none harmful. In that mixed pair the new reader binds
  its rows and follows the restarts.
- *The CONTROL pair is not affected:* it uses A1's reader, whose CRC
  differs, so the key differs.
- *The reverse is not affected:* the new K-UI with A1's reader misses the
  stored record, refuses fresh and logs the new line.
- *Action:* change the README sentence, or accept it. Mixed pairs are a
  copy mistake.

**L3. The header's guard is narrower than the code's needs.**
`native_heap_restart.h:24` asks for `KUI_NATIVE_HEAP_RESTART_ROUTINE`
only. The DIRECT32 branch of `native_restart_init_holds()` uses `holds`
(`:54`), which exists only under `KUI_NATIVE_HEAP_RESTART_START`. The
direct-row lookup (`:240`) sits inside the `KUI_NATIVE_HEAP_RESTART_CALL`
block.
- *Without the start switch:* the build fails to compile.
- *Without the call switch:* the build compiles without the direct rows.
  `retail_entry.S`'s new `#error` and the recipe's `TOY_HEAP_CALL=1`
  requirement then stop bit 22 from being published.
- *Console effect:* none.
- *Action:* optional tidy (name all three in the header).

**L4. The define reaches more objects than the spec says.** Spec 3.7
says `NATIVE_FLAGS` carries the define to "the worker's C and the
handler". The build's own check 10 lists 51 objects compiled with it,
including the auxiliary and front-page objects
(`native_readahead_aux.o`, `native_ra_aux_entry.o`, `toy_wire_stream.o`).
Only code under `#if KUI_NATIVE_HEAP_RESTART_DIRECT` reads the define. The
auxiliary, front page, low reader and low hook keep their byte counts
(check 9).
- *Console effect:* none.
- *Action:* correct the wording in the record. Byte identity of the
  auxiliary and front page was shown by size. A per-section comparison
  would settle it fully; this read did not run one.

**L5. Coverage of the unchanged TAIL32 path.** `UT_US` is not in the
corpus, so `test_native_heap_restart.py`'s level-change and mutation
cases are skipped at both commits. The TAIL32 replay through the new
handler (three instructions added in front of it) is exercised by
`test_native_heap_call.py`, `_start.py` and `_routine.py`. Their
restart cases passed on the `TOY_HEAP_DIRECT=1` build. Check 8 shows the
TAIL32 path's linked instructions are the base's, except for the
inserted test and the moved literal displacements. Record only.

## Points checked and found sound

**Admission (K-UI, `9d30e915`).**
- `direct_restart_row()` keys on size and SHA-256. The three rows'
  sizes and SHA-256 equal the supplied originals: 840,576 `3ef48a63…595d`,
  815,104 `6534c7c7…da56`, 1,232,256 `092239f9…1a85`.
- `kui_vmu_native_heap_reviewed_reinit()` takes DIRECT32 only for a
  listed row with routine 0 (169) (`vmu_native_heap.c:1295`). Every
  TAIL32 row keeps today's test.
- The routine proof (`:1487`) runs only where today's call proof and the
  start rows have already refused. It needs the data-word proof beside a
  rule bit (`vmu_native_resolution_cache.c:424`). That needs `dual`
  (`kui_native_exit_rules_allowed`). The disc VMU launcher passes rules
  0. So no other route, and no unlisted program, changes its answer.
- `call_discover(...,0)` answers 0 for Roadsters because its census finds
  two consumers of the slot. With the routine's own load excused it
  answers 1, and the census still refuses any aligned word naming the
  slot.
- The launch check (`games_native_cache.inc:796`) runs after `admit:`,
  for fresh and stored records. 169 meets round 2's bit 24 check first
  (it is a call image, `!plan->data`), then bit 22.

**The handler (`vmu_native_passive_hooks.S:486`, `:559-571`).**
- The replay matches each game's initializer, disassembled from the
  three originals. The first 0x36 bytes of 169's, 1018's and 1019's
  initializers have the same instruction stream, literals aside:
  - `ADD #31,R4; MOV.L copy,R3; MOV #-32,R6; MOV.L begin,R7; AND R6,R4;
    MOV.L bytes,R2`;
  - then `AND R6,R5; MOV.L R14,@-R15; …; BRA release; MOV.L @R15+,R14`.
- From +0x0C the initializer reads R2 (stored before it is set to 0),
  R3, R4, R5 and R7. R6 is read only at +0x0C. R1 is written before it
  is read. It has no JSR and no branch back into the patched first
  twelve bytes. It ends in a tail `BRA` to the release with R14
  restored in the delay slot.
- So the handler's registers are the ones the patched six instructions
  would have left:
  - R2 = the block's `bytes_cell` = the record's bytes cell, which the
    stage proved equal to the literal at +10;
  - R3 = copy cell, R7 = begin cell, R6 = −32;
  - R4 = (R9 + 31) & −32;
  - R5 = R10 in the delay slot.
- PR is `kui_native_heap_restart_direct_return` when the release runs,
  which step 3a now expects. The release's `RTS` lands there, and that
  branches to `kui_native_heap_restart_return`. Step 4 reads only heap
  words, so the release's R5 to R7 do not matter. R8 (the frame) is
  callee-saved. R15 nets to R8, because the initializer pushes and pops
  R14 itself.
- `tst r2,r2` changes T ahead of the TAIL32 path. The TAIL32 six never
  read T, so nothing depends on it.
- The `BF` reach and the literal pool were checked linked (check 8).

**Step 2 and step 3a (`native_heap_restart_worker.inc:77`, `:97`,
`:136`).**
- `(got==pr2 || got==pr3) ? pr : got` parses as intended, and a stop
  still names pr.
- `pr3 = pr` for every non-direct row, so TAIL32 rows accept exactly the
  returns they accepted before.
- The family word is compared against `l->owner` (the worker's own
  record) after the PR, pool, stack, armed, hooks, lease and stack
  checks. That is before the handler reads it and before any game code.
- Step 3a picks the return by the same word.

**Roadsters' returns and the whole start.**
- The PAL routine at `8C015670` and the US one at `8C0154F0` match
  `kui_native_heap_direct_ops` instruction for instruction. The 14th
  instruction's literal is the slot. `JMP @R3` has `ADD #4,R15` in its
  delay slot.
- Each listed return follows `JSR @R13` (PAL) or `JSR @R14` (US) with a
  `NOP`.
- The main loop (`8C0157A0` to `8C015B50`, PAL) reaches its top (the
  mode function) only through the following:
  - `8C015818` and `8C015B4E`, both with the flag nonzero;
  - `8C015822`, whose test `8C020BC0` passes 1;
  - `8C0157E6`, a `BF/S` on a register that is always 0.
- The four other references to the flag (`8C0297E8`, `8C029F8C`,
  `8C02A1FA`, and `8C02A23C`, which is a literal word) only read it.
- So the start-up return (`8C015608`), which step 2 would stop with
  0x31, is not reached after the first start, as read. As the spec says,
  this is reading, not a run.

**Stage (`native_heap_restart_stage.inc`).**
- The direct rows are looked up last, only when no UT, routine, start or
  call row matched. 169 binds as a call row. The call loop's bound is
  the new macro, and nothing else indexes the table.
- `native_direct_ok()` (`:161`) checks the items 1 to 6 of spec 3.4 in
  RAM before any patch:
  - the record's startup slot holds the low heap hook;
  - the six DIRECT32 instructions and their three cell literals;
  - the 21 instructions;
  - the five literals and the slot;
  - the pool from the cell's word;
  - the caller's load into the row's register, and the three
    `JSR @reg; NOP` returns.
- The bind writes slot to pr3, count and armed once (`:294-295`), after
  the worker's `.bss` has been zeroed (`vmu_native_passive_stage.inc`,
  the `memset` before the descriptor checks) and before arm. The KHR1
  room check uses the 48-byte size.
- The install writes the handler into the startup slot after the release
  and the exits are patched. The worker already witnesses the handler,
  not the low heap hook, wherever the block's slot is the record's
  startup slot (H2-A's rule, keyed on the slot, not on a row kind).
- The DIRECT32 branch of the initializer check fires for a DIRECT32
  record only. No existing UT, H1 or H2-A row is DIRECT32 (each would
  have failed the old six-word test).

**Block lifetime, re-entrancy, further starts.**
- The worker writes only `armed` (step 2 sets it, step 3a clears it) and
  `count` (step 8). Step 4 requires `armed == 0`.
- IMASK 15 holds from entry to step 9. Neither DIRECT32's initializer
  nor its release lowers it: they restore the SR they saved.
- A third or later start repeats the same path and adds one to the
  count. A stop names the step and freezes the count.
- A launch with no row leaves the block zero, so it has no report row
  and no handler.

**The report row (`toy_suite_report_save.inc:465`).**
- The row is bounded by `toy_report_short` against the 1,024-byte file.
- The A1 console reports for the same suite use 582 to 593 bytes before
  `END REPORT` (`docs/evidence/cdda-disc-check-a1/console-2026-12-15/STREAM.TXT`).
  So the roughly 10-byte row cannot push out the rows after it.

**Entry word and switch.**
- `retail_entry.S` puts the new branch first, behind an `#error` for the
  six base switches. The word is `0x3FF` plus bits 22 to 31, that is
  `0xFFC003FF`.
- Bit 22 is not in `KUI_NATIVE_EXIT_RULE_KUI_BITS` (`0x3FF`), so K-UI
  cannot read it as an exit family.
- Switched off, the reader's bytes equal A1's, and the three K-UI
  objects' preprocessed sources equal the base's (check 2). The other
  readers keep their bytes (check 5).
- In K-UI, `Makefile.dc` sets the define on the three named objects
  only. `_ALLOWED=1` is set on `games_retail.o` only.

**Room.** Stage +1,040 bytes (stop +2 KiB), worker +64 (stop +192), K-UI
code +1,472 with `.init` kept at `8C220000` (check 9). Within the stop
rules.

## Not covered by this read

- No host test and no build was run here. The builder's outputs were
  read, not reproduced.
- Roadsters' restart and 169's second call are not reached by the
  start-up model. The stack at those calls, and whether step 2's window
  admits them, are inferred (spec 3.1), not shown.
- The branch head this file is committed on also carries the S1 and S2
  merges. They change `vmu_native_heap.c` and
  `vmu_native_passive_stage.inc` in the zero-tail code only. Their
  interaction with this round was not read, and the round's delivered
  modules were built from `9d30e915`, without them.
