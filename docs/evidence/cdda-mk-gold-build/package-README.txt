K-UI bb1e4616e537: MORTAL KOMBAT GOLD AND SOUTH PARK RALLY
Prepared 26 December 2026, 20:23 CST.
Not run on a console; PC checks only.

WHAT THIS IS
  Mortal Kombat Gold (US, both versions) starts with a CD music
  reader that can load its sounds. Until now every reader stopped it.
  South Park Rally (US) gets past the page you photographed. The game
  changes a pointer when it starts, and the reader did not expect
  that.
  Every other game keeps the file it has.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge
  with the KUI folder there. Two files are replaced, one is new:
      KUI/boot.kui                   4,115,360 bytes
      KUI/runtime.kui                the same file
      KUI/apps/games/retail-native-cdda-mk.kui   (new)
                                     378,524 bytes
  Start the console cold from the boot disc (power on, not Restart
  K-UI).

CONFIRM
  Diagnostics, first line: build bb1e4616e537.

SETTINGS
  Games, Options, Background loading: On - New (X)
  Games, Options, CD music: On
  Games, Options, RAM patches: Off
  VMU tools, "Use virtual VMU": Off

START EACH GAME ONCE, IN THIS ORDER
  1. South Park Rally (US)    T-8116N V1.001,  CRC-32 0DE05EEF
     Last time a page came right at the start. Now: menus, then one
     whole race with as many players as you can choose, then a
     second track.
  2. Mortal Kombat Gold (US)  T-9701N V1.006,  CRC-32 8FFA4F89
     ("Rev 1".) Do the menus have their sounds? Two fights with
     different fighters: hits, voices, music. Then let the title
     screen run until a movie plays.
  3. Mortal Kombat Gold (US)  T-9701N V1.001,  CRC-32 556A02EF
     Only if this one is on the card too. One fight is enough.

  In each: does the music play? Does it drop out? Do voices or hits
  come late or go missing? Is any picture garbled?
  Then, while music plays, hold both triggers with A, B, X and Y,
  without Start, until REPORT SAVED TO SD.

  If one game fails, go on with the next. They do not depend on each
  other.

IF ONE FAILS
  - A page of text comes up: one photo with every line sharp.
  - It hangs, or the picture goes wrong, with no page: tell me where
    in the game. That is an answer too.
  - K-UI refuses to start it: a photo of the text.

CONTROL: NONE
  Only these discs use the new file. Every other CD music reader
  still builds to the bytes on your card, and K-UI still gives every
  other disc the same file.

BRING BACK
  KUI/SURVEY/STREAM.TXT and KUI/apps/games/launch-timing.txt, once,
  after the last game. And what you heard and saw, for each game.

TO GO BACK
  Copy the KUI folder inside 2-BACK onto the card. That is K-UI
  34d0631a92ed. The new mk file can stay; that K-UI does not use it.

SIZE OF K-UI
  34d0631a92ed: 4,114,592 bytes. bb1e4616e537: 4,115,360 bytes
  (+768 bytes).

NOT IN THIS ZIP
  Other readers, banks, settings, cards, saves, games. No update
  package.
