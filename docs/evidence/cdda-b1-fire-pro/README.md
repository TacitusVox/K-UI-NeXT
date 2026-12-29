<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Reader `f4515fbd0d9d` and K-UI `a4a604100142`: Fire Pro Wrestling D's sound channels

Why, and what the change is: [the page](../../cdda-fire-pro-wrestling-d.md). The checks here are host checks.
**Run on the console on 26 December 2026:** the music plays, with gaps ([result](../../cdda-fire-pro-wrestling-d.md#console-result-26-december-2026);
[report, launch times and model fit](console-2026-12-26)).

| | |
|---|---|
| ZIP | `KUI-Fire-Pro-Music-26DEC2026-1457-CST-a4a604100142.zip`, 12,515,547 bytes, SHA-256 `8b84d70fafc46947b883531804dd1968d411d649b091396802346fcefb7ccc40` |
| `KUI/boot.kui` = `KUI/runtime.kui` | 4,113,552 bytes (no change against `8a5fbcc53b51`), SHA-256 `1f424664515f89975c5963a25087b7e025cb54ba0aba34448512c0a3b3b11a82` |
| `retail-native-cdda-b1.kui` | build `f4515fbd0d9d`, 375,760 bytes, CRC-32 `CA20CCE7`; replaces `9b45e89e94cc` |
| Its discs | Fire Pro Wrestling D (Japan), Shutokou Battle (Japan), Tokyo Xtreme Racer (US), Tokyo Highway Challenge (Europe), TrickStyle (US, Europe) |
| To go back | K-UI `8a5fbcc53b51` with `9b45e89e94cc`, in the ZIP |
| Every other reader | not in the ZIP, not changed |

## Source

One behaviour change, the switch `TOY_FIRE_PRO` (`7bd4cbe6`); then the recipe `f4515fbd`, K-UI's row for the file, and the
reader-inputs record `a4a60410`.

## Checks [PC]

- **The reader** against the old recipe built with the same label: only `stage.bin` differs, 367,436 to 367,504 bytes: one
  edit list and one table row. The part that runs beside the game is the same bytes.
- **The edit** on the real program: `tests/test_game_port_split.py` with the owner's file, both halfwords and nothing else.
- **The sound driver** in a model ([results](results/driver-split.txt)); its limit is on the page.
- **K-UI's launch check** on the real program, with the B1 route on: READY, first and repeat, the same answers as the old
  reader ([results](results/launch-answers.txt)).
- All 46 rows take their own file. This reader's six rows refuse the old one, the V-Rally one, the everyday one, and none
  ([results](results/trial-routes.txt)).
- **The 41 readers accepted or delivered before** rebuild to their bytes ([results](results/other-readers.txt)). None of the
  24 Windows CE recipes reads a changed file.
- The K-UI differs from `8a5fbcc53b51` only in its build label and this reader's build, size and CRC-32
  ([results](results/kui.txt)). The complete C tests were therefore not repeated.
- The Python tests on this source: 1,842 ran in four parts beside each other, none failed; 142 skip themselves, most for files
  that are not on this machine.
- `make test-game-vga`, `check_native_test_vga.py`, the K-UI link test, `--verify-gui` (1,556 checks) and
  `check_gui_lines.py` pass.

**One check does not fit this reader.** `tests/test_stage_port_split.py --build` passes its checks of the edit values and
the last step, then stops at its check of the order in the stage's main function. It stops the same way on the unchanged
B1 reader, so this change is not the reason. The order was read in the source instead: the edit comes after every hash
of the program. The V-Rally reader changes its programs at that same step and played.

## Not established

- That the music plays on the console, and that the game's own tunes sound right with 38 voices.
- The console's sound driver, 2.02.07, was not run in the model.
