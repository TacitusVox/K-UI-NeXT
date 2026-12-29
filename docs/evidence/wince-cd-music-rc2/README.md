<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Windows CE CD music on K-UI 3.0 RC2 (28 December 2026)

**Status: replaced the same evening by [readers that save their report](../wince-cd-music-report-save/README.md); not run.** Host checks only. The round is the one of
[24 December](../../wince-cdda-all-games-test.md), whose K-UI `bfebfd03014a` is older than RC2, so its ZIP must not
be copied over RC2. No console result for it is recorded.

`KUI-WinCE-CD-Music-RC2-28DEC2026-1903-CST-fd3df5a0f801.zip`, 17,985,576 bytes, SHA-256
`017cfe2b35ab94e3abff077718dffad133239889522fd7170c77f1b1d3661d52`.

## What it is

- **K-UI `fd3df5a0f801`**: Main `cc6e7405` (K-UI 3.0 RC2, `a41ab75b56b9`) merged into `claude/project-thread-eulyl2`
  as `fd3df5a0`. The one K-UI change against RC2 is the 96-slot map that Nightmare Creatures II's module asks for
  (`465e0a39`). 4,134,424 bytes, 16 fewer than RC2. SHA-256
  `4de9870e47e4ca1591b99466ee0f756aa75d1dd507a303e75bec196b1030da95`.
- **49 CD music modules and `ce-boot.kui`**, the files of `3745ff510b53`, not relabelled. 23 replace accepted files, 27 are
  new on the card.
- **`2-BACK/`**: RC2's K-UI from the public ZIP, the 23 accepted files, and the list of the 27 new ones.

## Checks

- **The modules are the reviewed ones.** All 50 were built again from the merge and are byte for byte the files recorded
  on 24 December: 50 of 50. The build set the version text back to `3.0.0-rc.1`, which every reader carries in its launch
  line; with RC2's text each file would differ in that character and its checksums.
- **Launch preparation**, K-UI's own source from the merge with each real module, raw and 2048-byte DATA
  (`test-wince-packaged-prepare`): 49 of 49, Nightmare Creatures II also with 89 tracks. The games' kernels are not in this
  container, so the kernel's place is taken by the test's stand-in; the runs with the real kernels (54 of 54) are those of
  24 December, on `bfebfd03`.
- **K-UI:** `check_gui_lines.py`, the SCI2 link test, `stage_distribution.py --verify-gui` with the accepted files and with
  these 50 in their place, `test-shared-game-launch`, `test-gui-launch-preparation`, `test-game-vga`, the four kernel groups'
  tests, `test-wince-cdda-manatee`, `test-wince-runtime-families`, `test-wince-cooked-admission`, `test-wince-sound-restart`.
- **The accepted readers** (same version text): 83 readers built again from the merge, all the same bytes: the 24
  Windows CE recipes, 58 readers of the regular games (the stand-alone reader and Deep Fighter's among them, and some that
  have been replaced since) and Mortal Kombat Gold's current `dfd2c53fd015`. Not rebuilt: Standard
  `9209cc9e1e42` and the older files of `f8807cb16561`, `5032d31d211d`, `cc81e63ca4d2` and `d3c8472d8302`, which stay on the
  card as they are.
- **`make -k test`:** all pass but the three known to fail the same way on Main: `test-ce-gd-completion-lifecycle`,
  `test-ce-virtual-vram-copy`, `test-toy-test-switches`, which compare old source text.
- **Not done:** a console run, and anything with the games' own programs.

## The console round

Six games and one control, one launch each ([README of the ZIP](package-README.txt)). Greatest Arcade Hits 2 runs with
CD music Off, as the regular loader's one run. The control is Worms World Party with CD music On: it was heard on this
reader design (`42158ee6183e`), and the round replaces the reader of every Windows CE game that already works. The CRC-32
values are of each `0WINCEOS.BIN`, joined from the two part checksums in the kernel records under `docs/evidence`.

Known risks are listed in [the record of 24 December](../../wince-cdda-all-games-test.md#questions-for-the-console).

Packed by [package.py](package.py); [inventory](package-INVENTORY.json), [checksums](package-SHA256SUMS.txt).
