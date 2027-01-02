<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the music of Smash Pack's menu

For [the spec](../../smash-menu-music-spec.md). Not run on a console yet.

| | |
|---|---|
| ZIP | `KUI-Smash-Menu-Music-01JAN2027-2225-CST-a70a9d79a899.zip`, 12,272,336 bytes, SHA-256 `730122bdec6eb3971e2f3afd3c5f2c773ec13fbaa42da1df875a194e4b620a1c` |
| `KUI/boot.kui` = `KUI/runtime.kui` | build `a70a9d79a899`, 4,149,028 bytes (`3b35c985ca2e`: 4,147,152; +1,876) |
| `retail-smash-menu.kui` | source `ed59a540`, header id `cc81e63ca4d2` (the set's), 105,384 bytes (before: 103,092), CRC-32 `633E4D13`, SHA-256 `b399e4781ae53c5445042070f49d51434b09edd89d78dcb369c70d57c5381c55` |
| Way back | K-UI `3b35c985ca2e` and the menu module without music |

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
