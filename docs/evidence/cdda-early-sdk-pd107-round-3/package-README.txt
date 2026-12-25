K-UI CD music, pd 1.07 round 3 - a new K-UI and a new CD music
reader, together: Incoming, Puyo Puyo 4, Seventh Cross, Tetris 4D

FIRST, BEFORE ANYTHING ELSE
After copying this archive, check the Diagnostics top line as you
always do. It should name the new build 98e7183e1f40:
   Running K-UI 3.0 RC1 SD runtime build 98e7183e1f40
If it names another build, stop and tell me which.

WHAT I NEED BACK (two things)
1. KUI/SURVEY/STREAM.TXT from the card, as it is, after the session.
2. One line per run: did K-UI start it or refuse it, did the game
   start, did the controller work, did its music play, where did the
   console go when you ended the run, and what stopped it if
   anything. For a stop page: a photo of the page, or its PHASE and
   DETAIL lines copied by hand. If K-UI refuses a game, the refusal
   text. No times needed.

WHAT THIS ROUND IS
Five Japanese programs use the same early Sega code as PenPen
(round 2), but ask for a memory pool whose last 32 bytes lie just
past the end of the console's main memory. K-UI refused them for
that before they started. This round lets both K-UI and the reader
accept exactly that pool and nothing wider. Only with CD music On,
Background loading New and Virtual VMU Off. Every other game runs as
before.

Godzilla Generations and Monaco Grand Prix 2 are still refused, with
the same sentence as before. They are a later round.

What changes:
1. A new K-UI (boot.kui and runtime.kui), build 98e7183e1f40.
2. A new CD music reader (retail-native-cdda.kui), build
   36dda6dc085a: round 2's reader with this change only.
3. A new blank report file.
Copy both K-UI files and the reader: one without the other changes
nothing for these games. No menu, start-up or updater change.

The CART reader retail-native-cdda-cart.kui (build be05b52800ec) is
not in this archive. Leave it on the card as it is: the new K-UI
still sends CART (US) and Super Speed Racing to it.

READ THIS FIRST
- Cold boot the K-UI CD every time (never Restart K-UI from the menu:
  that can start an older K-UI saved on the card).
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots (ID
  below). If you ran CD music games since round 2, send me your
  current one first. Copy the new one over the old one as it is: do
  not open and save it in an editor.
- If a game saves, put a real VMU in controller port A BEFORE you
  launch (never plug or unplug a VMU while a game runs).

WHAT TO DO
A. On the computer
 1. Copy these from this archive's KUI folder over the card's:
       KUI/boot.kui
       KUI/runtime.kui
       KUI/apps/games/retail-native-cdda.kui
       KUI/SURVEY/STREAM.TXT
    Keep the CONTROL folder on your computer.

B. On the console: settings for every run
 2. Cold boot. Diagnostics, top line names build 98e7183e1f40.
 3. Settings:
       VMU tools, "Use virtual VMU": Off
       Games, Options, Background loading: On - New (X)
       Games, Options, CD music: On

    End each run by saving the report while the music plays
    (controller in port A, both triggers and A+B+X+Y for about three
    seconds; the two report pages say REPORT SAVED TO SD), then press
    Start. Note where the console goes: K-UI, or the Dreamcast menu.
    Cold boot before each disc.

C. On the console: the runs, one launch each, in this order
 4. The five programs, a few minutes of play each with music:
    1. Incoming (J): into a mission if it can.
    2. Puyo Puyo 4 (J), the pressing you have: into a match.
    3. The other Puyo Puyo 4 pressing, if you have it: the same.
    4. Seventh Cross (J): a few minutes of play.
    5. Tetris 4D (J): into a game (it has two music tracks).
    The report file names the program that ran (its BOOTCRC line),
    so tell me which disc you put in for each run.
 5. Then the two controls:
    C1. PenPen TriIcelon (J), the pressing you have: a few minutes
        of play with music, as in round 2.
        Why: the changed memory checks sit on PenPen's path (the
        same early memory code, with its pool inside memory). If
        one of the five stops and PenPen plays, the stop is in
        this round's new case or in that game.
    C2. POD SpeedZone (US): a race with music.
        Why: the reader checks every game's memory releases, and
        two of those checks are new; the reader is also a new
        build. POD is an ordinary CD music game on another memory
        code whose pool ends exactly at the end of memory: it must
        play as before.
    Wetrix+, KOF, Toy Commander, CART and Super Speed Racing are
    not run this round: the computer checks show their routes and
    records unchanged, C2 stands for the new reader on an ordinary
    game, and CART and Super Speed Racing keep their own reader.
 6. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 105; its BUILD line names the reader. K-UI's build is in
  the Diagnostics top line.
