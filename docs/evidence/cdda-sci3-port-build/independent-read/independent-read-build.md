# Independent read of the CD music SCI3 build (C1)

22 December 2026 (CST). A read of branch `sci3cd-build` (`b40b84d9`, `66d5cf58`, `1328fc25`, `0c3dccf3`,
`81d7e9c0`, `66582b57`) and its uncommitted evidence `docs/evidence/cdda-sci3-port-build/`, against
`docs/cdda-sci3-port-spec.md` (amended 22 December, answers D1 to D9). Read-only. Nothing was committed,
pushed or edited in either checkout. Every check here is a host check or a rebuild. None is a console result.

## What was rerun here

All in a scratch worktree, removed afterwards (logs kept beside this file).

- Reader-inputs digest at each commit: `fced255e` at `77b38aaf` and `b40b84d9`; `78e66fbf` from `66d5cf58`
  on, unchanged by `1328fc25`, `0c3dccf3`, `66582b57`. The pin at `81d7e9c0` equals it. Only commit 1 moves it.
- Remote Main is still `7df0af48`, merged in `b40b84d9`.
- Build (c) at `0c3dccf3`, from the builder's `build.sh`: SHA-256 `37159ab1…09fb3b50d`, the console file's bytes.
  Payload CRC-32 recomputed from the file: `C38D0BB1`, equal to the header field. Size 373,808. The label
  `0c3dccf39d6a` appears 10 times; `78b9fec622e6` none.
- Build (a): `3d55f24f…`, the delivered standard reader. Build (b): `39fce930…`, as recorded.
- The delivered recipe at `0c3dccf3`: std `3d55f24f…` and CART `7806f089…`, both equal `reader-builds-c3.txt`.
  Fix A from its tool: `194f92e6…`.
- (a) against (b) in one worktree: `resident-legacy.elf`, `native-ra-aux.elf`, `native-worker.elf` and
  `worker.elf` are identical with their debug sections too. So the README's open item (DWARF differences)
  is the two worktrees' paths, as it guessed.
- Room from the (c) link: `.entry` 44 + `.text` 12,952 + `.vmu_sd_lease` 952 + `.rodata` 356 = 14,304 bytes;
  `.bss` ends 0x8c007860, hook stack bottom 0x8c007e80: free 1,568. Within 14,420 (stop rule 3).
- Stack walk (`stack_gate_cdda.py`) on (a) and (c): worst 212 and 196; 196 + 64 = 260 within 304.
  `depth_named.py` on (c) gives the README's figures; the claim is 32 and the release 20.
- `tests/run_sci3_cdda.sh`: SAME, 828 blocks, 814,174 lines, 83 ended at the resume; own checks 13 and 27;
  both compile checks stop with their texts.
- `make test-sci3-cdda-faults` under `make` with relative paths: 23 of 23 caught. `make test-sci3`: exit 0.
- A mutant that puts back commit 1's first form (`|| port.fault` in the token loop) differs in scenario 14
  only (`fetch 12 polled`: old `PENDING`, SCI3 `RESET`). So the comparison guards the amendment.

## Commit 1 against 5.2 and the old engine

Read line by line against `pp/cdda-new-sci_stream.i` (mode 66).

- Item 1: `kui_sci_stream_token_budget` sets `token_bounded` and 64 (`sci3.c` L955-959). No `kui_sci3_budget`
  (behind `#elif`), no `token_pending`. As the old engine (`pp` L1057-1060).
- Items 2, 3, 9: `ready_wait` (`sci3.c` L944-953) is the old `command_ready` (`pp` L1102-1111) word for word.
  The CD music `token` (L1024-1044) is the old `token` (`pp` L1066-1094) less the TEND wait after the token,
  which SCI3's byte clock covers (SCI3 spec §10 item 3). Limits 50,000 and 200,001 (L136).
- Item 4: `start` sets `position` on entry (L1096-1100); `fetch` resumes a token wait or a start wait only for
  its block (L1224-1240). The old `start` also writes `position` after CMD18; with the entry write that is
  the same value.
- Item 5: a failed start deselects, closes unless `PENDING`, returns `COMMAND` or `RESET` (L1103-1107).
- Item 6: polled kept only for a resumed token wait (L1225-1227).
- Item 7: `stop` clears `token_bounded` and bits 8 and 16 before its card work (L1416-1421).
- Item 8: `open` clears neither (L1397).
- Item 10: both `#error`s at L89-94, after `sci_stream.h` (L44) defines `KUI_TOY_SUITE_ASYNC_DEMAND`.
- Every fault scenario but 27 (6c, 8c, 14, 20b) matches in every field, the marked fields included.

