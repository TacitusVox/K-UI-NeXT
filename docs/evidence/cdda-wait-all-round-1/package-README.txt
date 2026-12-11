K-UI CD music, fixed wait round 1 - a new CD music reader only:
fewer music cut-outs in games that keep both spare timers (Monaco)

WHAT I NEED BACK (two things)
1. KUI/SURVEY/STREAM.TXT from the card, as it is, after the session.
2. One line per run: did it reach play, was the music heard, and did
   it cut out more, less or about the same as last time (and when, if
   you notice: busy races, menus). And anything that stopped it (a
   page, a hang, a restart).
No times and no stopwatch.

WHAT THIS ROUND IS
The music reaches the console from the card as a stream of bytes.
While the game is busy with its own sound work, the reader can lose a
byte. When the reader has a spare timer, it then waits 2.62 ms for
the game's busy spell to pass before it listens again. The Monaco
games keep both spare timers for themselves, so the reader started
listening again at once, lost a second byte, and read the whole block
again. Several of those in a row ran the music out: the cut-outs you
heard.

This reader waits the same 2.62 ms without a spare timer, using the
clock it can already read. A game that does give the reader a timer
(KOF, for example) is not changed.

What changes:
1. A new CD music reader (retail-native-cdda.kui), build f44a296bc308.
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
  below). I have read your current one up to the Monaco Racing
  Simulation run of 11 December; if you ran CD music games after that,
  send it to me first. Copy the new one over the old one as it is: do
  not open and save it in an editor.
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
       Control with a timer: it should play as before. A match.
    2. POD SpeedZone (US).
       Control without a timer: a race.
    3. Monaco Grand Prix Racing Simulation 2 On-line (PAL), the
       ON-LINE entry. A race with the cars bunched up, a few minutes.
    4. Monaco Grand Prix (US). Intro to the menu, a race, back to the
       menu.
    5. Optional: Racing Simulation - Monaco Grand Prix (PAL), the
       "MONACO GRAND PRIX RACING SIMULATION 2" entry without ON-LINE.
       The same as run 4.

 5. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 105; its BUILD line names f44a296bc308 (the reader). K-UI's
  build is in the Diagnostics top line.
- Some cut-outs may remain. This round asks whether there are fewer.
- Silence while a game loads from the disc.
- On the PAL discs, a picture that rolls or sits low on your TV: the
  TV's 50/60 Hz, not the reader. Judge the music by ear.

HOW I WILL READ THE RESULT
- Fewer cut-outs on the Monaco discs, and fewer blocks "read again"
  in the report: the fix works.
- About the same: the game's busy spells are longer than the wait,
  and the study's second option is next.
- KOF and POD as before: nothing else changed.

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
  That is reader e6a7c70c3103, the one on your card today.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-cdda.kui
  Replaced. The CD music reader, build f44a296bc308, 363,500 bytes,
  payload CRC32 224AC624.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  092910828673E588B42606B4BA3BD5B5. A report file, not software.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Not copied unless you go back. The CD music reader on your card
  today, build e6a7c70c3103, 363,532 bytes, payload CRC32
  37D7A327.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
K-UI (boot.kui and runtime.kui), every other reader and helper under
KUI/apps, updater packages, saved K-UI banks and their selection
records, settings, virtual VMU cards, saves and games.

Checked on the computer only: the new wait on a model of the card
stream, K-UI 70cec325e38a's own admission run on this exact file, the
start-up placement of your 426 programs (the same as before), and
every other reader built from the new source is the same file as
before. Not yet run on a console.
