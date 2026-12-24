# CD music runs for the other readers

24 December 2026. The owner: "Okay, give me a list of what to do. I want to knock this new run reader out today
and make sure we're good." The standard reader with runs (`5feb45896865`, [cdda-run-build.md](cdda-run-build.md))
passed its round the same day; four more games then passed on it as well
(`cdda-run-build.md`), so this record's launches are cleared. This record is for the other
readers. Ten of them passed on the console the same day; S has not been run.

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

## The console result, 24 December 2026 [console]

Files: `docs/evidence/cdda-run-readers/console-2026-12-24/`. K-UI `55e8593d95a2` on all four; each game used the
reader meant for it and saved its report (slots 7 to 10).

| Game | Reader | `RUN ARM SHORT BLK BAD` | SD BLOCKS, PIO, OVR, CRC | From runs | OVR share | Music: blocks, underruns |
|---|---|---|---|---|---|---|
| Airforce Delta (US) | j `4c43369e3437` | 618, 3, 26,094, 0 | 28,155, 54, 522, 0 | 93% | 1.9% | 29,491, 0 |
| Expendable (US) | exp `64aaf27f67c3` | 727, 0, 32,450, 0 | 34,111, 88, 699, 0 | 95% | 2.0% | 52,254, 0 |
| CART (US) | cart `3f236a39e576` | 1,382, 2, 62,567, 0 | 64,353, 335, 1,362, 0 | 97% | 2.1% | 25,226, 0 |
| Vanishing Point (US) | f `5f4ca741dcf0` | 784, 3, 31,263, 0 | 34,729, 93, 632, 0 | 90% | 1.8% | 26,669, 0 |

The owner: "Air force delta seemed okay, not sure if it was different. Expendable was a LOT more playable but maybe
a tiny bit of input lag remained. CART seemed very responsive (not sure if it was a problem before). Vanishing point
still had a decent amount of lag, though probably not as much as before".

Result: **the round passes.** No bad run, no CRC error, no underrun, no refused or failed music stream, no fault page.
Expendable's staging, which the host checks could not show, is shown here.

**The six readers Vanishing Point stands in for** (g, h, i, c, l, v) ran later the same day (next section).

### The lag left in Vanishing Point

- The game sent no read while its music played: `CD ST RD` is 0 [code: `toy_cdda_player.c` counts every read command
  that arrives in a playing state]. So its disc reads, and runs with them, are not at work during play with
  music. The same row is 0 on Re-Volt and Expendable. **So these files do not explain why those two feel better.**
- The music's own card work: 3.98 s of visits for 77.4 s of music (5.1%), longest visit 2.96 ms. On 19 December,
  without runs: 4.03 s for 73.6 s (5.5%), longest 2.88 ms. Expendable today: 5.6%, 2.95 ms. Vanishing Point's cost is
  not higher than that of a game the owner calls far more playable.
- What is left [inference]: that steady music cost weighing more on this game, or the game or K-UI's route
  without the music. One launch with CD music Off separates the two. **Shelved by the
  owner on 24 December** ("Just shelve that issue for later. Game works."), so that launch is not asked for
  ([shelved.md](shelved.md)).

## The last six games, 24 December 2026 [console]

Files: `docs/evidence/cdda-run-readers/console-2026-12-24-last-six/`. K-UI `55e8593d95a2`; each game used the reader
meant for it and saved its report (slots 11 to 16).

| Game | Reader | `RUN ARM SHORT BLK BAD` | SD BLOCKS, PIO, OVR, CRC | From runs | OVR share | Music: blocks, underruns |
|---|---|---|---|---|---|---|
| Vigilante 8 Second Battle (J) | h `da3eaa4922b6` | 323, 18, 13,147, 0 | 16,002, 377, 409, 0 | 82% | 2.6% | 27,226, 0 |
| Disney's Magical Racing Tour (US) | i `e9718a3d2e29` | 1,082, 9, 47,735, 0 | 50,363, 1,238, 1,061, 0 | 95% | 2.1% | 21,372, **156** |
| Cool Boarders Burrrn (J) | g `7fafa36ce7f1` | 86, 13, 3,174, 0 | 38,343, 914, 1,879, 0 | 8% | **4.9%** | 5,045, 0 |
| Viva Rock Vegas (PAL) | v `8a2a75445dff` | 267, 15, 6,346, 0 | 7,928, 195, 152, 0 | 80% | 1.9% | 21,518, 0 |
| Lake Masters Pro (J) | c `41f8a3f1c956` | 678, 1, 29,722, 0 | 31,211, 6, 655, 0 | 95% | 2.1% | **0**, 0 |
| Redline Racer (J) | l `b8f5f7ae4986` | 442, 13, 12,723, 0 | 16,135, 76, 277, 0 | 79% | 1.7% | 23,246, 0 |