## Findings

### F1. Note. Departure 1 (commit 1 amended) is within the spec, but the record should name the spec error

- **Claim.** The amendment makes the CD music form copy mode 66 after a latched fault: the token wait keeps
  counting and spending its budget with nothing clocked. That follows 5.2's rule "each item copies the old
  engine". It departs from two texts: SCI3 §10 item 10 ("every wait ends at once") and 5.2 item 3's wording
  ("each *clocked* wait byte spends one budget byte"). 6.3 listed item 10 as an allowed difference "which
  neither the card nor a caller can see". The first host run showed a caller can see it (`PENDING` against
  `RESET`). So stop rule 4 did not strictly fire (item 10 was on the list), and keeping the first form would
  also have been allowed. Copying mode 66 is the safer choice. It acts only after a latched fault, when the
  claim is dead either way.
- **Evidence.** `sci3.c` L1017-1044 (amended loop L1033-1036); diff `8feb0551..66d5cf58`; `pp/cdda-new-sci_stream.i`
  L1066-1094; `sci3-spec.md` L747 (item 10), L750-752; spec 6.3. The mutant above differs in scenario 14 only.
  Scenario 14 now matches in every field.
- **Fix.** None in code. In the record (commit 6), say the spec's 6.3 premise for §10 item 10 was wrong for
  this form, that the CD music form now keeps mode 66's behaviour after a fault on purpose, and that the
  owner may read this as a stop-rule-4 case. Add a fault to `sci3_cdda_faults.py` that puts back the first
  form, so the guard is named, in a later test commit (not needed for C1).

### F2. Note. Departure 2 (scenario 27's later calls not compared) is allowed; the latched fault is acceptable for C1 with one README line

- **Claim.** 6.3 allows §10 items 2 and 5 "which show only after a fault", and 3.3 says the later fetch must
  differ (old `OK`, SCI3 `RESET`). So "results only from there" cannot hold for those later calls, and the
  builder's split is the only consistent reading. The failing call itself is compared (`tag = 1` before
  `wait_`). SCI3's own check 27 asserts `RESET` and no clock after it. SCI3's hand-back checks are the old
  engine's (select line high, SCR, SMR, BRR, flags, module reset); only the latch is new. The same `finish`
  ran in SCI3 stage 1 and in the accepted SCI4 Standard reader. The spec states the consequence (3.3; R9),
  and the owner approved the spec. Acceptable for C1.
- **One gap in the C1 reading.** Pass rule 7 reads a failed save on SCI3 as "a failure of the lent port".
  After a latched hand-back in play, the save also fails (the loan refuses), but the cause is R9, not the
  loan. The page shows no `port.fault`.
- **Evidence.** `tests/test_sci3_cdda.c` L860-877, L1057-1066; `sci3.c` L1314-1319; spec 3.3 (the latched
  fault), 6.3, 8.1 pass rule 7, R9.
- **Fix.** In the C1 README, one line: if the music or the game stopped before the report gesture, a
  failed save is read with R9 (a latched hand-back) first, not as the lent port. No code change.

### F3. Note. Departure 3 (test fix after the pin): nothing depends on it

- **Claim.** `66582b57` changes only `tests/run_sci3_cdda.sh` and `tests/run_sci3_cdda_faults.sh`. The digest
  is `78e66fbf` at `81d7e9c0` and at `66582b57`. Build (c) rebuilt from `0c3dccf3` gives the console file's
  bytes. Under `make`, the faults now build and all 23 are caught (rerun here).
- **Evidence.** `git show 66582b57`; digests above; rebuild above.
- **Fix.** None. Commit order: the pin (5) went in before the evidence (4); the evidence commit should follow
  now, before the ZIP.

### F4. Note. Departure 4 (`h1.sh`, `readers.sh` repointed): sound

- **Claim.** Only the worktree path changed. The files they read (`reader-builds-c3.txt`, the packaged
  `2169b7ca8619` reader, `ce_compare.py`, `switches.txt`, `build_readers.sh`, `build_s.sh`) are byte-identical
  in `sci3cd` and `dfdiag`. Both scripts build in fresh worktrees at the named revisions.
- **Evidence.** `diff` of each script against `docs/evidence/cdda-deep-fighter-diag-a-build/scripts/`: L7
  (h1), L12-13 (readers). `cmp` of the inputs.
