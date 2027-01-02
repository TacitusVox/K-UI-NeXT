K-UI 36556d490d6b: EVERYTHING IN ONE COPY
Diagnostics, first line, must show build 36556d490d6b (no photo).
Prepared 02 January 2027, 02:07 CST.
Not run on a console; PC checks only.

WHAT THIS IS
  The ZIP KUI-All-Tests e253e01639cb again, with three things changed:
   - NBA Hoopz: the reader takes the request it refused. On the PC the
     game's own search for its music now ends; the same test stops
     both earlier builds at the sectors on your two photos.
   - Rogue Spear (US): K-UI picks the reader that has room for its 98
     tracks. The one it picked before has room for 64.
   - Vigilante 8, both discs below: the wheels turn twice as fast.
  Four files differ: boot.kui, runtime.kui, retail-native-cdda-hs.kui
  and retail-native-cdda-v8.kui. Every result you have from
  e253e01639cb still counts. Every other game keeps the reader it had.
  No game file is touched.

FIRST: A COPY OF YOUR SAVES
  Copy the folder KUI/vmu-test from the card to your PC, for Smash
  Pack.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge:
  K-UI itself (boot.kui, runtime.kui) and 12 files in KUI/apps/games.
  Copy all of it. Start cold from the boot disc (power on, not
  Restart K-UI).

SETTINGS
  Games, Options, unless a test says otherwise:
    Background loading: On - New (X)
    CD music for this game: On     (not on by default, set it)
    RAM patches: Off
  VMU tools, "Use virtual VMU": Off.

"REPORT" in a test: while music plays, hold both triggers with A, B,
X and Y, without Start, until REPORT SAVED TO SD.

THE TESTS, ONE START EACH
  1. NBA Hoopz (US)   T9709N V2.000   CRC-32 D2146285
       or Europe, T9713D V1.000, CC072DDF
     The boot screen shows MEMORY FIT: and the disc's number.
     a. Does it get past bootstrap 2, where it stopped?
     b. A minute in the menus: is there music, does it start at its
        beginning, and does it start again when it ends?
     c. One period: announcer, crowd and ball all there?
     d. REPORT.
  2. Rogue Spear (US)   T40402N V1.002
     CD music On or Off makes no difference here.
     a. Does it start? Choose the game on its first screen.
     b. Start one mission. The game loads itself again there, which
        is the next place it could stop. There is no CD music, and
        saves go to a real card. Anything else missing or wrong?
  3. Vigilante 8, one of these is enough:
       Second Battle (Japan)     T36501M   CRC-32 6F076661
       Second Offense (Europe)   T13002D   CRC-32 8B124A00
     The boot screen shows MEMORY FIT: and that number. If the line
     is missing or says NOT APPLIED, stop there and tell me.
     This changes how the game handles. If you don't like it, say so
     and it comes out again.
     a. One match: does the car turn in quickly enough now, or is it
        too twitchy?
     b. Does one press of a button still count once?
     c. REPORT.
     Star Wars Demolition uses the same file; its steering is as it
     was.
 IF YOU HAVE TIME
  4. NBA Showtime (US)   T-9706N V1.003   CRC-32 26543994
     CD music: Off for this one. On again afterwards. (Your last run
     had it On, and was clean.)
     a. Part of a match: does it run with its sounds, without music?

CONTROL
  None. PC checks show that every other game keeps its reader file.

IF IT STOPS
  A page of text: one photo with every line sharp.
  Back in K-UI with a message: Diagnostics, Y saves the log.
  A black or frozen screen: hold the six buttons above for three
  seconds, and tell me where you were. Go on with the next game.

BRING BACK
  One line on each disc, and from the card:
    KUI/SURVEY/STREAM.TXT
    KUI/apps/games/launch-timing.txt
    KUI/apps/games/last-launch-a.txt and last-launch-b.txt

TO GO BACK
  Copy the KUI folder inside 4-BACK: K-UI e253e01639cb and its two
  reader files. The three games are then as they were.

SIZE OF K-UI
  e253e01639cb: 4,038,212 bytes. This one: 4,038,404 bytes
  (+192 bytes).

NOT IN THIS ZIP
  Other readers, banks, settings, cards, saves, games. No update
  package. Every other file on the card is left as it is.
