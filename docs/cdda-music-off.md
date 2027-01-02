<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music Off in the games that only their own CD music reader starts

1 January 2027, late evening. **State: in K-UI since `4c01e6aa9a88`, the stragglers' round 1, and checked on the PC. No console has run it yet.** NBA Showtime
with CD music Off is test 4 of that ZIP, and can run on round 2's `6c99cbb0ce0a` as well.

Tags: [console] seen there, [PC] run on the PC, [code] read in K-UI or the reader, [design] a choice made here.

## The fault

These games stopped at their start as soon as CD music was Off, whatever the other settings said:

| Game | Discs | Its own reader |
| --- | --- | --- |
| NBA Showtime | US V1.003, Europe V1.001 | `sm3` |
| NFL Blitz 2000 | US V2.000 and V1.002, Europe V1.006 | `sm2` |
| NFL Blitz 2001 | US V1.001 | `sm2` |
| Arabian Nights | US V1.001 | `sm2` |
| Record of Lodoss War | Japan V1.001, only with Background loading On | `sm2` |
| Hydro Thunder | US V1.002 and V1.020, Europe V1.009 | `sm` |
| Centipede | US V1.004 | `sm` |
| Roadsters | US V1.007, Europe V1.010 | `rd` |

- **Why:** all but Lodoss War read their sounds from the disc straight into the sound chip's memory. Every reader refuses such a read, and the game stops
  ([the study](cdda-sound-memory-games-study.md)). Only the CD music readers in the table change the game's routine, so that the sounds take the way through main memory.
  With CD music Off K-UI took the everyday readers. Hydro Thunder (Europe) stopped that way on 11 December, Roadsters (Europe) on 26 December [console].
- **Lodoss War** reads nothing that way. Its main block does not fit beside a background reader, and only `sm2` makes it smaller. With Background loading Off it
  needs no reader of its own [code].

## What K-UI does now

With CD music Off it starts these discs on their own CD music reader all the same, **and leaves the audio tracks' files out of the launch map.** So the game runs on
the reader that it is known to run on, and hears nothing from its CD track.

- **No reader file changes.** They are the delivered ones, byte for byte.
- **The drive behaves as with music.** When the game plays a track, the reader runs the play by the drive's clock: it says "playing" for as long as the track
  lasts, then that it has ended. In the place of a track without its file it writes silence [PC]. That matters for NBA Showtime, which asks whether the last
  piece has ended before it starts the next.
- **Background loading** may be New, Legacy or Off: the launch is the same. Lodoss War with Background loading Off goes on as before, on the Standard reader.
- **The last launch** (`last-launch-a.txt`) names the reader "CD music reader, silent (chosen by K-UI)", with "cd music: off".
- **The CD music switch does not change,** and these discs open with it On. For Hydro Thunder US V1.020 that is so since K-UI `6c99cbb0ce0a`: this later pressing has the
  European disc's program, but was missing from [the default list](game-defaults.md). It opened with CD music Off and so stopped with K-UI's own settings. The pressing itself has not run on a console.

It happens only where CD music On would start as well: a GDI on the SCI card, with its audio tracks, no RAM patches and no virtual VMU. A copy with another program
starts as its settings say, as before. If the game's own reader file is missing, K-UI refuses and names the file.

## Why not another way [design]

The pack New reader can read into sound memory too, and it takes no memory of the game. It was the other candidate. But none of these games has run on it, it only
acknowledges a play, without running its time, and it is in test K-UIs only. Each game's own reader has run with its game on the console.

## Checked on the PC

[The record](evidence/cdda-music-off/README.md). In short:

- The eight programs on hand (NBA Showtime, NFL Blitz, Arabian Nights, Lodoss War) go through the whole launcher and come up ready on their own reader, with no audio
  file in the map. The other six discs were checked with stand-in programs of the same name, size and checksums.
- **Everything else is as before.** 52 real programs under five settings make 260 launches. 23 changed, all of them wanted, and the other 237 are the same in every
  answer, report, log line and staged byte.
- **The reader plays silence:** plays in a track without its file run to their own end on three sound drivers, every frame silent.
- K-UI grows by 192 bytes, to 4,147,468.

## To run on the console

1. **NBA Showtime**, CD music Off, Background loading New: it should start and play as on 1 January, without the announcer's CD voice.
2. **Hydro Thunder or Roadsters**, CD music Off: one race. They use the other two reader files.

## Open

- Whether the games run on the console with the track silent. The silence itself has only run on the PC.
- The sounds still take the slower way through main memory, so Hydro Thunder's wrong frames while it loads stay.
