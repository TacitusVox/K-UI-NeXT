K-UI Test 105 - the CD music reader: a guard for disc images whose
sectors fail the read-ahead's check

WHAT THIS TEST IS
The reader loads ahead of the game from the SD card. It accepts a
sector only if the sector's own checksum agrees. On a disc image whose
checksums are not valid, every such load-ahead would fail first and
the game would then load the slow way: correct, but with a pause on
every read. None of your images has done this. It is a guard for
images not met yet.

From Test 105 on: when a load-ahead cannot take even its first sector,
read twice, the reader gives it up at once. After three of those in a
row it stops loading ahead for the rest of that session, and the game
loads the plain way.

On your images nothing should change. So the hoped-for result is:
every game as in Test 104. The saved report has one new row that
tells me whether the guard ever acted.

There are three reader files in this archive:
- KUI/     Test 105. The one to test.
- FORCED/  Test 105 made to fail on purpose, for ONE launch (step 8).
           It treats every sector as failed, so I can see the guard
           act on your console. Never leave it on the card.
- CONTROL/ Test 104's file, the one on your card now. Only if
           something is wrong.

READ THIS FIRST
- BEFORE YOU COPY ANYTHING: cold boot your card as it is now, open
  Diagnostics on the Home screen and press UP until the top line. It
  must read
     Running K-UI 3.0 RC1 SD runtime build 8e1161da2808
  (Test 91's K-UI). With any other build, stop and tell me: this file
  needs that K-UI.
- Cold boot the K-UI CD every time (never Restart K-UI from the menu).
- Same TV and cable as before. If you use VGA, say so.
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots (ID
  below). Copy it over the old one as it is: do not open and save it
  in an editor. You have sent me the old one already.
- Virtual VMU is Off for these runs. If a game saves, put a real VMU
  in controller port A BEFORE you launch (never plug or unplug a VMU
  while a game runs).
- Keep a short list as you go: for each launch, what you did and
  anything that was not as in Test 104.

WHAT TO DO (about 35 minutes, two trips to the computer)
A. On the computer
 1. Copy this archive's KUI/SURVEY/STREAM.TXT over the card's.
 2. Copy this archive's KUI/apps/games/retail-native-cdda.kui over the
    card's. Keep the FORCED and CONTROL folders on your computer.

B. On the console
 3. Cold boot. Diagnostics, top line: build 8e1161da2808 as above.
 4. VMU tools: set "Use virtual VMU" to Off.
 5. For each game below, in Games, Options:
       Background loading: On - New (X)
       CD music: On
 6. Launch each game TWICE. The first time, only watch it start and
    reach its first screen, then power off. The second time, play it
    as you did for Test 104 and save the report WHILE MUSIC PLAYS:
    controller in port A, both triggers and A+B+X+Y for about three
    seconds. The two report pages say REPORT SAVED TO SD. Press Start:
    the console restarts into K-UI.
    In your list, say for each launch whether the game took longer to
    start than you are used to.

    a. POD SpeedZone, about four minutes: the menus, one race. Report
       during the race.
    b. PAL Toy Commander, nine or ten minutes, a real VMU in port A:
       the title screen, the opening movie, the menus, a mission or
       two.
    c. ChuChu Rocket, three or four minutes.

C. The forced launch (one launch)
 7. On the computer: copy this archive's
    FORCED/KUI/apps/games/retail-native-cdda.kui over the card's.
 8. Cold boot. Launch ChuChu Rocket once, same options. Play two or
    three minutes: menus, a stage or two. Loading may be slower than
    usual; that is expected here. Save the report while music plays,
    as above.
 9. On the computer: copy this archive's
    KUI/apps/games/retail-native-cdda.kui over the card's again. The
    FORCED file must not stay on the card.
10. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off.

D. What to send
11. KUI/SURVEY/STREAM.TXT, as it is.
12. Your list.

WHAT TO LISTEN AND LOOK FOR
Steps 6a to 6c: is anything different from Test 104?
- Does every game start, both times?
- Does every game load and run at its normal speed?
- Is the music where it was, without new breaks?
- The game's own sounds and voices, Toy Commander's movie, the VMU
  saves: as before?
"All as before" is the result I hope for, and it is a full answer.
Step 8: does ChuChu Rocket start and play, with its music? Slower
loading is expected. A hang or wrong graphics is not.

HOW I WILL READ THE RESULT
- The three as in Test 104, and the new row shows the guard never
  acted: Test 105 becomes the baseline.
- The new row shows the guard counted something on one of your normal
  images: that should not happen. I look at that image before
  anything else changes.
- A game is clearly slower or its music clearly worse with the KUI/
  file: please run that game once more with CONTROL, the same way,
  and note both.
- The forced launch plays, and its row shows three load-aheads given
  up and then none: the guard works on the console, at a real game's
  pace.
- The forced launch plays, but its row shows load-aheads given up one
  after another without the guard acting: that game asks the disc too
  rarely for the guard to see the failure. No harm done; I then know
  the guard needs a second way in.
- The forced launch hangs or shows wrong data: the reader's way of
  giving up a load-ahead fails on the console. That path is older
  than this test and has never run on your console; I fix it from
  the report. Your normal images do not take that path.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 105 for the KUI/ and FORCED/ files and TEST 104 for
  CONTROL.
- Diagnostics says "CD music reader: music plays with MANATEE or
  NAMIHEI drivers only". That K-UI text is older than this file.
- Silence while a game loads from the disc (Test 102's rule).
- A short break in the music now and then. Tell me if there are more
  than in Test 104.
- With Virtual VMU On, K-UI refuses a game whose CD music is On and
  names the setting (as before).

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- SAVE FAILED on the report pages: photograph both pages and go on.
- A stop page, a hang, a crash, a restart, a game at the wrong speed,
  or music gone for good: note what you did just before. If the game
  still reacts, save the report first. Power off.
- Then, for that game (steps 6a to 6c only): copy the CONTROL file
  over the card's, launch the game once more the same way, and note
  both in your list. If CONTROL shows the same, it is not this test's
  change; tell me.

GOING BACK
- To Test 104: copy CONTROL/KUI/apps/games/retail-native-cdda.kui
  over the card's. That is the file on your card today.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-cdda.kui
  Replaced. The CD music reader, Test 105, build 0b7ba38f8142, payload
  CRC32 078F71A7, 353,260 bytes. Its saved report says TEST 105.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  2e6a300c9f4d5ac2b2d2ad7ab88403ac. A report file, not software.
FORCED/KUI/apps/games/retail-native-cdda.kui
  For the one launch of step 8 only. The same source built to answer
  every sector as failed: build 0b7ba38f8142, payload CRC32 DAA40DB7,
  353,196 bytes. Its report's new row is headed CD EC.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Only if something is wrong. Test 104's delivered file, its exact
  bytes: build 1693ca28a8cd, payload CRC32 0BBC8915, 353,068 bytes.
  Its saved report says TEST 104.
INVENTORY.json
  The files above with their full hashes, and what stays on the card.

Nothing else is in this archive: no K-UI, no other reader, no updater
package, game data or save data. Your K-UI, readers, games, saves and
settings are retained.

The KUI/ and FORCED/ files passed their host and linked checks. They
have not run on a console. The guard has acted on the computer's model
only: none of your images is known to set it off.

SHA256SUMS.txt verifies every file in this archive.
