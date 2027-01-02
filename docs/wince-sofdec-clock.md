# Windows CE movies that follow their sound (`KUI_CE_SOFDEC_CLOCK`)

A test switch, 0 by default, for the CD music readers built with the music by runs. **Console result: FAIL in Resident
Evil 2 (1 January 2027, reader `5b054bec2fa4`): freezes and stutter from the first logo on, worse than without it.** Its
pictures do not fall behind for want of data, as assumed below, but because the game's own loop leaves the decoder no
processor time (`docs/evidence/wince-movie-freezes/emulator/`). Made to follow the sound, the picture then also waits
for a sound that keeps running dry. Do not use it there. The same change by the earlier per-disc builds played Armada and
Championship Surfer, whose loops sleep while they wait for the screen (`docs/evidence/wince-surfer-own-player/`).

## The fault

Resident Evil 2 (1 January 2027, reader `96caf34c4214`): the intro was smooth until the driver is bitten, then the
picture stood still while the sound went on.

Resident Evil 2, KISS Psycho Circus, Championship Surfer, Armada and Tomb Raider Chronicles link the same CRI Sofdec
library (December 1999). The games' movie layer sets its parameter 15, the master clock, to 1: a timer. The timer goes
on while late data holds the sound back. From then on the player finds its pictures overdue and leaves them out.

Reproduced in Flycast with the card model of the movie study, in Surfer's Mattel film, one read made late once
(pictures shown per second afterwards):

| One read late by | Timer (1), as shipped | Sound (2) |
|---|---|---|
| 0.7 s | recovers | recovers sooner |
| 1.5 s | none for over 2 s, then 2 to 16 | 15, 16, 26, 29 at once |
| 3.0 s | **none for the rest of the film, the sound plays on** | 12, 16, 26, 29 within about a second |

With 2 the player compares each picture with the sound's position. The library itself goes back to 1 for a film
without sound.

What made Resident Evil 2's data late is not known; many short shortfalls add up in the same way.

## The change

One entry in the table of changes in a game's own program (`include/kui/armada_ce_program_change.h`):

- **Stage** (`src/loader/armada_ce_program_stage.inc`): walks the disc's root directory and the directories in it,
  searches every EXE and DLL file of 32 KiB to 4 MiB (8 MiB in all) for the one call, by 22 bytes of its code, and
  gives the controller the card block and byte of the instruction that changes. It reads that instruction back from the
  card. No title, product number or kernel is named.
- **Controller** (`armada_ce_stream_transport.c`, `program_visit`): when that block is in and its checksum holds, the
  controller holds it as it already holds blocks for the game while music is read, changes `mov #1,r6` to `mov #2,r6` in
  that copy, and the reader gets the copy. So every way the game can read the file is covered. The card is never
  written, and the boot-checked function bodies are unchanged.
- More than three places, a place that does not read back or lies across two card blocks, or a seed that did not survive
  bootstrap 2: nothing is changed there and the game plays as before.
- The saved report's row `M`: places known, blocks changed, blocks refused, files and KiB searched.

The low reader is unchanged. `make test-wince-program-change`.
