K-UI d245d546e405: CD MUSIC ON BY DEFAULT
Prepared 27 December 2026, 15:18 CST.
Not run on a console; PC checks only.

WHAT THIS IS
  1. Every disc marked as working with CD music now starts with
     Background loading On - New (X) and CD music On: 168 regular
     discs and 9 Windows CE discs.
  2. The virtual VMU works only in the 21 games you tested with it.
     Every other regular game uses your real VMU, whatever the
     "Use virtual VMU" setting says.
  No reader file changes.

SAVED CHOICES STAY
  K-UI saves the options of each game once you change one. A game
  saved with CD music Off stays Off. To turn it on: its Options,
  CD music, or Advanced, Restore defaults.

VIRTUAL CARDS STAY
  Nothing is deleted. If a game off the list saved to a virtual card,
  that card stays on the SD card, but the game does not see it.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge
  with the KUI folder there. It holds two files:
      KUI/boot.kui                   4,134,456 bytes
      KUI/runtime.kui                the same file
  Copy both. Start the console cold from the boot disc (power on,
  not Restart K-UI).

CONFIRM
  Diagnostics, first line: build d245d546e405.

SETTINGS
  VMU tools, "Use virtual VMU": On, for both launches.

TWO LAUNCHES
  1. Any game marked as working whose options you never changed. If
     you changed them all: Options, Advanced, Restore defaults on one.
     Do its options read "CD music: On" and "Saving: Physical VMUs"?
     Start it without changing anything. Is there music?
  2. The control, because the virtual VMU rule changed: Power Stone 2
     (US, T1211N), or any other game you use a virtual card with.
     Does it still find its saves?

IF IT FAILS
  A photo of the text on screen, and the game's name.

BRING BACK
  KUI/apps/games/launch-timing.txt, and one line on each game.

TO GO BACK
  Copy the KUI folder inside 2-BACK onto the card: K-UI 1b6339077629.

SIZE OF K-UI
  1b6339077629: 4,121,872 bytes. d245d546e405: 4,134,456 bytes
  (+12584 bytes).

NOT IN THIS ZIP
  Readers, banks, settings, cards, saves, games. No update package.
