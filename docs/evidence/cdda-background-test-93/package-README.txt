K-UI Test 93 - the CD music reader: music under Toy Commander's sound driver

WHAT TEST 92 SHOWED (your report file of 29 November)
- Nothing you heard or saw changed, as expected. The new rule acted
  only a few times, and launch times matched Test 91's.
- The control's one-off stop (Test 91's file, Mr. Driller's "Loading"
  screen) is recorded. The reader shows that stop page when it gives
  up on a read; a later file will say which read and why.

WHAT TEST 93 CHANGES
Only the CD music reader file. This round does not replace your K-UI.
Until now the reader played CD music only under two families of sound
driver (MANATEE and NAMIHEI: Mr. Driller, KOF, Tetsuman, ChuChu). With
Test 93 it also plays it under AUDIO64, the driver of Toy Commander,
Toy Racer, Shadowman and a few other games. It plays the music on the
two sound channels AUDIO64 leaves free, from a buffer in sound memory
the driver never uses.

When the game stops all its sounds (a pause, a new level, a movie),
AUDIO64 also stops the music's two channels. The reader then starts
the music again at the point the CD has reached: you may hear a short
break, a fraction of a second.

Use your PAL (European) Toy Commander. K-UI still gives your US Toy
Commander its own CD music file (unchanged), so the US copy does not
use this reader yet. That comes once this round works.

For Mr. Driller and the other games nothing should change. Their saved
report loses one number (TB, an old measurement).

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
- Toy Commander saves to a real VMU here (Virtual VMU is Off). Put a
  VMU in controller port A BEFORE you launch (never plug or unplug a
  VMU while a game runs).
- Keep a short list as you go: for each launch, in order, the game,
  which file was on the card (the control or this archive's), and
  anything you saw or heard.

WHAT TO DO (about an hour, two trips to the computer)

A. On the computer (trip 1)
 1. Copy this archive's KUI/SURVEY/STREAM.TXT over the card's.
 2. Copy CONTROL/KUI/apps/games/retail-native-cdda.kui over the card's
    KUI/apps/games/retail-native-cdda.kui. It is Test 92's file (the
    one you have now); copying it makes sure. The first launch is the
    control.

B. On the console
 3. Cold boot. Diagnostics, top line: build 8e1161da2808 as above.
 4. VMU tools: set "Use virtual VMU" to Off.
 5. Home, File Manager. At the card's top folder (the path reads /),
    press Y (New folder), type T93 with A on the keys, and press Start.
 6. Games, your PAL Toy Commander, Options:
       Background loading: On - New (X)
       CD music: On
 7. Launch. Play about three minutes: the opening movie, the menus and
    the start of the first mission. There is no CD music with this
    file: that is expected (Test 92's file does not know AUDIO64).
    Note how smooth the movie and the play are. Then save the report:
    controller in port A, both triggers and A+B+X+Y for about three
    seconds. The two report pages say REPORT SAVED TO SD. Press Start:
    the console restarts into K-UI.
 8. Keep the timing file as in Test 92: File Manager, KUI, apps, games,
    launch-timing.txt, X (Actions), "Copy to another folder", B until
    the path reads /, open T93, Y (Copy here), A (Copy).
 9. Power off.

C. On the computer (trip 2)
10. Copy this archive's KUI/apps/games/retail-native-cdda.kui over the
    card's (the control file goes away).

D. On the console
11. PAL Toy Commander, the same options, VMU in port A. Play 20 to 30
    minutes: the title screen, the opening movie, the menus and at
    least two missions. Pause the game once or twice for a few
    seconds. Save to the VMU once, and load once if the game offers
    it. Listen to the music the whole time (see below). Then save the
    report while music plays, press Start, and keep the timing file
    (step 8).
12. PAL Toy Commander again at once, about two minutes: report, Start,
    timing file.
13. If you have Toy Racer (or else Shadowman), as a GDI with its audio
    tracks: Background loading On - New (X), CD music On. About five
    minutes where the music plays: report, Start, timing file. Toy
    Racer carries two sound drivers; the report shows which one ran.
14. Mr. Driller, as in Test 92 (Background loading On - New (X), CD
    music On): about three minutes, report, Start, timing file.
15. PAL Toy Commander, Options, Advanced, Check executable. When it
    says "Executable preparation passed. The game was not started.",
    open Diagnostics and photograph the newest lines: one reads
       CD music reader 77d257cadb52 CRC32 F6D22CE8 ...
    (the control's would say cca6e3320613 CRC32 4D1EE58B).
16. Back to normal play: VMU tools, "Use virtual VMU": On, and for each
    game you play normally, CD music Off.

E. What to send
17. KUI/SURVEY/STREAM.TXT, as it is.
18. The T93 folder (the timing files).
19. KUI/apps/games/last-launch-a.txt and last-launch-b.txt.
20. Your photos and your list.

WHAT TO LISTEN FOR IN TOY COMMANDER
- Does the music play from the title screen on, and through the
  missions?
- At a pause, a new mission or a movie: is there a break in the music,
  about how long, and does the music come back each time?
- Clicks, crackles, repeats or a wrong speed in the music, above all
  after several minutes in one piece of music.
- The game's own sounds and voices: are they all there, as before?
- The movies and the play: as smooth as with the control?
- Saving and loading on the VMU.
If the music stops for good, note what had just happened, and save the
report soon after.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 93, or TEST 92 for the control.
- Diagnostics says "CD music reader: music plays with MANATEE or
  NAMIHEI drivers only". That K-UI text is older than this file.
- No CD music in Toy Commander with the control file (step 7).
- A short break in the music when the game stops all its sounds.
- With Virtual VMU On, K-UI refuses a game whose CD music is On and
  names the setting (as in Tests 91 and 92).

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- A refusal for one of the games: photograph Diagnostics, press Start
  then A to save a report, and go on with the next game.
- SAVE FAILED on the report pages: photograph both pages and go on.
- A stop page like Test 91's control: photograph it and note what
  you did just before (as you did last time).
- A hang, a crash or silence: if the game still reacts, save the
  report first. Power off, copy the CONTROL file back, launch that
  game once more the same way, and note both in your list.

GOING BACK
Copy CONTROL/KUI/apps/games/retail-native-cdda.kui (Test 92's file)
over the card's.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-cdda.kui
  Replaced. The CD music reader, Test 93, build 77d257cadb52, payload
  CRC32 F6D22CE8, 349,228 bytes. Its saved report says TEST 93.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  17EA55612810BC35A0B0564F9B8745CF.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  For the first launch only (steps 2 to 10), and for going back.
  Test 92's delivered file, build cca6e3320613, payload CRC32 4D1EE58B,
  349,068 bytes.
INVENTORY.json
  The files above with their full hashes, and what stays on the card.

Nothing else is in this archive: no K-UI, no other reader, no updater
package, game data or save data. Your K-UI, readers, games, saves and
settings are retained.

This file passed its host and linked checks. It has not run on a
console.

SHA256SUMS.txt verifies every file in this archive.
