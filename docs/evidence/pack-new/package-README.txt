K-UI 3b35c985ca2e: PACK GAMES, SECOND ROUND, AND NBA SHOWTIME
Diagnostics, first line, must show build 3b35c985ca2e (no photo).
Prepared 01 January 2027, 21:51 CST.
Not run on a console; PC checks only.

WHAT THIS IS
  One ZIP for both of tonight's. It replaces K-UI d1fc94b852bd and the
  NBA Showtime ZIP (cd5c23ea5103). Copy only this one.
  New for the pack games: when a disc's menu starts a game, the New
  reader lost its background loading, and reads went on only when the
  game asked. That is the likely cause of the 10 fps movie. A new
  reader file takes background loading up again in every game the
  menu starts. Generator and the Official Magazine discs use it now.
  New for Smash Pack: it always has its own save card, whatever the
  virtual VMU setting says. Its menu has no music yet.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge:
    KUI/boot.kui and KUI/runtime.kui             4,147,152 bytes
    KUI/apps/games/retail-native-pack.kui        new, 76,968 bytes
    KUI/apps/games/retail-native-cdda-sm3.kui    new, 378,728 bytes
  Copy all four. Start cold from the boot disc (power on, not
  Restart K-UI).

SETTINGS FOR THE PACK DISCS
  Games, Options:
    Background loading: On - New (X)
    RAM patches: Off
    CD music and virtual VMU: either way

THE TEST, IN THIS ORDER
  1. Dream On Collection 4 (Europe)   8320040 50   THE MAIN TEST
     Sonic Adventure: is the opening movie smooth, and does its sound
     match? Then play a minute, and start one more demo if you like.
  2. Dreamcast Generator Vol. 1 (US)   51034
     Ready 2 Rumble: one fight. Is the lag gone? Is all the sound
     there?
  3. Sega Smash Pack (US)   MK-51146   V1.002
       1ST_READ.BIN CRC-32 C28E5F94
     Sonic, a minute, then back to the menu and start one other game.
  4. NBA Showtime (US)   T-9706N   V1.003
       1ST_READ.BIN CRC-32 26543994
     Games, Options: Background loading On - New (X), CD music On
     (set it), RAM patches Off. VMU tools, "Use virtual VMU": Off.
     The boot screen shows MEMORY FIT: T-9706N. Let the opening run,
     then play two quarters. The CD track is the announcer: are the
     players' names and the shots called on time? Right after an
     announcement, hold both triggers with A, B, X and Y, without
     Start, until REPORT SAVED TO SD.
  If you have the European NBA Showtime disc, one start is enough.

CONTROL: ONE ORDINARY GAME
  A game with CD music you know well, with its usual settings. It
  must start and play as always.

IF IT STOPS
  A page of text: one photo with every line sharp.
  A black or frozen screen: tell me the disc, the game and where you
  were. For a pack disc, then set Background loading Off and try the
  same again: that is the slow reader.

BRING BACK
  One line on each disc, and from the card:
    KUI/SURVEY/STREAM.TXT
    KUI/apps/games/launch-timing.txt
    KUI/apps/games/last-launch-a.txt and last-launch-b.txt

TO GO BACK
  Copy the KUI folder inside 4-BACK: K-UI d1fc94b852bd. The new
  reader files may stay; that K-UI does not use them.

SIZE OF K-UI
  d1fc94b852bd: 4,146,696 bytes. This one: 4,147,152 bytes
  (+456 bytes).

NOT IN THIS ZIP
  Other readers, banks, settings, cards, saves, games. No update
  package. Every other file on the card is left as it is.
