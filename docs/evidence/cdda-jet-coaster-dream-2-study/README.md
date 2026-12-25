<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Jet Coaster Dream 2 (Japan), no picture with CD music On

For [the study](../../cdda-jet-coaster-dream-2-study.md), 25 December 2026 (UTC). Host work only: nothing here ran on a
console, no reader and no K-UI was built, and no source changed. The programs are the owner's: they are read in place,
and this folder holds addresses, sizes, counts and hashes only.

`CORPUS` is the folder that holds `games/`; `SCRATCH` is an empty folder outside the repository.

| File | What it shows | Run it again |
|---|---|---|
| `facts.py`, `facts.txt` | Both programs' identity, the three numbers in question and the one place that loads each, the pool beside each lease, who can ask the pool for memory, the map slots | `python3 -I facts.py CORPUS > facts.txt` |
| `model.sh`, `model.txt` | Each game's own start-up and its own memory allocator, run on the host: every request and its answer with no reader, with the reader's lease, and with the fix; then where the 3D library puts the drawing lists | `bash model.sh CORPUS SCRATCH > model.txt` (ten seconds) |
| `vertex_table.py`, `vertex-table.txt`, `vertex-table-maybe.txt` | How far into the 3D vertex table the game's library can read and write, and the longest vertex list its model format can hold | `B2_CORPUS=CORPUS python3 vertex_table.py > vertex-table.txt`; the stricter pass adds `--any-slot --maybe` |
| `fit-row.patch` | The proposed switch and row for the reader. A prototype: not applied to the tree | Applies with `patch -p1` at `8f2bfe5d` |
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
- **The console figures in section 4** come from reports that are already in the repository, read with
  `tools/toy_cdda_report.py`: `../cdda-stream-ports-round-1/console-2026-12-12/`, `../cdda-sci3-c1/console-2026-12-23/`
  and `../cdda-run-build/console-2026-12-24/`. The overrun count is the low half of the last word of the row `CD W`.
