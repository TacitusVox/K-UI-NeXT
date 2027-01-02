K-UI e253e01639cb: EVERYTHING IN ONE COPY
Diagnostics, first line, must show build e253e01639cb (no photo).
Prepared 02 January 2027, 01:29 CST.
Not run on a console; PC checks only.

WHAT THIS IS
  The ZIP KUI-All-Tests bf49d4932a9a again, with one thing put right:
  NBA Hoopz starts. It looked for its music one second before the
  track begins, in a gap that no disc image holds. It now looks from
  the track's first second. Three files differ: boot.kui, runtime.kui
  and retail-native-cdda-hs.kui. If bf49d4932a9a is on your card,
  every result you have from it still counts.
  Also new, as in that ZIP:
    Virtua Cop 2 in Sega Smash Pack plays its CD music.
    Hydro Thunder keeps its picture on while it loads (the flashes).
    Vigilante 8 and Star Wars Demolition use the newest controller
    reading instead of one that is up to 0.12 s old.
    Panzer Front (Japan) starts on the pack games' reader.
  Every other game keeps the reader it had. No game file is touched.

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
 FIRST, THE ONE THAT CHANGED
  9. NBA Hoopz (US)   T9709N V2.000   CRC-32 D2146285
       or Europe, T9713D V1.000, CC072DDF
     The boot screen shows MEMORY FIT: and the disc's number.
     a. Does it get past bootstrap 2, where it stopped?
     b. A minute in the menus: is there music, does it start at its
        beginning, and does it start again when it ends?
     c. One period: announcer, crowd and ball all there?
     d. REPORT.
 VIRTUA COP 2
  0. Sega Smash Pack (US)   MK-51146 V1.002   CRC-32 C28E5F94
     Settings as you had them last time. Choose Virtua Cop 2.
     a. Is there music in the first beginner stage, and before it at
        the title and the stage choice? Is it clean?
     b. Are the shots and the voices all there?
     c. The game's options have a sound test. If you see it there, do
        two or three of its tunes play?
     d. Back to the menu: does the menu's music start again?
     If it stays silent, launch-timing.txt tells me whether K-UI
     found the tracks on your card.
 NEW
  1. Hydro Thunder (EUROPE)   T-9702D-50 V1.009   CRC-32 55E9B520
     Not your US disc (V1.002): it has another program and keeps its
     flashes.
     a. Load a race, and change a few menus. Are the black and white
        flashes gone? Is the picture right in the race?
     b. REPORT.
  2. ONE of these, whichever you like best:
       Vigilante 8: Second Battle (Japan)     T36501M  6F076661
       Vigilante 8: Second Offense (Europe)   T13002D  8B124A00
       Star Wars Demolition (Europe)          T13010D  ED2B99ED
     The boot screen shows MEMORY FIT: and that number. If the line
     is missing or says NOT APPLIED, stop there and tell me.
     a. Play one match. Does steering answer sooner than before?
     b. Does one press of a button count once, in menus and weapons?
     c. REPORT.
  3. Panzer Front (Japan)   T2102M V1.003   CRC-32 9A02A2C6
     a. Does it get past the black screen? Give it 30 seconds.
        There is no CD music, and saves go to a real card.
     b. Only if it stays black: set Background loading Off, start it
        once more, and tell me if that differs.
  4. Smash Pack's other games: done, they worked for you.
 STRAGGLERS
  5. Ready 2 Rumble Boxing (US)   T9704N V1.000   the full game
       CRC-32 6C2E1B14 or F2A246A6   Line: MEMORY FIT: T9704N
     a. Let the movies run, fight one match, go back to the menu. Is
        there music, and are the announcer and the punches right?
     b. REPORT.
  6. Sydney 2000 (US)   T36808N V1.000   CRC-32 2900A2D6
     a. A minute in the menus, then one event. Does the music play,
        and go on after a screen change?
     b. REPORT.
  7. Rogue Spear (US) T40402N, or ESPN NBA 2Night (US) T9505N
     a. Start the game from its first screen and play a minute. No CD
        music; saves go to a real card.
  8. NBA Showtime (US)   T-9706N V1.003   CRC-32 26543994
     CD music: Off for this one. On again afterwards.
     a. Part of a match: does it run with its sounds, without music?
 10. Sega Worldwide Soccer 2000 (Europe)   51031-50, 97756A82 or
       50C5418B; or the Euro Edition, MK51083 50, EF16C821
     a. Menu music for a minute, and after a screen change?
     b. One half: does the commentary run without gaps?
     c. REPORT.
 IF YOU HAVE TIME
 11. Vanishing Point (US or Europe), CD music Off for this one.
     a. One race: does it lag as it does with CD music On? Nothing in
        it is new. The answer tells where its lag comes from.

CONTROL
  None. PC checks show that every other game keeps its reader file.

IF IT STOPS
  A page of text: one photo with every line sharp.
  A black or frozen screen: hold the six buttons above for three
  seconds, and tell me where you were. Go on with the next game.

BRING BACK
  One line on each disc, and from the card:
    KUI/SURVEY/STREAM.TXT
    KUI/apps/games/launch-timing.txt
    KUI/apps/games/last-launch-a.txt and last-launch-b.txt

TO GO BACK
  Copy the KUI folder inside 4-BACK: K-UI bf49d4932a9a and the file
  of NBA Hoopz and the soccer games that belongs to it. NBA Hoopz
  then stops again. The other files may stay.

SIZE OF K-UI
  bf49d4932a9a: 4,038,212 bytes. This one: 4,038,212 bytes
  (+0 bytes).

NOT IN THIS ZIP
  Other readers, banks, settings, cards, saves, games. No update
  package. Every other file on the card is left as it is.
