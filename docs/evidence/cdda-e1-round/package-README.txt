K-UI CD music, rule E1 - a new K-UI and a new CD music reader:
games whose memory manager is syMalloc 2.01

WHAT I NEED BACK (three things)
1. KUI/SURVEY/STREAM.TXT from the card, as it is, after the session.
2. One line per game: did it start, did it play CD music, did the
   controller work, and what stopped it (a page, a hang, a restart)
   if anything did.
3. For a game K-UI refuses: a photo of the Diagnostics page right
   after the refusal (the lines at the bottom), or Y on that page to
   save the log, and the saved file.
No times and no stopwatch.

WHAT THIS ROUND IS
With CD music On and Background loading "On - New (X)", K-UI checks a
game's program before it starts it. One part of that check finds the
game's memory manager, so the CD music reader can borrow a small piece
of the game's memory. 59 of your CD music programs use a second build
of that memory manager (syMalloc 2.01) that K-UI did not know, and
K-UI refused them.

This K-UI and this reader know it. On the computer, 28 of the 59 now
pass K-UI's check: among them Ms. Pac-Man Maze Madness, Freestyle
Scooter, Speed Devils Online, Star Wars Episode I: Jedi Power Battles
and Aqua GT. The other 31 are still refused for other reasons.
K-UI tries the new check only for a game that every older check
refuses, only for this CD music reader, and never with Virtual VMU
On. Games that start today get the same answer as before.

What changes:
1. A new K-UI (boot.kui and runtime.kui), build 2ef39f4e2f3c.
2. A new CD music reader (retail-native-cdda.kui), build 36d3b303a1cd.
3. A new blank report file.
Copy both K-UI and the reader: either one alone changes nothing for
these games. No menu, start-up or updater change.

READ THIS FIRST
- BEFORE YOU COPY ANYTHING: cold boot your card as it is now, open
  Diagnostics on the Home screen and press UP until the top line. It
  should read
     Running K-UI 3.0 RC1 SD runtime build 945f4e0a836c
  If it names another build, tell me which; then go on.
- Cold boot the K-UI CD every time (never Restart K-UI from the menu:
  that can start an older K-UI saved on the card).
- Same TV and cable as before. If you use VGA, say so.
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots (ID
  below). Send me your current one first if it holds reports I have
  not seen. Copy the new one over the old one as it is: do not open
  and save it in an editor.
- Virtual VMU is Off for these runs. If a game saves, put a real VMU
  in controller port A BEFORE you launch (never plug or unplug a VMU
  while a game runs).

WHAT TO DO
A. On the computer
 1. Copy from this archive's KUI folder over the card's, all four:
       KUI/boot.kui
       KUI/runtime.kui
       KUI/apps/games/retail-native-cdda.kui
       KUI/SURVEY/STREAM.TXT
    Keep the CONTROL folder on your computer.

B. On the console
 2. Cold boot. Diagnostics, top line:
       Running K-UI 3.0 RC1 SD runtime build 2ef39f4e2f3c
    Another build: stop and tell me.
 3. VMU tools: set "Use virtual VMU" to Off.
 4. For each game below, in Games, Options:
       Background loading: On - New (X)
       CD music: On

 5. The games, in this order. Each one: launch it, play as the row
    says, then save the report: controller in port A, both triggers
    and A+B+X+Y for about three seconds. The two report pages say
    REPORT SAVED TO SD. Press Start: the console restarts into K-UI.

    1. Ms. Pac-Man Maze Madness (US). Into a maze; play a few minutes;
       save the report while the music plays.
    2. Freestyle Scooter (PAL) or Speed Devils Online (PAL). Into a
       run or a race; play a few minutes. With Speed Devils Online,
       also say whether a race loads.
    3. Star Wars Episode I: Jedi Power Battles (either region). Into a
       level; play five minutes or more. It is expected to play
       without music.
    4. POD SpeedZone, the control. A race with music, as before.
    5. KOF Dream Match 1999 (US), the second control. A match with
       music, as before.
    Optional: Aqua GT (PAL). Play until a page or a game over.

    Optional, if easy: right after Ms. Pac-Man's first launch, before
    anything else, copy KUI/apps/games/launch-timing.txt from the card;
    and again after its second launch. The file keeps the last launch
    only.

 6. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 105; its BUILD line names 36d3b303a1cd (the reader). K-UI's
  build is in the Diagnostics top line.
- The first launch of a newly offered game takes K-UI a moment longer
  before the game starts. A repeat launch does not.
- Jedi Power Battles plays without music: its one CD track is not
  game music.
- Aqua GT plays until its whole start runs again, then stops on page
  0x100.
- Silence while a game loads from the disc. A short break in the
  music now and then.

HOW I WILL READ THE RESULT
- Ms. Pac-Man, Freestyle Scooter or Speed Devils Online, and Jedi
  Power Battles start and play with no page: the reader runs beside
  this memory manager. Whether Ms. Pac-Man's music plays is about an
  even chance; a silent game with no page is still that answer.
- POD and KOF as before: the change in the reader's memory hook did
  not disturb the games that already worked. Report both.
- The game is refused with "Only standalone New can take this game":
  most likely the K-UI or the reader on the card is not this one. The
  Diagnostics photo decides.
- A page, a hang, a crash or a restart by itself: I read the page and
  the report, and look at that program again.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build after the copy: stop and tell
  me.
- SAVE FAILED on the report pages: photograph both pages and go on.
- A stop page, a hang, a crash, a restart, a game at the wrong speed,
  or music gone for good: note what you did just before. If the game
  still reacts, save the report first. Power off.

GOING BACK
- Copy all three CONTROL files over the card's:
     CONTROL/KUI/boot.kui                   -> KUI/boot.kui
     CONTROL/KUI/runtime.kui                -> KUI/runtime.kui
     CONTROL/KUI/apps/games/retail-native-cdda.kui
                                            -> KUI/apps/games/retail-native-cdda.kui
  That is K-UI 945f4e0a836c and reader 201d5199b434, the ones on your
  card today. The newly offered games are then refused again; nothing
  this K-UI stored is used by that one.

FILES IN THIS ARCHIVE
KUI/boot.kui and KUI/runtime.kui
  Replaced. K-UI build 2ef39f4e2f3c, the same file twice, 3,857,552
  bytes, payload CRC32 615FFE6B.
KUI/apps/games/retail-native-cdda.kui
  Replaced. The CD music reader, build 36d3b303a1cd, 362,864 bytes,
  payload CRC32 AD1D95F1.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  41CD821AA7728625F25939923C590EF8. A report file, not software.
CONTROL/KUI/boot.kui and CONTROL/KUI/runtime.kui
  Not copied unless you go back. The K-UI on your card today, build
  945f4e0a836c, the same file twice, 3,857,004 bytes, payload CRC32
  53EF35E9.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Not copied unless you go back. The CD music reader on your card
  today, build 201d5199b434, 362,084 bytes, payload CRC32
  3B02955D.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
Every other reader and helper under KUI/apps, updater packages, saved
K-UI banks and their selection records, settings, virtual VMU cards,
saves and games.

Checked on the computer only: K-UI's check against your 426 programs
(every program outside the 59 gives the same answer and the same
record as before; 28 of the 59 get a record, each replayed by the
reader), the memory manager's steps with each of the 28 programs' own
code, the reader's memory hook with Ms. Pac-Man's own code, and every
other reader built from the new source is the same file as before.
Not yet run on a console.
