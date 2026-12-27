<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the Mortal Kombat Gold study

For [the study](../../cdda-mk-gold-study.md). All of it ran on a PC. No game program or data is kept here: `B2_CORPUS` names a
folder with `games/ID/1ST_READ.BIN` and `startup-info.json` for the two IDs in `mk_rows.py`.

| File | What it does |
|---|---|
| `mk_rows.py rows` | Assembles the replacement for the loading routine. Result: `results/rows.txt` |
| `mk_rows.py test` | Runs the routine before and after, on the game's own code. Result: `results/read-test.txt` |
| `mk_rows.py channels` | The three halfwords that keep the game off channels 62 and 63, checked against the programs. Used by [the channels round](../cdda-mk-gold-channels/README.md) |
| `memory.py` | The fixed blocks and the movie player's size. Result: `results/memory.txt` |

The form of the rows and the test are those of [the sound-memory study](../cdda-sound-memory-games-study/README.md). V1.006 was tested with
the disc list of V1.001, because its own is not here.
