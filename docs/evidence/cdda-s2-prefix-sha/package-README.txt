K-UI CD music, fix S2 - a new K-UI only: K-UI's last check before
the reader hashes much less of these games' programs

FIRST, BEFORE EACH PART
After copying, cold boot and check the Diagnostics top line as you
always do. Part A should name the K-UI on your card today:
   Running K-UI 3.0 RC1 SD runtime build 24e67e824a4c
Part B should name the new K-UI:
   Running K-UI 3.0 RC1 SD runtime build 5e555cf70a86
If it names another build, stop and tell me which.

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
Second Offense are slow before the reader's first screen. Part of
that time is one hash in K-UI: K-UI hashes the whole game program,
and then, for these games only, hashes the first 3.3 to 3.7 MB of it
a second time. The computer estimates that second hash at about 1.5
to 1.7 seconds.
The new K-UI takes that second hash from the first one: it keeps the
hash's state every 64 KB, as it already does for its other checks,
and hashes at most 64 KB more. The answer does not change. Only
these games take this step; every other game starts as before.

What changes:
1. A new K-UI (KUI/boot.kui and KUI/runtime.kui, the same file),
   build 5e555cf70a86: K-UI 24e67e824a4c with this change, and with the
   main line's browser and theme fixes of the last week.
2. A new blank report file.
No reader changes. No menu, start-up or updater change.

Every reader stays on the card as it is: the CD music reader
retail-native-cdda.kui (build 75805fbde542) and the CART reader
retail-native-cdda-cart.kui (build be05b52800ec). Neither is in this
archive.

This round times the same launches on the K-UI you have now (Part
A) and on the new one (Part B), in the same session, so the two can
be compared.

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
For each run I need M1 - M0 (K-UI to the reader). You may also note
M4, the game's first picture; this round does not change the time
from M1 to M4.

SETTINGS FOR EVERY RUN
   VMU tools, "Use virtual VMU": Off
   Games, Options, Background loading: On - New (X)
   Games, Options, CD music: On
End each run, once the game plays, by saving the report while the
music plays (controller in port A, both triggers and A+B+X+Y for
about three seconds; the two report pages say REPORT SAVED TO SD),
then press Start. Cold boot before the next launch.

PART A: THE K-UI YOU HAVE NOW (24e67e824a4c)
 1. On the computer, copy these over the card's:
       CONTROL/KUI/runtime.kui -> KUI/runtime.kui
       CONTROL/KUI/boot.kui    -> KUI/boot.kui
       KUI/SURVEY/STREAM.TXT   -> KUI/SURVEY/STREAM.TXT
    (The CONTROL K-UI is the one on your card today. Copying it
    makes sure that Part A runs it.)
 2. Cold boot. Diagnostics, top line names build 24e67e824a4c.
 3. The runs, in this order, one launch each (cold boot before
    each), video running from M0 to the game's first picture, then a
    few seconds of play and the report:
    A1  Dave Mirra Freestyle BMX (PAL, T8120D-50)
    A2  Star Wars Demolition (PAL, T13010D-05)
    A3  Vigilante 8: Second Offense (PAL, T13002D)

PART B: THE NEW K-UI (5e555cf70a86)
 4. On the computer, copy these over the card's:
       KUI/runtime.kui -> KUI/runtime.kui
       KUI/boot.kui    -> KUI/boot.kui
    Do not copy STREAM.TXT again: keep the one from Part A.
 5. Cold boot. Diagnostics, top line names build 5e555cf70a86.
 6. The same runs, in the same order and the same way:
    B1  Dave Mirra Freestyle BMX (PAL, T8120D-50)
    B2  Star Wars Demolition (PAL, T13010D-05)
    B3  Vigilante 8: Second Offense (PAL, T13002D)
 7. Then the control, once, on the new K-UI:
    C1  F1 Racing Championship (PAL, 17706D-50): play with music, as
        before.
        Why: the new K-UI's code is laid out a little differently
        (it has grown past a boundary in memory, so part of it now
        starts 8 KB higher), and every launch runs it. This game
        does not take the changed step. It played on 24e67e824a4c and
        75805fbde542. It must start and play as before. The computer
        checks cover every other program's answers and every
        reader's bytes.
 8. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off. Keep the new K-UI on
    the card unless something below says otherwise.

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
  of start-up. Vigilante 8 (PAL) is the third game with this step.
  The US discs take the same code: they are not run.
