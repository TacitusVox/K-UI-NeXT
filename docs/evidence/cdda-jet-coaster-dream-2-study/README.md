<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Jet Coaster Dream 2 (Japan), no picture with CD music On

For [the study](../../cdda-jet-coaster-dream-2-study.md), 25 December 2026 (UTC). Host work only: nothing here ran on a
console, no reader and no K-UI was built, and no source changed. The programs are the owner's: they are read in place,
and this folder holds addresses, sizes, counts and hashes only.

`CORPUS` is the folder that holds `games/`; `SCRATCH` is an empty folder outside the repository.

A second reader ran every script again on 25 December: the outputs are the same. `fit_row.sh` ran on `8f2bfe5d`,
`0378d052` and `691b5806`, where Cleopatra Fortune's reader is merged; the launch check ran on the study's own tree,
`d6d839b8`.
Cleopatra Fortune's build has compared all 426 programs since, and only that game's line moved
(`../cdda-cleopatra-build/results/routes-426.txt`). `walk_lists.c` and its output are the second reader's.

| File | What it shows | Run it again |
|---|---|---|
| `facts.py`, `facts.txt` | Both programs' identity, the three numbers in question and the one place that loads each, the pool beside each lease, who can ask the pool for memory, the map slots | `python3 -I facts.py CORPUS > facts.txt` |
| `model.sh`, `model.txt` | Each game's own start-up and its own memory allocator, run on the host: every request and its answer with no reader, with the reader's lease, and with the fix; then where the 3D library puts the drawing lists | `bash model.sh CORPUS SCRATCH > model.txt` (ten seconds) |
| `vertex_table.py`, `vertex-table.txt`, `vertex-table-maybe.txt` | How far into the 3D vertex table the game's library can read and write, and the longest vertex list its model format can hold | `B2_CORPUS=CORPUS python3 vertex_table.py > vertex-table.txt`; the stricter pass adds `--any-slot --maybe` |
| `walk_lists.c`, `walk-lists.txt` | The same question answered by running the library, not reading it: its three routines that fill the table, on made-up lists of every type, from the last start and with the longest list | `cc -std=c11 -O2 walk_lists.c -o SCRATCH/walk_lists`, then `SCRATCH/walk_lists CORPUS/games/607-T41201M-JETCOASTER-DREAM2/1ST_READ.BIN > walk-lists.txt` (two seconds) |
| `fit-row.patch` | The proposed switch and row for the reader. A prototype: not applied to the tree | Applies with `patch -p1` at `8f2bfe5d` and, with moved lines, at `691b5806` |
| `fit_row.c`, `fit_row.sh`, `fit_row.txt` | The row through the reader's own headers on the real program, then the sound-channel row the program already has, in the reader's order | `bash fit_row.sh TREE CORPUS SCRATCH > fit_row.txt`, with TREE at or after `0849b06e` |
| `launch-answers.txt` | K-UI's launch check today: both games READY | `B2_CORPUS=CORPUS bash ../cdda-b1-build/routes.sh TREE MAKELOG ../cdda-run-fix/retail-native-cdda-1897440c59f4.kui OUT.jsonl 606 607` |

## What to know before trusting it

- **`model.sh`** runs the game's code, not the reader's. It makes the three allocator calls the reader's start-up stage
  makes, in the same order (`native_allocate_bottom`, `src/loader/vmu_native_heap_probe_stage.c`), and changes the one
  halfword as the stage would. It has no interrupts, no drive and no graphics chip, so it stops in the game's first wait,
  after all three requests. The emulator and its settings are `../cdda-odd-yamazaki/model.sh`'s; the script checks
  the emulator's SHA-256.
- The model does not follow the library's sharing-out of the vertex buffer between its lists, which is floating-point
  work, so only the buffer's address and the two frames' first addresses are printed. The 16 MB memory file it reads
  them from holds the program; it stays in SCRATCH and is deleted at once.
- **`vertex_table.py`** is `../cdda-odd-yamazaki/work_area.py` pointed at this program; that script's text says what it
  follows. Negative offsets in its output stand for a model with a negative point number, which would already break the
  game without a reader. One of the 18 loads it lists as not reached, `8C1C9328`, is a data word in a table, not an
  instruction.
- **What `vertex_table.py` does not follow.** Its notes name each jump whose target it does not know. Three kinds
  hold the table's address:
  - the jumps to the two shorter fill forms' routines (`8C1B0B3C`; `8C1C9456`, listed with `--maybe` only).
    `walk_lists.c` runs both;
  - the five in `8C1B1128`. They go to the 112 routines that the script follows separately;
  - the six in `8C1C8C36`. They go to 34 routines that it does not follow: 32 named in the tables `8C21DCF4` and
    `8C21ECF4`, and two named at `8C21FCF4` (`8C20DEC8`, `8C20D644`). The second reader read these: each takes a
    point's number as a signed halfword, times 32, so none goes past 0x100000 bytes. No script of that is kept.
- **`walk_lists.c`** works out integers, addresses and branches exactly, and no floating-point values. It does not try
  negative starts or numbers.
- **The console figures in section 4** come from reports that are already in the repository, read with
  `tools/toy_cdda_report.py`: `../cdda-stream-ports-round-1/console-2026-12-12/`, `../cdda-sci3-c1/console-2026-12-23/`
  and `../cdda-run-build/console-2026-12-24/`. The overrun count is the low half of the last word of the row `CD W`.
