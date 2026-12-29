<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Test Drive V-Rally (US) and V-Rally 2 Expert Edition (E) with CD music, paper study

For [the study](../../cdda-v-rally-study.md). 24 December 2026 (CST). Host work only. No reader and no K-UI was built,
nothing ran on a console, and no source in this repository changed. On 25 December 2026 (UTC) a second reader ran every
script again, with the same results, and changed three files: `vrally.patch` has one more hash, `prototype.sh` runs one
more test and now stops when a test fails, and `model.sh` looks at two more areas. `stack.py` is new. The stored output
of `prototype.sh` had lacked ten lines of the older tests. The owner's two programs are read in place:

| Folder in the corpus | Program | CRC-32 |
|---|---:|---|
| `1314-T15110N-TEST-DRIVE-V-RALLY` | 2,401,060 bytes | `4F65A454` |
| `1393-T15105D-50-V-RALLY-2-EXPERT-EDITION` | 2,399,460 bytes | `9AD00B70` |

These files hold addresses, sizes, counts, hashes, answers and the rows' halfwords. They hold no program code, no
instruction listing and no disc data.

`CORPUS` is the unpacked 20 November bundle with `games/`. `SCRATCH` is a folder outside the repository, a new one for
each script. Run from this folder, with `PYTHONDONTWRITEBYTECODE=1`.

| File | What it answers | Rerun |
|---|---|---|
| `rows.py`, `outputs/rows.txt` | The six halfwords and the fixed place for each program: the old values are in the file, the call has the shape round B1 needs, one instruction loads its address word, and no word of the program names an address inside the place | `python3 -I rows.py CORPUS check` |
| `facts.py`, `outputs/facts.txt` | What a search of both programs shows, most of it with a check that stops the script if it is not so: one start-up and no second one, the heap's two ends and who reads them, the memory-card work area, the controller buffers, the sound slots, who touches a sound channel, the drivers, reads of sound memory, the picture, the exits, the serial port, the disc calls, the tracks. The routine at the borrowed call against round B1's six | `python3 -I facts.py CORPUS` |
| `twins.py`, `outputs/twins.txt` | That both discs hold one program: how much of the code is the same apart from addresses, in how many pieces, and that the four places the row changes or uses lie in such a piece | `python3 -I twins.py CORPUS` |
| `libraries.py`, `outputs/libraries.txt` | Which of the 103 discs heard with CD music, or copies of them, have the same library code, sound driver files and movie library | `B2_CORPUS=CORPUS python3 -I libraries.py CORPUS` |
| `stack.py`, `outputs/stack.txt` | How much stack the two programs need along their direct calls, with two others beside them: Spec Ops, a heard disc, and Monaco, whose stack ran into the reader's low memory. Calls through a table are not followed | `python3 -I stack.py CORPUS` (two minutes, most of it for Monaco) |
| `model.sh`, `make_model.py`, `heap_walk.py`, `outputs/model.txt` | Both programs' start-up in the shared host model, as they are and with the six halfwords: every write to the reader's place, the memory-card library's answer, and the game's heap block by block. Then again from random memory, and with random hardware answers. Last, every write to the reader's low memory and to the window of its start-up part | `bash model.sh CORPUS SCRATCH` (50 seconds, 20 MB of scratch) |
| `records.sh`, `outputs/records.txt` | The launch record K-UI would make with the two places, by K-UI's own functions: layout, row, exits, encoded and replayed, the reader's memory taken, clear of the reader's start-up part | `bash records.sh CORPUS SCRATCH` |
| `fit.sh`, `fit_rows.py`, `fit_row.c`, `outputs/fit.txt` | The two memory-fit rows through the reader's own header, on the real programs. Without the switch the table compiles to the same object. `fit_rows.py` changes a **copy** of the table in the scratch folder | `bash fit.sh CORPUS SCRATCH` |
| `vrally.patch` | The whole source change of the spec, with its tests and the new hash in the launcher's witness test, against `691b5806`. The reader file's build, size and CRC-32 in it are placeholders until the reader is built | |
| `prototype.sh`, `outputs/prototype.txt` | The patch on a copy of `691b5806`: without the switch the changed files are the old ones; round B1's own tests; the launcher's witness test; the tests of the earlier memory rows; then all of them with the switch and the two programs, K-UI's launch check, and three syntax-only compiles | `bash prototype.sh CORPUS SCRATCH 691b5806 HEADERS` (47 seconds, 70 MB of scratch). `HEADERS` is a folder in which any reader of this line was built; the last syntax check needs its generated headers |

**Outside pieces, used as they are:**

- The host model is `../cdda-f1-study-2026-12-11/emu.c` with the changes of four later evidence folders. `model.sh`
  checks the hash of the result before it adds its own.
- `records.sh` builds the tool of [the Virtual-On study](../cdda-odd-virtual-on/README.md). It passes the rows through
  the test hook of the older table of fixed places. That table and round B1's use the same checks.
- `libraries.py` takes its list of heard discs from `../cdda-per-game-triage/standing.py`, and the programs' places from
  `../cdda-b2-study-2026-12-05/corpus.py`.

**Limits:**

- The model answers no hardware. It steps over the waits for the display and for frames that `model.sh` names, and it
  stops where the game starts its sound driver. So it shows the start-up, not play. It has no memory card, no disc files
  and no interrupts.
- `facts.py` finds addresses that the program holds as numbers. An address computed at run time does not show.
- In `facts.txt`, "reached from" lists branches and loads of the address. A load found in data would show too. The one
  known case (`ACAAA730`) is named there.
- `libraries.py` compares code, not behavior. It leaves out the words a routine loads and the padding before them.
- `prototype.sh` runs production code compiled for the host, and compiles for the console without linking. No reader
  file came out of it.
