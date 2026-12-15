K-UI CD music, fix A1 - a new CD music reader only: the disc
check is left to the reader's low part

FIRST, BEFORE ANYTHING ELSE
After copying, cold boot and check the Diagnostics top line as you
always do. It should name the K-UI already on your card:
   Running K-UI 3.0 RC1 SD runtime build 24e67e824a4c
If it names another build, stop and tell me which. This archive has
no K-UI files. It changes the reader only.

WHAT I NEED BACK (two things)
1. KUI/SURVEY/STREAM.TXT from the card, as it is, after the session.
2. One line per run: did the game start, did it go past its start
   with no page, did the controller work, did its music play, where
   did the console go when you ended the run, and what stopped it
   if anything. For a stop page: a photo of the page, or its PHASE,
   DETAIL, PR, FN, CMD and LBA lines copied by hand. No times needed.

WHAT THIS ROUND IS
In round 3, Dave Mirra Freestyle BMX (PAL and US) stopped on the
0x100 page at its start. At its start the game asks the console
whether the disc changed. The reader had put its own stop in that
call's place, so the question never got its answer.
This reader leaves that call to the game. The reader's low part
answers it: the disc did not change. Every other part of the reader
is as in round 3.

What changes:
1. A new CD music reader (retail-native-cdda.kui), build
   75805fbde542: round 3's reader 40a75f064390 with this change
   only.
2. A new blank report file.
K-UI does not change. No menu, start-up or updater change.

The CART reader retail-native-cdda-cart.kui (build be05b52800ec) is
not in this archive. Leave it on the card as it is.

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
 4. The two games. Run the discs you have; if a disc is not to
    hand, skip it and tell me which:
    1. Dave Mirra Freestyle BMX (PAL, T8120D-50).
    2. Dave Mirra Freestyle BMX (US, T-8120N).
    For each: the launch screen shows VERIFIED ZERO TAIL, then SDK
    SCI ROUTE WAITS / LEVEL 0. Then, this time, no page: the title
    screen, the pad in the menus, and a session for a few minutes.
    Music: listen once a track plays. The game plays its tracks at
    its own places, so a menu may be silent.
 5. Then the two controls:
    C1. Suzuki Alstare Extreme Racing (PAL, T17703D-50): play with
        music, as in round 3.
        Why: the reader now leaves both of this game's exit calls
        alone, and stops checking their bytes. It frees memory often
        from the start, and each free runs that changed check. It
        must play with music as before.
    C2. F1 Racing Championship (PAL, 17706D-50): play with music, as
        in round 3.
        Why: it is the common kind, the largest on the CD music
        route: the reader leaves one of its exit calls alone and
        still guards the other. It must play with music as before.
    The other CD music games are not run this round: the computer
    checks show K-UI's answers, the records and every other reader
    unchanged.
    The report file names the program that ran (its BOOTCRC line):
       Dave Mirra (PAL)               94735121
       Dave Mirra (US)                77D187B2
       Suzuki Alstare (PAL)           5EF8662C
       F1 Racing Championship (PAL)   69A8D955
    Tell me which disc you put in for each run.
 6. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off.

WHAT IS EXPECTED, AND NOT A FAULT
- Dave Mirra still starts slowly. Its record is not stored on the
  card, so K-UI checks the whole program again at each launch. This
  round does not change that.
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 105; its BUILD line names the reader. K-UI's build is in
  the Diagnostics top line.
- Silence while a game loads from the disc, and music that stops at
  a load until the next track starts.
- Whether Dave Mirra plays past its start is not known yet. Nothing
  on the computer ran it that far. Tell me either way.

HOW I WILL READ THE RESULT
- The 0x100 page again at Dave Mirra's start: a photo, or its PR
  and BUILD lines. STREAM.TXT names the reader that ran.
- FAULT 0x30 or 0x45 soon after the start, in any of the four runs:
  a photo of the page, or its lines.
- A page headed RET during Dave Mirra's start (it shows for about 15
  seconds, then the console restarts): copy its FN, CMD and LBA
  lines. The game took its own way out.
- Another 0x100 page with a different PR: a photo, or its lines.
- A hang with no page: tell me where. If it happens, run that disc
  once more with Background loading Off: if it fails there too, it
  is the game's own.
- Dave Mirra plays but no music: tell me. STREAM.TXT says why.
- The console goes to the Dreamcast menu where K-UI is expected when
  you end a run: tell me.
- A control differs from round 3: stop, and run it on CONTROL/
  (below). I read the page and the report before anything else is
  built.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- SAVE FAILED on the report pages: photograph both pages and go on.
- A stop page, a hang, a crash, a restart, or music gone for good:
  note what you did just before. If the game still reacts, save the
  report first. Power off, copy the CONTROL file back, and tell me
  before playing anything else with this reader.

GOING BACK
- Copy the CONTROL file over the card's:
     CONTROL/KUI/apps/games/retail-native-cdda.kui
                       -> KUI/apps/games/retail-native-cdda.kui
  That is reader 40a75f064390, the one on your card today. K-UI
  and the CART reader stay as they are.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-cdda.kui
  Replaced. The CD music reader, build 75805fbde542, 376,232
  bytes, payload CRC32 F3DC12C1.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  4606CFD5F90053B2A8DFAC650C352A6D. A report file, not software.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Not copied unless you go back. The CD music reader on your card
  today, build 40a75f064390, 376,168 bytes, payload CRC32
  DEB0FCA8.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
K-UI (KUI/boot.kui, KUI/runtime.kui, build 24e67e824a4c), the CART
reader KUI/apps/games/retail-native-cdda-cart.kui (build be05b52800ec),
every other reader and helper under KUI/apps, updater packages,
saved K-UI banks and their selection records, settings, virtual VMU
cards, saves and games.

Checked on the computer only: with the change switched off, the
reader is round 3's reader byte for byte; K-UI 24e67e824a4c gives every
one of your 426 programs the same answer with this reader as with
round 3's; every other reader is the same file as before; the
changed checks ran on the reader's own code. Not yet run on a
console.
