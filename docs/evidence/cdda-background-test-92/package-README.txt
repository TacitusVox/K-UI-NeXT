K-UI Test 92 - the CD music reader: closing a card read that stands open

WHAT TEST 91 SHOWED (your report file of 29 November)
- K-UI started the CD music reader with Background loading New (X),
  and Mr. Driller, KOF and Tetsuman played their music.
- The card repaired about 6% of its blocks, as in Test 89 (the
  control): Test 90's doubling came from its extra timer measurement,
  which Test 91 had removed.
- Toy Commander kept its own CD music file, which is the slow one for
  videos and play. It moves to the CD music reader once that reader
  plays its sound driver (AUDIO64), after this round and the next two.

WHAT TEST 92 CHANGES
Only the CD music reader file. This round does not replace your K-UI.
The CD music reader reads ahead of the game. When the game pauses its
reading for a while, the reader's read-ahead fills and, until now, its
read stood open on the card for as long as the game did not read
elsewhere: the card stayed inside its read command, and the reader
kept one of the console's transfer channels and one of its timers.
With Test 92, a read-ahead that has stood full for half a second is
closed and its channel and timer are given back. What it has already
read stays: the game's next read in the same place is still served
from it, and the card opens a new read where it left off.

Nothing you hear or see should change. The saved report gains one
number, SS, on its "SD BLK PIO OVR CRC DECL" line: how many times this
happened.

READ THIS FIRST
- BEFORE YOU COPY ANYTHING: cold boot your card as it is now, open
  Diagnostics on the Home screen and press UP until the top line. It
  must read
     Running K-UI 3.0 RC1 SD runtime build 8e1161da2808
  (Test 91's K-UI). With any other build, stop and tell me: this file
  needs that K-UI.
- Check that the card's KUI/apps/games/retail-native-dual.kui is your
  own reader: 290,104 bytes, or 313,696 bytes if you installed Main's
  VGA reader. If it is 325,092 or 348,876 bytes, a test file is still
  there: put your own back first (ask me if you no longer have it).
- Cold boot the K-UI CD every time (never Restart K-UI from the menu).
- Same TV and cable as before. If you use VGA, say so.
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots (ID
  below). Copy it over the old one as it is: do not open and save it
  in an editor. You have sent me the old one already.
- Keep a short list as you go: for each launch, in order, the game,
  which file was on the card (the control or this archive's), and
  anything you saw or heard.

WHAT TO DO (about 40 minutes, two trips to the computer)

A. On the computer (trip 1)
 1. Copy this archive's KUI/SURVEY/STREAM.TXT over the card's.
 2. Copy CONTROL/KUI/apps/games/retail-native-cdda.kui over the card's
    KUI/apps/games/retail-native-cdda.kui. It is Test 91's own file
    (the one you have now): the first launch is the control.

B. On the console
 3. Cold boot. Diagnostics, top line: build 8e1161da2808 as above.
 4. VMU tools: set "Use virtual VMU" to Off.
 5. Home, File Manager. At the card's top folder (the path reads /),
    press Y (New folder), type T92 with A on the keys, and press Start.
 6. Games, Mr. Driller, Options:
       Background loading: On - New (X)
       CD music: On  (Test 91's last step set it Off)
 7. Launch. Play about three minutes where the music plays, and
    remember which part you played. Then save the report while music
    plays: controller in port A, both triggers and A+B+X+Y for about
    three seconds. The two report pages say REPORT SAVED TO SD. Press
    Start: the console restarts into K-UI.
 8. Keep the timing file as in Test 91: File Manager, KUI, apps, games,
    launch-timing.txt, X (Actions), "Copy to another folder", B until
    the path reads /, open T92, Y (Copy here), A (Copy).
 9. Power off.

C. On the computer (trip 2)
10. Copy this archive's KUI/apps/games/retail-native-cdda.kui over the
    card's (the control file goes away).

D. On the console
11. Mr. Driller, the same options: the same part for about three
    minutes, report, Start, timing file (step 8).
12. Mr. Driller again at once, about one minute: report, Start, timing
    file.
13. King of Fighters Dream Match 1999 (Background loading On - New
    (X), CD music On, as you left it): about three minutes, report,
    Start, timing file.
14. Tetsuman Menkyokaiden: put its VMU in controller port A BEFORE you
    launch (never plug or unplug a VMU while a game runs). The same
    options. Play to a save and save once to the VMU. Report, Start,
    timing file.
15. If you have time: ChuChu Rocket, the same options, about three
    minutes, report, Start, timing file.
16. Mr. Driller, Options, Advanced, Check executable. When it says
    "Executable preparation passed. The game was not started.", open
    Diagnostics and photograph the newest lines: one reads
       CD music reader cca6e3320613 CRC32 4D1EE58B ...
    (the control's would say 8e1161da2808 CRC32 1FCFE6A1).
17. Back to normal play: VMU tools, "Use virtual VMU": On, and for each
    game you play normally, CD music Off.

E. What to send
18. KUI/SURVEY/STREAM.TXT, as it is.
19. The T92 folder (the timing files).
20. KUI/apps/games/last-launch-a.txt and last-launch-b.txt.
21. Your photos and your list.

WHAT TO LISTEN FOR
That nothing changed from Test 91: the music, the game's own sounds,
its speed and its saves.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 92, or TEST 91 for the control.
- With Virtual VMU On, K-UI refuses a game whose CD music is On and
  names the setting (as in Test 91).

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- A refusal for one of the games: photograph Diagnostics, press Start
  then A to save a report, and go on with the next game.
- SAVE FAILED on the report pages: photograph both pages and go on.
- A hang, a crash or silence: if the game still reacts, save the
  report first. Power off, copy the CONTROL file back, launch that
  game once more the same way, and note both in your list.

GOING BACK
Copy CONTROL/KUI/apps/games/retail-native-cdda.kui (Test 91's file)
over the card's.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-cdda.kui
  Replaced. The CD music reader, Test 92, build cca6e3320613, payload
  CRC32 4D1EE58B, 349,068 bytes. Its saved report says TEST 92.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  B92AE0ACFDCFD3D89D1FAE2375A296D9.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  For the first launch only (steps 2 to 10), and for going back.
  Test 91's delivered file, build 8e1161da2808, payload CRC32 1FCFE6A1,
  348,716 bytes.
INVENTORY.json
  The files above with their full hashes, and what stays on the card.

Nothing else is in this archive: no K-UI, no other reader, no updater
package, game data or save data. Your K-UI, readers, games, saves and
settings are retained.

This file passed its host and linked checks. It has not run on a
console.

SHA256SUMS.txt verifies every file in this archive.
