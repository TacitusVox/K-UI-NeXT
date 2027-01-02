K-UI 62f1fa7166a0: PACK DISCS, STEP C (QUAKE III WITH CD MUSIC)
Diagnostics, first line, must show build 62f1fa7166a0 (no photo).
Prepared 01 January 2027, 17:24 CST.
Not run on a console; PC checks only.

WHAT THIS IS
  Quake III Arena (US) can now play its CD music on the New background
  reader. With CD music On, K-UI starts the game itself, so the opening
  films are skipped. With CD music Off nothing changes: films, game and
  reader are those of the last test. No other game changes.
  The music reader takes 284 KiB of the game's memory for levels, about
  2.6 percent. Whether every arena still loads is the main question.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge:
    KUI/boot.kui and KUI/runtime.kui               4,144,712 bytes
    KUI/apps/games/retail-native-cdda-q3.kui       378,784 bytes, new
    KUI/apps/games/retail-native-standalone.kui    the one you have
  Start cold from the boot disc (power on, not Restart K-UI), before
  each launch.

THE GAME, FOR BOTH LAUNCHES
  Quake III Arena (US)  MK-51061  V0.800
    1ST_READ.BIN CRC-32 1D36993F, game Q3_USA.BIN CRC-32 21B6B077
  Games, Options:
    Background loading: On - New (X)
    RAM patches: Off
  VMU tools, "Use virtual VMU": Off. Saves go to a real memory card.

LAUNCH 1. CD music: On
  Expected: the boot screen shows MEMORY FIT: MK-51061, and then the
  game comes up without the films.
  1. Start a single-player match in an early arena and play it to its
     end.
  2. Play a second match in the largest arena you know, with as many
     bots as the menu allows. If split-screen is easy to set up, start
     one of those too.
  3. In both: is there music, and do any sounds cut off or go missing?
  4. Save once to the memory card.
  5. In a menu, hold both triggers with A, B, X and Y, without Start,
     until REPORT SAVED TO SD.
  6. Leave through the game's own menu, and note what comes.
  If an arena does not load: note which one, and go on to launch 2.
  If there is no music: turn the music up in the game's options first.

LAUNCH 2, THE CONTROL. CD music: Off
  It tells a memory problem of the new reader from a problem of the
  game. Expected: films, game, and K-UI's page with numbers on leaving,
  as in the last test. Load the largest arena of launch 1 once.

IF IT STOPS
  A page of text: one photo with every line sharp.
  A freeze without a page: where you were.

BRING BACK
  One line for each launch, and from the card:
    KUI/SURVEY/STREAM.TXT
    KUI/apps/games/launch-timing.txt
    KUI/apps/games/last-launch-a.txt and last-launch-b.txt

TO GO BACK
  Copy the KUI folder inside 4-BACK: K-UI 14a69ce948c1, the one from
  the last test. The new reader file may stay; that K-UI does not use
  it.

SIZE OF K-UI
  14a69ce948c1: 4,144,232 bytes. This one: 4,144,712 bytes
  (+480 bytes).

NOT IN THIS ZIP
  Other readers, banks, settings, cards, saves, games. No update
  package. Every other file on the card is left as it is.
