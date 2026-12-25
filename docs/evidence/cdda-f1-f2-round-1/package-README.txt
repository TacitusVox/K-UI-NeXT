K-UI CD music, F-1 and F-2 round 1 - a new K-UI only:
six start-up pool rows, and a direct start for Unreal Tournament (US)

WHAT I NEED BACK (two things)
1. KUI/SURVEY/STREAM.TXT from the card, as it is, after the session.
2. One line per run: did it reach play, was the disc's music heard,
   and what stopped it (a page, a hang, a restart) if anything did.
No times and no stopwatch.

WHAT THIS ROUND IS
With CD music On and Background loading "On - New (X)", K-UI checks a
game's program before it starts it. This K-UI has two changes. No
reader changes.
- F-1: K-UI gets a checked table of where six games set up their
  memory. Those six were refused until now.
- F-2: for Unreal Tournament (US), K-UI starts the game's own program
  (UTDC.BIN) in place of the disc's launcher.
No menu, start-up or updater change. Other games get the same answer
as before.

READ THIS FIRST
- Before you copy anything, the Diagnostics top line should name
  build 1ea24df141e9. If it names another build, tell me which; then go
  on.
- The CD music reader on the card stays build 2169b7ca8619. This archive
  has no reader. Do not change the one on the card.
- Cold boot the K-UI CD every time (never Restart K-UI from the menu:
  that can start an older K-UI saved on the card).
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots (ID
  below). If you ran CD music games since round 3's reports, send me
  your current one first. Copy the new one over the old one as it is:
  do not open and save it in an editor.
- If a game saves, put a real VMU in controller port A BEFORE you
  launch (never plug or unplug a VMU while a game runs).

WHAT TO DO
A. On the computer
 1. Copy this archive's KUI folder over the card's KUI folder:
       KUI/boot.kui
       KUI/runtime.kui
       KUI/SURVEY/STREAM.TXT
    Keep the CONTROL folder on your computer.

B. On the console
 2. Cold boot from the card. Diagnostics, top line:
       Running K-UI 3.0 RC1 SD runtime build 70cec325e38a
    Another build: stop and tell me.
 3. Settings for every run unless it says otherwise:
       VMU tools, "Use virtual VMU": Off
       Games, Options, Background loading: On - New (X)
       Games, Options, CD music: On

 4. One session, 11 runs, in this order. Each run: launch the game,
    play past the first loading screen or level change, and a few
    minutes more. A game that runs short of memory shows it later,
    not at launch. Then note: did it reach play, and was the disc's
    music heard.
    Runs 1 to 8: end each run by saving the report (controller in
    port A, both triggers and A+B+X+Y for about three seconds; the
    two report pages say REPORT SAVED TO SD), then press Start.

    1. The King of Fighters Dream Match 1999 (US).
       Control: it plays today. A match with music.
    2. Monaco Grand Prix Racing Simulation 2 On-line (PAL), if you
       have it. Control: it plays today and fills the same memory as
       the two Monaco rows. Into a race.
    3. PenPen TriIcelon (US). New row. Into a race.
    4. Monaco Grand Prix (US). New row. Into a race.
    5. NFL Blitz 2001 (US). New row. Into a match.
    6. Hydro Thunder (PAL). New row. Into a race.
    7. PenPen (PAL). New row. Into a race.
    8. Monaco Grand Prix Racing Simulation 2 (PAL). New row. Into a
       race.
    9. Unreal Tournament (PAL). Control: it plays with CD music today.
       Start a match.
   10. Unreal Tournament (US). The direct start. Start a match, listen
       for the music, and change level at least once. Play a few
       minutes past the first level change.
   11. Unreal Tournament (US) again, with CD music Off. The disc's own
       launcher, as on 6 December. Start a match.

 5. Unreal Tournament runs (9 to 11):
    - Do not choose the web browser in the game's menu. It restarts
      the console.
    - End each run by switching the console off. A+B+X+Y+Start goes
      back to the game's own menu, not to a report page.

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
- A rolling or distorted picture on a PAL disc: the TV's 50/60 Hz,
  not the reader. Judge the music by ear.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build after the copy: stop and tell
  me.
- K-UI refuses a game: Y on the Diagnostics page saves the log; send
  it with the report file.
- SAVE FAILED on the report pages: photograph both pages and go on.
- A stop page, a hang, a crash, a restart, or music gone for good:
  note what you did just before. If the game still reacts and it is
  not Unreal Tournament, save the report first. Power off, then go on
  with the next run.

GOING BACK
- Copy both CONTROL files over the card's:
     CONTROL/KUI/boot.kui     -> KUI/boot.kui
     CONTROL/KUI/runtime.kui  -> KUI/runtime.kui
  That is K-UI 1ea24df141e9, the one on your card today. The six new
  rows are then refused again, and Unreal Tournament (US) with CD
  music On starts its launcher as before.

FILES IN THIS ARCHIVE
KUI/boot.kui and KUI/runtime.kui
  Replaced. K-UI build 70cec325e38a, the same file twice, 3,866,924
  bytes, payload CRC32 2CDA6D64.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  CDF63D39B46F122493D48BB99188D4E8. A report file, not software.
CONTROL/KUI/boot.kui and CONTROL/KUI/runtime.kui
  Not copied unless you go back. The K-UI on your card today, build
  1ea24df141e9, the same file twice, 3,865,720 bytes, payload CRC32
  7A9B4F30.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
The CD music reader and every other reader and helper under KUI/apps,
updater packages, saved K-UI banks and their selection records,
settings, virtual VMU cards, saves and games.

Checked on the computer only: K-UI's check against your 426 programs
(with the new rows off, every program gets the same answer as before;
with them on, the six rows pass and nothing else changes), Unreal
Tournament's game program against the reviewed file, K-UI's own
admission run on this exact file with reader 2169b7ca8619, and every
reader built from the new source is the same file as before. Not yet
run on a console.
