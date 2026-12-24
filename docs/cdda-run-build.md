# CD music runs: the build

The build of [`docs/cdda-run-spec.md`](cdda-run-spec.md): the standard CD music reader on SCI3 (C1,
`0c3dccf39d6a`) with runs and the call rule behind the recipe switch `KUI_CDDA_RUN`. Branch
`claude/project-thread-wnfca3`. Evidence: [`docs/evidence/cdda-run-build/`](evidence/cdda-run-build/README.md).
All results here are host checks. **Nothing here has run on a console.**

## Commits

| Commit | What |
|---|---|
| A `8779375` | `toy_wire_stream.c`, `.h`: the three card steps (arm, stored, end), with 11.1 |
| B `e81873c` | the receiver in the helper (`toy_cdda_run_aux.inc`, `native_readahead.h`), with 11.2; nothing calls it |
| C `4dffd0f` | the worker's rules (`toy_cdda_run.inc`, `toy_cdda_player.c`), the two calls, the switch, with 11.3 to 11.5 |
| D `d0adfd3` | the report row, with 11.6 |
| E `5811b2c` | the reader-inputs pin |
| `d7bebfe` | the existing host tests build with the switch on (see Deviations) |
| E′ `5feb458` | the reader-inputs pin again: `1fb75c72…` |

Source commit of the delivered test reader: `5feb45896865`.

## Deviations from the spec

