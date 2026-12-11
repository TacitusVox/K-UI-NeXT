K-UI CD music, serial route re-bind round 1 - a new CD music reader
only: music for Monaco Grand Prix after the game sets itself up again

WHAT I NEED BACK (two things)
1. KUI/SURVEY/STREAM.TXT from the card, as it is, after the session.
2. One line per run: did it reach play, was the disc's music heard
   (and did it come back after the race), and what stopped it (a
   page, a hang, a restart) if anything did.
No times and no stopwatch.

WHAT THIS ROUND IS
Monaco Grand Prix (US) sets itself up twice: at power-on and again
after its intro movies. The second set-up takes back the two places
the CD music reader uses to hear the card, so on 11 December every
music start was turned down and the game was silent.

This reader puts itself back in those two places just before music
starts, but only when both still hold the game's own default (the
state the game's set-up leaves them in). If anything else is there,
it writes nothing and behaves exactly as the reader on your card
today. Every game gets the same rule; games that never set up twice
are not touched by it.

What changes:
1. A new CD music reader (retail-native-cdda.kui), build e6a7c70c3103.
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
  below). I have read your current one up to the 11 December reports;
  if you ran CD music games after that, send it to me first. Copy the
  new one over the old one as it is: do not open and save it in an
  editor.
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

 4. The runs, in this order. End each one by saving the report
    (controller in port A, both triggers and A+B+X+Y for about three
    seconds; the two report pages say REPORT SAVED TO SD), then press
    Start.

    1. The King of Fighters Dream Match 1999 (US).
       Control: it plays today. A match with music.
    2. Monaco Grand Prix (US). Let the intro movies play through to
       the menu. Start a race, finish it or quit it, and go back to
       the menu. Listen in the menu, in the race and back in the menu.
    3. Monaco Grand Prix Racing Simulation 2 (PAL), the plain one (not
       On-line), if you have it. The same as run 2.
    4. Optional: Boku Doraemon. Into a stage, then A+B+X+Y+Start to
       restart the game, as on 9 December, and into a stage again.
       It plays no CD music; this run only checks it still comes back
       with no page.

 5. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 105; its BUILD line names e6a7c70c3103 (the reader). K-UI's
  build is in the Diagnostics top line.
- Skips in Monaco's music. Both Monaco discs keep the console's two
  spare timers for themselves, as On-line does, so the reader streams
  without one. Music that plays with skips is this round's success;
  the skips are a later fix.
- Monaco may feel laggier than with CD music Off, as On-line did. Say
  so if it does.
- Silence while a game loads from the disc.
- A rolling or distorted picture on the PAL disc: the TV's 50/60 Hz,
  not the reader. Judge the music by ear.

HOW I WILL READ THE RESULT
- Monaco plays music (even with skips): the fix works. The report's
  new line says how many times the reader put itself back.
- Monaco silent: the report's new line names why the reader wrote
  nothing, and that names the next study.
- KOF plays as before: the change left a game that sets up once
  alone.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- K-UI refuses a game: Y on the Diagnostics page saves the log; send
  it with the report file.
- SAVE FAILED on the report pages: photograph both pages and go on.
- A stop page, a hang, a crash, a restart, or music gone for good:
  note what you did just before. If the game still reacts, save the
  report first. Power off, then go on with the next run.

GOING BACK
- Copy the CONTROL file over the card's:
     CONTROL/KUI/apps/games/retail-native-cdda.kui
                       -> KUI/apps/games/retail-native-cdda.kui
  That is reader 2169b7ca8619, the one on your card today.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-cdda.kui
  Replaced. The CD music reader, build e6a7c70c3103, 363,532 bytes,
  payload CRC32 37D7A327.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  6DF2D6E72119CA60BAE8E2C8A4DF2C2E. A report file, not software.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Not copied unless you go back. The CD music reader on your card
  today, build 2169b7ca8619, 363,500 bytes, payload CRC32
  A1C08D08.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
K-UI (boot.kui and runtime.kui), every other reader and helper under
KUI/apps, updater packages, saved K-UI banks and their selection
records, settings, virtual VMU cards, saves and games.

Checked on the computer only: the reader's new step against every
case of its rule on a model, K-UI 70cec325e38a's own admission run on this
exact file, the start-up placement of your 426 programs (the same as
before), and every other reader built from the new source is the same
file as before. Not yet run on a console.
