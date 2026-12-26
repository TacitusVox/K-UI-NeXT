<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Roadsters (Europe, US): the reboot after LOADING

26 December 2026. **Not settled.** Read from both programs' code, mostly the US one (T22901N, `F918AAE8`; Europe is T22901D 50,
`702D56A6`). Nothing is built. It continues section 4 of [the study](cdda-sound-memory-games-study.md#4-what-rebooted-roadsters).

## In short

- Both still reboot after the loading screen on reader `1b8a1fb3dd39`, with no page.
- Reading did not find the cause. It made two explanations unlikely and added one that the study did not name.
- **It is not known whether the game also reboots with CD music Off.** No record says. That is one launch with nothing to
  build, and it decides where to look. It is game 2 of the Fire Pro ZIP.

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

## Next

| CD music Off, Background loading Off | Then |
|---|---|
| It reboots too | Not the CD music reader. The disc copy or K-UI's plain reader is next |
| It reaches the menu | A test build that leaves marks in memory for K-UI to read after the restart. Whether such marks survive the start-up ROM must be tested first. High effort |

If a race also runs, the plain route is a way to play the game today, without CD music.
