<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Reader M `38a776620a43` and K-UI `91586fca9239`: room for the Capcom logo

Star Gladiator 2 (J, and its trial) and Plasma Sword (US, Europe). Why: [the diagnosis](../../cdda-sg2-logo-memory.md).
The K-UI also brings [the menu order and six songs of 25 December](../kui-menu-songs/README.md), whose own ZIP was never
sent. The checks here are host checks. **On the console** (26 December): Star Gladiator 2 (J) and Plasma Sword (US, Europe)
run past the logo with music ([result](../../cdda-sg2-logo-memory.md#console-result-26-december-2026)).

| | |
|---|---|
| ZIP | `KUI-Logo-Fix-Menu-Songs-26DEC2026-1322-CST-91586fca9239.zip`, 19,238,954 bytes, SHA-256 `67b74588314192bdcd5f85f29bd6cea04b51b18ebcd50fac01ddedaaec07954c` |
| `KUI/boot.kui` = `KUI/runtime.kui` | 4,113,552 bytes (+916 against `e842d183f6c4`, from the menu work), SHA-256 `afb2ed86e7831770ff451a3d061b148d37f1437623eca9ae0f593e0ef57f9f05` |
| `retail-native-cdda-m.kui` | build `38a776620a43`, 376,980 bytes, CRC-32 `0F2C7A34`; replaces `9279b5b7d51b` |
| New files | six songs in `KUI/apps/music/`, 9,007,778 bytes |
| To go back | K-UI `e842d183f6c4` with reader M `9279b5b7d51b`, in the ZIP |
| Every other reader | not in the ZIP, not changed |

The ZIP is to be copied after round 2 of [the CD music discs](../../cdda-fixes-delivery.md), so that round 2 belongs to one
K-UI.

## Source

One behaviour change: the switch `TOY_SG2_ROOM` (`4b8e70dc`), which cuts the translucent list by two more steps of 4 KiB.
Then the recipe `38a77662`, K-UI's row for the file, and the reader-inputs record `91586fca`.

## Files

| File | What it is |
|---|---|
| `build.sh`, `recipes/m` | how the reader is built |
| `retail-native-cdda-m-38a776620a43.kui`, `kui-runtime-91586fca9239.kui` | the two programs as delivered |
| `console-2026-12-26/` | the owner's report rows for the three discs, as read, and K-UI's timings |
| `package.py`, `README.template.txt` | the ZIP's assembly (`package.py OUTDIR KUI_RUNTIME`) |
| `package-README.txt`, `package-INVENTORY.json`, `package-SHA256SUMS.txt` | the ZIP's own texts |
| `results/reader.txt` | the reader's bytes against the old recipe, the row tests, the VGA checks, Windows CE |
| `results/launch-answers.txt` | K-UI's launch check with the real Plasma Sword (US) |
| `results/other-readers.txt` | the 39 earlier readers, rebuilt |
| `results/trial-routes.txt` | the 46 rows, their files, and the wrong files each refuses |
| `results/kui.txt`, `results/kui-diff.txt` | the K-UI's build and checks; its bytes against `2caa104d983b` |

## Checks [PC]

- **The reader differs in four bytes** from the old recipe built with the same label: `50` to `30`, one in each disc's row.
- Its row takes the real Plasma Sword (US) program and changes six halfwords. K-UI's launch check answers READY, first and
  repeat. The programs of the other three discs are not on this machine: their rows are checked by their pinned values only.
- The 39 readers accepted or delivered before rebuild to their bytes. None of the 24 Windows CE recipes reads a changed file.
- All 46 rows take their own file. This reader's four rows refuse the old one, the shared one, the everyday one, and none.
- The K-UI differs from `2caa104d983b` only in its build label and in the reader's build and CRC-32. The complete C tests
  of `2caa104d983b` were therefore not repeated. The 1,838 Python tests were run again on this source,
  in parts beside each other, and pass; 138 skip themselves, most for files that are not on this machine.
- `make test-game-vga`, `check_native_test_vga.py`, the K-UI link test, `--verify-gui` (1,556 checks) and
  `check_gui_lines.py` pass.

## Not established

- Whether a scene later in the game fills the smaller list (5.3% below the disc's; it was 4.8%).
- Why Plasma Sword starts so slowly. This does not change it.
