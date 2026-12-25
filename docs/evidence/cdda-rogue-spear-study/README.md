<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Rogue Spear (Europe) with CD music, paper study

Scripts and outputs behind [the study](../../cdda-rogue-spear-study.md). 24 December 2026 (CST). Host work only: no reader
or K-UI was built, nothing ran on a console, and nothing here changes `src/`. The programs are private. They are read in
place and never copied. These files hold addresses, sizes, hashes, counts and answers only.

**Second read, 25 December 2026 (UTC):** every script was run again and gave the same output. Then `facts.py` got two
additions: a look at every aligned word that lies in the reader's place (section 3), and the third search for a sound port
(section 5). Every other line of `facts.txt` is as it was.

## Inputs

| Input | Size | CRC-32 | SHA-256 |
|---|---:|---|---|
| The source tree | - | - | commit `d6d839b8` |
| `RELEASE.BIN`, the disc's game program | 3,215,524 | `CDA7D79C` | `d9211e59...e881121d` |
| `1ST_READ.BIN`, its launcher | 169,120 | `6FD4BAEC` | `08547757...7ee322cc` |
| `IP.BIN` | 32,768 | `61798ECF` | `0a5edc0f...920c0ac1` |
| `AUDIO64.DRV` | 18,608 | `E88ACECD` | `9fcdbb82...4dc7f947` |
| `GINXFER.BIN` of **two other discs** (Looney Tunes Space Race, Europe; Speed Devils Online, US). Both are the same file | 8,436 | `688C64ED` | `fa121969...a51ed5b3` |

Rogue Spear's own `GINXFER.BIN` is not on hand. Its size is the same. Full hashes are in `facts.txt`.

## Files

| File | What it answers | Rerun |
|---|---|---|
| `facts.py`, `facts.txt` | The files' identities; where the program, its heap and the reader's place lie; what the borrowed call sets up; every address the program names above its own data, and every word that lies in the reader's place; what can start the relaunch; the start argument; the CD track calls, the CD level, the sound ports, the picture mode; the launcher's copy routine against the game's own; what the two notes at `8C0080F0` do after a direct start; the timers; which builds of Sega's disc and controller libraries it carries, and how many other programs do | `python3 -I facts.py --corpus=GAMES TREE RS GINXFER.BIN GINXFER.BIN` (6 s) |
| `carry.S` | The small routine of the page's commit R3. It is this study's own code, not the game's | assembled by `carry.py` |
| `carry.py`, `carry.txt` | The memory-fit edits, and a host run of two relaunches in a row with the other discs' `GINXFER.BIN`: does the fresh program get exactly the reader's changes? First without the two edits for sound port 62, then with them | `python3 -I carry.py TREE RELEASE.BIN GINXFER.BIN SCRATCH [--port62] [--rows]` (under a minute each) |
| `host.sh`, `rows.py`, `exits_show.c`, `host.txt` | K-UI's own launch proof on `RELEASE.BIN` with the page's place as a trial row: the launch record, its replay, the exits, the controller layout | `host.sh TREE RELEASE.BIN SCRATCH` (11 s) |

`TREE` is a checkout with `.deps`. `RS` is the folder with the disc's five files. `GAMES` is the `games` folder of the
owner's library of 20 November; without it, two counts are left out. `SCRATCH` is an empty folder outside the
repository.

- `host.sh` copies the harness of [`cdda-b2-seven-games-study`](../cdda-b2-seven-games-study/README.md) into `SCRATCH`
  and swaps in this folder's `rows.py`. The harness prints the trial row under its own old label, "B2 placeholder row".
- `carry.py --rows` writes the edits as text for the reader's table to `SCRATCH/rows.inc`. **That file holds halfwords of
  the program. Keep it out of the page and the evidence.** `carry.txt` has the text's SHA-256, so a builder can check it.

## Limits

- `carry.py` starts at the relaunch's last instructions, with the fresh copy already in place. It has no caches, no drive
  and no interrupts. It stands in for the reader's jumps with marker values. The build repeats it with the real ones.
- Each run ends at one instruction of `GINXFER.BIN` that the interpreter does not know, after the copy and the scan.
  What follows (set the registers, jump to the program's start) was read, not run.
- `facts.py` checks addresses that were found by reading. It does not find them by itself.
