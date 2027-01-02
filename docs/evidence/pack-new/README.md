<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the pack New reader

For [the spec](../../pack-new-spec.md). Accepted on the console on 1 January 2027 (at the end).

| | |
|---|---|
| ZIP | `KUI-Pack-Games-2-01JAN2027-2151-CST-3b35c985ca2e.zip`, 12,410,395 bytes, SHA-256 `98885395b0bc454607e7904484914d8829e3658ac745554ba8e1ead39e466b55` |
| `KUI/boot.kui` = `KUI/runtime.kui` | build `3b35c985ca2e`, 4,147,152 bytes (`d1fc94b852bd`: 4,146,696; +456), CRC-32 `6BBC0B1A`, built with `GUI_PACK_ROUTE=1` |
| `retail-native-pack.kui` | build `e721601c9dd6`, 76,968 bytes, SHA-256 `9b82e9a9e1dbe9fbbe97de85f49754bda60611a10537f74a65e0535d9413b3de` |
| `retail-native-cdda-sm3.kui` | NBA Showtime's reader `23d4e4e0b050`, [its own evidence](../cdda-nba-showtime-build/README.md) |
| Way back | K-UI `d1fc94b852bd` |

Against `cd5c23ea5103`: the reader `e721601c`, the route `4076a01c` and Smash Pack's own save card with every setting
`98d67786` (the owner's choice of 1 January 2027).

## Checks

- The reader's gates pass: worst stack 228 of 304 bytes with 64 kept free; the data ends at `8C007E94`, the stack starts at
  `8C007EA0`. `build_standalone_runs.py` gives the everyday New reader's bytes from the same source.
- `test_pack_rebind.py`: authored programs, 16 bound and 91 refused. 569 program files of the library: K-UI's search knows
  416, and the reader found the same four addresses in all 416.
- With a program's own routine building the table: Quake III's three programs without the stub, DreamOn 4's menu, Sonic
  Adventure 2, Sonic Adventure International and Sonic Adventure (Japan), which the search itself refuses: bound in all.
- `test_games_pack_auto_route.py` (84 cases), `test_games_pack_route.py`, `test_games_native_cdda_route.py`,
  `test_games_native_sm_route.py`, `test_gui_game_switches.py`, `test_problem_report_images.py`, `make test-pack-route
  test-pack-hook`; `make test-shared-game-launch test-native-direct-start test-game-vga` on `73a57601`: pass.
- `stage_distribution.py --verify-gui`: 1,556 checks. `check_gui_lines.py`: every active line is in.
- `tests/test_stage_distribution.py` fails on one point: reader sm3 is named by K-UI and not in the distribution yet. It
  goes there once NBA Showtime has run.

Not on hand: Dream On 4's own Sonic Adventure. It is an early build of its own; the two in the library stand in for it.

## The console run, 1 January 2027

Mike on K-UI `3b35c985ca2e`: "Dreamon played well, as well as generator and ready 2 rumble. Sega Smash pack still had no sound in the
main menu but the games played well", and "I did not try a normal game".

- `last-launch-b.txt`, sequence 1486: Generator Vol. 1, reader "Background New (X) for a pack disc (chosen by K-UI)", module
  `e721601c9dd6`, CRC-32 `66B19DCB`. Sequence 1487: Smash Pack on its own module `cc81e63ca4d2`.
- So the reader is in the release files, and `GUI_PACK_ROUTE` is 1 by default.
- The silent menu is the disc's CD track, which no module played ([its spec](../../smash-menu-music-spec.md)).
- Open: an ordinary game on this K-UI. It is the control of the next ZIP.
