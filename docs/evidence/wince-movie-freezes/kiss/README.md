<!-- SPDX-License-Identifier: GPL-3.0-only -->
# KISS Psycho Circus: why the European disc is black and the US disc stops (1 January 2027)

Both causes were found with the owner's discs in Flycast, without any part of K-UI in it. US T41901N V1.000, Europe T40506D 50 V1.100.

## Europe: a 50 Hz picture that the console does not have

The program's display set-up (`CLIENTDC.EXE`, function 75914) first asks DirectDraw for 640 x 480 at **25 Hz**, the 50 Hz European
television picture. Windows CE allows that only on a console set to PAL with a television cable. On a US console, and with a VGA cable on
any console, it answers DDERR_INVALIDMODE. The program does not handle that. It goes on without a display object and ends about 4.4 s after
power-on, as it loads its first picture (`menu/take2logo.pvr`).

| Emulated console | Result |
|---|---|
| NTSC, television cable | refused, the program ends: black |
| NTSC, VGA | refused, black |
| PAL, VGA | refused, black |
| PAL, television cable | runs, and asks for 50 or 60 Hz |
| **NTSC, television cable, 60 Hz asked first** (one byte of the program, 75932: `mov #1,r9` to `mov #0,r9`) | runs: logos, title, memory card page |

So CD music and the reader have no part in it. The US disc is the one to play. A change that answers this for every European disc would
be a step of its own.

## US: out of memory

"The first intro movie after the main menu" is no movie. It is the game's own scene, a camera flight over the roofs. Free memory,
without any reader:

| | Free |
|---|---|
| at the first logo | 923 pages (3,692 KiB) |
| as the scene begins | 242 |
| at its end | 211 (844 KiB) |
| in the first room, in play | 147 (588 KiB) |

The CD music reader takes 640 KiB off the top of memory, 128 of them only because K-UI's own stage and stack lie above it, and 345 KiB
for the music's sound buffer in the game's process: 985 KiB, 247 pages. Taken away in the emulator by a lower end of memory:

| Taken away | Result |
|---|---|
| nothing | plays on |
| 160 pages (the 640 KiB) | plays on, 51 pages left at the scene's end |
| **247 pages (all of it)** | **last new picture in the camera flight; the game's process then ends. Where Mike's console stopped** |

With CD music Off the US disc has run without trouble on the console (21 November 2026). Half the sound buffer and no room above the
pool would still take 685 KiB, more than the 588 free in the first room. So music in KISS needs a much smaller reader, about 300 to
400 KiB in all, which is a design of its own. Later rooms were not measured.

## Files

`pe.py` disassembles a program with its strings and imports; `hz.txt` and `mv_us.txt` are the traced places. `run2.sh` and `host2.c` run
a disc and save states; `ks.sh` goes from power-on into the first level; `th.py` lists processes and threads in a memory picture. No file
here holds game data. Paths are those of the working machine.
