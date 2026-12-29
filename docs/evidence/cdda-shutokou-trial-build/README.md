<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: CD music reader T for the trial disc of Shutokou Battle (Japan, 6107134), the build (host only)

For [section 7 of the study](../../cdda-shutokou-trial-study.md). Nothing here ran on a console. The owner's program is
private: read in place, with no program bytes, listings or disc data here.

- **Reader:** `retail-native-cdda-t-2d1c156bc592.kui`, on the card `KUI/apps/games/retail-native-cdda-t.kui`. 376,636
  bytes, payload 376,572, CRC-32 `CC4D00AF`. SHA-256
  `9d91e1a0b97f874f8ead8788f0d4d5222cd496be8eea7d8cc70f52761d55e0d1`. Published word `FFE407FF`: the everyday reader's
  and bit 22. Built by `build.sh t DIR`; the same bytes in two new folders, and once more after the K-UI commits.
- **K-UI:** none was built. One K-UI is to come from the merge of this and other fixes.
- **Reader commits:** `393dcdf2` the row; `2d1c156b` the recipe, the reader's label.
- **K-UI commits:** `24c10185` the switch `GUI_TWIN_START` and its guard; `04b59beb` the route.
- **Room:** 1,728 bytes free in the worker (the everyday reader has 1,856), as the study's trial link had.
- **Reader inputs:** the hash in `config/distribution.json` is not updated here. That belongs to the merge.

| Check (study 7.7) | Result file | What ran | Answer |
|---|---|---|---|
| 1, in part | `rebuilds.txt` | Five delivered readers and this one, at the last source commit | All the same bytes |
| 2 | `room.txt` | `../cdda-hidden-start-build/compare_builds.py`, T against the everyday recipe and against its own without `TOY_TWIN_START`, at T's label | Without the switch only the stage differs, by 152 bytes in one object (the entry embeds it): the row's 60 and its check's 92. The other sizes are those of the study's 7.1 |
| 3 | `heap-tests.txt` | `heap_tests.sh` on T's own linked worker | The new test 5 of 5; the others pass. Unreal Tournament (PAL): 10 of 10. The plain run of that test skips its known ten |
| 4 | `pad-serial.txt` | `pad_serial.sh`: the study's `twin_pad.py` and `twin_serial.py` on this source | Word for word the study's: with the reader's restart rule 5 restarts in a row in each of three states, no error; both interrupt entries can be bound again after each |
| 5 | `kui-host-tests.txt` | `make test-native-twin-start` with the program, the witness test, the routes and the study's other listed tests | Pass, 62 checks in the first |
| 6, this disc and three others | `kui-host-tests.txt` | `tests/test_games_native_twin_route.py` with the packaged file | Record `ff52c72de4577640`, as in the study, replayed at the next launch. Without bit 22 or bit 24: refused, and the log says why |
| 7 | `trial-route.jsonl` | `trial_routes.sh` with the packaged file | The disc takes `2d1c156bc592`. A wrong or missing file is refused with its text and nothing is started. Reader W's two rows are as before |
| 8 | `vga.txt` | `make test-game-vga`, `tools/check_native_test_vga.py` | Pass |
| 8 | `stage-stack.txt` | `../cdda-cleopatra-build/stage_stack.py` against the everyday reader | The largest frame is the same, 2,468 bytes. Only the restart binding's frames changed |
| Switches | `switches.txt`, `kui-host-tests.txt` | Refused settings, and the four K-UI objects with 0, 1 and 2 | `TOY_TWIN_START` alone, 2, or beside `TOY_HEAP_CALLERS` is refused. `GUI_TWIN_START=0` gives the objects of the commit before; 1 adds 2,124 bytes; 2 is refused |

To repeat: `B2_CORPUS` names the folder with `games/`. Each script's first lines have its usage. `pad_serial.sh` needs
the study's evidence folder beside this one, or `STUDY`. `SHA256SUMS` covers every other file in this folder.

## Where the build differs from the page

- **`TOY_HEAP_CALLERS`** (Marionette Handler's row, reader W) came in just before, in the same files. It refuses
  `TOY_HEAP_DIRECT`, which `TOY_TWIN_START` needs, so no reader has both rows.
- **`tests/test_games_native_witness.py`** now pins both new switches to their places. The page did not ask for it.
- **The route test** also checks that K-UI's row and the reader's row name the same program.

## Limits

- **Check 7** uses an authored program of the row's size and CRC-32. The run that reaches staging replaces the row's two
  pins and the SDK's answer. The real program's record is check 6's.
- **The restart, controller and interrupt tests** run the game's code and the production code in a model, without a drive
  or a graphics chip.

## Not checked here

Left to the merge: the other accepted readers (check 1), the 24 Windows CE recipes (`Makefile.dc` changed), the sweep of
the 426 programs, `make test-shared-game-launch` as a whole, and check 9's K-UI build. The
independent read has not been done. Nothing is known from a console: the start, the way back to the title, the music.
