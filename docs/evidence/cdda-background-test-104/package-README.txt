K-UI Test 104 - the CD music reader: whose timer is it?

WHAT THIS TEST IS
While CD music plays, the reader borrows one of the console's two
spare hardware timers to pace its work with the SD card. Until now it
took for granted that no game uses that timer. If a game did, the
reader wrote over the game's settings, and a game can run at the
wrong speed from that.

From Test 104 on, the reader looks before every write to that timer.
If anything is not as the reader left it, the timer is the game's:
the reader lets it go for the rest of the session, writes nothing
more to it, and the music goes on without a timer. It also puts the
timer back exactly as it found it after every use.

No game we know of touches the spare timer. So the hoped-for result
is: every game as in Test 103. The saved report has two new rows that
tell me what the timers looked like in each game.

The file in KUI/ is Test 104. The file in CONTROL/ is Test 103's
file, the one on your card now. You need CONTROL only if something is
wrong (see below).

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
  anything that was not as in Test 103.

WHAT TO DO (about 45 minutes, one trip to the computer)
A. On the computer
 1. Copy this archive's KUI/SURVEY/STREAM.TXT over the card's.
 2. Copy this archive's KUI/apps/games/retail-native-cdda.kui over the
    card's. Keep the CONTROL folder on your computer.

B. On the console
 3. Cold boot. Diagnostics, top line: build 8e1161da2808 as above.
 4. VMU tools: set "Use virtual VMU" to Off.
 5. For each game below, in Games, Options:
       Background loading: On - New (X)
       CD music: On
 6. Play each game the way you did for Test 103. Each time, save the
    report WHILE MUSIC PLAYS: controller in port A, both triggers and
    A+B+X+Y for about three seconds. The two report pages say REPORT
    SAVED TO SD. Press Start: the console restarts into K-UI.

    a. POD SpeedZone, about four minutes: the menus, one race. Report
       during the race.
    b. ChuChu Rocket, three or four minutes.
    c. PAL Toy Commander, nine or ten minutes, a real VMU in port A:
       the title screen, the opening movie, the menus, a mission or
       two.
    d. The King of Fighters Dream Match 1999, three or four minutes.
    e. Mr. Driller, three or four minutes.
    f. Tetsuman, three or four minutes. Its VMU in port A before you
       launch.
    g. Sega GT, three or four minutes.

 7. Only if you have it at hand: Nasubi no Heya (T14305M), the game
    that "ran really badly, was pretty slow" in Test 88.
    h. With CD music On: two or three minutes. Note its speed (normal,
       or slow as before). Save the report.
    i. With CD music Off (Options, CD music: Off): two or three
       minutes. Note its speed. No report: with CD music Off K-UI
       starts the game with your normal reader, not with this file.
    If you do not have it, leave step 7 out. It is not needed for the
    main question.

 8. Back to normal play: VMU tools, "Use virtual VMU": On, and for each
    game you play normally, CD music Off.

C. What to send
 9. KUI/SURVEY/STREAM.TXT, as it is.
10. Your list.

WHAT TO LISTEN AND LOOK FOR
Is anything different from Test 103?
- Does every game start?
- Does every game run at its normal speed?
- Is the music where it was, without new breaks?
- The game's own sounds and voices, Toy Commander's movie, the VMU
  saves: as before?
"All as before" is the result I hope for, and it is a full answer.

HOW I WILL READ THE RESULT
- All seven as in Test 103, and the new rows show no timer let go:
  Test 104 becomes the baseline. The rule holds where no game touches
  the timer.
- A game's rows show it has no spare timer free: no fault. Its music
  has run without a timer all along, and now I know.
- A game's rows show a timer let go: that game uses the spare timer.
  The rows say how. I then check that its music holds without it.
- A game freezes or runs at the wrong speed with the KUI/ file and
  not with CONTROL: the put-back leaves that game's timer other than
  it expects. CONTROL lets you go on; I fix it from the rows.
- The music clearly has more breaks in most games: the new checks
  cost more time than estimated. Please run two of the games once
  more with CONTROL, the same way, and note both.
- Nasubi no Heya slow with CD music On only, and its rows show a
  timer let go: the borrowed timer was that game's, and the speed
  now says whether leaving it alone is enough.
- Nasubi no Heya slow with CD music On only, and no timer touched:
  not the timer. Its slowness stays open.
- Nasubi no Heya slow with CD music Off too: not the music at all.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 104 for the KUI/ file and TEST 103 for CONTROL.
- Diagnostics says "CD music reader: music plays with MANATEE or
  NAMIHEI drivers only". That K-UI text is older than this file.
- Silence while a game loads from the disc (Test 102's rule).
- A short break in the music now and then. Tell me if there are more
  than in Test 103.
- With Virtual VMU On, K-UI refuses a game whose CD music is On and
  names the setting (as before).

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- SAVE FAILED on the report pages: photograph both pages and go on.
- A stop page, a hang, a crash, a restart, a game at the wrong speed,
  or music gone for good: note what you did just before. If the game
  still reacts, save the report first. Power off.
- Then, for that game: copy the CONTROL file over the card's, launch
  the game once more the same way, and note both in your list. If
  CONTROL shows the same, it is not this test's change; tell me.

GOING BACK
- To Test 103: copy CONTROL/KUI/apps/games/retail-native-cdda.kui
  over the card's. That is the file on your card today.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-cdda.kui
  Replaced. The CD music reader, Test 104, build 1693ca28a8cd, payload
  CRC32 0BBC8915, 353,068 bytes. Its saved report says TEST 104.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  65c72f4ff3582fd5360053f8c101e796.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Only if something is wrong. Test 103's delivered file, its exact
  bytes: build f32be88a41f8, payload CRC32 5283B16D, 353,292 bytes.
  Its saved report says TEST 103.
INVENTORY.json
  The files above with their full hashes, and what stays on the card.

Nothing else is in this archive: no K-UI, no other reader, no updater
package, game data or save data. Your K-UI, readers, games, saves and
settings are retained.

The KUI/ file passed its host and linked checks. It has not run on a
console. The parts of the rule that let a timer go have run on the
computer's model only: no game is known that sets them off.

SHA256SUMS.txt verifies every file in this archive.
