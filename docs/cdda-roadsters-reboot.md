<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Roadsters (Europe, US): the reboot after LOADING

26 December 2026. **Not settled.** Read from both programs' code, mostly the US one (T22901N, `F918AAE8`; Europe is T22901D 50,
`702D56A6`). Nothing is built. It continues section 4 of [the study](cdda-sound-memory-games-study.md#4-what-rebooted-roadsters).

## In short

- Both still reboot after the loading screen on reader `1b8a1fb3dd39`, with no page.
- Reading did not find the cause. It made two explanations unlikely and added one that the study did not name.
- **CD music Off cannot answer it today.** The European disc was launched that way on 26 December (Background loading Off
  too). It stops earlier, at its first sound file ([below](#console-result-26-december-2026)).

## What the reboot is probably not

- **The game quitting by itself.** It checks the lid and A+B+X+Y+Start every frame, and then calls the console's menu [program:
  `8C02CC0A`-`8C02CCD0`]. Since `1b8a1fb3dd39` the reader answers that call with a page, and no page came. One gap: before
  that call the game shuts down its disc, sound and controllers. The page was tested on the PC without that shutdown.
- **The reader taking the game's clock.** The clock is timer 2 (`8C032A60`). The reader's timer choice leaves a running timer
  alone, and the game's timer 1 routines have no callers [program, code]. This does not explain the US version's 5 frames
  a second.

## What is left

1. **A jump through an empty pointer.** Address 0 is the console's start-up ROM, so a call to 0 restarts the console without
   any fault and without a page. The study did not name this one [inference].
2. **A fault while faults are blocked**, in the reader or at the start of the game's interrupt code (the study's own answer).
3. **Memory.** The game's data ends near `8CB76790` and its pool follows. The reader takes 290,816 bytes at the pool's
   bottom. A game that runs short could end in 1. Not measured.

New at that place are the first CD track and file loads beside it [program].

## Console result, 26 December 2026

Roadsters (Europe), CD music Off and Background loading Off, on the Standard reader `9209cc9e1e42`: GD REQUEST REJECTED, command
`11`, reject `7`, PR `8C0BBECA`.

- Command `11` (hex) is a DMA read, and reject 7 is a destination that the reader does not take [code:
  `include/kui/retail_gd.h`]. It fits the game's first sound file, read straight into sound memory [inference: the page does
  not print the address].
- **This run should not have been asked for.** [The study](cdda-sound-memory-games-study.md) (2.1) already said that every
  reader refuses that read and that CD music Off does not help. Only reader `1b8a1fb3dd39` has the way round it.
- So it says nothing about the reboot. Nor is there a way to play Roadsters without CD music today.

## Next

Either needs a build and the owner's go-ahead.

1. **Marks in memory** that K-UI reads after the restart, on reader `1b8a1fb3dd39`. Whether such marks survive the start-up ROM
   must be tested first. It points at the place of the reboot.
2. **The way round for sound files in the Standard reader**, to see whether the game reboots without the CD music reader. If
   it does not, the game is also playable without CD music.
