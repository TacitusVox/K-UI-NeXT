<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Reader `1d2c1d1df3ee` and K-UI `8a5fbcc53b51`: Speed Devils' controller shutdown

Why, and what the change is: [the page](../../cdda-speed-devils-pal-stop.md). **Console-run on 26 December 2026** on Speed
Devils (Europe): the owner, "Speed Devils Europe is fixed" ([files](console-2026-12-26/)). The checks below are the PC's.

| | |
|---|---|
| ZIP | `KUI-Speed-Devils-Fix-26DEC2026-1430-CST-8a5fbcc53b51.zip`, 12,516,828 bytes, SHA-256 `8795687936445b7939af5176b761f2af03b82b0b2c5292c0df8bf2a5725f9059` |
| `KUI/boot.kui` = `KUI/runtime.kui` | 4,113,552 bytes (no change against `91586fca9239`), SHA-256 `d962597e955ea0938fa88b2bb2d5524be946bb8e2b18b78fdf28719dda2ed654` |
| `retail-native-cdda-rows.kui` | build `1d2c1d1df3ee`, 376,924 bytes, CRC-32 `493BCB92`; replaces `4f931ddd3515` |
| Its discs | Speed Devils (US, Europe, Japan), Jet Coaster Dream 2, Freestyle Scooter, Stunt GP, Incoming (US, Europe), Expendable (Japan) |
| To go back | K-UI `91586fca9239` with `4f931ddd3515`, in the ZIP |
| Every other reader | not in the ZIP, not changed |

## Source

One behaviour change, the switch `TOY_EARLY_SHUTDOWN`; then the recipe `1d2c1d1d`, K-UI's row for the file, and the
reader-inputs record `8a5fbcc5`.

## Checks [PC]

- **The reader** against the old recipe built with the same label: the worker and the stage that carries it differ, the
  other five parts are the same bytes; one function changed size, by 4 bytes ([results](results/reader.txt)).
- **The model on Speed Devils (Europe)'s own program** passes; the US and Japanese programs are not on this machine, so
  their tests skip. December's comparison found the same driver code in all three.
- **K-UI's launch check** on the real program: READY, first and repeat ([results](results/launch-answers.txt)).
- All 46 rows take their own file. This reader's nine rows refuse the old one, reader M, the everyday one, and none
  ([results](results/trial-routes.txt)).
- **The 40 readers accepted or delivered before** rebuild to their bytes ([results](results/other-readers.txt)). None of the
  24 Windows CE recipes reads a changed file.
- The K-UI differs from `91586fca9239` only in its build label and this reader's build, size and CRC-32
  ([results](results/kui.txt)). The complete C tests were therefore not repeated.
- The Python tests on this source: 1,842 ran in four parts beside each other, none failed; 142 skip
  themselves, most for files that are not on this machine.
- `make test-game-vga`, `check_native_test_vga.py`, the K-UI link test, `--verify-gui` (1,556 checks) and
  `check_gui_lines.py` pass.

## Not established

- How often a frame falls there. One good launch does not prove the stop gone.
- Why Speed Devils loads slowly. This does not change it.
