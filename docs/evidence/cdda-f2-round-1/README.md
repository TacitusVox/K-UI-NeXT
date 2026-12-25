<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: F-2 round 1, direct start, and the one K-UI with F-1 round 1 (build, 11 December 2026, CST)

The spec: [docs/cdda-f2-handover-spec.md](../../cdda-f2-handover-spec.md), section 5. The study's evidence:
[../cdda-f2-study-2026-12-11/](../cdda-f2-study-2026-12-11/README.md). F-1 round 1, built into the same K-UI:
[../cdda-f1-round-1/](../cdda-f1-round-1/README.md). Host and linked checks only: nothing here was run on a
console. No program bytes, disassembly or module bytes are kept here.

**Stopped before packaging.** One check of 5.6 does not hold as the spec words it (check 2, "RAM patches
on: refused with text A"; see below). By the building session's instructions a spec that is wrong against
the code stops the work before the package. No ZIP was made, no delivery record written, and
`docs/gui-lines.json` was not changed.

## Commits

| # | Commit | Change |
|---|---|---|
| F-1 1 | `b11dd6bf` | Start-up pool rows (docs/cdda-f1-pool-table.md 7.5 commit 1) |
| F-1 2 | `f22538ee` | Reader-inputs record `9b048ab0…` |
| F-2 1 | `85556a4d` | Direct start: the table, the route and the switch, with their host tests |
| F-2 2 | `88487137` | Reader-inputs record `1da3862e…` |
| — | `70cec325` | Merge of remote Main `4e721153` (two documentation commits) |

## Built

| File | Build | Bytes | SHA-256 | Payload CRC32 |
|---|---|---|---|---|
| K-UI `runtime.kui` (= `boot.kui`), at `70cec325` | `70cec325e38a` | 3,866,924 | `890b59429fffb6982d1f4388b72c285315e322bb76483d52985695d1ce60ae0d` | `2CDA6D64` |

`bash tools/build_distribution_gui.sh --candidate`, then
`python3 tools/runtime_package.py build build/kui-runtime.elf runtime.kui --build-id 70cec325e38a`, in a
clean worktree (`gui.sh`). Payload 3,866,860 bytes, memory 8,234,628 bytes. Not packaged.

## Checks (5.6)

| # | Check | Result | Output |
|---|---|---|---|
| 1 | The table (`tests/test_native_direct_start.c`), and the compiled row against 5.1 and the owner's two files in place | Pass: 92 checks; every field equals 5.1; on the bundle's `IP.BIN` and `1ST_READ.BIN` and the owner's `UTDC.BIN` the candidate, launcher and target answers are true and the CRCs, sizes and hashes are 5.1's | `table-test-output.txt`, `row-output.txt`, `row.json` |
| 2 | The route on a card image (`tests/test_games_native_cdda_route.py`) | Pass, but for one case: see below. Synthetic module: 124 cases; packaged reader `2169b7ca8619`: 122 cases | `route-synthetic-direct.txt`, `route-reader-direct.txt` |
| 3 | `tests/test_games_native_cache.c` and `make test-native-exit-rules` | Pass, unchanged | `gui-output.txt` |
| 4 | The owner's `UTDC.BIN` in place, production code: 4.5's four results | Pass: record, pool `8C312CC0..8CFDD000`, no pool refusal, exit family 9, digest `82f9551c…`; admitted for the packaged reader; the stage checks pass; the heap rows hold the program (reader bytes offset 259,156) | `utdc-output.txt` |
| 5 | The 426 programs, round 3's harness | Pass: the run is byte-identical to the stored baseline (`11c5a0c2…`) | `corpus-output.txt` |
| 6 | Other readers keep their bytes (before `f22538ee`, after `85556a4d`) | Pass: CD music reader `a53928f7…8b35b8da` = the packaged bytes in both; installed dual, Test 84 dual and physical root the same; 24 CE recipes, 0 differ | `readers-output.txt` |
| 7 | K-UI: `check_gui_lines.py` from the clean checkout; `--verify-gui`; the CD music route test with reader `2169b7ca8619`; `1ea24df141e9` rebuilt | Pass: every line contained (Main `4e7211537cff`, this line, great-darwin `3f757bc2ac0a`); reader-inputs record matches; `--verify-gui` 1,556 checks; route test 122 cases; `1ea24df141e9` rebuilt = its delivered bytes (`27152435…`) | `gui-output.txt` |
| 8 | One independent read | Not run: no subagent could be started from the building session | — |

### The case that does not hold: RAM patches on

5.3 step 3 refuses with text A where RAM patches are on, and 5.6 check 2 expects text A. The code refuses
RAM patches with CD music On earlier, for every disc, before any disc read
(`src/apps/games_retail.c`, `prepare_source`: `if(patched && (ce || cdda || ce_excerpt))`, log line "RAM
patches require a native game with CD music Off", no refusal text). The direct start needs the CD music
reader, so `patched` is always false at step 3: text A is never reached. The step is in the code as the spec
writes it; it cannot run. The route test records what happens: the launch is refused by that earlier rule,
with the same log, reads and result at switch 1 and switch 0, and the candidate is not asked.

No patch can follow the launcher to the game either way, which is what step 3 is for. The open question for
the owner is only the check's wording: accept the earlier rule's refusal in place of text A, or change the
code (not done: no change beyond the spec).

## Files

| File | What it is |
|---|---|
| `build.sh`, `row.c`, `row.py` | Check 1's script: the compiled row against 5.1 and the owner's files |
| `utdc.py` | Check 4: 4.5's four results with the tools of `../cdda-f1-round-1/build.sh` |
| `gui.sh` | The one K-UI in a clean worktree and its checks (F-1 7.6 checks 5 and 9, F-2 5.6 checks 3 and 7) |
| `*-output.txt`, `*.txt`, `row.json` | The outputs (`SCRATCH` stands for the scratch folder) |

Check 6 used `../cdda-f1-round-1/readers.sh f22538ee 85556a4d f2`.

## Running it again

From the repository root. `D` is the US disc's folder in the bundle of 20 November
(`games/1389-T15125N-UNREAL-TOURNAMENT`); `UTDC.BIN` is the owner's file; `OUT`, `F1` and `SCRATCH` are
scratch folders.

```bash
bash docs/evidence/cdda-f2-round-1/build.sh OUT
python3 -I docs/evidence/cdda-f2-round-1/row.py OUT/row D/IP.BIN D/1ST_READ.BIN UTDC.BIN OUT/row.json
bash docs/evidence/cdda-f1-round-1/build.sh F1
python3 -I docs/evidence/cdda-f2-round-1/utdc.py "$(pwd)" F1 UTDC.BIN OUT/ut
python3 -I docs/evidence/cdda-groups-b-d-after-e1/run_all.py "$(pwd)" BUNDLE F1/g3_prod OUT/prod-426.json 1ff 8ced3728
SCRATCH=... bash docs/evidence/cdda-f2-round-1/gui.sh 70cec325 docs/evidence/cdda-bd-round/retail-native-cdda-2169b7ca8619.kui
```

## Not established

- Nothing ran on a console. No package was made.
- No independent read of either code commit was run.
- What the US game needs from its launcher beyond what was read (the spec's 11).
- The boot sectors in memory still name `1ST_READ.BIN` after a direct start; whether the game reads that
  name was not checked.
