<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the music of Smash Pack's menu

For [the spec](../../smash-menu-music-spec.md). Accepted on the console, 1 January 2027: "Yeah music in the menu works, and returning to the main menu starts the music again, from both Sonic Adventure and Virtua Cop 2." The module is in the release files.

| | |
|---|---|
| ZIP | `KUI-Smash-Menu-Music-01JAN2027-2235-CST-985db8db993a.zip`, 12,272,279 bytes, SHA-256 `78d3e0be61e33548407e2f888bc4b0768d098574f43e630494a38ee5f54af3c8` |
| `KUI/boot.kui` = `KUI/runtime.kui` | build `985db8db993a`, 4,149,036 bytes (`a70a9d79a899`: 4,149,028; +8) |
| `retail-smash-menu.kui` | source `5e8eaa8f`, header id `cc81e63ca4d2` (the set's), 105,384 bytes (without music: 103,092), CRC-32 `174F9594`, SHA-256 `1a5139188f32bc06c2046d4a264a1f358c1b7332924ac1c9ec99a424811dfd01` |
| Way back | K-UI `3b35c985ca2e` and the menu module without music |

## The first ZIP stopped at Smash Pack's start

`a70a9d79a899` with the module of `ed59a540` (1 January 2027, CRC-32 `633E4D13`): the console showed
`SMASH ALLOCATION EPOCH CONFIG REFUSED`, detail 1. K-UI writes the id of the modules' headers into each card config; this
module had the set's id there, but compared the config with its own. `5e8eaa8f` compares it with the set's
(`KUI_SMASH_SET_ID`). `make -f Makefile.smash-card-session-tests smash-menu-start-test` now runs the module's linked start-up
on the payload K-UI prepares: the first module fails with the console's message, the corrected one passes.
With the same K-UI, the full Toy Commander played well: the ordinary game check.

The module's recipe: `make -f Makefile.smash-menu-loader SMASH_CARD_SESSION=1 SMASH_PHASE_DIAGNOSTIC=2 SMASH_SET_ID=cc81e63ca4d2 all`.

## Checks

- The resident and the hand-off code are the delivered module's: the hand-off byte for byte, the resident but for its build id.
  New are the player (1,364 bytes), the stage's part and two switches of the raw card read.
- The stage's part ran on the owner's own menu program: eight places changed, nothing else.
- The player over two laps of the track, the card read's two new ways, and the map: see the spec.
- `retail-native-standalone.kui` and `retail-native-pack.kui` rebuilt from the merged source: the delivered bytes.
- `Makefile.smash-menu-capsule-tests`, `-loader-tests`, `-return-tests`, `-ui-tests` and `Makefile.smash-card-session-tests`: pass.
  `--verify-gui`: 1,556 checks. `check_gui_lines.py`: passes.
- `tools/check_smash_menu_loader.py` knows only modules from before the collection's save card, the delivered one included, and
  refuses this one for its capability record. That record is the delivered module's.
