K-UI CD music, fix S1 - a new CD music reader only: the zero-tail
check at the start runs with the cache on

FIRST, BEFORE ANYTHING ELSE
After copying, cold boot and check the Diagnostics top line as you
always do. It should name the K-UI already on your card:
   Running K-UI 3.0 RC1 SD runtime build 24e67e824a4c
If it names another build, stop and tell me which. This archive has
no K-UI files. It changes the reader only.

WHAT I NEED BACK (three things)
1. The phone video of each run (or the times read from it; see the
   marks below).
2. KUI/SURVEY/STREAM.TXT from the card, as it is, after the session.
3. One line per run: did the game start, did it go past its start
   with no page, did its music play, and what stopped it if
   anything. For a stop page: a photo of the page, or its PHASE,
   DETAIL, PR, FN, CMD and LBA lines copied by hand.

WHAT THIS ROUND IS
Dave Mirra Freestyle BMX, Star Wars Demolition and Vigilante 8:
Second Offense are slow to leave the reader's first screens. Part of
that time is one check: the reader checks that the end of the game's
program is empty before it uses K-UI's record. That check runs with
the console's data cache off, and the computer estimates it at 3 to
5 seconds on these games.
This reader runs the same check, on the same bytes, with the data
cache on for that check only, as it already does for the check just
before it. The answer does not change. Estimated: about 1 second.
Every other part of the reader is as in 75805fbde542, the reader on
your card today. Only these games take this check; every other game
starts as before.

What changes:
1. A new CD music reader (retail-native-cdda.kui), build
   84b6a23bde6c: reader 75805fbde542 with this change only.
2. A new blank report file.
K-UI does not change. No menu, start-up or updater change.

The CART reader retail-native-cdda-cart.kui (build be05b52800ec) is
not in this archive. Leave it on the card as it is.

This round times the same launches on the reader you have now
(Part A) and on the new one (Part B), in the same session, so the two
can be compared.

READ THIS FIRST
- Cold boot the K-UI CD before every launch (never Restart K-UI from
  the menu: that can start an older K-UI saved on the card).
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots (ID
  below). If you ran CD music games since the last round, send me
  your current one first. Copy the new one over the old one as it
  is: do not open and save it in an editor. Copy it once, before
  Part A, and keep it for the whole session.
- If a game saves, put a real VMU in controller port A BEFORE you
  launch (never plug or unplug a VMU while a game runs).
- Use the same game images, the same card and the same settings for
  every run.

THE MARKS TO TIME (on the video)
   M0  you start the game in K-UI
   M1  the reader's first screen: LOADING OWNER IP AND EXECUTABLE
   M2  the line COLD 05 NATIVE RESOLUTION BEGIN
   M3  the line VERIFIED ZERO TAIL
   M4  the game's first picture
For each run I need M1 - M0 (K-UI to the reader), M4 - M1 (the
reader to the game) and M3 - M2 (the check this round changes). If
you only have a stopwatch: M0, M1 and M4. C1 has no VERIFIED ZERO
TAIL line: M0, M1 and M4 only.

SETTINGS FOR EVERY RUN
   VMU tools, "Use virtual VMU": Off
   Games, Options, Background loading: On - New (X)
   Games, Options, CD music: On
End each run, once the game plays, by saving the report while the
music plays (controller in port A, both triggers and A+B+X+Y for
about three seconds; the two report pages say REPORT SAVED TO SD),
then press Start. Cold boot before the next launch.

PART A: THE READER YOU HAVE NOW (75805fbde542)
 1. On the computer, copy these over the card's:
       CONTROL/KUI/apps/games/retail-native-cdda.kui
                       -> KUI/apps/games/retail-native-cdda.kui
       KUI/SURVEY/STREAM.TXT -> KUI/SURVEY/STREAM.TXT
    (The CONTROL reader is the one on your card today. Copying it
    makes sure that Part A runs it.)
 2. Cold boot. Diagnostics, top line names build 24e67e824a4c.
 3. The runs, in this order, each a first and then a repeat launch
    (cold boot before each), video running from M0 to M4, then a
    few seconds of play and the report:
    A1, A2  Dave Mirra Freestyle BMX (PAL, T8120D-50)
    A3, A4  Star Wars Demolition (PAL, T13010D-05)
    A5, A6  Vigilante 8: Second Offense (PAL, T13002D)