- **Fix.** None.

### F5. Note. Departure 5 (folder name): fine

- **Claim.** The spec names no build-evidence folder. `cdda-sci3-port-build` follows the `<spec>-build` form
  of `sci4-off-build` and `cdda-deep-fighter-diag-a-build`. `SHA256SUMS` covers every file and checks.
- **Fix.** None.

### F6. Note. D9: no C1 risk; the programmed figure overstates

- **Claim.** DMA: +2,372 instructions per block (+16.5%). At 200 MHz that is about 12 µs against about 330 µs
  of wire time per block, and the scheduler starts the next block before it checks this one, so the take
  overlaps the next transfer. Programmed: +72.7% counts the take alone. The old engine turned each
  programmed byte while reading it (`transfer` calls `reverse` twice per byte); SCI3's `raw` turns nothing,
  and the take turns the block once. So a whole programmed block is likely not slower with SCI3. Programmed
  blocks are the rare fallback.
- **Evidence.** `d9/d9-take-count.txt`; `pp/cdda-new-sci_sd_bus.i` L1043-1053; `pp/cdda-new-sci_stream.i`
  L1207-1209; `sci3.c` L402-421, L1353-1367; `retail_async.c` L930-947 (the fetch ahead, per spec 3.3).
- **Fix.** Add one sentence to `d9-take-count.txt` and the record: the programmed count excludes the old
  read loop's turning, which SCI3 moves into the take. Not a measured time (as the file says).

### F7. Note. Text slips in the evidence README

- 7.1 row "fix A, diag A | `765c265d…`, `194f92e6…`": the order is reversed. Fix A is `194f92e6…` (the
  disc-header tool, `2397bf19`), diag A `765c265d…` (`bc-modules.sha256` L1-2; spec 1.2, 2.5).
- "Build warnings … only the offsets differ in (b) and (c)": the count differs too. In the New resident's
  link, (a) prints 54 "symbol in unexpected section" lines and (c) 36.
- **Fix.** Correct both lines before the evidence commit.

### F8. Note. Coverage limits of the host comparison (none blocks)

- Scenario 30: 82 of 256 seeds end at the old engine's resume (D1-a), 15 of them before 100 calls. 155,540
  calls are compared across the seeds. No seed latches a port fault, so faults are covered only by the
  named scenarios (6c, 8c, 14, 20b, 27).
- Scenario 20 runs the real worker's save code (`sd_reader.c`, `vmu_backing.c`, `sci_sd_storage.c`) in the
  order of `toy_suite_report_write.inc`, with SCI3's claim and release. It is a model, not the card.
- Fault 5's mutant clears `token_bounded` only; the spec says "or `token_budget`".
- `TOY_SLICE` with `KUI_SCI3_REVIVE` and no loan would compile and drop revival silently (the CD music
  `fetch` has no `SETTLED`). Unreachable today: every CD music New resident lends, and `sci3.c` L74-75 refuses
  revival with a loan.
- **Fix.** None for C1. If a later stage needs it, add a mutant for `token_budget` and an `#error` for
  `TOY_SLICE && KUI_SCI3_REVIVE`.

### F9. Note. VGA catalog "equal" means equal after relocation

- **Claim.** Spec 7.4 says the catalog must equal the delivered reader's. Its bytes differ in 248 pointers,
  each moved by 0x20 with the text it names. The precedents (diag A H10, Looney Tunes L1 H9) checked with
  `check_native_test_vga.py`, which passes here. The README already says this.
- **Fix.** None; the record should use the same words.

## Checked and found as claimed

- `#error` checks: both texts, and the other recipes compile (7.1 same-object, 26 of 26, options on).
- Switch off: std, CART, fix A rebuilt here to their recorded bytes; build (a) = `3d55f24f…`.
- Build (c) is the console file; identity lines match the file.
- Stack 196 and room 14,304 / 1,568 from the actual links.
- Scenario 20 runs the save and the loan; scenario 3 the music seek as written in `toy_cdda_aux_card.inc`
  L213-235; scenario 30 runs the loan with a save 701 times.
- The test recipe has "test" in its name, so it is not a reader input; the digest moves only at commit 1.
- K-UI `8132389774cc` admits the file with no answer differing from the control; the three
  `--installed-has` checks pass.

## Verdict

**Go for packaging C1.** No finding blocks it. Before the ZIP: correct F7's two lines, commit the evidence,
and add F2's README line. The rest are notes for the record.