- "LOW AREA PUT BACK BEFORE HEAP HOOK" for about a second, then the
  game. Not a fault.
- K-UI's log names "controller pd 1.07" and "ends 32 bytes past main
  RAM (1.01's last unit)" for the five. Y on the Diagnostics page
  saves the log; send it if a game is refused.
- Silence while a game loads from the disc, and music that stops at
  a load until the next track starts.
- Whether each game's music plays is open: their sound code was not
  read. Tell me either way.

HOW I WILL READ THE RESULT
- K-UI refuses one of the five before the game: check the
  Diagnostics line and that the new reader is in place, then send
  the log. "ends past main RAM" there means the new check did not
  apply.
- "NO MATCHING NATIVE CACHE - SCANNING", then a page: tell me the
  page's numbers.
- A page with 4 and an address, or 6 and 62: the new memory checks
  at start-up. A photo of the page, or its PHASE and DETAIL lines.
- A page with 10 and 6 or 7, or 9 and 3: the start-up checks from
  round 2 (for Incoming, its first run of this kind).
- FAULT 0x30 during play: the reader refused one of the game's
  memory releases. A photo of the page, or its lines.
- The game runs but the controller is dead or wrong: tell me what
  the buttons do.
- A hang with no page: tell me where. If it happens, run that disc
  once more with Background loading Off: if it fails there too, it
  is the game's own.
- The console goes to the Dreamcast menu where K-UI is expected when
  you end a run: the exit code. Tell me.
- A control differs: stop, and run it on CONTROL/ (below). I read the
  page and the report before anything else is built.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- K-UI refuses a game: Y on the Diagnostics page saves the log; send
  it with the report file.
- SAVE FAILED on the report pages: photograph both pages and go on.
- A stop page, a hang, a crash, a restart, or music gone for good:
  note what you did just before. If the game still reacts, save the
  report first. Power off, copy the CONTROL files back, and tell me
  before playing anything else with this K-UI and reader.

GOING BACK
- Copy all three CONTROL files over the card's:
     CONTROL/KUI/boot.kui    -> KUI/boot.kui
     CONTROL/KUI/runtime.kui -> KUI/runtime.kui
     CONTROL/KUI/apps/games/retail-native-cdda.kui
                       -> KUI/apps/games/retail-native-cdda.kui
  That is K-UI 3ec361b0fabb and reader 372697beaff9, the accepted
  ones on your card today. Both K-UI files and the reader go back
  together. The CART reader stays as it is in both cases.

FILES IN THIS ARCHIVE
KUI/boot.kui, KUI/runtime.kui
  Replaced. K-UI build 98e7183e1f40, the same file twice, 3,896,288
  bytes, payload CRC32 1A03FAF3.
KUI/apps/games/retail-native-cdda.kui
  Replaced. The CD music reader, build 36dda6dc085a, 368,584
  bytes, payload CRC32 E09EB6B7.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  F4A182036041EDDE2260355B31D83848. A report file, not software.
CONTROL/KUI/boot.kui, CONTROL/KUI/runtime.kui
  Not copied unless you go back. The K-UI on your card today, build
  3ec361b0fabb, the same file twice, 3,896,192 bytes, payload CRC32
  16658C6C.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Not copied unless you go back. The CD music reader on your card
  today, build 372697beaff9, 368,328 bytes, payload CRC32
  0FCE9C54.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
KUI/apps/games/retail-native-cdda-cart.kui (the CART reader, build
be05b52800ec), every other reader and helper under KUI/apps, updater
packages, saved K-UI banks and their selection records, settings,
virtual VMU cards, saves and games.

Checked on the computer only: K-UI's check against your 426
programs gives the five programs a record and changes no other
program's answer; with the change switched off the reader is round
2's reader byte for byte; every other reader is the same file as
before; the CART reader's route ran in the new K-UI's own admission
on its exact file. Not yet run on a console.
