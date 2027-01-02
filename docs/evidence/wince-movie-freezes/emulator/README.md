<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Resident Evil 2's movie player in the emulator (1 January 2027)

**Its own movies are in [real-films/](real-films/README.md)**, run later the same day. This page is the search for the cause before the
owner's disc was at hand.

Resident Evil 2 (US, disc 1): its own Windows CE, program and sound driver, on a disc built from its file list. Films of Championship
Surfer and Tomb Raider Chronicles stand in for them (`build.py`, `var.sh`), and one film re-encoded to 480 x 224 at 4.5 Mbit/s, the
largest picture this player allows (`mux.py`). Two size checks are opened for the 240-line films, and two picture files of zeros are
accepted. Flycast with the card model of the movie study (`model/`; processor factor 1.6, as fitted on Surfer). So the order of the
results counts, not their exact size.

No file here holds game data. Paths are those of the working machine.

## Why the picture stops

- The pictures are decoded by a thread of the lowest priority in use (7). The game's own loop runs at 3.
- While a film plays, that loop shows the current picture and then asks Windows CE **over and over** whether the screen is done
  (`GetFlipStatus`, program address 11ECA), 370,000 to 400,000 times a second. It never sleeps there.
- So pictures are decoded only while the loop waits for the drive. Once the decoder is a little behind, its queue and the file's are
  full, nothing more is read, and it gets no time at all: the picture stands still for good. The sound goes on for a while on what is left.
- The sound clock (`KUI_CE_SOFDEC_CLOCK`) made it worse: the picture then waits for a sound that keeps running dry.

The console's own report says the same (`../console-2027-01-01/slot-030.txt`): seven of eight samples in that loop or the Windows CE
calls it makes, one in the decoder; the decoder's thread ready but not running.

## Why Championship Surfer and Tomb Raider Chronicles pass

They call `Flip` with the wait flag. Windows CE then puts the game's thread to sleep until the screen is done, and the decoder runs.
`flips.py`, `pat.py`: of 932 different programs and libraries on 86 Windows CE discs of the library, this loop stands only in Resident
Evil 2's, once on each of its two European discs. So it does on the two US discs.

## The correction tried

Two instructions of the program: the loop's jump back becomes `nop`, and `Flip` gets the wait flag (`mov #0,r6` to `mov #1,r6`).

## Results

Pictures shown per second, the longest time one picture stood, and how long the sound had run dry, over the first 15 seconds of film:

| Film | As shipped | Corrected |
|---|---|---|
| Surfer's Mattel film, 30 pictures a second | 29 pictures, then none for 12.1 s; dry 6.0 s (k1) | 30.1, 50 ms, 0 (f1) |
| Tomb Raider's FMV01, 25 a second | stuck after 1.1 s; dry 11.3 s (k3) | 23.9, 85 ms, 0 (f3) |
| Surfer's intro, 30 a second | none for 9.6 s; dry 2.9 s (i1) | 29.9, 51 ms, 0 (i2) |
| 480 x 224, 30 a second | stuck after 1.8 s; dry 5.7 s (h1) | 25.7, 84 ms, 0 (h2) |

| Further runs | Result |
|---|---|
| As shipped with the sound clock, Mattel film (the failed build's change) | 17.7, holds of 550 to 2,569 ms (k2) |
| Corrected, other card errors (seeds 2 and 3) | 25.6 and 29.9, 84 ms at most, 0 (s1, s2) |
| Corrected, a slower processor (1.9 and 2.2 instead of 1.6) | 20.0 and 16.1, 84 ms at most, 0 (s3, s4) |
| Corrected, a minute of film (Surfer's intro, FMV01) | 29.8 and 23.9, 85 ms at most, 0 (L4, L5) |
| Corrected, with the sound clock too, 480 x 224 | 25.2, 100 ms, 0 (L3) |
| The decoder's thread at the loop's priority instead (g1, g3) | no film within 15 s: that thread never sleeps |
| The report's timer look alone, as shipped and corrected (w1 to w3) | the same pictures as without it; it never asked the controller itself |
| The same with A, B, X and Y held from the film's third second (w4) | report composed after 3.06 s |

Not covered: the card itself.
