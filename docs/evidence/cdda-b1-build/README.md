<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: CD music round B1, the build (host only)

For [the build spec](../../cdda-b1-build-spec.md). Nothing here ran on a console. The six programs are private:
read in place, with no program bytes, opcodes or disassembly here.

- Reader: `retail-native-cdda-b1-9b45e89e94cc.kui`, on the card `KUI/apps/games/retail-native-cdda-b1.kui`. Built by
  `build.sh b1 DIR`. The same bytes three times, the last from the merge below.
- K-UI: `kui-runtime-24bbf42dda98.kui` (boot.kui and runtime.kui), from merge commit `24bbf42dda98`.
- The reader checks and the readers' rebuilds ran at `77302c6ce60d`, before the pin and the merge. Neither of those
  changes a reader input (the reader-inputs hash is `75c9ed3b...` before and after).

| Check (spec 5) | Result file | What ran |
|---|---|---|
| 1 | `results/accepted-runs-readers.txt`, `delivered-readers.txt`, `wince-readers.txt` | `../cdda-run-fix/check-run-fix-readers.sh`, `readers15.sh`, `../cdda-s1-zero-tail-cache/check7_ce.py` against `4bb02759` (run with `-j2`): all rebuilt for real |
| 2 | `results/b1-vs-standard.txt` | File comparison with the standard recipe at the same label |
| 3 | `results/switches-and-stage.txt` | `tests/test_native_b1_arena.py --build` |
| 4 | `results/arena-table.txt` | `make -f Makefile.vmu-native-compat native-heap-b1-arena-host-tests B1_STARTUPS=...` |
| 5 | `results/arena-route.txt` | `tests/test_native_b1_arena_route.py`, and the spec's harness with the production table |
| 6 | `results/game-window.txt` | `tests/test_native_game_stack.py` and `game_stack_sci3.py` |
| 7 | `results/builder.txt` | `tests/test_vmu_native_exit_rule_builder.c` in 17 rule states, the switch off and on |
| 8 | `results/routes-426.txt`, `kui-route-test.txt` | `routes.sh`, `routes_compare.py`; `tests/test_games_native_b1_route.py` |
| 9 | `results/trial-route.jsonl` | `b1_trial_route.py` |
| 10 | `results/vga.txt`, `stage-size-stack.txt` | `make test-game-vga`, `tools/check_native_test_vga.py`; `stage_frames.py` |
| 11 | `results/check-gui-lines.txt`, `kui.txt` | See the file |
| extra | `results/deep-fighter-admission.txt`, `trial-route-looney-tunes.jsonl` | `../cdda-b1-map-round/admission.py --gui 24bbf42dda98`; `one_trial_row.sh s` |

Limits:

- **Check 4:** The House of the Dead 2's program is not in the corpus. No row of the B1 table has its identity; its
  program itself was not run against the table.
- **Check 6:** the last linked part of `tests/test_native_game_stack.py --build` holds the old SCI driver's low reader
  addresses and stops on every SCI3 build, the standard included. `game_stack_sci3.py` asks the same questions with the
  standard build's addresses.
- **Check 7:** the whole of `tests/run_native_exit_rules.sh` was not run to its end (too slow here); the builder test
  it holds was run by itself in each state.
- **Check 9:** the programs are authored ones of each row's size and CRC-32, and the run that reaches staging replaces
  the row's two pins (`../cdda-run-readers/scripts/trial-override.patch`, in a scratch tree) and the SDK's answer. The
  real programs' records are checks 5 and 8.
- **Check 10:** `tools/check_vmu_native_stage_stack.py` refuses the standard recipe as well as B1, each with its own
  message, so it proves nothing about either. In its place are the stage's end against its limit and each function's
  own frame, which is not a bound on the deepest call chain.
- **Check 11:** there is no `make verify-gui`; `tools/stage_distribution.py --verify-gui` ran, as in earlier rounds.
