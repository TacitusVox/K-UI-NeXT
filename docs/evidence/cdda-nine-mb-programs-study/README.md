<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Star Gladiator 2 and Plasma Sword, four discs

For [the study](../../cdda-nine-mb-programs-study.md), 24 December 2026 (CST). Host work only. Nothing here ran on a
console and nothing was delivered. The four programs are the owner's: they are read in place, and this folder holds
addresses, sizes, counts and hashes only.

The programs are named by one letter: T is the Star Gladiator 2 trial (Japan), J is Star Gladiator 2 (Japan), U is
Plasma Sword (US), E is Plasma Sword (Europe).

## Run everything again

    B2_CORPUS=DIR bash rerun.sh SCRATCH

`DIR` is the folder that holds `games/`. `SCRATCH` is an empty folder outside the repository. It takes about 350 MB
and a bit more than a minute. The script exports the main line at `8f2bfe5d`, applies `trial.patch`, builds five trial
readers, runs every check, and prints `same` or `DIFFERENT` for each output beside it. From an empty folder on 24
December all ten said `same`. A second reader ran it again on 25 December (UTC): ten times `same`, in about
four minutes on a busy machine.

## Files

| File | What it shows | Run it alone |
|---|---|---|
| `nine.py` | Shared by the scripts: opens the four programs, finds the same function in another of them | - |
| `facts.py`, `facts.txt` | The waits with no time limit on the way from the logo to the demo; what a CPU error does; what keeps the controller going while the main program stands; the memory pool with and without the reader; where the files on the way lie on each disc | `python3 -I -B facts.py` |
| `places.py`, `places.txt` | The table of addresses to read the freeze rows with. Given words from a report, it names each one | `python3 -I -B places.py J 8C806AD0 8C861032` |
| `trial.patch` | The prototype of the whole change, with two of its tests. The other tests are not in it, and `rerun.sh` makes the fourth launch record. Not applied to the tree | `patch -p1` at `8f2bfe5d` |
| `fit_rows.c`, `fit-rows.txt` | The four memory rows through the reader's own header, on the programs | through `rerun.sh` |
| `trial_row.c`, `trial-rows.txt` | The reader file K-UI gives each disc, from the disc's own boot sector | through `rerun.sh` |
| `map_slots.c`, `map-slots.txt` | How many map places Plasma Sword (US) needs on the owner's card, and how many pieces its track 3 may have. K-UI's own mapper on a card image | through `rerun.sh` |
| `room.py`, `trial-builds.txt` | The room left in five trial readers, one switch more in each | `python3 -I -B room.py NM KEPT NAME=BUILD_DIR...` |
| `launch-records.txt` | K-UI's reviewed record for each program, made by `tools/native_large_rows.sh` | through `rerun.sh` |
| `launch-answers.txt` | K-UI's launch check on the four programs, at both of the console's memory limits | through `rerun.sh`, with `../cdda-sg2-round-1/real_route_limit.sh` |
| `second_start.py`, `second-start.txt` | Plasma Sword (E)'s second memory start on the linked reader | `python3 -I -B second_start.py TREE BUILD_DIR 1ST_READ.BIN` |
| `freeze_rows.py`, `freeze-rows.txt` | The four new report rows on the linked reader, for each of the four programs | `python3 -I -B freeze_rows.py TREE BUILD_DIR SH_ELF_NM` |
| `rerun.sh` | All of it | above |
| `SHA256SUMS` | The hash of every other file here | `sha256sum -c SHA256SUMS` |

`TREE` and `BUILD_DIR` are `SCRATCH/tree` and `SCRATCH/b/t4`. The scripts that read programs need `B2_CORPUS` set.

## What to know before trusting it

- **The trial readers were built to measure room.** All five carry the label `1897440c59f4`, so that only the switches
  differ. The first is the accepted everyday reader byte for byte, which shows the build is right. None is kept.
- **`map_slots.c` uses made files.** Only the number of tracks, the number of data tracks and the number of pieces are
  the disc's. That each music file on the owner's card is in one piece is an assumption, so 263 is the least the disc
  needs.
- **`launch-answers.txt` does not run the map step.** Plasma Sword (US) says READY there because that harness starts
  after it. `map-slots.txt` is the answer for the map.
- **`second_start.py` runs the game's own memory code** with the reader's linked handler, in `tests/sh4_mini.py`. It
  has no interrupts, no controller and no drive. It follows `tests/test_native_heap_start.py`, which has to learn the
  same three things: five start rows, the long map's stack top, and a DIRECT32 record's empty dispatch cell.
- **`freeze_rows.py` makes the stack itself.** It reads each game's own interrupt entry and stores the words in its
  order, with values of its own. The names it then prints for places are not from a freeze.
- **`facts.py` finds a wait by its shape:** a loop whose last instruction goes back to its first and that neither
  counts nor compares sizes. It looks only at functions the study names. The logo's own program, `CAP_LOGO.BIN`, is
  not on hand.
- **Not in these scripts:** the stack depth (9,460 bytes), the later memory blocks and the seven logo files. The study's
  section 3 says how they were found.
- **`places.txt`:** a star marks a function that is in a program but that nothing in it leads to.