PART B: THE NEW READER (84b6a23bde6c)
 4. On the computer, copy this over the card's:
       KUI/apps/games/retail-native-cdda.kui
    Do not copy STREAM.TXT again: keep the one from Part A.
 5. Cold boot. Diagnostics, top line names build 24e67e824a4c.
 6. The same runs, in the same order and the same way:
    B1, B2  Dave Mirra Freestyle BMX (PAL, T8120D-50)
    B3, B4  Star Wars Demolition (PAL, T13010D-05)
    B5, B6  Vigilante 8: Second Offense (PAL, T13002D)
 7. Then the control, once, on the new reader:
    C1  F1 Racing Championship (PAL, 17706D-50): play with music, as
        before.
        Why: every address in the reader's start code after the new
        part moves, and every launch runs that code. This game does
        not take the changed check. It played on 75805fbde542. It must
        start and play as before. The computer checks cover every
        other program's answers and every other reader's bytes.
 8. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off. Keep the new reader
    on the card unless something below says otherwise.

The report file names the reader (its BUILD line) and the program
that ran (its BOOTCRC line):
   Dave Mirra Freestyle BMX (PAL)       94735121
   Star Wars Demolition (PAL)           ED2B99ED
   Vigilante 8: Second Offense (PAL)    8B124A00
   F1 Racing Championship (PAL)         69A8D955
Tell me which disc you put in for each run. If a disc is not to
hand, skip its runs in both parts and tell me which.

WHY THESE RUNS
- Dave Mirra (PAL) has the largest program of these games and is the
  one you found slow. Star Wars Demolition (PAL) is the other kind
  of start-up. Vigilante 8 (PAL) is the third game with this check.
  The US discs take the same code: they are not run.
- First and repeat launch: no record of these games is kept between
  launches, so both should take the same time. Together they show
  how much the timing varies.
- Part A: no timing of this check on the console exists yet. Part A
  measures it on the reader you have now, with the same settings.

WHAT IS EXPECTED, AND NOT A FAULT
- M3 - M2: about 3 to 5 seconds in Part A, about 1 second in Part B
  (estimates). M4 - M1 shorter by about the same in Part B. M1 - M0
  about the same in both parts: K-UI does not change.
- These games still start slowly. The rest of the time is K-UI's
  check before the reader and the reader's other checks, which this
  round does not change.
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 105; its BUILD line names the reader. K-UI's build is in
  the Diagnostics top line.
- Silence while a game loads from the disc, and music that stops at
  a load until the next track starts.

HOW I WILL READ THE RESULT
- M3 - M2 shorter by 1 second or more in Part B on these games, and
  all of them play: the change works. Next: the other speed fixes,
  each its own round.
- M3 - M2 the same in both parts (within about half a second): the
  report's BUILD line shows which reader ran. If it is 75805fbde542
  in Part B, the old reader ran. If not, I read the new part against
  the console's cache setting.
- No VERIFIED ZERO TAIL line in Part B, and NO MATCHING NATIVE CACHE
  - SCANNING instead: the new part answered no. A fault of this
  build; I trace it.
- A page, a fault or a hang after VERIFIED ZERO TAIL in Part B only:
  run the same disc on the CONTROL reader. A photo of any page.
- C1 differs from before: stop, and run it on the CONTROL reader.
- Star Wars Demolition stops in Part A: not this round's change. It
  is its first run on 75805fbde542 (it played on an earlier
  reader). Stop, note the page, and tell me.
- M1 - M0 differs between the parts: not this change (K-UI is the
  same). It is the timing spread or the card; I note it.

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
  That is reader 75805fbde542, the one on your card today. K-UI
  and the CART reader stay as they are.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-cdda.kui
  Copied in Part B. The CD music reader, build 84b6a23bde6c,
  376,392 bytes, payload CRC32 CB34BB0A.
KUI/SURVEY/STREAM.TXT
  Copied in Part A. A new blank report file, 154,112 bytes,
  ID 20B82C5A03932718BD466B629CAC2BE2. A report file, not software.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Copied in Part A, and to go back. The CD music reader on your card
  today, build 75805fbde542, 376,232 bytes, payload CRC32
  F3DC12C1.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
K-UI (KUI/boot.kui, KUI/runtime.kui, build 24e67e824a4c), the CART
reader KUI/apps/games/retail-native-cdda-cart.kui (build be05b52800ec),
every other reader and helper under KUI/apps, updater packages,
saved K-UI banks and their selection records, settings, virtual VMU
cards, saves and games.

Checked on the computer only: with the change switched off, the
reader is 75805fbde542 byte for byte; the changed check is the same
code with the same answer; K-UI 24e67e824a4c gives every one of your
426 programs the same answer with this reader as with 75805fbde542;
every other reader is the same file as before. Not yet run on a
console. Every time above is an estimate.
