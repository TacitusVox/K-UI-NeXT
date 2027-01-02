<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Quake III Arena (US) with CD music, the build

For [the plan of pack step C](../../pack-quake3-cdda-spec.md), section 7. **Not run on a console.** The owner's files were
read in place and are not here: no program bytes, no disc data.

| | |
|---|---|
| ZIP | `KUI-Pack-Quake3-CD-Music-01JAN2027-1724-CST-62f1fa7166a0.zip`, 12,399,985 bytes, SHA-256 `3ff88765d1f57c82682542e4477dcc59b676a54e398234e9b7fe69c0b5da70b8` |
| `KUI/boot.kui` = `KUI/runtime.kui` | build `62f1fa7166a0`, 4,144,712 bytes (+480 against `14a69ce948c1`), SHA-256 `dbd0087cd39fa50e543bdcc7dac8b708103ec5e012ae8640d2f0f2fafc51daaa` |
| `retail-native-cdda-q3.kui` (new) | build `80b31282e52c`, 378,784 bytes, payload 378,720, CRC-32 `9CA4D20E`, SHA-256 `a5b0d3decd208861ff793f5f86a5f6929c85a5fefc85282eb7209ebb2e92ca55` |
| To go back | K-UI `14a69ce948c1`, in the ZIP |

## Source

| Commit | What |
|---|---|
| `94f381d7` | Reader: the place `8C54B460..8C592460` and the memory row's first two halfwords, `TOY_QUAKE3` |
| `b88f989f` | Reader: the third halfword, 14 looping sounds in place of 16 |
| `80b31282` | The recipe, the reader's build ID |
| `1ccd2eb4` | A test: two readers may share a stop page's text |
| `0e5092e1` | K-UI: a direct start's program may be in a folder |
| `d535affa` | K-UI: the disc's place, reader file, direct start and route, `GUI_QUAKE3` |
| `f7097bdb` | The reader-inputs record |
| `84d968a2` | K-UI: the new file in the problem report's list, from the independent read |

## Checks (section 7.5 of the plan)

| # | Result | File |
|---|---|---|
| 1 | `check_gui_lines.py` passes at `62f1fa71`. Two docs commits of the unfinished run reader's draft are missing, as before | |
| 2 | With the switch off every accepted reader rebuilds to its delivered bytes: 35 of 35 CD music readers, 24 of 24 Windows CE files before and after `Makefile.dc` changed, the stand-alone New reader, the pack reader | [other-readers.txt](results/other-readers.txt) |
| 3 | Against `mk-channels` under one label only the start-up part differs, by 236 bytes | [same-parts.txt](results/same-parts.txt) |
| 4, 9 | The new and changed tests, step B's, `make test-shared-game-launch`, `make test-game-vga`, `check_native_test_vga.py`, `stage_distribution.py --verify-gui` pass | [tests.txt](results/tests.txt) |
| 5 | The study's five scripts give their stored outputs; the row passes against this tree's own catalog | [tests.txt](results/tests.txt) |
| 6 | K-UI's launch check on the game program with this reader file: ready, and ready again from the stored record. The reader's own start checks take that record with the stack at `8CFFFFD4` | [launch-check.jsonl](results/launch-check.jsonl), [stage-check.txt](results/stage-check.txt) |
| 7 | Every disc with a reader of its own keeps it; this disc has the new one. A missing or a different file is refused | [trial-routes.txt](results/trial-routes.txt) |
| 6, 8 | The whole launcher on the owner's files, in 12 combinations of settings, twice each, on this source and on K-UI `14a69ce948c1`'s. Only CD music On with New (X) differs; every launch with CD music Off is the same in answer, report, log and staged bytes | [whole-launch.txt](results/whole-launch.txt) |

Scripts here: `build.sh`, `launch_checks.py`, `whole_launch.py`, `package.py`. The reader rebuilds ran with the scripts of
`claude/project-thread-1og1n7`, the routes with [`cdda-us-twins-build/trial_routes.py`](../cdda-us-twins-build/trial_routes.py).

## The independent read

One fresh reader, Opus 5.6 at high, at `f7097bdb`. **Nothing that can stop or damage the game, a save or another disc's
launch.** It found no other user of the pool's start word, of the borrowed call or of the 16.

| Finding | What was done |
|---|---|
| K-UI's problem report did not list the new reader file, and `tests/test_problem_report_images.py` failed | Fixed: `84d968a2` |
| The start-up part ignores the answer of the routine that writes the row; the check before it covers that | Left. V-Rally's and Mortal Kombat Gold's readers do the same |
| A card error while looking for the folder or the file shows "not the reviewed one" | Left. Today's rows do the same; the log names the true cause |
| The real disc's folder record was not seen: the owner's files hold no directory | Open. An unusual record would be refused with a text |

## Limits

- `tests/test_native_game_stack.py --build` stops on this reader, as on the accepted ones with the newer card driver.
- A direct start's row names its folder in a last field. The compiler asks for every field, so the six older rows end with an
  empty one; the plan expected their text to stay.
- Not run: the whole of `make test`, an emulator.
- Not known before the console: whether every arena loads with 284 KiB less, and the page on leaving the game.
