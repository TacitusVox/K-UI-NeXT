K-UI CD music, MagForce stack round 1 - a new CD music reader only:
MagForce Racing should get past the blue page with only the build line

WHAT I NEED BACK (two things)
1. KUI/SURVEY/STREAM.TXT from the card, as it is, after the session.
2. One line per run: did it reach the menu and play, was the music
   heard, and anything that stopped it (a page, a hang, a restart).
   For a stop page: a photo of that page, or its PHASE and DETAIL
   lines copied by hand.
No times and no stopwatch.

WHAT THIS ROUND IS
On 9 December MagForce Racing stopped on the blue page with only the
build line, before the game appeared. The cause: before its first
memory request, MagForce moves its stack into a block inside its own
data. The reader's check at that request only lets a stack through in
two fixed places, so it refused this one.

This reader lets a third place through, worked out for each launch:
the game's own memory, between the end of its loaded program and
where its memory pool starts. Only the stage (the part that starts
the game) changes. The small readers in low memory, the background
worker and K-UI do not.

What changes:
1. A new CD music reader (retail-native-cdda.kui), build 4cb9553b3834.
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
  below). I have read your current one up to the Racing Simulation -
  Monaco Grand Prix run of 11 December; if you ran CD music games
  after that, send it to me first. Copy the new one over the old one
  as it is: do not open and save it in an editor.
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

 4. The runs, in this order. Cold boot before each disc. End each run
    by saving the report (controller in port A, both triggers and
    A+B+X+Y for about three seconds; the two report pages say REPORT
    SAVED TO SD), then press Start.

    1. The King of Fighters Dream Match 1999 (US).
       Control: it should play as before. A match.
    2. Sega Extreme Sports (PAL).
       Control: into play, as on 9 December. Its start-up goes
       through the changed code.
    3. MagForce Racing (PAL).
       The game of this round. To the menu, then a race for a few
       minutes, then save the report.
    4. MagForce Racing (PAL) again, after a second cold boot.
       To the menu, then save the report.

 5. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 105; its BUILD line names 4cb9553b3834 (the reader). K-UI's
  build is in the Diagnostics top line.
- "LOW AREA PUT BACK BEFORE HEAP HOOK" for about a second, then the
  game. Not a fault.
- Silence while a game loads from the disc.
- On the PAL discs, a picture that rolls or sits low on your TV: the
  TV's 50/60 Hz, not the reader. Judge the music by ear.

HOW I WILL READ THE RESULT
- MagForce reaches its menu and a race, with music: the fix works.
  Everything past the start is new for MagForce on a console, so
  anything later (a page, a hang, silence) is a new question.
- The blue page with only the build line again: the check still
  refused. Tell me which build that page names.
- A page headed AUTOMATIC NATIVE ALLOCATOR PROBE: its PHASE and
  DETAIL lines say which later step stopped.
- KOF and Sega Extreme Sports as before: nothing else changed.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- K-UI refuses a game: Y on the Diagnostics page saves the log; send
  it with the report file.
- SAVE FAILED on the report pages: photograph both pages and go on.
- KOF or Sega Extreme Sports behaves differently from last time: stop,
  copy the CONTROL file back (below), and tell me.
- A stop page, a hang, a crash, a restart, or music gone for good:
  note what you did just before. If the game still reacts, save the
  report first. Power off, then go on with the next run.

GOING BACK
- Copy the CONTROL file over the card's:
     CONTROL/KUI/apps/games/retail-native-cdda.kui
                       -> KUI/apps/games/retail-native-cdda.kui
  That is reader f44a296bc308, the one on your card today.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-cdda.kui
  Replaced. The CD music reader, build 4cb9553b3834, 364,140 bytes,
  payload CRC32 AE6C8BF6.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  4EEA392F9234289CBD140FED5D135DC8. A report file, not software.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Not copied unless you go back. The CD music reader on your card
  today, build f44a296bc308, 363,500 bytes, payload CRC32
  224AC624.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
K-UI (boot.kui and runtime.kui), every other reader and helper under
KUI/apps, updater packages, saved K-UI banks and their selection
records, settings, virtual VMU cards, saves and games.

Checked on the computer only: the new check on a model of the
reader's hook, MagForce's own memory set-up run on its own stack,
K-UI 70cec325e38a's own admission run on this exact file, the start-up
placement of your 426 programs (the same as before), and every other
reader built from the new source is the same file as before. Not yet
run on a console.
