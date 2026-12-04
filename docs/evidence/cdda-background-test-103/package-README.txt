K-UI Test 103 - the CD music reader: room for the next fixes

WHAT THIS TEST IS
The CD music reader was full: 15 bytes left where the next two fixes
have to go. Test 103 makes room and changes nothing else. No game
should sound, load or behave differently from Test 102. That is the
whole question of this test: is everything still as it was?

What changed inside the file, in two steps:
1. Memory the reader kept for the virtual VMU, which it never uses,
   is now two small stand-ins. About 5.5 KB came free.
2. With that, one part of the reader moved down by 4 KB, and the 4 KB
   that came free went to the part that needed room. The reader takes
   the same 284 KB from each game as before.

The file in KUI/ has both steps. The file in CONTROL/ has step 1
only. You need CONTROL only if something is wrong (see below).

One new thing happens at every launch: the reader runs a few bytes of
code in the new 4 KB once, to prove that page works. If it does not,
the launch stops on a text page (see IF SOMETHING GOES WRONG).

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
  anything that was not as in Test 102.

WHAT TO DO (about 50 minutes, one trip to the computer)
A. On the computer
 1. Copy this archive's KUI/SURVEY/STREAM.TXT over the card's.
 2. Copy this archive's KUI/apps/games/retail-native-cdda.kui over the
    card's. Keep the CONTROL folder on your computer.

B. On the console
 3. Cold boot. Diagnostics, top line: build 8e1161da2808 as above.
 4. VMU tools: set "Use virtual VMU" to Off.
 5. Home, File Manager. At the card's top folder (the path reads /),
    press Y (New folder), type T103 with A on the keys, and press Start.
 6. For each game below, in Games, Options:
       Background loading: On - New (X)
       CD music: On
 7. Play each game the way you did for Test 102. Each time, save the
    report WHILE MUSIC PLAYS: controller in port A, both triggers and
    A+B+X+Y for about three seconds. The two report pages say REPORT
    SAVED TO SD. Press Start: the console restarts into K-UI.

    a. POD SpeedZone, about four minutes: the menus, one race. Report
       during the race. Then keep the timing file (step 8).
    b. POD SpeedZone again at once, two or three minutes, one race.
       Report, timing file.
    c. ChuChu Rocket, three or four minutes.
    d. PAL Toy Commander, nine or ten minutes, a real VMU in port A:
       the title screen, the opening movie, the menus, a mission or
       two. Report, timing file.
    e. PAL Toy Commander again at once, two or three minutes. Report,
       timing file.
    f. The King of Fighters Dream Match 1999, three or four minutes.
    g. Mr. Driller, three or four minutes.
    h. Tetsuman, three or four minutes. Its VMU in port A before you
       launch.
    i. Sega GT, three or four minutes.

 8. Keeping the timing file (after a, b, d and e only): File Manager,
    KUI, apps, games, launch-timing.txt, X (Actions), "Copy to another
    folder", B until the path reads /, open T103, Y (Copy here), A
    (Copy). Check that you copy launch-timing.txt, not another file.
    From the second copy on it says "That name is taken there; it will
    be launch-timing (2).txt": that is right.
 9. Back to normal play: VMU tools, "Use virtual VMU": On, and for each
    game you play normally, CD music Off.

C. What to send
10. KUI/SURVEY/STREAM.TXT, as it is.
11. The T103 folder (the timing files).
12. Your list.

WHAT TO LISTEN AND LOOK FOR
Only one thing: is anything different from Test 102?
- Does every game start?
- Is the music where it was, without new breaks?
- The game's own sounds and voices, Toy Commander's movie, the VMU
  saves: as before?
- Does loading feel as fast as before?
"All as before" is the result I hope for, and it is a full answer.

HOW I WILL READ THE RESULT
- All seven as in Test 102, by ear and in the reports: Test 103
  becomes the baseline, and the next fix has its room.
- Every game stops at launch with the page PHASE 0000000B, DETAIL
  00000103: the new 4 KB is not set up as designed. CONTROL lets you
  go on; I fix it.
- Every game fails at launch with the KUI/ file and runs with
  CONTROL: the moved layout. I fix it.
- CONTROL fails too: the stand-ins. Then Test 102's file is the way
  back.
- One game differs and the others do not: please run that game once
  more with CONTROL, the same way, and note both.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 103, for the KUI/ file and for CONTROL alike. The build
  in the report tells me which file ran.
- Diagnostics says "CD music reader: music plays with MANATEE or
  NAMIHEI drivers only". That K-UI text is older than this file.
- Silence while a game loads from the disc (Test 102's rule).
- A short break in the music now and then. Tell me if there are more
  than in Test 102.
- With Virtual VMU On, K-UI refuses a game whose CD music is On and
  names the setting (as before).

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- A text page at launch that says PROBE REFUSED - PHOTO THEN POWER
  OFF: photograph it (the lines PHASE and DETAIL matter). Power off.
- SAVE FAILED on the report pages: photograph both pages and go on.
- Any other stop page, a hang, a crash, a restart, or music gone for
  good: note what you did just before. If the game still reacts, save
  the report first. Power off.
- Then, for a failed game: copy the CONTROL file over the card's,
  launch that game once more the same way, and note both in your
  list. If CONTROL fails too, stop there and tell me.

GOING BACK
- To step 1 only: copy CONTROL/KUI/apps/games/retail-native-cdda.kui
  over the card's.
- To Test 102: copy KUI/apps/games/retail-native-cdda.kui from Test
  102's archive over the card's. Use this if both files of this
  archive fail.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-cdda.kui
  Replaced. The CD music reader, Test 103, both steps, build f32be88a41f8,
  payload CRC32 5283B16D, 353,292 bytes. Its saved report says
  TEST 103.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  8711284ae6971aa5671e7f7660a39b9f.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Only if something is wrong. Test 103 with step 1 only, build
  e7894ddff0e3, payload CRC32 E20319B0, 349,100 bytes. Its saved report
  says TEST 103 too.
INVENTORY.json
  The files above with their full hashes, and what stays on the card.

Nothing else is in this archive: no K-UI, no other reader, no updater
package, game data or save data. Your K-UI, readers, games, saves and
settings are retained.

Both files passed their host and linked checks. Neither has run on a
console.

SHA256SUMS.txt verifies every file in this archive.
