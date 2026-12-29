<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Readers `9f98ffd68fd3` (Fire Pro) and `1f7932f2ca10` (Roadsters, diagnostic), K-UI `51b1fc82c79d`

Why, and what each change is: [Fire Pro Wrestling D](../../cdda-fire-pro-wrestling-d.md#the-gaps-what-is-built-26-december-2026),
[Roadsters](../../cdda-roadsters-reboot.md#the-diagnostic-reader-1f7932f2ca10). **Run on the console on
26 December 2026** ([reports](console-2026-12-26)): Fire Pro's gaps are gone, 0 in 162 seconds of music. Roadsters is still
broken: both versions rebooted with no page. [The cause](../../cdda-roadsters-reboot.md) was found on the PC afterwards. The checks
below are host checks.

| | |
|---|---|
| ZIP | `KUI-Fire-Pro-Fix-Roadsters-Diag-26DEC2026-1559-CST-51b1fc82c79d.zip`, 12,517,901 bytes, SHA-256 `ad1463a174868880e09d73d5af5f8a9c38f8f7fa0a85fe8a39a357a169ad646e` |
| `KUI/boot.kui` = `KUI/runtime.kui` | 4,113,720 bytes (+168 against `a4a604100142`) |
| `retail-native-cdda-fp.kui` (new) | build `9f98ffd68fd3`, 375,824 bytes, CRC-32 `84A093B3`: Fire Pro Wrestling D (Japan) |
| `retail-native-cdda-rd.kui` (new) | build `1f7932f2ca10`, 381,556 bytes, CRC-32 `0E80C8BF`: Roadsters (Europe, US) |
| Every other reader | not in the ZIP, not changed; the b1 and sm files stay for their other discs |
| To go back | K-UI `a4a604100142`, in the ZIP |

## Source

- Fire Pro: the switch `TOY_CDDA_AT_ONCE` (`070cac7a`), the recipe `9f98ffd6`.
- Roadsters: the switch `TOY_TRAP_PAGE` (`515467fc`, with `ab0d87a2`), the recipe `1f7932f2`. Its first build, `98637a05d912`,
  was never delivered: its other page, for the game's own exit, had lost the registers.
- K-UI: the two files' rows (`b1d58f8c`, `2b0f4331`), and the reader-inputs record (`51b1fc82`). It is built with
  `NATIVE_STANDARD_MANIFEST=docs/evidence/sci4-test-kui/vga-standard-sci4-test.h`, as `a4a604100142` was.

## Checks [PC]

- **The re-read at once:** the card tests with the switch on (102,065,195 checks, one new case for it) and off; the window
  tests; the run tests. Three deliberate breaks of the rule are all caught.
- **The trap page:** the linked reader is run with both programs' own handler code, seven ways in: a jump to the exit, and in
  each program an exception, an interrupt and an empty pointer. The page shows each time. The game's own exit still shows its page with
  its registers.
- **Both readers, linked:** the family's checks pass, but for one whose sizes are pinned to other recipes. It fails the same way
  with the switch off.
- **K-UI's launch check** on the three real programs: READY, first and repeat, with the launch records they had
  ([results](results/launch-answers.txt)).
- **All 46 rows** take their own file, unaltered, and refuse the wrong ones; discs without a row still get the everyday reader
  ([results](results/trial-routes.txt)).
- **The 42 readers accepted or delivered before** rebuild to their bytes, and so do the 24 Windows CE recipes
  ([results](results/other-readers.txt)). The 42 ran at `b1d58f8c`; after it only lines under `TOY_TRAP_PAGE` changed.
- The Python tests: 1,842 ran in three parts, none failed; 142 skipped themselves.
- The VGA tests, the K-UI link test, `--verify-gui` and `check_gui_lines.py` pass ([results](results/kui.txt)).

## Not established

- That Roadsters' page appears on the console. The user breaks and the start-up ROM exist in the PC run as a model only.
- `tests/test_toy_cdda_card_mutations.py` says little here. Of its 203 changes 15 were caught; the rest no longer build or
  apply with its own recipe. One of them, tried on the source before this work, does not build there either.
- There was no independent read of the two changes.
