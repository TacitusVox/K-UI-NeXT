K-UI 1b6339077629: LOONEY TUNES SPACE RACE AND
RAZOR FREESTYLE SCOOTER (US), CD MUSIC
Prepared 27 December 2026, 14:09 CST.
Not run on a console; PC checks only.

WHAT THIS IS
  CD music for two US discs. Their European versions already play with
  the same two fixes.
  - Looney Tunes Space Race: the disc starts with a small launcher
    that shows a film and then loads the game over the CD music
    reader. K-UI now starts the game itself, so with CD music On that
    film does not play. The game also asked for more memory than is
    free beside the reader, so it now asks for 2% less.
  - Razor Freestyle Scooter: the game cleared memory the reader uses.
    That is switched off, as in Freestyle Scooter (Europe).
  Both use one new reader file. No other game changes.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge
  with the KUI folder there. It holds three files:
      KUI/boot.kui                   4,121,872 bytes
      KUI/runtime.kui                the same file
      KUI/apps/games/retail-native-cdda-us.kui
                                     376,688 bytes, new
  Copy all three. Start the console cold from the boot disc (power on,
  not Restart K-UI).

CONFIRM
  Diagnostics, first line: build 1b6339077629.

SETTINGS
  Games, Options, Background loading: On - New (X)
  Games, Options, CD music: On
  Games, Options, RAM patches: Off
  VMU tools, "Use virtual VMU": Off

ONE LAUNCH OF EACH
  1. Looney Tunes Space Race (US)   T15116N V1.000
     Game program SPACERACE.BIN, CRC-32 D530F1A4
     Run one whole race. Is there music, and does it reach the end?
  2. Razor Freestyle Scooter (US)   T40219N V1.000
     Game program 1ST_READ.BIN, CRC-32 E3BBD1F1
     Play one level for a minute or two. Is there music?
  While music plays in each, hold both triggers with A, B, X and Y,
  without Start, until REPORT SAVED TO SD.

IF IT FAILS
  - A page of text comes up: one photo with every line sharp, and tell
    me the screen you were on.
  - Looney Tunes freezes with no page: tell me the track and how far
    you were. It may then need back some of the memory I took.
  - K-UI refuses to start it: a photo of the text.

CONTROL: NONE
  Every other reader still builds to the bytes on your card.

BRING BACK
  KUI/SURVEY/STREAM.TXT and KUI/apps/games/launch-timing.txt, and one
  line on each game.

TO GO BACK
  Copy the KUI folder inside 2-BACK onto the card: K-UI 9c99ac4544a2,
  the one you ran Speed Devils Online (US) on. The new reader file
  may stay; that K-UI does not use it.

SIZE OF K-UI
  9c99ac4544a2: 4,121,588 bytes. 1b6339077629: 4,121,872 bytes
  (+284 bytes).

NOT IN THIS ZIP
  Other readers, banks, settings, cards, saves, games. No update
  package.
