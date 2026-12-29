<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Speed Devils (E, J, US), no music and garbled menu pictures with CD music On

For [the study](../../cdda-speed-devils-music-study.md), 25 December 2026 (UTC). Host work only: nothing here ran on a
console, no reader and no K-UI was built, and no source changed. The programs are the owner's: they are read in place,
and this folder holds addresses, sizes, counts, hashes and the halfwords the rows replace, nothing else of them.

`CORPUS` is the folder that holds `games/`; `SCRATCH` is an empty folder outside the repository. Every script takes the
three programs from `B2_CORPUS=CORPUS`. `rows.py` stops if a program is not the one the page names.

A second reader ran the first four scripts and `prototype.sh` again on 25 December 2026. All five outputs were the same
to the byte. `record_names.py` and the launch check were not run again.

| File | What it shows | Run it again |
|---|---|---|
| `rows.py`, `rows.txt` | The 20 memory halfwords for each program and the European program's 60 Hz halfword: place, old value, new value. Under each list, the checks on the program that the list rests on | `python3 -I -B rows.py > rows.txt` |
| `heap_run.c`, `heap_run.py`, `heap_run.txt` | The games' own memory code, run on the host with no reader, with the reader's block, with fix 5b's rows and with the new rows. Its parts are below | `cc -O2 -w heap_run.c -o SCRATCH/heap_run`, then `python3 -I -B heap_run.py SCRATCH/heap_run SCRATCH > heap_run.txt` (ten seconds). Name a part to run it alone |
| `reach.py`, `reach.txt` | Which routines each state of the game can reach: who uses the font pictures' memory, whether a race opens a file, whether the two picture loaders can meet, what runs after the music starts, and which words name the last 128 KB of memory | `python3 -I -B reach.py > reach.txt` (15 seconds) |
| `music.py`, `music.txt` | The places that ask for a CD track, the music level with no save, and two routines compared with games that play with music: the level (four discs) and the one that fills the interrupt table (two) | `python3 -I -B music.py > music.txt` |
| `record_names.py`, `record_names.txt` | How far the changed halfwords are from every place that K-UI's launch record names | Its header says how: `../cdda-f1-later-round-1-spec/dump_records.sh` first, then the script |
| `launch-answers.txt` | K-UI's launch check today: the three discs READY, and each record names the whole program | `B2_CORPUS=CORPUS bash ../cdda-b1-build/routes.sh TREE MAKELOG ../cdda-run-fix/retail-native-cdda-1897440c59f4.kui OUT.jsonl 1218 1219 1220` |
| `prototype.patch` | The switch, the rows and what the standing tests must learn, as one patch. Not applied to the tree | Applies with `patch -p1` at `691b5806` |
| `apply_rows.c`, `prototype.sh`, `prototype.txt` | The patch on a copy of the files it changes: the repository's own table tests on the owner's programs with the switch off and on. Then what the reader's start-up does to each program: how much of the file it keeps (all of it), the 60 Hz row, the memory rows, and the check sum afterwards | `bash prototype.sh > prototype.txt` (ten seconds) |

## The parts of `heap_run.txt`

| Part | What runs |
|---|---|
| `boot` | The heap start, the reader's block, then the first request the game makes. It is block 0, and it lies at the very top of memory |
| `cycles` | Boot, menus, and three races with the menus after each. Every fixed block of the game, at its real size and in its real order. How much is free each time, and what is refused |
| `pictures` | The game's two picture loaders on made-up picture files. Where each picture is sent from, and whether it is right to the last byte |
| `pages` | The menu engine's own loader in the smaller page block, with the real file sizes of every language |
| `recorder` | The race's recorder and the ghost: where they go, and what they take from the race block |
| `fonts` | Race data left in the font pictures' memory, then a menu start |
| `storm` | Thousands of small requests in the menus, as a limit test. The game asks for far fewer |
| `pal60`, `sixty` | The European program's 50/60 Hz change, and its main menu with and without the 60 Hz halfword |

## What to know before trusting it

- **`heap_run.c`** includes the emulator of `../cdda-f1-study-2026-12-11/emu.c`, unchanged. It runs the game's
  instructions for its memory, its picture loaders and its menu engine. There are no interrupts, no drive, no sound chip
  and no picture chip. Routines that need them are replaced, and `heap_run.py` says beside each list what they are. In
  the runs that count memory only two of them ask the pool for any: the load of the sound driver and the console's
  stereo setting. Both give it back before they return.
- **The reader's block** is taken as the reader takes it: 290,816 bytes and a 32-byte header at the bottom of the pool,
  at the game's one heap start. The reader itself does not run here.
- **The race's small blocks** are 22,944 bytes in the runs, set on the high side. The fix study worked out 8 to 16.5 KB
  from the console's page of 7 December. Most of them are the tables of six sound banks. The six largest tables on the
  disc take 24,352 bytes together.
- **`reach.py`** follows branches, calls through a loaded address, and tables of addresses. A call through an address
  that is worked out while the game runs is missed. What it lists as reached is a list of ways that exist in the code,
  not of things that happen.
- **Sounds straight from the disc.** `reach.py` finds one way from a race to a disc read, through the sound library.
  Which sounds are marked for it stands in the sound banks, which are not on hand. The page says what follows.
- **`prototype.sh`** needs a repository that holds `691b5806`. The two tests that read a linked reader
  (`tests/test_stage_memory_fit.py`, `tests/test_stage_tv60.py`) are changed in the patch but were not run, because no
  reader was built.
