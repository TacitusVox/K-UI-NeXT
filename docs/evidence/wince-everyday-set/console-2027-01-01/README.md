<!-- SPDX-License-Identifier: GPL-3.0-only -->
# The everyday Windows CE set on the console (1 January 2027)

K-UI `62f1fa7166a0`, composite cable, US console. Four of the five launches ran a reader of this set (`d39d3920a6c8`).

| Launch | Reader | Result | Report |
|---|---|---|---|
| Sega Rally 2 (Europe) V1.001 | new, CD music | **works** [owner] | [slot 37](slot-037.txt): 76,018 card blocks, 4,207 lost bytes (55 per 1,000), 0.5% of blocks at half speed, no CRC error |
| 4x4 Evolution (US), CD music On | 256 KiB | **works** [owner] | [slot 39](slot-039.txt): 68,714 blocks, 2,027 lost bytes (29 per 1,000), 2.4% at half speed, no CRC error |
| 4x4 Evolution (US), CD music Off | `ce-boot.kui` | **works** [owner] | [K-UI's launch record](last-launch-4x4-off.txt); this reader saves no report |
| Super Runabout (Europe) V1.002 | new, CD music | **black screen**, no report | [slot 36](slot-036.txt): launched, nothing saved |
| "Rainbow Six" | **none of this set** | picture too distorted to play | [slot 38](slot-038.txt): it was *Rogue Spear + Urban Operations* (Europe), T45002D-05, a regular game on `retail-native-cdda-r.kui` `1a35e65b2b25` |

## Super Runabout (Europe): it asks for a picture this console does not have

From the game's own files [program]; not run in an emulator.

- `SUPERRA.EXE`, function 3DF24, asks for 640 x 480 at **25 Hz** (50 Hz PAL), at 3E01A. If refused, at 60 Hz, at 3E046, its "VGA mode". If that
  is refused too it notes "Failed to SetDisplayMode()", and the main function at 3DC30 cleans up and returns: the program ends.
- The disc's own display driver (`DDHAL.DLL`, `68db614aff95`) lists what it accepts ([table](ddhal-modes.txt)). US television: 640 x 480 at 30
  only. VGA: at 60 only. European television: 25 and 30. So on a US console with composite both are refused.
- The US program asks for no rate (0, the default), one call, at 3DF72. Its display driver is the same file.
- No report is to be expected: the hold for the report starts with the first CD music command, and the program ended before one.
- This is what KISS (Europe) does, which was shown in an emulator without any part of K-UI
  ([record](../../wince-movie-freezes/kiss/README.md)). Super Runabout differs in one thing: with a **VGA** cable its second request fits, so it
  should start [inference].

So the black screen has a full explanation without the reader. **The reader itself has not been shown to work in this game.**

## Rogue Spear (Europe)

The known 50 Hz picture: with any television cable the game chooses 50 Hz, with VGA 60 ([study](../../../cdda-rogue-spear-study.md)). Already in the release
notes. Its reader is not in this set and was not changed by it.

## The other European games of the set

[`display_modes.py`](display_modes.py) over the programs at hand:

- **The Next Tetris (Europe): 50 Hz only, at both of its calls.** Expect the same failure on a US console, with VGA too [program].
- Sega Rally 2, Quarterback Club 2000, Rainbow Six, Sno-Cross: no 50 Hz request found. Sega Rally 2 and, earlier, Sno-Cross ran on this console.
- Giant Killers: its program was not at hand.

## What this leaves

- **Run on the console from this set, or the same file before:** the CD music recipe (Sega Rally 2, Resident Evil 2), the 256 KiB one and
  `ce-boot.kui`. Resident Evil 2 plays its music through the same kind of sound driver as Super Runabout.
- **Not run:** Super Runabout and Rainbow Six with CD music, any region. Rainbow Six leaves the least memory. The US discs are a fair test
  of both: same recipe, same sound drivers, and nothing in their picture set-up that a US console refuses in Super Runabout's case.
