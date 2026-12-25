K-UI CD music, room round 2 - a new CD music reader only:
nothing should sound or play differently

WHAT I NEED BACK (two things)
1. KUI/SURVEY/STREAM.TXT from the card, as it is, after the session.
2. One line per game: did it start, did it play its music as before,
   did the controller work, and what stopped it if anything. For a
   stop page (a page, a hang, a restart): a photo of the page, or its
   PHASE and DETAIL lines copied by hand. No times needed.

WHAT THIS ROUND IS
The CD music reader has a small part that runs beside the game (the
worker). It had 4 bytes of room left, so no new fix could go into it.
This reader lets three of its memory buffers share one block, because
they are never in use at the same time. That frees 4,612 bytes for
the next rounds (the games that stay silent, and the measurements).

Nothing is meant to change in play. Every routine in the worker is the
same, at the same place; only where five of them look for their
memory moved. The small readers in low memory, the stage's own code,
the start-up placement and K-UI do not change.

What changes:
1. A new CD music reader (retail-native-cdda.kui), build 99d6c6eb6b93.
2. A new blank report file.
K-UI does not change. No menu, start-up or updater change.

READ THIS FIRST
- Check the Diagnostics top line as you always do. It should name
  build 70cec325e38a:
     Running K-UI 3.0 RC1 SD runtime build 70cec325e38a
  If it names another build, stop and tell me which. This archive has
  no K-UI.
- Cold boot the K-UI CD every time (never Restart K-UI from the menu:
  that can start an older K-UI saved on the card).
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots (ID
  below). I have read your current one (KOF, MagForce and EOS of 11
  December); if you ran CD music games after that, send it to me
  first. Copy the new one over the old one as it is: do not open and
  save it in an editor.
- If a game saves, put a real VMU in controller port A BEFORE you
  launch (never plug or unplug a VMU while a game runs).

WHAT TO DO
A. On the computer
 1. Copy from this archive's KUI folder over the card's, both:
       KUI/apps/games/retail-native-cdda.kui
       KUI/SURVEY/STREAM.TXT
    Keep the CONTROL folder on your computer.

B. On the console
 2. Cold boot. Diagnostics, top line names build 70cec325e38a.
 3. Settings for every run:
       VMU tools, "Use virtual VMU": Off
       Games, Options, Background loading: On - New (X)
       Games, Options, CD music: On

 4. The runs, in this order, one launch each. Cold boot before each
    disc. End each run by saving the report while the music plays
    (controller in port A, both triggers and A+B+X+Y for about three
    seconds; the two report pages say REPORT SAVED TO SD), then press
    Start: the console restarts into K-UI.

    1. POD SpeedZone (US): a race with music.
    2. The King of Fighters Dream Match 1999 (US): a match with music.
    3. Toy Commander (PAL): a few minutes with music.
    4. Optional: Ms. Pac-Man Maze Madness (US): into a maze, a few
       minutes.

 5. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 105; its BUILD line names 99d6c6eb6b93 (the reader). K-UI's
  build is in the Diagnostics top line.
- "LOW AREA PUT BACK BEFORE HEAP HOOK" for about a second, then the
  game. Not a fault.
- Silence while a game loads from the disc.
- On the PAL disc, a picture that rolls or sits low on your TV: the
  TV's 50/60 Hz, not the reader. Judge the music by ear.

HOW I WILL READ THE RESULT
- All three start, play their music as before, the controller works,
  and each report is saved: the room is free to use in the next
  rounds.
- A stop page, no report saved, or Start not restarting: put the
  CONTROL file back (below) and tell me; I read the page and the
  report before anything else is built.
- It plays but sounds different to you, with no page: tell me which
  game; one run of it with the CONTROL file then tells this change
  apart from earlier ones.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- K-UI refuses a game: Y on the Diagnostics page saves the log; send
  it with the report file.
- SAVE FAILED on the report pages: photograph both pages and go on.
- A stop page, a hang, a crash, a restart, or music gone for good:
  note what you did just before. If the game still reacts, save the
  report first. Power off, copy the CONTROL file back, and tell me
  before playing anything else with this reader.

GOING BACK
- Copy the CONTROL file over the card's:
     CONTROL/KUI/apps/games/retail-native-cdda.kui
                       -> KUI/apps/games/retail-native-cdda.kui
  That is reader 5e4a7842d3c6, the one on your card today.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-cdda.kui
  Replaced. The CD music reader, build 99d6c6eb6b93, 364,140 bytes,
  payload CRC32 066693A1.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  4F26E19B7894E4CAB43430AB41F418B6. A report file, not software.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Not copied unless you go back. The CD music reader on your card
  today, build 5e4a7842d3c6, 364,140 bytes, payload CRC32
  38C335E8.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
K-UI (boot.kui and runtime.kui), every other reader and helper under
KUI/apps, updater packages, saved K-UI banks and their selection
records, settings, virtual VMU cards, saves and games.

Checked on the computer only: with the change switched off the build
is reader 5e4a7842d3c6 byte for byte; only the worker changed, every
routine at the same place and size; a new check finds no other user
of the shared block; K-UI 70cec325e38a's own admission run on this exact
file; every other reader is the same file as before; and one separate
read of the change found nothing that would misbehave on a console.
Not yet run on a console.
