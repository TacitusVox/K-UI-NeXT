<!-- SPDX-License-Identifier: GPL-3.0-only -->
# NBA Showtime: NBA on NBC with its CD track

1 January 2027. US disc T-9706N V1.003 and European disc T-9706D-50 V1.001. Both hold the same program, byte for byte, and the same files.

**State: the US disc ran on the console the same evening and works, with its CD track.** The owner: "NBA seems to work just fine". The European disc was not run.
One reader file, `KUI/apps/games/retail-native-cdda-sm3.kui`, build `23d4e4e0b050`, and K-UI `cd5c23ea5103`, which picks it for these two discs only
([record](evidence/cdda-nba-showtime-build/README.md)). The reader is in the distribution, and **the K-UI after `3b35c985ca2e` starts both discs with CD music On**.

Tags: [console] seen there, [PC] the game's own program run on the PC model, [code] read in K-UI, [program] read in the game's program.

## Why it stopped

1. **It loads its sounds from the disc straight into the sound chip's memory** [PC], as NFL Blitz 2000 does
   ([that story](cdda-few-tracks-failures.md)). Our readers put disc data into main memory only, so each of them refuses the first such
   read, `BALLETC.KAT` into `00820080`. Five sound files are loaded this way before the title.
2. **Its controller library is set up in a way that the reader refuses** [PC]. The library is the one of NFL Blitz 2000, instruction for
   instruction. But this game's start-up changes one pointer of that library, the one to its lock, to the uncached address of the
   same place. The reader knows only the cached one and stops at the first controller reading.

## The change

The reader's start-up part changes 49 halfwords of the program in memory, after it has checked the whole program. The files on the card stay
as they are.

| Where | What |
| --- | --- |
| `8C0F9E80`, `8C0F9EC8` and the word at `8C0F9F40` | The game's own routine that loads a sound file: each sector goes through the routine's own buffer and is copied on with the sound library's writer. This is the change of NFL Blitz 2000 and Hydro Thunder at this program's addresses |
| `8C0E0650` | One store in the start-up becomes a NOP, so the lock's pointer stays as it is in the file and in NFL Blitz 2000 |

The worker, the part that runs beside the game, is the one of reader `sm2` (`9f5c2a7d1a29`) but for the build number. `sm2` itself and its games stay as they are.

## What the CD track holds

**It looks like the announcer, not the songs** [program]. On the console the game asked for 35 pieces, 1.4 seconds each on average [console], which fits.

- The track is 71 minutes long. The game plays it in pieces: a start and a length, from its sound scripts (the `.BNK` files).
- **312 of the 349 scripts have no sound file of their own:** 275 named after players (`SC_…`), 30 after teams (`TM_…`), six named
  `SCA_TAKE`, `SCA_MAKE`, `SCA_MAK1`, `SCA_MAK2`, `SCA_ISIH` and `SCA_MISC`, and `ALLCREAT`. What they play can only come from the CD track.
- The loudness of the CD track is the second of three settings, and the menu's second line is ANNOUNCER VOLUME. The songs are streams (`.STR`) with a
  setting of their own.
- **One piece at a time.** The game lets the next one start only after the last one's length and a quarter second more, and when the drive no longer
  says that it plays. A call that comes earlier is dropped. So the reader must say when a piece has ended, and it does: 3 while it plays, 1 after
  that [code]. NFL Blitz 2001 has the same sound library and played eight pieces in a row on the console.
- **A disc read ends a piece,** in the reader as in a real drive, which has one pickup [code]. The game holds its player back around its own reads.

So the thing to listen for is a voice in the game itself, and menus without CD sound are no fault.

## 50 or 60 Hz

The start-up asks for a VGA cable first and then for the TV standard in the console's own flash memory [program]. It never asks the disc. So the European disc
should run on a US console as the US disc does, at 60 Hz. This was read, not run.

## On the PC

- **Before:** 5 of 138 disc reads ask for a place in sound memory, and the reader's check refuses the controller library. **After:** none of 725, and the check
  passes, with the same answers as NFL Blitz 2000.
- **Loading is the same:** the same files in the same order, and after 400 screens the sound memory is the same, byte for byte.
- **One minute of game time** (4,000 screens, with a stand-in for one file that I do not have): past the legal pages, every memory request answered, and the picture
  keeps coming, 3,737 frames against 3,739 without the change.
- **Three pieces of the CD track,** set off by hand: the game sends the same three play commands with and without the change.
- **Not run on the PC:** the four movies, the menus and a match. They need files that only the discs have.

## On the console

One launch of the US disc, on the evening of 1 January 2027 ([numbers](evidence/cdda-nba-showtime-build/README.md#the-console-run-1-january-2027)):

- 35 pieces of the CD track, 49 seconds in all. None ran dry, none was cut off by a disc read, none was lost, and no read failed.
- 34 pieces came to their own end, and the last was playing when the report was saved. So the game's wait for the drive works with the reader.
- **Left to try:** the European disc, with the same steps ([README of the ZIP](evidence/cdda-nba-showtime-build/package-README.txt)).

## Open

- Whether a word ever comes late. That was not said after the console run.
- The largest memory use during a match. At the start the game holds 4.8 of its 11.8 MB, and the reader needs 0.3 MB. All streams of the disc together would
  still fit (estimate).
- Single wrong frames while a screen loads, as Hydro Thunder shows with the same change.
- CD music Off: since `4c01e6aa9a88` K-UI starts the game on this reader without its CD track ([how](cdda-music-off.md)). No console has run that yet. Older
  K-UIs stop, because the other readers do not have the change. A saved choice of Off still wins over the new default.