- One launch per game in each part, by your standing request.
- Part A: no timing of this step on the console exists yet. Part A
  measures it on the K-UI you have now, with the same settings.

WHAT IS EXPECTED, AND NOT A FAULT
- M1 - M0: about 16 to 24 seconds on Dave Mirra in Part A, and about
  1.5 to 1.7 seconds less in Part B (estimates). The time after M1
  about the same in both parts: the reader does not change.
- These games still start slowly. The rest of the time is K-UI's
  other checks and the reader's, which this round does not change.
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 105; its BUILD line names the reader. K-UI's build is in
  the Diagnostics top line.
- Silence while a game loads from the disc, and music that stops at
  a load until the next track starts.

HOW I WILL READ THE RESULT
- M1 - M0 shorter by 1 second or more in Part B on all three games,
  and all of them play: the change works. Next: fix S3, its own
  round, with this K-UI as its CONTROL.
- M1 - M0 the same in both parts (within about half a second): the
  Diagnostics line you checked shows which K-UI ran. If it was the
  new one, I ask for one launch timing file from a Dave Mirra launch
  on each K-UI.
- A game refused before its launch in Part B only ("cannot
  recognize...", "SDK pool..."): a fault of this build; I trace it.
- A page, a fault or a hang after the reader's first screen in Part
  B only: not this change (the reader and K-UI's record are the
  same). Run the same disc on the CONTROL K-UI. A photo of any page.
- C1 differs from before: stop, and run it on the CONTROL K-UI.
- A1 to A3 differ from what you saw before: not this change; I note
  it.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- SAVE FAILED on the report pages: photograph both pages and go on.
- A stop page, a hang, a crash, a restart, or music gone for good:
  note what you did just before. If the game still reacts, save the
  report first. Power off, copy the CONTROL files back, and tell me
  before playing anything else with this K-UI.

GOING BACK
- Copy the CONTROL files over the card's:
     CONTROL/KUI/runtime.kui -> KUI/runtime.kui
     CONTROL/KUI/boot.kui    -> KUI/boot.kui
  That is K-UI 24e67e824a4c, the one on your card today. The readers
  stay as they are.

FILES IN THIS ARCHIVE
KUI/runtime.kui, KUI/boot.kui
  Copied in Part B. The new K-UI, build 5e555cf70a86, 3,906,204
  bytes each, payload CRC32 3A558CA4. The two files are the same.
KUI/SURVEY/STREAM.TXT
  Copied in Part A. A new blank report file, 154,112 bytes,
  ID F553685B097F0E104CCD912D1DB3638C. A report file, not software.
CONTROL/KUI/runtime.kui, CONTROL/KUI/boot.kui
  Copied in Part A, and to go back. The K-UI on your card today,
  build 24e67e824a4c, 3,897,980 bytes each, payload CRC32
  AE031F93. The two files are the same.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
Every reader and helper under KUI/apps (the CD music reader
75805fbde542 and the CART reader be05b52800ec included), updater
packages, saved K-UI banks and their selection records, settings,
virtual VMU cards, saves and games.

Checked on the computer only: with the change switched off, the new
K-UI's sources build the same bytes as before the change; the new
K-UI gives every one of your 426 programs the same answer with the
CD music reader 75805fbde542; only these games' second hash is
shorter; every reader is the same file as before. Not yet run on a
console. Every time above is an estimate.
