K-UI Test 91 - CD music from the menu: a new K-UI and the CD music reader

WHAT TEST 90 SHOWED (your report file of 29 November)
- Every game played its music as under Test 89.
- The card had to repair about twice as many blocks as in Tests 88
  and 89 (about 12% instead of 6% in Mr. Driller). The likely cause
  is Test 90's own extra measurement of the sound chip's timers:
  reading the chip while the card was sending held the card back.
  Your cable was the same (composite), and the only other change in
  that file, the VGA fix, acts only with a VGA cable. This round
  checks the cause: its first launch uses Test 89's own file as a
  control, and the measurement is gone from Test 91's file.

WHAT TEST 91 CHANGES
1. A new K-UI (boot.kui and runtime.kui), build 8e1161da2808. In a game's
   Options, CD music On now works with Background loading
   "On - New (X)". With Virtual VMU Off, K-UI then starts the new CD
   music reader file instead of refusing the launch:
     KUI/apps/games/retail-native-cdda.kui
   Your own KUI/apps/games/retail-native-dual.kui stays on the card
   for good: it is still the reader for CD music Off. After this
   round you no longer swap reader files for these tests (this round
   swaps the CD music reader file once, for the control).
2. The CD music reader is Test 89's reader, rebuilt and labelled
   TEST 91, on Test 90's start-up code. Nothing you hear should
   differ from Test 89.
3. Where the CD music reader cannot start, K-UI says why and which
   setting starts the game, on the Diagnostics page.
4. Toy Commander and MDK2 keep their own CD music files, as today,
   whichever Background loading you choose.
5. The K-UI also carries Main's automatic VGA fix of 28 November,
   which acts only with a VGA cable. It also accepts Main's newer
   Standard reader (retail-boot.kui) if you installed it; yours is
   accepted as before.

Changes you may notice in the menu:
- Turning CD music On no longer turns Background loading Off when it
  reads "On - New (X)". Turning CD music Off again leaves "On - New
  (X)". Changing Background loading still turns CD music Off, so set
  Background loading first, then CD music.
- The CD music row's hint names the CD music reader with "On - New
  (X)" ("The CD music reader needs Virtual VMU Off (VMU tools)."
  while Virtual VMU is On), and with Background loading Off reads
  "Set Background loading New (X) first to use the CD music reader."
  A game your current K-UI saved with CD music On shows Background
  loading Off: set Background loading New (X), then CD music On.
- Legacy (Y) and Standard with CD music work as before.

What the CD music reader does not do yet:
- No virtual VMU: saves go to a real VMU. That comes later (part 2).
- Music plays only for games whose sound driver is MANATEE or
  NAMIHEI (Mr. Driller, ChuChu Rocket, KOF and Tetsuman among them).
  A game with another sound driver (AUDIO64 and others) starts with
  no CD music. That includes a Toy Commander or MDK2 version without
  its own CD music file (your PAL Toy Commander). AUDIO64 is the next
  step after this part.
- Tested with raw-track images only, as yours are.
- Games with more than about 80 tracks (YAMAZAKI, ROGUE SPEAR) do not
  fit its map with their music; K-UI says so.

READ THIS FIRST
- BEFORE YOU COPY ANYTHING: boot your card as it is now and open
  Diagnostics on the Home screen. It opens at the newest lines: press
  UP until the top line, and write down or photograph it. It names
  the K-UI you run now (expected aaaba0ea3640 or 53a33ec708ab; "Build"
  at the top of every page shows the same 12 characters). Power off.
- On your computer, keep a copy of your card's KUI/boot.kui and
  KUI/runtime.kui. They are your way back (see GOING BACK).
- Check that the card's KUI/apps/games/retail-native-dual.kui is your
  own: 290,104 bytes, or 313,696 bytes if you installed Main's VGA
  reader. If it is 325,092 or 348,876 bytes, a test file is still
  there: put your own back first.
- Cold boot the K-UI CD every time (never Restart K-UI from the menu).
- Same TV and cable as for Test 90 (composite). If you use VGA, say
  so.
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots (its
  ID is below). Copy it over the old one as it is: do not open and
  save it in an editor. You have sent me the old one already.
- Play only the games below. To try another game, do it in step 7,
  while the control file is on the card.
