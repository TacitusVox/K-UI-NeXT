<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: F-1 round 1, the start-up pool rows (build, 11 December 2026, CST)

The spec: [docs/cdda-f1-pool-table.md](../../cdda-f1-pool-table.md), section 7. The study's evidence:
[../cdda-f1-study-2026-12-11/](../cdda-f1-study-2026-12-11/). Host and linked checks only: nothing here
was run on a console. No program bytes, disassembly or module bytes are kept here.

Built together with F-2 round 1 in one K-UI, `70cec325e38a` ([../cdda-f2-round-1/](../cdda-f2-round-1/README.md)).
The work stopped before packaging, on one case of F-2's check 2 (RAM patches); that record says why.

## Commits

| # | Commit | Change |
|---|---|---|
| 1 | `b11dd6bf` | The rows: the table and the row check, the builder's flag, K-UI's switch, key, read, store and log line, with their host tests |
| 2 | `f22538ee` | The reader-inputs record (`9b048ab0…`), no source change |

## Checks (7.6)

| # | Check | Result | Output |
|---|---|---|---|
| 1 | The row check on authored programs (`tests/test_vmu_native_heap_start_row.c`) | Pass in the `rules`, `layout` and `heap` states: 241, 241 and 243 checks | `tests/run_native_exit_rules.sh` |
| 2 | The table: compiled table = the six `round-1` rows of `rows.json`, field by field; on the owner's programs in place, each extent is the whole file and the ordinary proof answers 0 | Pass, six of six | `table-output.txt`, `table.json` |
| 3 | The builder's gating (`tests/test_vmu_native_exit_rule_builder.c`) | Pass in `rules`, `layout`, `heap` (19,296, 21,114, 40,698 checks) | as 1 |
| 4 | K-UI's launch check (`tests/test_games_native_cache.c`) | Pass in every state (launcher cache 150,093 to 153,661 checks) | as 1 |
| 5 | `make test-native-exit-rules`, all five states | Pass | [../cdda-f2-round-1/gui-output.txt](../cdda-f2-round-1/gui-output.txt) |
| 6 | The 426 programs in place, production code, round 3's harness (`run_all.py … 1ff 8ced3728`) | Switch off: 426 of 426 as the baseline, 215 records. On: 221, the six and nothing else | `corpus-compare.txt` |
| 7 | Each row against the installed reader (`proto/check_rows.py`, `proto/admits.c`, with `g3_rows_off` and `g3_rows` built from the production sources) | Pass: all six and the five controls; `rows-check.json` equal to the stored `proto/rows-check.json`; `admits.txt` equal to the stored one (reader `2169b7ca8619`'s packaged bytes) | `check-rows-output.txt`, `admits.txt` |
| 8 | Other readers keep their bytes (before `74ed0000`, after `b11dd6bf`) | Pass: CD music reader `2169b7ca8619` `a53928f7…8b35b8da` = the packaged bytes in both; installed dual `3547bf73…`, Test 84 dual `82f6f7a3…`, physical root `0ec0719d…` the same; 24 CE recipes, 0 differ | `readers-output.txt` |
| 9 | K-UI: `check_gui_lines.py`, `--verify-gui`, the CD music route test with reader `2169b7ca8619`, `1ea24df141e9` rebuilt | Pass, on the one K-UI `70cec325e38a` (with F-2 round 1): every line contained; `--verify-gui` 1,556 checks; route test 122 cases; `1ea24df141e9` rebuilt = its delivered bytes | [../cdda-f2-round-1/gui-output.txt](../cdda-f2-round-1/gui-output.txt) |
| 10 | One independent read | Not run: no subagent could be started from the building session | — |

In `corpus-compare.txt` the labels are the study script's (`proto/corpus_compare.py`): "prototype sources"
there are, in this round, the production sources at `b11dd6bf` (`g3_rows_off`, `g3_rows`). Its two files
`rows-off.json` and `rows-on.json` have the same SHA-256 as the study's prototype runs. The baseline is the
study's `runs/prod.json` (`11c5a0c2…`).

## Files

| File | What it is |
|---|---|
| `build.sh` | Builds the checks' host tools from the production sources into a scratch folder: `table` (`table.c`), `g3_prod`, `g3_rows_off`, `g3_rows`, `admits`, `stage_replay` |
| `table.c`, `table.py` | Check 2 |
| `readers.sh` | Check 8 (and F-2's check 6): round 3's reader recipes in clean worktrees before and after |
| `*-output.txt`, `*.txt`, `table.json` | The outputs |

## Running it again

From the repository root. `GAMES` is the `games/` folder of the unpacked CD-audio bundle of 20 November;
`OUT` and `SCRATCH` are scratch folders; `PROD.json` is `runs/prod.json` of the study's `rerun.sh`.

```bash
bash docs/evidence/cdda-f1-round-1/build.sh OUT
python3 -I docs/evidence/cdda-f1-round-1/table.py GAMES docs/evidence/cdda-f1-study-2026-12-11/rows.json OUT/table OUT/table.json
python3 -I docs/evidence/cdda-groups-b-d-after-e1/run_all.py "$(pwd)" BUNDLE OUT/g3_rows_off OUT/rows-off.json 1ff 8ced3728
python3 -I docs/evidence/cdda-groups-b-d-after-e1/run_all.py "$(pwd)" BUNDLE OUT/g3_rows OUT/rows-on.json 1ff 8ced3728
python3 -I docs/evidence/cdda-f1-study-2026-12-11/proto/corpus_compare.py PROD.json OUT/rows-off.json OUT/rows-on.json
python3 -I docs/evidence/cdda-f1-study-2026-12-11/proto/check_rows.py GAMES docs/evidence/cdda-f1-study-2026-12-11/rows.json OUT OUT/rows-check.json
(cd OUT/rec && ../admits "$(pwd)/../../docs/evidence/cdda-bd-round/retail-native-cdda-2169b7ca8619.kui" 571.wire 752.wire 950.wire 867.wire 871.wire 792.wire 951.wire)
SCRATCH=... bash docs/evidence/cdda-f1-round-1/readers.sh 74ed0000 b11dd6bf f1
```

(In the `admits` line, give the packaged reader's absolute path.)

## Not established

- Nothing ran on a console.
- No independent read of the code commit was run.
- What each of the six games asks of its pool in play (the spec's 11).
- A CD music reader older than `2169b7ca8619` was not checked against a row record.