1. **The report row's place** (spec 9). The sketch put `RUN ARM SHORT BLK BAD` behind `D N T SEEK`, inside
   the report's `#if !KUI_TOY_CDDA_CARD`. The card reader (C1's recipe) writes no `D N T SEEK` row, so the
   row was never compiled: the sketch's 375,312 bytes carry no `RUN ARM` string [host: `strings`]. The row
   is now the report's last row, compiled in the card reader. There it cannot leave out a row written before
   it. Cost: 96 bytes of module, 64 of them in the worker (1,344 used, the budget's limit).
2. **Two existing host tests with the switch on.** The report test did not link (the row's counters) and
   the wire integration test did not assemble (the receiver's `ocbp` on the host). The report test now
   defines the counters; the helper built for the host (`KUI_NATIVE_READAHEAD_AUX_HOST_TEST`) purges
   nothing. The Dreamcast bytes did not change (module `e2a8b46a…` before and after, build label
   `0c3dccf39d6a`). The pin moved a second time for it.

Neither changes a rule of section 7, a constant, or the low program.

## Gates (spec 11.7) [host]

- **Switch off = C1.** `37159ab1…` (373,808 bytes) at build label `0c3dccf39d6a`, at D and at the final tree.
- **Low program unchanged.** `resident-sci.bin` and `resident-legacy.bin` identical off and on in all 15
  recipes (`results/room15.txt`). The test reader's own residents differ from C1's only in the 12 bytes of
  the build label (`5feb45896865` for `0c3dccf39d6a`; checked by substitution).
- **Budgets (3.6)**, standard recipe: helper front page 1,492 of 1,536; helper main 64 of 96; helper
  data 0; worker 1,344 of 1,344; reader J 320 left free (at least 320); deepest stack 1,088, 1.55 times.
  All 15 recipes in `results/room15.txt`. Two budgets are met exactly, at their limit (worker, J), because
  of the report row's 64 bytes.
- **Delivered readers.** The 15 rebuild to `reader-builds-c3.txt` at the final tree (`results/delivered-readers.txt`).
- **`make test-game-vga`**: PASS. The recipe's `check_native_test_vga.py` on the test reader: PASS.
- **Stage.** `stage.bin` off and on: the worker, the helper and their relocation tables equal each build's
  own files; outside them 1,764 words differ, each an address moved with what it points at; 0 other
  (`results/stage-account.txt`, `scripts/stage_account.py`).
- **Host checks 11.1 to 11.6**: PASS (`make toy-cdda-run-host-tests`; `results/run-host-tests.txt`).
  The 11.4 order check reads the preprocessed source. Linked checks 11.5: stack bound 1,088 (player 664,
  receiver 88), cached gate, page scripts: PASS (`results/linked-checks.txt`).
- **11.6, the report.** With every value nought the run row is written (515 of 1,000 bytes). With every
  value at eight digits today's 14 rows fill 970 bytes and the run row is the one left out. Console
  reports of Test 105 use 570 to 594 bytes (`cdda-disc-check-a1`, `cdda-early-sdk-cart-lease`), so on a
  console the row has about 400 bytes of room [estimate from those files].
- **The existing CD music host tests**: the same results with the switch off and on
  (`results/existing-host-tests.txt`). Three fail on C1's own recipe before any change and fail the same
  way with it: `test-toy-wire-report` (its header still expects an older test number),
  `toy-wire-integration-host-test` and `toy-cdda-card-host-test` (`kui_wire_test_late_offset` unlinked).
  `toy-wire-linked-check` and `test-toy-cdda-page-relocate` fail on C1 too (spec 11) and were not run.

## The console round

ZIP `KUI-CD-Music-SCI3-Runs-22DEC2026-1149-CST-5feb45896865.zip` (461,772 bytes, SHA-256
`b54b2c875edfd84960dd165bd7d121ad30ab373faff4aff870de399f51deaed0`), module-only, on the installed K-UI
`8132389774cc` (`check_gui_lines --installed-has 3b9385f0698b`: PASS). Reader `5feb45896865`,
375,408 bytes, payload CRC `4969CA4F`. Control: the delivered `78b9fec622e6`. **Run only after C1 has
passed on the console** (spec 13).

Games: R1 MagForce Racing (US), R2 Jet Coaster Dream (J), R3 Toy Commander (US) with runs; C1 to C3 the
same on the control. C1's own round is the second comparison, with no new launches.

C1 passed on the console on 23 December 2026 (`docs/cdda-sci3-c1-delivery.md`, "The console result"). It ran on
K-UI `90dc5a7618f5` (which contains `8132389774cc`) and with the European MagForce Racing (T40207D). The runs
round is asked to run the same way, so that it reads against C1's launches: K-UI `90dc5a7618f5` in place of
the README's `8132389774cc`, and the European MagForce Racing in place of the US copy. It also asks for one
page 2/2 photo per launch with runs, for the `SD BLOCKS PIO OVR CRC` row that the file does not carry.

## The console result, 24 December 2026 [console]

Files: `docs/evidence/cdda-run-build/console-2026-12-24/`. K-UI `90dc5a7618f5` on every launch. The first
attempt ran the control only (slots 5 to 10 of C1's report file, all `78b9fec622e6`); the three launches
with runs were then run again with `1-RUNS` copied. With runs: reader `5feb45896865`, payload CRC
`4969CA4F`, all three reports saved.

| Game | `RUN ARM SHORT BLK BAD` | Blocks a run | SD BLOCKS, PIO, OVR, CRC | Control |
|---|---|---|---|---|
| Toy Commander (US) | 9, 0, 266, 0 | 30 | 3,995, 725, 82, 0 | 3,995, 1,021, 82, 0 |
| Jet Coaster Dream (J) | 24, 1, 914, 0 | 38 | 1,381, 108, 20, 0 | 1,381, 131, 17, 0 |
| MagForce Racing (EU) | 567, 2, 24,764, 0 | 44 | 25,926, 70, 548, 0 | no page 2/2 photo |

Against spec 13's pass rules:
- **Play and music as with the controls:** the owner noticed no problem; Toy Commander and MagForce "felt
  marginally more responsive" [owner].
- **No fault page** on any launch.
- **`BAD` 0 and CRC 0** on every launch. Token and foreign counts are on no row of this reader.
- **`RUN ARM` and `BLK` above zero:** on all three titles, although every image keeps its data track raw
  (section "Not measured" expected it might stay 0). On MagForce, run blocks are 24,764 against SD BLOCKS'
  25,926; whether SD BLOCKS counts run blocks is not settled here [not checked].
- PIO, read against the controls: 1,021 to 725 (Toy Commander), 131 to 108 (Jet Coaster Dream).
- The music stream's own counters (`CD C BLK RB RR`) stay in C1's range: MagForce 26,795 blocks, 7.2%
  rebuilt, 0.24% read again; no stream refused or failed (`DCL`, `ERR` 0).
- Toy Commander's intro: 1,521 frames submitted, 1,519 on time (control: 1,657 and 1,655).

Result: **the runs round passes** spec 13 on every rule its files and photos show. Still not measured:
the longest call (no row), so the owner's 8 ms goal is judged only by feel.

## Not measured

- Nothing on a console.
- The longest call: the report has no such row. The owner's 8 ms goal cannot be read from this round.
- Whether `RUN ARM` rises above 0 on these games. The surveyed images all keep their data tracks raw
  (`TRACKS … RAW 3 COOKED 0` in every survey file in the evidence), where the movie window takes the
  plain reads it accepts first. If `ARM` stays 0, the round says nothing about runs.
- `tools/toy_cdda_report.py` reads only `CD` rows; the run row is read from `STREAM.TXT` itself.
