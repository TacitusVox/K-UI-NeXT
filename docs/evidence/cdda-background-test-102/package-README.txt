K-UI Test 102 - the CD music reader: POD SpeedZone's cut-outs

WHAT TEST 101 SHOWED, AND WHAT THE STUDY FOUND
- Test 101 ended Toy Commander's short breaks. POD SpeedZone still
  had its own: 8 in two minutes, about as many as in every earlier
  test (6 to 9 a session).
- POD's are another fault. POD reads its disc to load a race while
  its menu music is still on: 596 reads, every session.
- A real disc drive has one laser. It cannot play music and read
  game data at once: when the game reads, the music stops, and the
  game starts a track again when it wants music.
- The reader did what no drive does: it kept the music going through
  the game's reads. The game's reads go first on the card, so the
  music ran out again and again while the game loaded. Those were the
  cut-outs.

WHAT TEST 102 CHANGES
Only the CD music reader file, and one rule in it. When the game
reads data while music plays, the music stops, as on the real drive.
It comes back when the game next starts a track. Every game on the CD
music reader gets this rule. Nothing else is changed.

What I expect to hear in POD SpeedZone:
- The menu music stops at the moment the game starts to load.
- No music while it loads.
- The race music starts as before and plays without breaks.

In the games that read nothing while their music plays (Toy
Commander, King of Fighters, Mr. Driller) nothing should change.

This has not run on a console, and one thing is a guess: that POD
asks for its race music AFTER it has loaded, not before. If it asks
before, the race would be silent with this file. Then go back to the
CONTROL file (Test 101's) and send me the report all the same.

One question for you: on a real Dreamcast with a real POD disc, do
you remember music playing through the loading screen? I expect not.
If you do, tell me: that would change the plan.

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
- Keep a short list as you go: for each launch, what you did and what
  you heard, above all where the music stopped and where it started.

WHAT TO DO (about 25 minutes, one trip to the computer)
No Check executable and no last-launch files this round.

A. On the computer
 1. Copy this archive's KUI/SURVEY/STREAM.TXT over the card's.
 2. Copy this archive's KUI/apps/games/retail-native-cdda.kui over the
    card's. Keep the CONTROL folder on your computer: it is Test 101's
    file, for going back.

B. On the console
 3. Cold boot. Diagnostics, top line: build 8e1161da2808 as above.
 4. VMU tools: set "Use virtual VMU" to Off.
 5. Home, File Manager. At the card's top folder (the path reads /),
    press Y (New folder), type T102 with A on the keys, and press Start.
 6. For each game below, in Games, Options:
       Background loading: On - New (X)
       CD music: On
 7. POD SpeedZone, about five minutes, the same way as last time:
    the menus, start a race, drive for a minute or two. If you can,
    go back to the menus and start a second race. Listen (see below).
    Then save the report DURING A RACE, while its music plays:
    controller in port A, both triggers and A+B+X+Y for about three
    seconds. The two report pages say REPORT SAVED TO SD. Press Start:
    the console restarts into K-UI.
 8. Keep the timing file: File Manager, KUI, apps, games,
    launch-timing.txt, X (Actions), "Copy to another folder", B until
    the path reads /, open T102, Y (Copy here), A (Copy). Check that you
    copy launch-timing.txt, not another file. From the second copy on
    it says "That name is taken there; it will be launch-timing
    (2).txt": that is right.
 9. POD SpeedZone again at once, two or three minutes, one race:
    report during the race, Start, timing file (step 8).
10. ChuChu Rocket, three or four minutes, the same way as last time:
    the menus, a puzzle or a stage or two. Report while music plays,
    Start, timing file.
11. PAL Toy Commander, about five minutes: the title screen, the
    opening movie, the menus and one mission. VMU in port A. Report
    while music plays, Start, timing file.
12. Back to normal play: VMU tools, "Use virtual VMU": On, and for each
    game you play normally, CD music Off.

C. What to send
13. KUI/SURVEY/STREAM.TXT, as it is.
14. The T102 folder (the timing files).
15. Your list.

WHAT TO LISTEN FOR
POD SpeedZone
- When the game starts to load: does the music stop cleanly, and stay
  silent until the race? (Before, it came and went while loading.)
- The race: does its music start, and play without breaks?
- Does music start for a moment and stop again, several times in a
  row, while it loads? (It should not. If it does, tell me.)
- Back in the menus after a race: is the menu music there again?
- Did loading take about as long as before, or less?
ChuChu Rocket
- Is the music there wherever it was before? This game reads its
  disc twice in a session while music plays. At those two moments the
  music now stops until the game starts its next track. Tell me if
  music is missing anywhere for more than a moment, and where.
Toy Commander
- Everything as in Test 101: the music without breaks, the game's own
  sounds and voices, the movie, the VMU save.

HOW I WILL READ THE RESULT
- POD silent while loading, race music clean, no cut-outs: the rule
  is right, and Test 102 becomes the baseline.
- POD's race has no music: POD asks for it before it loads. Then the
  rule alone is not enough for POD, and I will say what the choices
  are.
- Music starts and stops again and again while POD loads: the game
  asks for its music whenever the drive is not playing. The same.
- Music missing in ChuChu Rocket where it should play: the same
  question for that game.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 102.
- Diagnostics says "CD music reader: music plays with MANATEE or
  NAMIHEI drivers only". That K-UI text is older than this file.
- Silence while a game loads from the disc. That is the change.
- A short break in the music now and then. Tell me if there are
  more than a few.
- With Virtual VMU On, K-UI refuses a game whose CD music is On and
  names the setting (as before).

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- SAVE FAILED on the report pages: photograph both pages and go on.
- A stop page: photograph it and note what you did just before.
- A hang, a crash or music gone for good: if the game still reacts,
  save the report first. Power off, copy the CONTROL file over the
  card's, launch that game once more the same way, and note both in
  your list.

GOING BACK
Copy CONTROL/KUI/apps/games/retail-native-cdda.kui (Test 101's file)
over the card's.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-cdda.kui
  Replaced. The CD music reader, Test 102, build b2d83178c68f, payload
  CRC32 77B2FC3A, 349,196 bytes. Its saved report says TEST 102.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  743E11E954ACB4BD1D88BBF3CEA86914.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  For going back only. Test 101's delivered file, build 25e890cc3fde,
  payload CRC32 73C9B1A8, 349,484 bytes.
INVENTORY.json
  The files above with their full hashes, and what stays on the card.

Nothing else is in this archive: no K-UI, no other reader, no updater
package, game data or save data. Your K-UI, readers, games, saves and
settings are retained.

This file passed its host and linked checks. It has not run on a
console.

SHA256SUMS.txt verifies every file in this archive.
