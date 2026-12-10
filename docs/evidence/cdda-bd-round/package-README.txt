K-UI CD music, round 3 - a new K-UI and a new CD music reader:
eight more soundtrack discs (groups B and D)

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
game's program before it starts it. Two parts of that check refused
these games until now: how the game exits back to its own loader, and
how it sets up the controller's memory. Six new rules teach K-UI and
the reader those shapes. On the computer, 20 more programs pass, 12
of them soundtrack discs. This round tries 8 of them.

What changes:
1. A new K-UI (boot.kui and runtime.kui), build 1ea24df141e9.
2. A new CD music reader (retail-native-cdda.kui), build 2169b7ca8619.
3. A new blank report file.
Copy both K-UI and the reader: either one alone changes nothing for
these games. No menu, start-up or updater change. Games that start
today get the same answer as before.

READ THIS FIRST
- Before you copy anything, the Diagnostics top line should name
  build 2ef39f4e2f3c. If it names another build, tell me which; then go
  on.
- Cold boot the K-UI CD every time (never Restart K-UI from the menu:
  that can start an older K-UI saved on the card).
- Same TV and cable as before. If you use VGA, say so.
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots (ID
  below). I have read your current one up to the 9 December reports;
  if you ran CD music games after that, send it to me first. Copy the
  new one over the old one as it is: do not open and save it in an
  editor.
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
       Running K-UI 3.0 RC1 SD runtime build 1ea24df141e9
    Another build: stop and tell me.
 3. VMU tools: set "Use virtual VMU" to Off.
 4. For each game below, in Games, Options:
       Background loading: On - New (X)
       CD music: On

 5. The games, in this order. Each one: launch it, play to where its
    music should be (a menu, a race, a level) and a few minutes more,
    then save the report: controller in port A, both triggers and
    A+B+X+Y for about three seconds. The two report pages say REPORT
    SAVED TO SD. Press Start: the console restarts into K-UI.

    The controls (they played before; they should play the same):
    1. KOF Dream Match 1999 (US). A match with music.
    2. F1 World Grand Prix (J), version 2.002. A race.
    3. Ms. Pac-Man Maze Madness (US). Into a maze.

    The new discs (each is let in by one new rule):
    4. Sega Extreme Sports (PAL). An event.
    5. EOS (PAL). Its menu, then into play.
    6. Sega GT (PAL). A race.
    7. Kao the Kangaroo (PAL). Into a level.
    8. MagForce Racing (PAL). A race.
    9. F1 World Grand Prix (J), version 1.011. A race.
   10. Soul Fighter (PAL). Into a level.
   11. F1 Racing Championship (PAL). A race.

    Optional, if you have them: Xtreme Sports (US), Conflict Zone
    (PAL), Magic the Gathering (J). Each once, to where its music
    should be.

    The version of F1 World Grand Prix (J) is on the disc's label or
    the K-UI game list. If you have only one of the two, play that one
    and say which it is.

 6. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 105; its BUILD line names 2169b7ca8619 (the reader). K-UI's
  build is in the Diagnostics top line.
- The first launch of a newly offered game takes K-UI a moment longer
  before the game starts. A repeat launch does not.
- Silence while a game loads from the disc. A short break in the
  music now and then.
- Some new discs may start and play with no music. That is an answer
  too: say so, and save the report.

HOW I WILL READ THE RESULT
- A new disc starts and plays with no page: its rule holds.
- The reader's page before the game starts: the reader's new start-up
  step for Kao or MagForce failed. I read the page and the report.
- A page during play (code 0x100): the game reached one of its exits.
  I may ask you to try that disc once with CD music Off.
- The game is refused on Diagnostics: most likely the K-UI or the
  reader on the card is not this one.
- The three controls as before: the new rules did not disturb the
  games that already worked.
- A hang, a crash or a restart by itself: I read the report and look
  at that program again.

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
  That is K-UI 2ef39f4e2f3c and reader 116aa23527c4, the ones on your
  card today. The newly offered games are then refused again; nothing
  this K-UI stored is used by that one.

FILES IN THIS ARCHIVE
KUI/boot.kui and KUI/runtime.kui
  Replaced. K-UI build 1ea24df141e9, the same file twice, 3,865,720
  bytes, payload CRC32 7A9B4F30.
KUI/apps/games/retail-native-cdda.kui
  Replaced. The CD music reader, build 2169b7ca8619, 363,500 bytes,
  payload CRC32 A1C08D08.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  4674A9D6EE7CE450D0E3F565BEFF4666. A report file, not software.
CONTROL/KUI/boot.kui and CONTROL/KUI/runtime.kui
  Not copied unless you go back. The K-UI on your card today, build
  2ef39f4e2f3c, the same file twice, 3,857,552 bytes, payload CRC32
  615FFE6B.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Not copied unless you go back. The CD music reader on your card
  today, build 116aa23527c4, 363,232 bytes, payload CRC32
  CFA8F7E1.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
Every other reader and helper under KUI/apps, updater packages, saved
K-UI banks and their selection records, settings, virtual VMU cards,
saves and games.

Checked on the computer only: K-UI's check against your 426 programs
(with the new rules off, every program gets the same answer and record
as before; with them on, the 20 expected programs pass and nothing
else changes but two group moves), K-UI's own admission run on these
exact files, and every other reader built from the new source is the
same file as before. Not yet run on a console.
