K-UI d1fc94b852bd: PACK GAMES ON THE NEW READER
Diagnostics, first line, must show build d1fc94b852bd (no photo).
Prepared 01 January 2027, 21:14 CST.
Not run on a console; PC checks only.

WHAT THIS IS
  The pack games lagged because K-UI gave them a slow reader that
  stops the game at every disc read. This K-UI gives Dream On and the
  other demo discs the New reader that you already have, whatever the
  CD music setting says. Smash Pack gets it too when the virtual VMU
  is off, where the last K-UI refused to start.
  Generator and the Official Magazine discs still use the slow
  reader. They need a small fix in the New reader first. That is the
  next step.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge:
    KUI/boot.kui and KUI/runtime.kui               4,146,696 bytes
  No other file changes. Start cold from the boot disc (power on, not
  Restart K-UI).

SETTINGS, FOR BOTH PACK DISCS
  Games, Options:
    Background loading: On - New (X)
    RAM patches: Off
    CD music for this game: either way
  For Smash Pack also, in VMU tools, "Use virtual VMU": Off. Saves
  then go to a real VMU.

THE TEST, IN THIS ORDER
  1. Dream On Collection 4 (Europe)   8320040 50
     Sonic Adventure again, a few minutes. Is the lag gone? How are
     the opening movie and its sound? If you like, one more demo.
  2. Sega Smash Pack (US)   MK-51146   V1.002
       1ST_READ.BIN CRC-32 C28E5F94
     Sonic the Hedgehog. Does it start quicker, does it still lag,
     and does Sonic itself have music? Then start Streets of Rage 2
     or any other Genesis game. The menu itself still has no music.
     Leave out Virtua Cop 2 and Sega Swirl in this test: with the
     virtual VMU off they go to the Dreamcast's own menu.

CONTROL: ONE ORDINARY GAME
  Any game you know well, with its usual settings. It must start as
  always.

IF IT STOPS
  A page of text: one photo with every line sharp.
  A black or frozen screen: tell me the disc, the game and where you
  were. Then set Background loading Off and try the same again: that
  is the slow reader from last time.

BRING BACK
  One line on each disc, and from the card:
    KUI/apps/games/launch-timing.txt
    KUI/apps/games/last-launch-a.txt and last-launch-b.txt

TO GO BACK
  Copy the KUI folder inside 4-BACK: K-UI de6b722b12a8.

SIZE OF K-UI
  de6b722b12a8: 4,146,848 bytes. This one: 4,146,696 bytes
  (-152 bytes).

NOT IN THIS ZIP
  Readers, banks, settings, cards, saves, games. No update package.
  Every other file on the card is left as it is. Also new in this
  K-UI: CD music starts switched on for NFL Blitz 2000 and 2001,
  Arabian Nights (US) and Lodoss War (Japan).
