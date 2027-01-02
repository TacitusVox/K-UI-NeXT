<!-- SPDX-License-Identifier: GPL-3.0-only -->
# The watch test for the tiny virtual VMU: build and PC checks

1 January 2027 (CST). **Parked: the owner runs it after 3.0. Nothing here has
run on a console.** Plan: [spec](../../vmu-lean-console-test-spec.md). Code:
[tests/vmu_lean_watch/](../../../tests/vmu_lean_watch/). Built on Opus 5.6.

- **Test reader** `036c5b91b917`, SHA-256 `3f42304e…ae76`, a changed
  `KUI/apps/games/retail-physical.kui`. Built twice from scratch, same bytes.
- **Base** `9209cc9e1e42`: the script rebuilt it from its recorded sources
  and got the delivered bytes (`3110e06f…fc18`). 3.0 RC2 and the K-UI branch
  of 2 January (`3e28fb28`) both ship that file.
- **Unchanged:** the four readers inside the module, byte for byte. Only the
  launch stage differs. No tracked reader source changed.
- **ZIP** `KUI-VMU-Watch-Test-RUN-AFTER-3.0-01JAN2027-1938-CST-036c5b91b917.zip`,
  115,453 bytes, SHA-256 `4e89f453…b1b0`, in the project files under
  `vmu-reservation-study/watch-test-parked/`. No K-UI, game data or saves.

| File | What |
| --- | --- |
| `build.json` | bytes and checksums of the base, the test reader and the unchanged parts |
| `check.txt`, `check.json` | 31 cases in the processor model, and K-UI's own scan of the module |
| `page-model.png` | the page as the linked code draws it in the model; the numbers are made up by the model |
| `programs.txt` | what the games' programs use: counts only |
| `package-*` | the ZIP's README, inventory and sums |

Repeat: `tests/vmu_lean_watch/build.py OUT`, then `check.py OUT`, then
`package.py OUT EVIDENCE ZIPS`, with the SH-4 tools on the path. `programs.py`
needs the private programs.

**What the model is.** `sh4.py` runs the linked bytes: integer instructions,
both register banks and the debug unit as the manual describes it. The chip,
the game's list handling and the clock are written for the test. It has no
caches and no real timing. The US program of Sonic Adventure 2 was not at
hand; `programs.txt` shows the Japanese one.

**Before the owner runs it:** compare 3.0's `retail-physical.kui` with the
base above. If it is newer, rebuild.
