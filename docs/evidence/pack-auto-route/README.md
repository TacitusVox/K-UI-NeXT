<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: K-UI chooses the pack reader by itself

For [pack step D](../../pack-auto-route-spec.md). Replaced by [the New reader's route](../pack-new-route/README.md).

**Console, 1 January 2027, evening.** Each disc took the reader K-UI was meant to choose (launch reports and timing file):

| Disc | Reader | Press to hand-over | The owner |
|---|---|---|---|
| Dream On Collection 4 (Europe), `8320040 50`, the Sonic Adventure demo | Pack reader | 2.3 s | Lags "a little bit" |
| Generator Vol. 1 (US), `51034`, Ready 2 Rumble | Pack reader | 1.4 s | The same |
| Smash Pack (US), `MK-51146`, Sonic, Virtual VMU On | `retail-smash-menu.kui` `cc81e63ca4d2` | 15.9 s | The same; no music in the menu |

No ordinary game was run. Causes: [the study](../../pack-lag-study.md).

| | |
|---|---|
| ZIP | `KUI-Pack-Games-Automatic-01JAN2027-1932-CST-de6b722b12a8.zip`, 12,403,254 bytes, SHA-256 `4f2724141b40639b02b4b207e319e67c711ad7964a359e1025f161d059ef66dc` |
| `KUI/boot.kui` = `KUI/runtime.kui` | build `de6b722b12a8`, 4,146,848 bytes (`e6383b4df9b7`: 4,145,196; +1,652), SHA-256 `e977ca8d73d1d9c7247f6b229fda0d708d58be36e45668304607f45fdfd1a5c7` |
| `retail-native-foreground.kui` | build `9e2427c951f6`, 73,728 bytes, CRC-32 `6A38D18E`, SHA-256 `72c1e170155ca171c317d324c3ccaae0f1f8880b33ccf81bc59981ece3c57b78` |
| `retail-native-cdda-sm2.kui` | as delivered with K-UI `e6383b4df9b7` |
| Way back | K-UI `e6383b4df9b7` |

| Commit | What |
|---|---|
| `5317ed8f` | K-UI: a listed pack disc starts on the pack reader |
| `805f21c8` | K-UI: Smash Pack takes its own reader |
| `f1802a35` | Problem report: the pack reader in its file list |
| `de6b722b` | Merge of `claude/project-thread-rwpmcn` at `3e28fb28`, which holds K-UI `e6383b4df9b7` |

## Checks at `de6b722b`

- The pack reader, rebuilt from a clean worktree of `9e2427c951f6`, has the SHA-256 of 11 December's delivery.
- `make test-pack-route`: 69 discs. `test_games_pack_auto_route.py`: 42 cases. `test_games_pack_route.py`: 34.
  `test_games_native_cdda_route.py`: 169. `test_games_cdda_trial_text.py`. All pass.
- Before the merge, on the two K-UI changes: `make test-game-vga test-shared-game-launch test-native-direct-start
  test-pack-hook`, and the `games-retail` build: pass. Not run again after it.
- `test_problem_report_images.py` first failed: its own list of allowed files did not know the new one. It passes with
  the file added; only the test changed.
- `check_gui_lines.py` passes; the reader-inputs record is unchanged (`3f27946e...`), so no reader source changed;
  `stage_distribution.py --verify-gui`: 1,556 checks pass.
- **Known failure:** `tests.test_stage_distribution`, 1 of 12: CD music readers `q3` and `sm2` are named by K-UI and not in
  `resources/distribution`. Neither comes from this step. Both, and the pack reader, go in when this line goes to Main.

Not tested on the PC: Smash Pack's own menu with its real files (the test disc has its numbers only, so the loader's check
turns it away with every setting alike), and any real demo disc. No independent read was done.
