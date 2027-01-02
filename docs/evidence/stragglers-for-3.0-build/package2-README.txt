K-UI 6c99cbb0ce0a: STRAGGLERS, ROUND 2
Diagnostics, first line, must show build 6c99cbb0ce0a (no photo).
Prepared 01 January 2027, 23:09 CST.
Not run on a console; PC checks only.

WHAT THIS IS
  One new reader file for two games that could not start with CD
  music On: NBA Hoopz (US and Europe) and Sega Worldwide Soccer 2000
  (Europe, three discs).
  K-UI also holds everything of round 1, and Hydro Thunder's later
  US pressing (T-9702N V1.020) now opens with CD music On. There is
  nothing to test for that one: its program is the European disc's,
  which played here on 26 December.
  Every other game keeps the reader it had. No game file is touched.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge:
    KUI/boot.kui and KUI/runtime.kui             4,153,528 bytes
    KUI/apps/games/retail-native-cdda-hs.kui     378,012 bytes, new
    KUI/apps/games/retail-native-cdda-r2r.kui    376,876 bytes
    KUI/apps/games/retail-native-pack.kui        76,968 bytes
    KUI/apps/games/retail-native-foreground.kui  73,728 bytes
    KUI/apps/games/retail-smash-menu.kui         105,384 bytes
  Copy all of it. The last four are round 1's files, unchanged.
  Start cold from the boot disc (power on, not Restart K-UI).
  If you have not run round 1 yet, copy only this ZIP and run round
  1's four tests on this K-UI: the results count the same.

SETTINGS
  Games, Options, for both tests:
    Background loading: On - New (X)
    CD music for this game: On     (not on by default, set it)
    RAM patches: Off
  VMU tools, "Use virtual VMU": Off.

THE TEST, ONE START EACH
  Each boot screen shows MEMORY FIT: and the disc's number (T9709N,
  T9713D, 51031-50 or MK51083 50). If that line is missing or says
  NOT APPLIED, stop there and tell me.
  1. NBA Hoopz (US)   T9709N V2.000
       1ST_READ.BIN CRC-32 D2146285
     or the European disc, T9713D V1.000, CRC-32 CC072DDF.
     a. Stay in the menus for a minute. Is there music, and does it
        start again when it ends?
     b. Play one period. Are the announcer, the crowd and the ball
        all there, with no sound missing or cut off?
     c. While music plays, hold both triggers with A, B, X and Y,
        without Start, until REPORT SAVED TO SD.
  2. Sega Worldwide Soccer 2000 (Europe)   50 Hz, one of:
       51031-50 V1.300     1ST_READ.BIN CRC-32 97756A82
       51031-50 V1.200     1ST_READ.BIN CRC-32 50C5418B
       Euro Edition, MK51083 50 V1.030     CRC-32 EF16C821
     a. Menu music for a minute, and after a screen change?
     b. Play one half. Does the commentary run without gaps, and
        does any CD music in the match play beside it?
     c. Save the report as in 1c.

CONTROL
  None. PC checks show that every other game that started on round
  1's K-UI starts the same way here.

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
  Copy the KUI folder inside 4-BACK: K-UI 4c01e6aa9a88, round 1's.
  The other files may stay.
  If round 1 never ran well on your console, go back further, with
  the 4-BACK folder of round 1's ZIP.

SIZE OF K-UI
  4c01e6aa9a88: 4,150,188 bytes. This one: 4,153,528 bytes
  (+3340 bytes).

NOT IN THIS ZIP
  Other readers, banks, settings, cards, saves, games. No update
  package. Every other file on the card is left as it is.
