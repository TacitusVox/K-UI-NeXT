K-UI 5ea69e1572cb: MORTAL KOMBAT GOLD, MUSIC AND START
Prepared 26 December 2026, 21:40 CST.
Not run on a console; PC checks only.

WHAT THIS IS
  Two fixes for Mortal Kombat Gold (US, both versions):
  1. The music cut out because the game took the two sound channels
     that the CD music plays on. It now keeps off them.
  2. V1.001 (without "Rev 1") was refused because K-UI had too little
     free memory to hold the whole 6.3 MB program for its check. K-UI
     now knows both versions and reads them in small pieces.
  No other game changes.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge
  with the KUI folder there. Three files are replaced:
      KUI/boot.kui                   4,117,624 bytes
      KUI/runtime.kui                the same file
      KUI/apps/games/retail-native-cdda-mk.kui
                                     378,548 bytes
  Copy all three: this K-UI refuses the old mk file, and the old K-UI
  refuses this one.
  Start the console cold from the boot disc (power on, not Restart
  K-UI).

CONFIRM
  Diagnostics, first line: build 5ea69e1572cb.

SETTINGS
  Games, Options, Background loading: On - New (X)
  Games, Options, CD music: On
  Games, Options, RAM patches: Off
  VMU tools, "Use virtual VMU": Off

START EACH GAME ONCE
  1. Mortal Kombat Gold (US)  T-9701N V1.001,  CRC-32 556A02EF
     (Without "Rev 1".) Browse the games menu a little first, as you
     normally would. Does it start now? Then two fights.
  2. Mortal Kombat Gold (US)  T-9701N V1.006,  CRC-32 8FFA4F89
     ("Rev 1".) Two or three fights, as last time. Does the music
     still cut out? A short break right before or after a movie can
     remain: the game restarts its sound there. During a fight there
     should be none.

  In each: do hits, voices and menu sounds all still play?
  Then, while music plays, hold both triggers with A, B, X and Y,
  without Start, until REPORT SAVED TO SD.

IF ONE FAILS
  - A page of text comes up: one photo with every line sharp.
  - It hangs with no page: tell me where in the game.
  - K-UI refuses to start it: a photo of the text.
  Go on with the other one either way.

CONTROL: NONE
  Only these two discs change. South Park Rally shares the mk file;
  its part of the file is the same. Every other CD music reader still
  builds to the bytes on your card.

BRING BACK
  KUI/SURVEY/STREAM.TXT and KUI/apps/games/launch-timing.txt, once,
  after the last game. And what you heard, for each game.

TO GO BACK
  Copy the KUI folder inside 2-BACK onto the card: K-UI
  bb1e4616e537 and its mk file. Copy all three.

SIZE OF K-UI
  bb1e4616e537: 4,115,360 bytes. 5ea69e1572cb: 4,117,624 bytes
  (+2264 bytes).

NOT IN THIS ZIP
  Other readers, banks, settings, cards, saves, games. No update
  package.
