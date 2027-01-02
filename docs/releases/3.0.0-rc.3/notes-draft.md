<!-- SPDX-License-Identifier: GPL-3.0-only -->
# K-UI 3.0 RC3: draft notes

> **Draft, not published.** The release tool reads `docs/release-v3.0.0-notes.md`, which this file does not change. Lines marked
> **[open]** wait for work that is not on Main yet. Remove the mark, or the line, once that work is in or out.

RC3 adds CD music to more games, renews the Windows CE readers and remembers the options of up to 2,048 games.

## Before you update

- **From 2.0.0:** it has no updater. Use the SD ZIP.
- **From 2.0.0 or RC1:** the virtual VMU works only in the 21 US games it was tested with. Every other regular game uses your real VMU, whatever the setting says. K-UI deletes nothing, but a game off the list does not see saves on its virtual card. Keep your old version until you have finished with them.
- **Options you saved are kept,** so they also win over the new defaults. To get CD music in a game below, choose **Options → Advanced → Restore defaults**.
- **Going back to RC2 or RC1:** options of games past the first 128 are ignored there. 2.0.0 cannot read the options file if any game uses a virtual card in slot A1, and replaces all options at its next save.

## New since RC2

- **Options for 2,048 games,** up from 128.
- **A read that could hang forever** in the CD music reader is fixed.
- **[open]** Windows CE readers rebuilt: faster card driver, and CD music offered in 35 more discs, Off by default.
- **[open]** CD music On by default in NFL Blitz 2000, NFL Blitz 2001, Arabian Nights (US), Record of Lodoss War (Japan) and Resident Evil 2 (US).
- **[open]** CD music in Quake III Arena (US).
- **[open]** Smash Pack with CD music and without the virtual VMU; the Dream On discs on the New reader; NBA Showtime.

## Known limits

- **Power Stone 2** does not start with Virtual VMU and Background New both On. Turn either one Off; only Background Off keeps the virtual VMU.
- **[open: check on a console]** Dead or Alive 2 with both On may use the real VMU instead of the virtual one.
- **[open]** Resident Evil 2's movies can freeze with CD music Off. The European disc starts with it Off.
- **[open]** KISS Psycho Circus (US) stops with CD music On.
- **[open]** European discs that need a 50 Hz picture stay black on a US console: KISS Psycho Circus, and Super Runabout with a TV cable. The Next Tetris is expected to do the same.
- **[open]** Quake III Arena (US) with CD music On skips its opening films and returns slowly to its menu.
- **[open]** Mr. Driller (Japan) needs Background and CD music Off, its new default.
- **[open]** NFL Blitz 2000 and 2001, Arabian Nights and Lodoss War (Japan) stop with Background New and CD music Off. Lodoss War never asks for its CD track.
- Speed Devils Online has noticeable input lag. Hydro Thunder flashes while it loads. Ducati World plays CD music in its first race only.
- TrickStyle and Rogue Spear (Europe) show a 50 Hz picture that some televisions do not display well.