- Keep a short list as you go: for each launch, in order, the game,
  its settings, which file was on the card (the control or this
  archive's), and what you heard.

WHAT TO DO (about an hour, three trips to the computer)

A. On the computer (trip 1)
 1. Merge this archive's KUI folder into the card's KUI folder. It
    replaces KUI/boot.kui, KUI/runtime.kui and KUI/SURVEY/STREAM.TXT,
    and adds KUI/apps/games/retail-native-cdda.kui.
 2. Then copy CONTROL/KUI/apps/games/retail-native-cdda.kui over the
    card's KUI/apps/games/retail-native-cdda.kui. The first launch
    uses this control file (Test 89's own bytes, from before the VGA
    fix); the archive's own file replaces it in trip 2.

B. On the console
 3. Cold boot. Diagnostics: press UP until the top line. It must read
       Running K-UI 3.0 RC1 SD runtime build 8e1161da2808
    and "Build 8e1161da2808" shows at the top. Photograph it. With any other
    build, stop: power off and copy the archive's KUI/boot.kui and
    KUI/runtime.kui again.
 4. VMU tools: set "Use virtual VMU" to Off.
 5. Home, File Manager. At the card's top folder (the path reads /),
    press Y (New folder), type T91 with A on the keys, and press Start.
    Each launch's timing file goes there.
 6. Games, Mr. Driller, Options:
       Background loading: On - New (X)  (press A on it if it reads Off)
       CD music: On
    Background loading must still read On - New (X). The Saving line
    reads "Physical VMU (virtual VMU Off)".
 7. Launch. The launch screen says SURVEY ON / REPORT SAVES TO SLOT 000
    (001 on the next launch, and so on). Play about three minutes
    where the music plays, and remember which part you played. Then
    save the report while music plays: controller in port A, both
    triggers and A+B+X+Y for about three seconds. Two pages headed TOY
    TEST 81 take turns, each with REPORT SAVED TO SD. Press Start: the
    console restarts into K-UI.
 8. Keep the timing file: Home, File Manager, open KUI, apps, games.
    On launch-timing.txt press X (Actions) and choose "Copy to another
    folder". Press B until the path reads /, open T91 with A, and press
    Y (Copy here). A page "COPY THIS FILE?" appears: press A (Copy) and
    wait for the folder list. From the second copy on it says "That
    name is taken there; it will be launch-timing (2).txt": that is
    expected, and the copies are numbered in launch order.
 9. Power off.

C. On the computer (trip 2)
10. Copy this archive's KUI/apps/games/retail-native-cdda.kui over
    the card's (the control file goes away again).

D. On the console
11. Mr. Driller, the same options (they are saved): launch, play the
    same part of the game as in step 7 for about three minutes, save
    the report, Start, and keep the timing file (step 8).
12. Mr. Driller again, at once and the same way, about one minute: a
    second launch reuses what the first one worked out. Report, Start,
    timing file.
13. ChuChu Rocket, the same options (step 6), about three minutes,
    report, Start, timing file.
14. King of Fighters Dream Match 1999, the same, about three minutes,
    report, Start, timing file.
15. Tetsuman Menkyokaiden: put its VMU in controller port A BEFORE you
    launch. Do not plug or unplug a VMU while a game runs: the game
    stops. The same options. Play to a save and save once to the VMU.
    Report, Start, timing file.
16. Still with Virtual VMU Off: Mr. Driller, Options, Advanced, Check
    executable. When it says "Executable preparation passed. The game
    was not started.", open Diagnostics and photograph the newest
    lines (they name the CD music reader, its build and CRC). Press
    Start, then A: this saves a report folder with every line.
17. Toy Commander: Options, Background loading On - New (X), CD music
    On. On the confirmation page (it shows "Background loading: On -
    New (X)" and "CD music: On") take a photo, then launch. Toy
    Commander keeps its own CD music file: its music plays as before,
    and the screen shows no SURVEY line. Play about a minute, then
    power off and on again into K-UI. No timing file for this one.
18. Back to normal play: VMU tools, "Use virtual VMU": On.
19. Mr. Driller, still with CD music On: launch. K-UI refuses, and
    Diagnostics shows
       Retail boot: This CD music reader has no virtual VMU, and Virtual VMU is On.
        Set CD music Off, or Virtual VMU Off; saves then need a real VMU
    (the long lines are cut on screen). Photograph it. Then press
    Start, then A: this saves a report folder with the whole text. No
    timing file for this one.
20. Mr. Driller: Options, CD music Off (Background loading stays On -
    New (X)). Launch: your own reader with its virtual VMU, as in
    normal play. Play a little, power off and on into K-UI, and keep
    the timing file (step 8). You are back to normal play.

E. On the computer (trip 3): what to send
21. KUI/SURVEY/STREAM.TXT, as it is.
22. The T91 folder (the timing files).
23. KUI/apps/games/last-launch-a.txt and last-launch-b.txt (Toy
    Commander's launch and the last one).
24. The two newest folders in KUI/reports/support (REPORT-nnnnnn).
25. Your photos and your list.

Games left with CD music On (Mr. Driller is Off again after step 20;
ChuChu Rocket, KOF, Tetsuman and Toy Commander stay On): with
Virtual VMU On, K-UI refuses the first three with the reason in step
19 until you set CD music Off for that game. Toy Commander behaves as
it does today.

WHAT TO LISTEN FOR
That nothing changed from Test 89: the music, the game's own sounds
and its speed. Toy Commander's music as before.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81, and the launch
  record above each saved report says SURVEY 83: that is Test 81's and
  83's text. The saved report itself says TEST 91, or TEST 89 for the
  control.
- Background loading reads "On - New (X)" for Toy Commander although
  its own CD music file runs: that is intended.
- KUI/updater-startup.txt and similar startup files can be old: a cold
  boot of the card does not rewrite them.

IF SOMETHING GOES WRONG
- Diagnostics names another build, or Background loading turns Off
  when you set CD music On: that is not this K-UI. Power off, copy
  the archive's KUI/boot.kui and KUI/runtime.kui again, cold boot.
- "The CD music reader file is missing or unreadable on this card":
  check the name and folder of KUI/apps/games/retail-native-cdda.kui
  and copy it again.
- "This CD music reader has no virtual VMU" during steps 6 to 16:
  set "Use virtual VMU" Off in VMU tools and launch again.
- Any other refusal for Mr. Driller, ChuChu Rocket, KOF or Tetsuman:
  photograph Diagnostics, press Start then A to save a report, and go
  on with the next game.
- The launch screen says SURVEY OFF instead of SURVEY ON, or a SURVEY
  line appears on Toy Commander's or step 20's launch: photograph that
  screen, play on, save the report if the pages appear, keep the
  timing file, and say so in your list.
- SAVE FAILED on the report pages: photograph both pages and go on.
- A hang, a crash or silence: if the game still reacts, save the
  report first. Power off, and launch that game once with CD music
  Off. Note both in your list.

GOING BACK
Copy your own KUI/boot.kui and KUI/runtime.kui back over the card's.
The CD music reader file may stay: your old K-UI never opens it. Your
old K-UI refuses a game saved with Background loading New (X) and CD
music On until you set CD music Off for it; then set Background
loading New again.

FILES IN THIS ARCHIVE
KUI/boot.kui
KUI/runtime.kui
  Replaced, identical to each other. K-UI 3.0 RC1, build 8e1161da2808,
  payload CRC32 5A44A8E5, 3,847,644 bytes.
KUI/apps/games/retail-native-cdda.kui
  Added. The CD music reader, Test 91, build 8e1161da2808, payload CRC32
  1FCFE6A1, 348,716 bytes. Its saved report says TEST 91.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes of text, ID
  29337F0440ADA392810638DD72F89E19.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Only for the first launch (steps 2 to 10). Test 89's delivered file,
  build d4d5871818df, payload CRC32 2C7E0D17, 325,092 bytes. It has no
  VGA fix.
INVENTORY.json
  The files above with their full hashes, and what stays on the card.

Nothing else is in this archive. Your reader for CD music Off, every
other reader, your games, saves and settings are retained. No updater
package, game data or save data is included.

These files passed their host and linked checks; the K-UI change was
read by independent reviewers. They have not run on a console.

SHA256SUMS.txt verifies every file in this archive.
