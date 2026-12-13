K-UI CD music, early SDK round 1 - a new K-UI and a new CD
music reader, together: CD music for seven early discs

WHAT I NEED BACK (two things)
1. KUI/SURVEY/STREAM.TXT from the card, as it is, after the session.
2. One line per game: did K-UI start it or refuse it, did the game
   start, did the controller work, did its music play, and what
   stopped it if anything. For a stop page (a page, a hang, a
   restart): a photo of the page, or its PHASE and DETAIL lines
   copied by hand. If K-UI refuses a game, the refusal text. No
   times needed.

WHAT THIS ROUND IS
Seven discs use an early Sega controller driver (pd 1.09) that K-UI
and the CD music reader did not know. K-UI refused them before they
started. This round teaches both K-UI and the reader that driver:
- Wetrix+ (PAL and US).
- Super Speed Racing (J) and CART Flag to Flag (US), one game.
- Pro Yakyuu Team de Asobou Tokubetsuban (J), Pro Yakyuu Team wo
  Tsukurou (J) and the Demolition Racer demo (US). These have one
  short CD track: start and controller only.
Only with CD music On, Background loading New and Virtual VMU Off.
Every other game runs as before.

What changes:
1. A new K-UI (boot.kui and runtime.kui), build daa1ec0316e1.
2. A new CD music reader (retail-native-cdda.kui), build 2e92c839c1aa.
3. A new blank report file.
Copy both K-UI files and the reader: one without the other changes
nothing for these games. No menu, start-up or updater change.

READ THIS FIRST
- After the copy, check the Diagnostics top line as you always do.
  It should name build daa1ec0316e1:
     Running K-UI 3.0 RC1 SD runtime build daa1ec0316e1
  If it names another build, stop and tell me which.
- Cold boot the K-UI CD every time (never Restart K-UI from the menu:
  that can start an older K-UI saved on the card).
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots (ID
  below). If you ran CD music games since the stream ports round,
  send me your current one first. Copy the new one over the old one
  as it is: do not open and save it in an editor.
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
 2. Cold boot. Diagnostics, top line names build daa1ec0316e1.
 3. Settings:
       VMU tools, "Use virtual VMU": Off
       Games, Options, Background loading: On - New (X)
       Games, Options, CD music: On

    End each run by saving the report while the music plays
    (controller in port A, both triggers and A+B+X+Y for about three
    seconds; the two report pages say REPORT SAVED TO SD), then press
    Start: the console restarts into K-UI. Cold boot before each disc.

C. On the console: one launch each, in this order
 4. Wetrix+ (PAL or US, whichever you have): a few minutes of play
    with music.
 5. Super Speed Racing (J) or CART Flag to Flag (US): a race with
    music.
 6. Optional: Pro Yakyuu Team de Asobou Tokubetsuban (J) or Pro
    Yakyuu Team wo Tsukurou (J); else the Demolition Racer demo
    (US). Start and controller only. Its one track is not expected
    to play.
 7. The three controls, to show nothing else changed:
    C1. KOF Dream Match 1999 (US): a fight with music.
    C2. POD SpeedZone (US): a race with music.
    C3. Toy Commander (PAL): a few minutes with music.
 8. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 105; its BUILD line names the reader. K-UI's build is in
  the Diagnostics top line.
- "LOW AREA PUT BACK BEFORE HEAP HOOK" for about a second, then the
  game. Not a fault.
- K-UI's log names "controller pd 1.09" for the seven. Y on the
  Diagnostics page saves the log; send it if a game is refused.
- Silence while a game loads from the disc, and music that stops at
  a load until the next track starts.
- On a PAL disc, a picture that rolls or sits low on your TV: the
  TV's 50/60 Hz, not the reader. Judge the music by ear.

HOW I WILL READ THE RESULT
- K-UI's refusal before the game: the new K-UI or reader is not in
  place, or K-UI did not take the new driver. Check the Diagnostics
  line, then send the log.
- "NO MATCHING NATIVE CACHE - SCANNING", then a page: tell me the
  page's numbers.
- A page before play or at the first controller read: the new
  driver's setup. A photo of the page, or its PHASE and DETAIL lines.
- The game runs but the controller is dead or wrong: tell me what
  the buttons do.
- A hang with no page: tell me where.
- Music stops, play goes on: the report tells me why.
- A control behaves differently, or a stop page: put the CONTROL
  files back (below) and tell me; I read the page and the report
  before anything else is built.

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
  That is K-UI 70cec325e38a and reader 87b0cf7e4123, the ones on your
  card today. Both K-UI files and the reader go back together.

FILES IN THIS ARCHIVE
KUI/boot.kui, KUI/runtime.kui
  Replaced. K-UI build daa1ec0316e1, the same file twice, 3,876,580
  bytes, payload CRC32 4703A32C.
KUI/apps/games/retail-native-cdda.kui
  Replaced. The CD music reader, build 2e92c839c1aa, 366,120
  bytes, payload CRC32 0AFE03D3.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  61D7A3B57C0C349DC0394FBFCF575429. A report file, not software.
CONTROL/KUI/boot.kui, CONTROL/KUI/runtime.kui
  Not copied unless you go back. The K-UI on your card today, build
  70cec325e38a, the same file twice, 3,866,924 bytes, payload CRC32
  2CDA6D64.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Not copied unless you go back. The CD music reader on your card
  today, build 87b0cf7e4123, 365,052 bytes, payload CRC32
  941D4D47.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
Every other reader and helper under KUI/apps, updater packages,
saved K-UI banks and their selection records, settings, virtual VMU
cards, saves and games.

Checked on the computer only: K-UI's check against your 426
programs; with the change switched off the reader is 87b0cf7e4123
byte for byte; every other reader is the same file as before; the
new driver's setup read in the seven games' own code; K-UI
daa1ec0316e1's own admission run on this exact reader; and one separate
read of the change. Not yet run on a console.
