K-UI CD music, fix S5 - a new CD music reader: the long wait on
COLD 40 SDK ROUTE BIND BEGIN runs with the caches on

FIRST, BEFORE ANYTHING ELSE
Your card now has round 2b's K-UI (fdec3387be2a) and reader
(9d30e9155a1e). This archive puts back S2's K-UI, 5e555cf70a86 (an
exact copy of the K-UI you accepted on 15 December), and brings the
new reader. After copying (step 1 below), cold boot and check the
Diagnostics top line as you always do. It should read:
   Running K-UI 3.0 RC1 SD runtime build 5e555cf70a86
If it names another build (for example round 2b's fdec3387be2a),
stop and tell me which before running anything.

WHAT I NEED BACK (three things)
1. The phone video of each run (or the times read from it; see the
   marks below).
2. KUI/SURVEY/STREAM.TXT from the card, as it is, after the session.
3. One line per run: did the game start, did it go past its start
   with no page, did its music play, the value on the COLD 40 CCR
   line, and what stopped it if anything. For a stop page: a photo
   of the page, or its PHASE, DETAIL, PR, FN, CMD and LBA lines
   copied by hand.

WHAT THIS ROUND IS
Dave Mirra Freestyle BMX sits about 18 seconds on the line
COLD 40 SDK ROUTE BIND BEGIN, and F1 Racing Championship about 5.
At that point the reader searches the game's program twice for its
serial routine, and the console's two caches are both off: the game
turns them on only later. This reader runs the same two searches,
with the same answers, with both caches on for the searches only,
then turns them off again exactly as the game had them. It does this
only when the caches are both off. Any game that already has a cache
on (Vigilante 8, Star Wars Demolition and most others) is left as it
is. Estimated: about 2 seconds instead of 18 on Dave Mirra, and well
under 1 second instead of about 5 on F1 Racing Championship.

One new line follows COLD 40 SDK ROUTE BIND BEGIN on these games:
   COLD 40 CCR xxxxxxxx
It shows the cache setting the reader found. Please read its value
from the video for each run.

What changes:
1. A new CD music reader (retail-native-cdda.kui), build
   713ffc33dbcf: reader 84b6a23bde6c (S1, accepted) with this
   change only.
2. K-UI back to S2's 5e555cf70a86 (KUI/boot.kui and KUI/runtime.kui,
   identical, exact copies of S2's delivered files, not rebuilt).
3. A new blank report file.
No menu, start-up or updater change.

Round 2b's reader and K-UI are not used in this round. The CART
reader retail-native-cdda-cart.kui (build be05b52800ec) is not in this
archive. Leave it on the card as it is.

READ THIS FIRST
- Cold boot the K-UI CD before every launch (never Restart K-UI from
  the menu: that can start an older K-UI saved on the card).
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots (ID
  below). If you ran CD music games since the last round (round
  2b), send me your current one first. Copy the new one over the old
  one as it is: do not open and save it in an editor.
- If a game saves, put a real VMU in controller port A BEFORE you
  launch (never plug or unplug a VMU while a game runs).
- Use the same game images, the same card and the same settings as
  in the S2 run of 14 December.

THE MARKS TO TIME (on the video)
   M0   you press A to start the game in K-UI
   M1   the reader's first screen: LOADING OWNER IP AND EXECUTABLE
   C40  the line COLD 40 SDK ROUTE BIND BEGIN first seen
   CCR  the value on the line COLD 40 CCR
   C41  SDK SCI ROUTE WAITS / LEVEL 0, or COLD 41 ..., first seen
   BL   the screen goes black
   M4   the game's first picture
For each run I need C41 - C40, M1 to BL, M4 - M1 and the CCR value.
Start the video before pressing A.

SETTINGS FOR EVERY RUN
   VMU tools, "Use virtual VMU": Off
   Games, Options, Background loading: On - New (X)
   Games, Options, CD music: On
End each run, once the game plays, with a few seconds of play, then
save the report while the music plays (controller in port A, both
triggers and A+B+X+Y for about three seconds; the two report pages
say REPORT SAVED TO SD), then press Start. Cold boot before the next
launch.

THE RUNS (one launch per game, no repeats)
 1. On the computer, copy these over the card's:
       KUI/boot.kui                          -> KUI/boot.kui
       KUI/runtime.kui                       -> KUI/runtime.kui
       KUI/apps/games/retail-native-cdda.kui
                       -> KUI/apps/games/retail-native-cdda.kui
       KUI/SURVEY/STREAM.TXT -> KUI/SURVEY/STREAM.TXT
 2. Cold boot. Diagnostics, top line names build 5e555cf70a86.
 3. The runs, in this order, one launch each, cold boot before each:
    B1  Dave Mirra Freestyle BMX (PAL, T8120D-50)
    B2  F1 Racing Championship (PAL, 17706D-50)
    B3  Vigilante 8: Second Offense (PAL, T13002D) - the control
    B4  Suzuki Alstare Extreme Racing (PAL, T17703D-50)
 4. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off. Keep the new reader
    on the card unless something below says otherwise.

The report file names the reader (its BUILD line) and the program
that ran (its BOOTCRC line):
   Dave Mirra Freestyle BMX (PAL)          94735121
   F1 Racing Championship (PAL)            69A8D955
   Vigilante 8: Second Offense (PAL)       8B124A00
   Suzuki Alstare Extreme Racing (PAL)     5EF8662C
Tell me which disc you put in for each run. If a disc is not to
hand, skip its run and tell me which.

WHY THESE GAMES
- B1 Dave Mirra (PAL) is the 18-second wait you reported. The
  change is made for it.
- B2 F1 Racing Championship (PAL) is the other kind of program that
  takes this path, with its own 5-second wait.
- B4 Suzuki Alstare (PAL) takes the same path. Its wait on this line
  has never been timed, so there is no number to compare with; this
  run gives its first one.
- B3 Vigilante 8 (PAL) is the one control. It goes through the new
  code but has a cache on, so the reader must leave it alone: its
  CCR line must read 00000121 and it must start as before. Every
  address in the reader's start code after the new part moves, and
  every launch runs that code, so it also shows that a game the
  change does not speed up still starts. The computer checks cover
  every other game's answers and every other reader's bytes.
- Not run: the US discs of Dave Mirra and Suzuki (the same code),
  and Star Wars Demolition (left alone as Vigilante 8 is).

THE COMPARISON (your S2 run of 14 December: the same K-UI
5e555cf70a86, the same reader as CONTROL, the same settings;
seconds, from the video, +-1)
   Run          CCR line   C41 - C40         M1 to BL
                           before -> now     before -> now
   B1 Dave M.   00000000   18 -> about 2     28 -> about 11 to 13
                           (1 to 3 on video)
   B2 F1 RC     00000000   5 -> under 1      12.5 -> about 8 to 9
                           (0 to 2 on video)
   B3 Vig. 8    00000121   under 1 -> same   13 -> 13
   B4 Suzuki    00000000   never timed       not timed before
                           (estimate 4 to 8)
                           -> under 1
                           (0 to 2 on video)
M1 - M0 is K-UI's phase. K-UI is the same as on 14 December, so it
should be about the same. All four games should start and play.

WHAT IS EXPECTED, AND NOT A FAULT
- These games still take a while to start. The rest of the time is
  K-UI's check before the reader and the reader's other checks,
  which this round does not change.
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 105; its BUILD line names the reader. K-UI's build is in
  the Diagnostics top line.
- Silence while a game loads from the disc, and music that stops at
  a load until the next track starts.

HOW I WILL READ THE RESULT
- B1, B2 and B4 show CCR 00000000 and C41 - C40 of about 1 to 3
  seconds (B2, B4 0 to 2); B3 shows 00000121 and starts as before;
  all play: the change works.
- B1 shows CCR 00000000 but still about 18 seconds: the reader did
  not use the caches. The report's BUILD line shows which reader ran
  first (84b6a23bde6c means the old one); otherwise I trace why.
- B1 shows another CCR value (for example 00000105) and about 18
  seconds: the cause is not what the computer found. Stop; I read
  the value you saw.
- B1 shows CCR 00000000 and a wait between about 4 and 12 seconds:
  a partial saving. I record it and ask you before any more runs.
- No COLD 41 line, and a page that names its check: run the same
  disc on the CONTROL reader, and send a photo of the page.
- A page, a fault or a hang after COLD 41 on these runs: run the
  same disc on the CONTROL reader.
- B3 shows a CCR other than 00000121, or starts differently: stop,
  and run it on the CONTROL reader.
- M1 - M0 differs from 14 December: not this change (K-UI is the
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
  That is reader 84b6a23bde6c (S1), which with K-UI 5e555cf70a86 is the
  pair you accepted on 15 December. K-UI and the CART reader stay
  as they are.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-cdda.kui
  Copied in step 1. The CD music reader, build 713ffc33dbcf,
  377,044 bytes, payload CRC32 E9CBD75C.
KUI/boot.kui, KUI/runtime.kui
  Copied in step 1. K-UI 5e555cf70a86 (S2), identical files,
  3,906,204 bytes each, payload CRC32 3A558CA4: exact copies of
  S2's delivered K-UI, not rebuilt. They put S2's K-UI back over
  round 2b's.
KUI/SURVEY/STREAM.TXT
  Copied in step 1. A new blank report file, 154,112 bytes,
  ID E27F152539CFE5E7B77A34906A973E0D. A report file, not software.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  To go back. The CD music reader 84b6a23bde6c (S1, accepted),
  376,392 bytes, payload CRC32 CB34BB0A.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
The CART reader KUI/apps/games/retail-native-cdda-cart.kui (build
be05b52800ec), every other reader, adapter and helper under
KUI/apps, the Windows CE and Smash Pack modules, saved K-UI banks
and their selection records, settings, virtual VMU cards, saves and
games. No updater package. Round 2b's reader and K-UI are not in
this archive.
