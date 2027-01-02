K-UI 4c01e6aa9a88: STRAGGLERS, ROUND 1
Diagnostics, first line, must show build 4c01e6aa9a88 (no photo).
Prepared 01 January 2027, 22:40 CST.
Not run on a console; PC checks only.

WHAT THIS IS
  Three repairs for games that did not start or had no CD music:
  Ready 2 Rumble Boxing, a new reader file and a shorter start;
  Sydney 2000, whose system library K-UI now recognizes;
  six games whose disc begins with a small launcher, which now take
  the pack reader: Rogue Spear (US), ESPN NBA 2Night (US), Striker
  Pro 2000 (US), UEFA Striker (Europe), Quake III Arena (Europe),
  Resident Evil 3 (French and Spanish).
  And one change from the CD music thread: NBA Showtime, NFL Blitz
  2000 and 2001, Arabian Nights, Hydro Thunder, Centipede, Roadsters
  and Lodoss War (Japan) now also start with CD music Off, silent.
  Every other game keeps the reader it had. No game file is touched.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge:
    KUI/boot.kui and KUI/runtime.kui             4,150,188 bytes
    KUI/apps/games/retail-native-cdda-r2r.kui    376,876 bytes, new
    KUI/apps/games/retail-native-pack.kui        76,968 bytes
    KUI/apps/games/retail-native-foreground.kui  73,728 bytes
    KUI/apps/games/retail-smash-menu.kui         105,384 bytes
  Copy all of it. The last three are the files of the pack ZIPs.
  Start cold from the boot disc (power on, not Restart K-UI).
  This K-UI holds everything of 985db8db993a, with the corrected
  Smash Pack menu. If you have not run that ZIP yet, copy only this
  one and run its test here: the result counts the same.

SETTINGS
  Games, Options, for tests 1 and 2:
    Background loading: On - New (X)
    CD music for this game: On     (not on by default, set it)
    RAM patches: Off
  For test 3 leave the options as they are. Test 4 says its own.
  VMU tools, "Use virtual VMU": Off.

THE TEST, ONE START EACH
  1. Ready 2 Rumble Boxing (US)   T9704N V1.000
       1ST_READ.BIN CRC-32 6C2E1B14 or F2A246A6
     This is the full game, not the demo on a pack disc.
     The boot screen shows MEMORY FIT: T9704N. If that line is
     missing or says NOT APPLIED, stop there and tell me.
     a. Let the opening movies run. Picture and sound right?
     b. Fight one match to its end, then go back to the menu. Do you
        hear the music, and are the announcer and the punches right?
     c. While music plays, hold both triggers with A, B, X and Y,
        without Start, until REPORT SAVED TO SD.
  2. Sydney 2000 (US)   T36808N V1.000
       1ST_READ.BIN CRC-32 2900A2D6
     Stay in the menus for a minute, then play one event. Does the
     menu music play and go on after a screen change? Save the
     report there as in 1c.
  3. Rogue Spear (US)   T40402N     or
     ESPN NBA 2Night (US)   T9505N, whichever you have
       (CRC-32 not on hand)
     Start the game from its first screen and play a minute. Before,
     such a disc could go back to the start when the game itself
     loaded. There is no CD music, and saves go to a real card.

  4. NBA Showtime (US)   T-9706N V1.003
       1ST_READ.BIN CRC-32 26543994
     Options: CD music Off, Background loading On - New (X).
     It used to stop at the start this way. Play a part of a match:
     it should run with its sounds and without CD music. Put CD music
     back On afterwards.

CONTROL
  None. You ran Toy Commander on a70a9d79a899, and PC checks show
  that every other game that started there starts the same way here.

IF IT STOPS
  A page of text: one photo with every line sharp.
  A black or frozen screen: hold the six buttons above for three
  seconds, and tell me where you were.

BRING BACK
  One line on each disc, and from the card:
    KUI/SURVEY/STREAM.TXT
    KUI/apps/games/launch-timing.txt
    KUI/apps/games/last-launch-a.txt and last-launch-b.txt

TO GO BACK
  Copy the KUI folder inside 4-BACK: K-UI 985db8db993a. The other
  files may stay.

SIZE OF K-UI
  985db8db993a: 4,149,036 bytes. This one: 4,150,188 bytes
  (+1152 bytes).

NOT IN THIS ZIP
  Other readers, banks, settings, cards, saves, games. No update
  package. Every other file on the card is left as it is.
