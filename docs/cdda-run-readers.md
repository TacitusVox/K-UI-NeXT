# CD music runs for the other readers

24 December 2026. The owner: "Okay, give me a list of what to do. I want to knock this new run reader out today
and make sure we're good." The standard reader with runs (`5feb45896865`, [cdda-run-build.md](cdda-run-build.md))
passed its round the same day; four more games then passed on it as well
(`cdda-run-build.md`), so this record's launches are cleared. This record is for the other readers. Nothing here has run on a console.

## What was built [host]

Eleven of the other fourteen readers, each with its accepted switches on the SCI3 recipe with
`KUI_SCI3=1 KUI_CDDA_RUN=1` ([build.sh](evidence/cdda-run-readers/build.sh), one recipe file and one label a reader).

| Reader | Games | Current | With runs | Bytes | Payload CRC |
|---|---|---|---|---:|---|
| cart | CART, Super Speed Racing | `be05b52800ec` | `3f236a39e576` | 363,036 | `A7DE97A7` |
| exp | Expendable, Millennium Soldier | `1ad3ccc4bb61` | `64aaf27f67c3` | 374,128 | `41934C1B` |
| f | Vanishing Point | `0ccfad3329b7` | `5f4ca741dcf0` | 375,268 | `663B1392` |
| g | Cool Boarders Burrrn | `b3ece7eaa825` | `7fafa36ce7f1` | 374,048 | `F0BE0A8F` |
| h | Vigilante 8 Second Battle | `b945d92b2d6a` | `da3eaa4922b6` | 373,928 | `CD9768A3` |
| i | Disney's Magical Racing Tour | `3a739b73687d` | `e9718a3d2e29` | 374,332 | `DBC91B77` |
| c | Lake Masters Pro | `03257f9f6577` | `41f8a3f1c956` | 374,596 | `0EEB469F` |
| l | Redline Racer | `c40c5bbee67a` | `b8f5f7ae4986` | 374,232 | `688F3A2F` |
| v | Viva Rock Vegas (PAL) | `639839a7adba` | `8a2a75445dff` | 376,104 | `1BA2E21D` |
| s | Looney Tunes Space Race (EU) | `08d46058a9ed` | `3064c5959abc` | 375,476 | `CEA72AA0` |
| j | Airforce Delta, Deadly Skies | `f9f17ea86b5e` | `4c43369e3437` | 375,752 | `6980CDC9` |

Left out: D (Yamazaki, Rogue Spear) and M (Star Gladiator 2, Plasma Sword), whose current readers are not
accepted, and V, which V' replaced. S is built and K-UI takes it, but it is not packaged: no result of the
owner's is recorded for its current reader, so a result with runs could not be read.

## The K-UI [host]

`55e8593d95a2`. K-UI pins every reader here but CART's by build, size and CRC, so new files need a new K-UI. Each
of those paths now takes two files, the accepted one and the one with runs; any other is refused as before. CART's
path pins no file. The standard reader's path is unchanged.

It merges Main (`d4db8232`) and the menu line (`claude/great-darwin-yjmgfi`, `065ebbba`), as `docs/gui-lines.json`
asks. It keeps the test entries of `90dc5a7618f5`, the K-UI on the card, so it admits whatever Standard module is
there. Against `90dc5a7618f5` built with the same ID, five objects differ once debug data is stripped
([list](evidence/cdda-run-readers/results/kui-changed-objects.txt)): `games_retail.o` (the pins) and four of the
menu line's fixes.

## Checks [host]

- The 15 accepted readers rebuild byte for byte from the merged tree, and so does the standard runs reader
  (`632029122ef8…`). Two builds of each new reader gave the same bytes.
- All eleven fit. Reader j has the least room, 320 bytes (`results/room15.txt` of the runs build).
- The low reader's code is the standard's in all eleven: 10 to 15 bytes differ (the label, and the smaller lease in cart
  and exp). The helper is the standard's byte for byte in nine; cart's and exp's differ
  ([parts](evidence/cdda-run-readers/results/parts-vs-standard.txt)).
- What K-UI reads from a reader (rule bits, lease, flags) is the same with and without runs, addresses aside
  ([list](evidence/cdda-run-readers/results/published-capabilities.txt)).
- The actual launcher code with the real files: all 19 trial pressings stage their current reader (rows equal the
  earlier build's), and those of f, g, h, i, c, l, v, s and j also stage the runs reader; a wrong file is refused.
  CART and Super Speed Racing stage both files and refuse the Expendable ones. Expendable's path takes both its
  files and refuses CART's; the authored program stops at the whole-file check after it, so staging Expendable is
  **not shown** here.
- `test-game-vga`, `test-shared-game-launch`, `test-gui-launch-preparation`, the CD music route test with each
  CART file, `test-shell`, `test-music`, `test-ui-rate`, `tests/test_stage_distribution.py`,
  `test_sci2_gui_link.py` and `stage_distribution.py --verify-gui` (1,556 checks) pass.
- `check_gui_lines.py` fails on `codex/gui-priority-fixes` alone, which shares no history with this line, as it
  did for `8132389774cc`.

Not done: the real programs of these games were not at hand, so their launch checks were not replayed with the
new files; no independent read.

## The round

Four launches that matter: CART (US), Expendable (US), Vanishing Point (US), Airforce Delta last. Six optional
start-up checks: Vigilante 8 Second Battle, Disney, Cool Boarders Burrrn, Redline Racer, Lake Masters Pro, Viva
Rock Vegas. No control launches: every game has run on its current reader. The ZIP's `2-CURRENT` holds the ten
current readers and K-UI `90dc5a7618f5`.

ZIP: `KUI-CD-Music-Other-Readers-Runs-24DEC2026-1204-CST-55e8593d95a2.zip`, 16,402,973 bytes, SHA-256
`1014210b438acf851aa5b1ba6d42fb1c74961dea3f4500fdf63d3a846a84b9dd`.
