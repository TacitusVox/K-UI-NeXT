K-UI 8a5fbcc53b51: THE SPEED DEVILS (EUROPE) FIX
Prepared 26 December 2026, 14:30 CST.
Not run on a console; PC checks only.

WHAT THIS IS
  1. A new CD music reader file for nine discs. Its one change is for
     Speed Devils: when the game changes its picture mode, it turns
     its controllers off and on again. If a frame fell in between,
     the reader stopped with FAULT CODE 00000046. It now lets that
     frame pass.
  2. K-UI 8a5fbcc53b51, which takes that file. It refuses the old one.
     Nothing else in K-UI changes.
  No other reader on the card changes. The logo fix and the songs of
  the last ZIP stay.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge
  with the KUI folder there. It replaces three files:
      KUI/boot.kui                   4,113,552 bytes
      KUI/runtime.kui                the same file
      KUI/apps/games/retail-native-cdda-rows.kui
                                     376,924 bytes
  boot.kui and runtime.kui have the same size as the old ones. So
  check that the copy finished without an error.
  Start the console cold from the boot disc (power on, not Restart
  K-UI).

CONFIRM
  Diagnostics, first line: build 8a5fbcc53b51.

SETTINGS FOR THE GAMES (cold boot before each)
  Games, Options, Background loading: On - New (X)
  Games, Options, CD music: On
  Games, Options, RAM patches: Off
  VMU tools, "Use virtual VMU": Off

GAMES, ONE LAUNCH EACH
  1. Speed Devils (Europe, T17702D 50 V1.004, CRC-32 18EB83DA)
     Does it get past the place where the blue page came, right
     after bootstrap 2? Then the menus and one race with music.
     Every change between the intro, the menus and a race is a new
     chance for the old stop, so go through a few. Leave the game's
     50/60 Hz option alone.
  2. Incoming (Europe, T40701D-50 V1.002, CRC-32 03BAB3EF)
     Only if it is still on the card. It uses the same file and has
     not run yet. First set the console's language to English. Then
     one mission with music.
  At the end of each, while music plays, hold both triggers with A,
  B, X and Y, without Start, until REPORT SAVED TO SD.
  If a blue page comes: a photo of it, and when it came.

CONTROL: NONE
  Nine discs use the changed file. The change acts only where the old
  file stopped with a page. Incoming runs on the same file.
  Every other reader still builds to the bytes on your card.

SLOW LOADING
  This does not change the slow loading of Speed Devils.

BRING BACK
  KUI/apps/games/launch-timing.txt, KUI/SURVEY/STREAM.TXT, and a few
  words on each game.

TO GO BACK
  Copy the KUI folder inside 2-BACK onto the card. That is K-UI
  91586fca9239 with the older file that belongs to it
  (376,892 bytes).

SIZE OF K-UI
  91586fca9239: 4,113,552 bytes. 8a5fbcc53b51: 4,113,552 bytes
  (no change).

NOT IN THIS ZIP
  Other readers, banks, settings, cards, saves, games. No update
  package.
