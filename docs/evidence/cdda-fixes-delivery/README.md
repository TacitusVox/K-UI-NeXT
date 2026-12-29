<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Cleopatra Fortune and the fixes that needed no launch first

The record is [cdda-fixes-delivery.md](../../cdda-fixes-delivery.md). Everything here was made on the computer on
25 December 2026. No game program or disc data is in this folder; the owner's programs were read in place.

| File | What it holds |
|---|---|
| `kui-runtime-e842d183f6c4.kui` | the delivered K-UI (`boot.kui` and `runtime.kui` are both this file) |
| `results/kui.txt` | how it was built, its size and hashes, its switches |
| `results/check-gui-lines.txt` | `tools/check_gui_lines.py` on that commit |
| `results/verify-gui.txt`, `launch-records.txt`, `launch-check.txt`, `deep-fighter-admission.txt` | the checks of the built K-UI |
| `results/accepted-readers.txt`, `new-readers.txt`, `wince-readers.txt`, `wince-inputs.txt`, `other-readers.txt` | every reader rebuilt from the merged sources |
| `results/reader-inputs.txt` | the reader-inputs hash before and after |
| `results/sweep.txt`, `reader-choice.txt` | K-UI's answer for 426 programs, before and after |
| `results/own-readers.txt` | each fixed disc with its own file, first and repeat launch, and with an old record on the card |
| `results/trial-routes.txt`, `builder-routes.txt`, `route-tests.txt` | the launcher's table, with right, wrong and missing files |
| `results/vga.txt` | the VGA test, and the readers rebuilt beside it |
| `results/host-tests.txt` | the repository's own tests |
| `results/independent-reads.md` | the seven reads: verdicts, odds, findings, what no test found |
| `scripts/` | the scripts of the checks. Their paths are arguments; they need the owner's programs |
| `README.template.txt`, `CONTROL.txt`, `package.py` | the ZIP's text and its maker |
| `package-*` | the ZIP's README, results sheet, inventory and hashes |

`accepted-readers.txt` to `trial-routes.txt` were made on `16b7f9e7`, before the repairs and the menu merge. The reader
sources are the same in the delivered commit: its reader-inputs hash is the same. `builder-routes.txt` shows the older
wording of the two refusals; the wording changed in `9d363251`.