The owner: "Vigilante 8 may have felt slightly better. Still had lag. Disney game had zero lag but may have still had
framerate slowness? The game never ran great. Cool boarders feels really smooth with zero lag. Flintstones didn't
change much and still played like garbage (probably due to beta). Lake masters was the same. Finally redline racer
feels quite smooth! I think that one gave me trouble last time".

Result: **the round passes.** All six start and play on their runs readers; no bad run, no CRC error, no fault page.

- **Disney's 156 underruns are not new with runs.** Its two launches of 19 December on `3a739b73687d` had them too:

  | Launch | Music blocks | Underruns, per 10,000 | Read again | Streams with, without a timer | Timer word |
  |---|---|---|---|---|---|
  | 19 Dec, EU | 19,808 | 123, 62 | 999 (5.0%) | 7, 1,181 | `11226` |
  | 19 Dec, US | 10,697 | 55, 51 | 412 (3.9%) | 7, 521 | `11226` |
  | 24 Dec, US, runs | 21,372 | 156, 73 | 1,107 (5.2%) | 8, 1,263 | `11226` |

  The pattern is the same: early on the reader lets go of the game's spare timers and nearly every later music stream
  runs without one. No other game here does. That this causes the underruns is an inference. The rate is
  somewhat higher than on either earlier launch; one launch each, played differently, cannot say whether that means
  anything. Runs were hardly at work beside the music: one read command came while it played, as on 19 December.
- **Lake Masters Pro's empty music rows are not new either.** On 19 December on `03257f9f6577` every music row was 0 as
  well: the game sent no play command in either launch. So reader c's CD music has not been shown on a console, with
  runs or without; the game's start and disc reads have.
- **Cool Boarders' 4.9% overruns** are Marionette Handler 2's pattern. One run counts at most one overrun, so at
  least 1,793 of the 1,879 came from single-block receptions, 5.1% of about 35,200. Only 8% of its blocks came by
  runs. Lost receptions are read again. No earlier page 2/2 exists for this game.
- No control launch is needed for the verdict: a Lake Masters control would show the same zeros, and Disney's two
  earlier reports are its control. The owner, asked about Disney: "I didn't notice Disney's music cutting but it felt
  like the framerate was a little choppy. [...] it was just as bad last time. Still, not a focus right now." So no Disney
  launch on `2-CURRENT` is asked for.

## Becoming the delivered CD music readers

"Delivered" here means the readers the owner's card uses and later builds are compared with. CD music readers are
manual-copy only (`AGENTS.md`), so no distribution file, updater catalog entry or K-UI build changes with this.

**Done:** all ten packaged readers and the standard one have passed on the console.

**Needed:** the owner's word that the runs readers are accepted. Not given yet.

**Ready:**
- The baseline: [reader-builds-runs.txt](evidence/cdda-run-readers/reader-builds-runs.txt), twelve readers.
  [check-runs-readers.sh](evidence/cdda-run-readers/check-runs-readers.sh) rebuilds and compares them, about two minutes.
  From a clean worktree at `576ed63b` all twelve are the delivered bytes
  ([output](evidence/cdda-run-readers/results/check-runs-readers.txt)). It takes over from `reader-builds-c3.txt`, which stays the record
  of the fallback readers and of D and M.
- K-UI `55e8593d95a2`: takes both files of every reader. No new K-UI is needed.
- The entry for `accepted-progress.md`, to go in on the owner's word:

  > ## CD music readers with SCI3 and runs, 24 December 2026
  >
  > The standard CD music reader is `5feb45896865` and the readers of `docs/cdda-run-readers.md` are the runs builds,
  > on K-UI `55e8593d95a2`. Console: seven games on the standard reader and ten on the other readers, all played with no
  > fault page. 331,890 blocks came by runs in the seventeen launches; four runs ended on a failed check, all in UEFA
  > Dream Soccer, and were read again. Bytes: `reader-builds-runs.txt`. The readers before them
  > (`reader-builds-c3.txt`) stay valid on the card. Known and open: input lag in Vanishing Point and Vigilante 8 Second
  > Battle ([shelved.md](shelved.md)); Disney's music underruns, as before runs; Lake Masters Pro asked for no CD music
  > in the time played.

**Not in the way, but open:**
- D (Yamazaki, Rogue Spear) and M (Star Gladiator 2, Plasma Sword) have no runs build: their current readers are not
  accepted. S (Looney Tunes, EU) has one, not packaged: no result is recorded for its current reader.
- The run code has had no independent read. The console rounds passed without one; a read is advised before the
  line goes to Main.
- Main does not have this line. `claude/project-thread-wnfca3` contains all of Main (`d4db8232`) and is about 280
  commits ahead, the whole regular-games and CD music line with it. Taking it to Main is a decision of its own.
