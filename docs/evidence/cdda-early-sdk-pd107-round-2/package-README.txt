K-UI CD music, early SDK pd 1.07 round 2 - a new K-UI and a new
CD music reader, together: CD music for the PenPen discs

FIRST, BEFORE ANYTHING ELSE
After copying this archive, check the Diagnostics top line as you
always do. It should name the new build 3ec361b0fabb:
   Running K-UI 3.0 RC1 SD runtime build 3ec361b0fabb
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
The three Japanese PenPen TriIcelon discs use an even earlier Sega
controller driver (pd 1.07), memory allocator (syMalloc 1.01) and
exit code than the seven discs of round 1. K-UI refused them before
they started. This round teaches both K-UI and the reader those
three. Only with CD music On, Background loading New and Virtual VMU
Off. Every other game runs as before.

The other seven discs with this driver (Seventh Cross, Incoming,
Puyo Puyo 4 x2, Tetris 4D, Godzilla Generations, Monaco Grand Prix 2)
are still refused by K-UI, with the same sentence as before. They are
later rounds.

What changes:
1. A new K-UI (boot.kui and runtime.kui), build 3ec361b0fabb.
2. A new CD music reader (retail-native-cdda.kui), build
   372697beaff9. It also carries the CART round's start-up fix.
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
  below). If you ran CD music games since the CART lease round, send
  me your current one first. Copy the new one over the old one as it
  is: do not open and save it in an editor.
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
 2. Cold boot. Diagnostics, top line names build 3ec361b0fabb.
 3. Settings:
       VMU tools, "Use virtual VMU": Off
       Games, Options, Background loading: On - New (X)
       Games, Options, CD music: On

    End each run by saving the report while the music plays
    (controller in port A, both triggers and A+B+X+Y for about three
    seconds; the two report pages say REPORT SAVED TO SD), then press
    Start. Note where the console goes: K-UI, or the Dreamcast menu.
    Cold boot before each disc.

C. On the console: five runs, one launch each, in this order
 4. The three PenPen discs, a few minutes of play each with music.
    All three are needed; none is optional.
    P1. PenPen Rev A
    P2. PenPen Taikenban
    P3. PenPen Tentou Taikenban
    Which disc is which program is my reading of each disc's header,
    so it is likely, not certain:
       Rev A           = T17001M version 2.000 (8 Nov 1998), probably
       Taikenban       = 6107102 "PENPEN TRIAL VERSION" (13 Nov 1998)
       Tentou Taikenban = T17001M version 0.033 (26 Oct 1998),
                          probably
    The report file names the program that ran (its BOOTCRC line),
    so a wrong guess here does not matter: just tell me which disc
    you put in for each run.
 5. Then the two controls, to show nothing else changed:
    C1. Wetrix+ (US): a few minutes of play with music.
        Why: it uses round 1's driver, which PenPen's builds on, and
        the start-up code that now also carries the CART fix. That
        start-up code has never run an ordinary early game on the
        console.
    C2. POD SpeedZone (US): a race with music.
        Why: an ordinary CD music game on the new reader, which every
        CD music game except CART and Super Speed Racing now uses.
    CART and Super Speed Racing are not run this round: their own
    reader is unchanged, and the new K-UI's route to it was checked
    on the computer with that reader's exact file.
 6. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 105; its BUILD line names the reader. K-UI's build is in
  the Diagnostics top line.
- "LOW AREA PUT BACK BEFORE HEAP HOOK" for about a second, then the
  game. Not a fault.
- K-UI's log names "controller pd 1.07" for the PenPen discs. Y on
  the Diagnostics page saves the log; send it if a game is refused.
- Silence while a game loads from the disc, and music that stops at
  a load until the next track starts.
- Whether PenPen's music plays is open: its sound code was not read.
  Tell me either way.

HOW I WILL READ THE RESULT
- K-UI refuses a PenPen disc before the game: the new K-UI or reader
  is not in place, or K-UI did not take the new driver. Check the
  Diagnostics line, then send the log.
- "NO MATCHING NATIVE CACHE - SCANNING", then a page: tell me the
  page's numbers.
- A page with 10 and 6 or 7, or 9 and a number: the reader's start-up
  checks. A photo of the page, or its PHASE and DETAIL lines.
- A page at the first controller read: the new driver's setup.
- The game runs but the controller is dead or wrong: tell me what
  the buttons do.
- A hang with no page: tell me where.
- The console goes to the Dreamcast menu where K-UI is expected when
  you end a run: the new exit code. Tell me.
- Music stops, play goes on: the report tells me why.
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
  That is K-UI d72ce8cbc8c1 and reader 2e92c839c1aa, the ones on your
  card today. Both K-UI files and the reader go back together. The
  CART reader stays as it is in both cases.

FILES IN THIS ARCHIVE
KUI/boot.kui, KUI/runtime.kui
  Replaced. K-UI build 3ec361b0fabb, the same file twice, 3,896,192
  bytes, payload CRC32 16658C6C.
KUI/apps/games/retail-native-cdda.kui
  Replaced. The CD music reader, build 372697beaff9, 368,328
  bytes, payload CRC32 0FCE9C54.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  22398ABEED04DDFEAE551B6D36A785DF. A report file, not software.
CONTROL/KUI/boot.kui, CONTROL/KUI/runtime.kui
  Not copied unless you go back. The K-UI on your card today, build
  d72ce8cbc8c1, the same file twice, 3,877,004 bytes, payload CRC32
  82D75FCF.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Not copied unless you go back. The CD music reader on your card
  today, build 2e92c839c1aa, 366,120 bytes, payload CRC32
  0AFE03D3.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
KUI/apps/games/retail-native-cdda-cart.kui (the CART reader, build
be05b52800ec), every other reader and helper under KUI/apps, updater
packages, saved K-UI banks and their selection records, settings,
virtual VMU cards, saves and games.

Checked on the computer only: K-UI's check against your 426
programs gives the three PenPen programs a record and changes no
other program's answer; with the change switched off the reader is
the CART round's reader byte for byte; every other reader is the
same file as before; the CART reader's route ran in the new K-UI's
own admission on its exact file. Not yet run on a console.
