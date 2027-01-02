<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Quake III Arena (US): CD music, the study's evidence

1 January 2027. The PC checks behind [the plan for step C](../../pack-quake3-cdda-spec.md). Nothing here is built into
K-UI or a reader, and nothing ran on a console.

The owner's files are read in place and are **not in this repository**: `IP.BIN`, `1ST_READ.BIN`, `QUAKE3/INTRO.BIN`,
`QUAKE3/Q3_USA.BIN` and the two `AUDIO64.DRV`. The outputs hold addresses, counts, sizes, hashes, the three halfwords of
the row and answers. They hold no program code and no disc data. Disassemblies stayed in private scratch.

`FILES` below is the folder the owner's ZIP was unpacked into, `SCRATCH` any empty folder. Run every script with
`PYTHONDONTWRITEBYTECODE=1`, the Python ones with `python3 -I`.

| Script | What it answers | Output | Time |
|---|---|---|---|
| `rows.py FILES check` | The disc's identity, the two programs' sizes and hashes, the three halfwords the row changes and the CRC-32 after them, the memory before and after, the shape of the borrowed call, who else names the place | [rows.txt](outputs/rows.txt) | a second |
| `facts.py FILES` | What a search of the game program shows: the start, the memory steps, the launcher's notes, the way out, the sound channels, the CD music calls, the sound driver, the timers. Most lines have a check that stops the script | [facts.txt](outputs/facts.txt) | a few seconds |
| `model.sh FILES SCRATCH` | The game's start on the shared PC model, as on the disc and with the row: where the pool and the level memory start, who writes the reader's place, its low memory, its start-up window and the interrupt table | [model.txt](outputs/model.txt) | about a minute |
| `records.sh FILES SCRATCH` | K-UI's own functions on the game program with the place added: the launch record, the exits, the lease | [records.txt](outputs/records.txt) | seconds |
| `fit.sh FILES SCRATCH` | The memory row through the reader's own header on the game program: found, applied, refused for anything else; the catalog unchanged without the switch | [fit.txt](outputs/fit.txt) | a second |

`rows.py FILES header` prints the place as the one line `records.sh` compiles in. `fit_rows.py` and `fit_row.c` are
`fit.sh`'s two parts.

## Limits

- **The model** (`docs/evidence/cdda-f1-study-2026-12-11/emu.c` with the later patches, built by `model.sh`) has no disc,
  no interrupts and no memory card. The disc library's start is stepped over. It stops where the game gives up after the
  first file it cannot open, about 350,000 steps after the borrowed call. It shows the start-up, and nothing of play.
- **`facts.py` is a search, not a run.** "Loads" are instructions that read a literal word. "Reached from" lists can hold
  a data word that looks like a call; they cannot miss a direct call. A call through a table of addresses is not seen.
  The two walks in the sound part treat every loaded address as code, so they reach more than ever runs.
- **`records.sh` uses a copy of an older evidence script** (`docs/evidence/cdda-odd-virtual-on/build.sh`) and adds one
  source file to the copy's list. The repository's script is not changed. With the exit rules off it prints `NO RECORD`:
  this game's exits are found by the rule pass, which K-UI has on.
- **`fit.sh` adds the row to a scratch copy** of the catalog. The tree's catalog is not changed.
- K-UI's whole launch route was not run: the folder lookup of the plan's commit K1 does not exist yet.
- The European disc's program (`Q3_EUR.BIN`) is not on hand. Nothing here is about it.
