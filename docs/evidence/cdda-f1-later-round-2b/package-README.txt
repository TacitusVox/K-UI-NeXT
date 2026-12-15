K-UI CD music, F-1 later kinds round 2b - a new K-UI and a new CD
music reader, together: games that start their memory a second time

FIRST, BEFORE ANYTHING ELSE
After copying this archive, check the Diagnostics top line as you
always do. It should name the new build fdec3387be2a:
   Running K-UI 3.0 RC1 SD runtime build fdec3387be2a
If it names another build, stop and tell me which.

WHAT I NEED BACK (two things)
1. KUI/SURVEY/STREAM.TXT from the card, as it is, after the session.
2. One line per run: did K-UI start it or refuse it, did the game
   start, did the controller work, did its music play, where did the
   console go when you ended the run, and what stopped it if
   anything. For a stop page: a photo of the page, or its PHASE,
   DETAIL, AT, VALUE and EXPECT lines copied by hand. If K-UI
   refuses a game, the refusal text. No times needed.

WHAT THIS ROUND IS
K-UI refuses Roadsters (PAL and US) and Cool Boarders Burrrn with
CD music On. Each of them sets up its memory a second time while it
runs. The reader keeps a small piece of that memory for itself, so
it must take that piece back each time. It could do that for one
kind of game memory set-up already (Rippin' Riders). These three use
the other kind.
This round, the reader follows the other kind too. Only with CD
music On, Background loading New and Virtual VMU Off. Every other
game gets the same answer as before.

What changes:
1. A new K-UI (boot.kui and runtime.kui), build fdec3387be2a. It also
   carries the browser and theme fixes from the main line.
2. A new CD music reader (retail-native-cdda.kui), build
   9d30e9155a1e: fix A1's reader 75805fbde542 with this change only.
3. A new blank report file.
Copy both K-UI files and the reader. A new K-UI with an older reader
refuses all three before the game. The older K-UI with the new
reader admits none of them. No menu, start-up or updater change.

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
- These games save no report when you leave them. Save it yourself,
  in the game, before you leave (step 3 below).

WHAT TO DO
A. On the computer
 1. Copy these from this archive's KUI folder over the card's:
       KUI/boot.kui
       KUI/runtime.kui
       KUI/apps/games/retail-native-cdda.kui
       KUI/SURVEY/STREAM.TXT
    Keep the CONTROL folder on your computer.

B. On the console: settings for every run
 2. Cold boot. Diagnostics, top line names build fdec3387be2a.
 3. Settings:
       VMU tools, "Use virtual VMU": Off
       Games, Options, Background loading: On - New (X)
       Games, Options, CD music: On

    End each run by saving the report in the game, before you leave
    it: controller in port A, hold both triggers and A+B+X+Y for
    about three seconds; the two report pages say REPORT SAVED TO
    SD. Then press Start. Note where the console goes: K-UI, or the
    Dreamcast menu. For Roadsters, save the report after its second
    race (below). Cold boot before each disc.

C. On the console: the runs, one launch each, in this order
 4. The three programs. Run the discs you have; if a disc is not to
    hand, skip it and tell me which:
    1. Roadsters (PAL, T22901D-50). The game should start with no
       page, and the pad should work. Play a race to its end, go
       back to the menus, then play a second race. Save the report
       after the second race.
    2. Roadsters (US, T22901N), if you have it: the same.
    3. Cool Boarders Burrrn (Japan, 6107174). Past its start to the
       title screen, then into a run for a few minutes. Save the
       report in the run.
    Music: listen once a track plays. Each game plays its tracks at
    its own places, so a menu may be silent.
 5. Then the two controls:
    C1. Rippin' Riders (US, MK-51010): play with music, as in round
        2.
        Why: the part of the reader that takes its memory back
        changed for every game that sets up its memory a second
        time. Rippin' Riders does that at its start, the other kind,
        on every run. It must play with music as before.
    C2. Suzuki Alstare Extreme Racing (PAL, T17703D-50): play with
        music, as in fix A1's round.
        Why: the reader is a new build, and every CD music launch
        runs its changed start-up. Suzuki Alstare sets up its memory
        the new kind of way, but only once. It must play as before.
    The other CD music games, CART and Super Speed Racing are not
    run this round: the computer checks show their routes, records
    and the reader's answers unchanged, and CART and Super Speed
    Racing keep their own reader.
    The report file names the program that ran (its BOOTCRC line):
       Roadsters (PAL)                702D56A6
       Roadsters (US)                 F918AAE8
       Cool Boarders Burrrn (Japan)   85E4B587
       Rippin' Riders (US)            21E782DA
       Suzuki Alstare (PAL)           5EF8662C
    Tell me which disc you put in for each run.
 6. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 105; its BUILD line names the reader. K-UI's build is in
  the Diagnostics top line.
- The saved report has a new row, CD HR N: how many times the reader
  took its memory back. I read it from STREAM.TXT. Roadsters should
  count at least 1 after a race and back to the menus; Cool Boarders
  Burrrn and Rippin' Riders 1. Suzuki Alstare has no such row.
- K-UI's log names "second heap start, DIRECT32" for the three. Y on
  the Diagnostics page saves the log; send it if a game is refused.
- Leaving a game may show a page headed RET for about 15 seconds,
  then the console restarts: that is the game's own way out, as in
  fix A1's round. That is why the report is saved before you leave.
- Silence while a game loads from the disc, and music that stops at
  a load until the next track starts.
- Whether these games play their music through the drive is open:
  their sound code was not read. Tell me either way.

HOW I WILL READ THE RESULT
- K-UI refuses one of the three before the game ("this reader does
  not follow it" in its log): check the Diagnostics line and that
  the new reader is in place, then send the log.
- "SDK not recognized" for one of the three: tell me which disc.
- Page 9 with 0x5C or 0x5D at the start: a photo of the page, or
  its lines; tell me which disc.
- A page with 0x31, 0x32 or 0x33 to 0x36 during play: a photo of the
  page, or its AT, VALUE, EXPECT and HEAP RESTARTS lines.
- A hang with no page: tell me where. If it happens, run that disc
  once more with Background loading Off: if it fails there too, it
  is the game's own.
- A page with 0x100 in play: a photo of the page, or its lines.
- The game plays but no music: tell me. STREAM.TXT says why.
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
  That is K-UI 24e67e824a4c and fix A1's reader 75805fbde542. Both
  K-UI files and the reader go back together. The CART reader stays
  as it is in both cases.

FILES IN THIS ARCHIVE
KUI/boot.kui, KUI/runtime.kui
  Replaced. K-UI build fdec3387be2a, the same file twice, 3,906,576
  bytes, payload CRC32 61CF2061.
KUI/apps/games/retail-native-cdda.kui
  Replaced. The CD music reader, build 9d30e9155a1e, 377,272
  bytes, payload CRC32 AA7728D9.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  46A24DD3656BD177DAA6A76E140EA9E6. A report file, not software.
CONTROL/KUI/boot.kui, CONTROL/KUI/runtime.kui
  Not copied unless you go back. K-UI build 24e67e824a4c, the same
  file twice, 3,897,980 bytes, payload CRC32 AE031F93.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Not copied unless you go back. Fix A1's CD music reader, build
  75805fbde542, 376,232 bytes, payload CRC32 F3DC12C1.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
KUI/apps/games/retail-native-cdda-cart.kui (the CART reader, build
be05b52800ec), every other reader and helper under KUI/apps, updater
packages, saved K-UI banks and their selection records, settings,
virtual VMU cards, saves and games.

Checked on the computer only: K-UI's check against your 426
programs admits exactly the three refused programs and changes no
other program's answer; the reader's start-up checks give every
record the same answer; in a model of the console, the three and
Rippin' Riders take the reader's memory back at each second start;
with the change switched off the reader is fix A1's reader byte for
byte; every other reader is the same file as before; the CART
reader's route ran in the new K-UI's own admission on its exact
file. Not yet run on a console.
