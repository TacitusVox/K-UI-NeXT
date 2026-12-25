K-UI CD music, F-1 later kinds round 3 - a new K-UI and a new CD
music reader, together: games that set up their serial port late

FIRST, BEFORE ANYTHING ELSE
After copying this archive, check the Diagnostics top line as you
always do. It should name the new build 24e67e824a4c:
   Running K-UI 3.0 RC1 SD runtime build 24e67e824a4c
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
On 9 December F1 Racing Championship stopped before the game, at
page 0xA with detail 7. K-UI refuses Suzuki Alstare Extreme Racing
and Dave Mirra Freestyle BMX. All three set up their interrupt
table after their start. The reader could only take the serial
port at the start, so it had nothing to take.
This round, the reader waits for these five programs. It takes the
serial port later, while the game runs, once the game's table is
the one it checked. Only with CD music On, Background loading New
and Virtual VMU Off. Every other game gets the same answer as
before.

What changes:
1. A new K-UI (boot.kui and runtime.kui), build 24e67e824a4c.
2. A new CD music reader (retail-native-cdda.kui), build
   40a75f064390: the accepted reader ccc4bb8af0f3 with this change only.
3. A new blank report file.
Copy both K-UI files and the reader. A new K-UI with the older
reader refuses all five before the game. The older K-UI with the
new reader starts only F1 Racing Championship of the five. No menu,
start-up or updater change.

The CART reader retail-native-cdda-cart.kui (build be05b52800ec) is
not in this archive. Leave it on the card as it is: the new K-UI
still sends CART (US) and Super Speed Racing to it.

READ THIS FIRST
- Cold boot the K-UI CD every time (never Restart K-UI from the menu:
  that can start an older K-UI saved on the card).
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots (ID
  below). If you ran CD music games since the last round, send me
  your current one first. Copy the new one over the old one as it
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
 2. Cold boot. Diagnostics, top line names build 24e67e824a4c.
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
 4. The five programs. Run the discs you have; if a disc is not to
    hand, skip it and tell me which:
    1. F1 Racing Championship (PAL, 17706D-50). The launch screen
       should show SDK SCI ROUTE WAITS / LEVEL 0 and no page. Then
       the title screen, the pad in the menus, and a race for a few
       minutes.
    2. Suzuki Alstare Extreme Racing, the pressing you have (PAL
       T17703D-50 or US T17703N): the same, into a race.
    3. The other Suzuki Alstare pressing, if you have it: the same.
    4. Dave Mirra Freestyle BMX, the pressing you have (PAL
       T8120D-50 or US T-8120N): VERIFIED ZERO TAIL, then SDK SCI
       ROUTE WAITS / LEVEL 0, then the same, into a session.
    5. The other Dave Mirra pressing, if you have it: the same.
    Music: listen once a track plays. Each game plays its tracks at
    its own places, so a menu may be silent.
    The report file names the program that ran (its BOOTCRC line):
       F1 Racing Championship (PAL)   69A8D955
       Suzuki Alstare (PAL)           5EF8662C
       Suzuki Alstare (US)            3F0D3574
       Dave Mirra (PAL)               94735121
       Dave Mirra (US)                77D187B2
    Tell me which disc you put in for each run.
 5. Then the two controls:
    C1. Monaco Grand Prix (US, 17701N): play with music, as on 11
        December.
        Why: the part of the reader that takes the serial port again
        during play changed, and it runs in every CD music game.
        Monaco takes it again on every run, without waiting. It must
        play with music as before.
    C2. POD SpeedZone (US): play with music, as before.
        Why: the reader is a new build, and every CD music launch
        runs its changed start-up. POD is an ordinary CD music game
        that takes the serial port at its start. It must play as
        before.
    The other CD music games, CART and Super Speed Racing are not
    run this round: the computer checks show their routes, records
    and the reader's answers unchanged, and CART and Super Speed
    Racing keep their own reader.
 6. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off.

WHAT IS EXPECTED, AND NOT A FAULT
- Dave Mirra starts slowly. Its record is not stored on the card,
  so K-UI checks the whole program again at each launch.
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 105; its BUILD line names the reader. K-UI's build is in
  the Diagnostics top line.
- The saved report has a new row, CD RL ST, for the five programs
  only. It says whether the reader took the serial port. I read it
  from STREAM.TXT. The controls have no such row.
- K-UI's log names "late serial route" for the five. Y on the
  Diagnostics page saves the log; send it if a game is refused.
- Silence while a game loads from the disc, and music that stops at
  a load until the next track starts.
- Whether these games play their music through the drive is open:
  their sound code was not read. Tell me either way.

HOW I WILL READ THE RESULT
- K-UI refuses one of the five before the game ("Only standalone New
  can take this game..."): check the Diagnostics line and that the
  new reader is in place, then send the log.
- "SDK not recognized" for Suzuki Alstare or Dave Mirra: tell me
  which disc.
- Page 0xA with 7, as on 9 December: another reader ran. STREAM.TXT
  names it.
- Page 0xA with 0x0D, 0x0E, 0x0F, 8 or 9: the reader could not set
  up its wait. A photo of the page; tell me which disc.
- SDK SCI ROUTE WAITS, the game plays, but no music: tell me. The
  CD RL ST row in STREAM.TXT says why.
- A hang with no page: tell me where. If it happens, run that disc
  once more with Background loading Off: if it fails there too, it
  is the game's own.
- A page with 0x100 in play, or FAULT 0x30 in play: a photo of the
  page, or its lines.
- The game runs but the controller is dead or wrong: tell me what
  the buttons do.
- The console goes to the Dreamcast menu where K-UI is expected when
  you end a run: tell me.
- A control differs: stop, and run it on CONTROL/ (below). I read
  the page and the report before anything else is built.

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
  That is K-UI 8eec1e9b3db7 and reader ccc4bb8af0f3, the ones on
  your card today. Both K-UI files and the reader go back together.
  The CART reader stays as it is in both cases.

FILES IN THIS ARCHIVE
KUI/boot.kui, KUI/runtime.kui
  Replaced. K-UI build 24e67e824a4c, the same file twice, 3,897,980
  bytes, payload CRC32 AE031F93.
KUI/apps/games/retail-native-cdda.kui
  Replaced. The CD music reader, build 40a75f064390, 376,168
  bytes, payload CRC32 DEB0FCA8.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  D996AEE71E35157B28DC8C78B9AE883D. A report file, not software.
CONTROL/KUI/boot.kui, CONTROL/KUI/runtime.kui
  Not copied unless you go back. The K-UI on your card today, build
  8eec1e9b3db7, the same file twice, 3,897,416 bytes, payload CRC32
  D04F8233.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Not copied unless you go back. The CD music reader on your card
  today, build ccc4bb8af0f3, 371,516 bytes, payload CRC32
  2FDD2C84.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
KUI/apps/games/retail-native-cdda-cart.kui (the CART reader, build
be05b52800ec), every other reader and helper under KUI/apps, updater
packages, saved K-UI banks and their selection records, settings,
virtual VMU cards, saves and games.

Checked on the computer only: K-UI's check against your 426
programs admits exactly the four refused programs and keeps F1
Racing Championship, and changes no other program's answer; the
reader's start-up checks give every record the same answer; in a
model of the console, each of the five and both controls find
their controller lock as their records say; with the change
switched off the reader is the accepted reader byte for byte; every
other reader is the same file as before; the CART reader's route
ran in the new K-UI's own admission on its exact file. Not yet run
on a console.
