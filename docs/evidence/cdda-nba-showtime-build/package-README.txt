K-UI cd5c23ea5103: NBA SHOWTIME, US AND EUROPE
Diagnostics, first line, must show build cd5c23ea5103 (no photo).
Prepared 01 January 2027, 21:31 CST.
Not run on a console; PC checks only.

WHAT THIS IS
  NBA Showtime should stop on the blue page with every reader so far,
  for the reason that NFL Blitz 2000 did: it reads its sound files
  from the disc straight into the sound chip's memory. One new reader
  file gives it the NFL Blitz fix, and switches off one instruction
  in its controller code.
  The new file is for NBA Showtime only. The reader that your four
  games passed on stays as it is. No game file is touched.

WHAT TO LISTEN FOR
  The CD track of this game seems to be the announcer, not the songs:
  71 minutes, played in short pieces. In the program its loudness is
  the setting ANNOUNCER VOLUME, and the names of its pieces are
  players, teams, shots taken and shots made. The songs, the crowd
  and the other sounds come from ordinary files.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge:
    KUI/boot.kui and KUI/runtime.kui             4,147,020 bytes
    KUI/apps/games/retail-native-cdda-sm3.kui    378,728 bytes, new
  Copy all three. Start cold from the boot disc (power on, not
  Restart K-UI).
  This K-UI holds everything of d1fc94b852bd, the one for the pack
  games. If you have not run the pack test yet, copy only this ZIP
  and run both tests on it.

SETTINGS
  Games, Options:
    Background loading: On - New (X)
    CD music for this game: On     (not on by default, set it)
    RAM patches: Off
  VMU tools, "Use virtual VMU": Off.
  CD music must be On. With Off the game still gets a reader without
  the fix.

THE TEST
  1. NBA Showtime (US)   T-9706N V1.003        THE MAIN TEST
       1ST_READ.BIN CRC-32 26543994
     The boot screen shows MEMORY FIT: T-9706N. If that line is
     missing or says NOT APPLIED, stop there and tell me.
     a. Let the opening run. Do the movies play, with their sound?
     b. Start a game and play two quarters. Does the announcer name
        the players and call the shots? Are words late or cut off?
        Are the songs, the crowd and the ball right?
     c. Right after you hear the announcer, hold both triggers with
        A, B, X and Y, without Start, until REPORT SAVED TO SD.
  2. NBA Showtime (Europe)   T-9706D-50 V1.001
       the same program, the same CRC-32
     The boot screen shows MEMORY FIT: T-9706D-50. One start and a
     few plays. The program asks your console, not the disc, for 50
     or 60 Hz, so it should look like the US disc. If the picture
     rolls or has no color, say so and leave it there.
  Known: single wrong frames while a screen loads, as in Hydro
  Thunder. Just say if you see them.

CONTROL
  NFL Blitz 2000 or one other game that plays CD music, a minute, if
  you have not run a control on this K-UI in the pack test.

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
  Copy the KUI folder inside 4-BACK: K-UI d1fc94b852bd. The new
  reader file may stay; that K-UI does not use it.

SIZE OF K-UI
  d1fc94b852bd: 4,146,696 bytes. This one: 4,147,020 bytes
  (+324 bytes).

NOT IN THIS ZIP
  Other readers, banks, settings, cards, saves, games. No update
  package. Every other file on the card is left as it is.
