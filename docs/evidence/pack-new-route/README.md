<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: pack discs on the standalone New reader, step 1

For [the pack route](../../pack-auto-route-spec.md) after [the study](../../pack-lag-study.md). Not run on a console yet.

| | |
|---|---|
| ZIP | `KUI-Pack-Games-New-Reader-01JAN2027-2114-CST-d1fc94b852bd.zip`, 12,130,657 bytes, SHA-256 `1f9d1794e6adb8e761c8d2bd22d44b6b4471ec63a4a1126e399044d49fa45014` |
| `KUI/boot.kui` = `KUI/runtime.kui` | build `d1fc94b852bd`, 4,146,696 bytes (`de6b722b12a8`: 4,146,848; -152), built with `GUI_PACK_ROUTE=1` |
| Readers | None in the ZIP. New `8ba142e721b5` and the pack reader `9e2427c951f6` are on the card |
| Way back | K-UI `de6b722b12a8` |

Against `de6b722b12a8`: the route `091e2388`, and CD music On by default for reader sm2's six discs (`44b32cdb`).

## Checks at `d1fc94b8`

- `test_games_pack_auto_route.py`: 84 cases on FAT32 and exFAT, with the delivered readers. It builds the launcher with the
  switch on and off. `make test-pack-route`, `test_games_pack_route.py`, `test_games_native_cdda_route.py` (169),
  `test_gui_game_switches.py`, `make test-shared-game-launch test-native-direct-start test-pack-hook test-game-vga` and
  `test_problem_report_images.py`: pass.
- `stage_distribution.py --verify-gui`: 1,556 checks pass. Reader inputs: only `Makefile.dc` changed, by K-UI's own switch.
- `check_gui_lines.py` names `claude/project-thread-rwpmcn`, which got its unbuilt sm3 rows in the meantime.
- Found after the build: DreamOn 3 (`8320006 71`) and `8320031 09` spell their numbers with other endings and are not
  recognised by this K-UI. Their settings stand. Fixed for the next one.

## The study's numbers

- [results/demo-menus.txt](results/demo-menus.txt): the first programs of the demo discs, from the owner's collected files;
  New's own check, and K-UI's launch check with the combined reader.
- [results/calls.txt](results/calls.txt): `run.py --output DIR`, New's disc calls once its interrupt is gone. Host model.

Not checked on the PC: Smash Pack's first program, which is not on hand. If New does not know it, K-UI takes the pack reader.
