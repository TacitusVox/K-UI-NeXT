K-UI a7c675bbcd79: QUAKE III WITH CD MUSIC, SECOND TRY
Diagnostics, first line, must show build a7c675bbcd79 (no photo).
Prepared 01 January 2027, 18:05 CST.
Not run on a console; PC checks only.

WHAT THIS IS
  In the last test the game played without music. The report you saved
  showed why: the game asked for music 13 times, and the reader dropped
  every request, because the game had changed the timer that the reader
  keeps the music's time with. The game does that each time it closes a
  file. This reader leaves that one step of the game out.
  With CD music Off nothing changes. No other game changes.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge:
    KUI/boot.kui and KUI/runtime.kui               4,144,712 bytes
    KUI/apps/games/retail-native-cdda-q3.kui       378,792 bytes
    KUI/apps/games/retail-native-standalone.kui    the one you have
  Copy all of it: this K-UI refuses the reader of the last ZIP.
  Start cold from the boot disc (power on, not Restart K-UI).

THE GAME
  Quake III Arena (US)  MK-51061  V0.800
    1ST_READ.BIN CRC-32 1D36993F, game Q3_USA.BIN CRC-32 21B6B077
  Games, Options:
    Background loading: On - New (X)
    CD music for this game: On
    RAM patches: Off
  VMU tools, "Use virtual VMU": Off. Saves go to a real memory card.

ONE LAUNCH
  Expected: the boot screen shows MEMORY FIT: MK-51061, and then the
  game comes up without the films, now with music.
  1. Leave the game's music volume as it is. Start a single-player
     match. Is there music?
  2. Play a match in the largest arena you know, with as many bots as
     the menu allows. Does the music keep going, and do any sounds cut
     off or go missing?
  3. Save once to the memory card.
  4. In a menu, hold both triggers with A, B, X and Y, without Start,
     until REPORT SAVED TO SD. Do this also if there is no music.
  5. Leave through the game's own menu, and note what comes.
  No control launch: the last test showed that the arenas load.
  If an arena does not load: note which one, then load it once with
  CD music Off.

IF IT STOPS
  A page of text: one photo with every line sharp.
  A freeze without a page: where you were.

BRING BACK
  One line on the launch, and from the card:
    KUI/SURVEY/STREAM.TXT
    KUI/apps/games/launch-timing.txt
    KUI/apps/games/last-launch-a.txt and last-launch-b.txt

TO GO BACK
  Copy the KUI folder inside 4-BACK: K-UI 14a69ce948c1, from before
  the CD music in Quake III. The reader file may stay; that K-UI does
  not use it.

SIZE OF K-UI
  62f1fa7166a0, the last ZIP: 4,144,712 bytes. This one: 4,144,712
  bytes, no change. 14a69ce948c1: 4,144,232 bytes (+480 bytes).

NOT IN THIS ZIP
  Other readers, banks, settings, cards, saves, games. No update
  package. Every other file on the card is left as it is.
