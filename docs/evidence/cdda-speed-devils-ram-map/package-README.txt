K-UI Speed Devils: the RAM map with a LOW row -
New standalone reader 51494846b661 (a test build)

WHAT I NEED BACK
1. A photo of the Diagnostics page's first line (READ THIS FIRST).
2. Did the stage screen show RAM MAP TEST - FREE PAGES MARKED before
   the game started?
3. Which races you ran, each to its end (track, mode, players).
4. After the SD card came out and a race was started: a photo of the
   whole reader page, with its RAM and LOW rows. Or: no page within
   about 30 seconds.
No report file and no times this round.

WHAT THIS ROUND IS
With CD music Off, Speed Devils races load. With CD music On, its
reader keeps a lease of memory at the bottom of the game's own memory
pool, and a race needs more of that pool than is left. To fix that
without guessing, I need to know how deep a race reaches into the
pool. This test measures it. It changes nothing for the game: it only
looks at memory afterwards.

How: before the game starts, this reader fills free memory with a
pattern. At the end it checks which parts the game wrote, and shows
two rows of numbers:
- RAM: the whole memory, in 128 KiB pieces;
- LOW: the bottom 1 MiB of the game's pool, in 8 KiB pieces.

Speed Devils only shows a reader page when a disc read fails, so the
run ends by taking the SD card out (step 6). The reader never writes
to the card while a game runs, so nothing is cut off. This has not
been tried on a console: if no page appears, the run has no rows.

What changes:
1. The New standalone reader, build 51494846b661 (yours shows
   e5af01888606 on its pages). It is the same reader with the map
   added. To make room for LOW, its stop page no longer shows the
   FN CMD and LBA COUNT DEST rows (your choice).
2. Nothing else. K-UI stays 945f4e0a836c. No menu, start-up or updater
   change. The CD music reader is not touched: CD music is Off.

READ THIS FIRST
- Cold boot: power the console off and on (not Restart K-UI), start
  from the K-UI CD, open Diagnostics on the Home screen and press UP
  until the top line. It must read:
    Running K-UI 3.0 RC1 SD runtime build 945f4e0a836c
  If it names another build, stop and tell me.
- Cold boot the K-UI CD every time (never Restart K-UI from the menu:
  that can start an older K-UI saved on the card).
- Virtual VMU is Off for this run. If the game saves, put a real VMU
  in controller port A BEFORE you launch.

WHAT TO DO
A. On the computer
 1. Copy KUI/apps/games/retail-native-standalone.kui from this
    archive over the one on your card. Nothing else: not boot.kui,
    not runtime.kui. The CONTROL folder holds a file with the SAME
    NAME (the reader you have now). Keep CONTROL on your computer;
    copy it back after the run (step 9).

B. On the console
 2. Cold boot. Diagnostics, top line: build 945f4e0a836c (as above).
    Photograph it.
 3. VMU tools: "Use virtual VMU" Off.
 4. Speed Devils, US (T-17702N). In Games, Options:
       Background loading: On - New (X)
       CD music: Off
    Launch it. Before the game, the stage screen must show
       RAM MAP TEST - FREE PAGES MARKED
    Without that line it is not a map run: stop and tell me.
 5. Watch the intro to its end, visit the menus, then race, each race
    to its end:
    - Canada 1, 2 and 3 (the tracks with the most data);
    - then Nevada and Atkey;
    - reverse mode and two players, if the game offers them.
 6. Back at the menu after the last race, take the SD card out. Then
    start a race.
 7. The reader should show a page (GD STOP or RET at the top) with
    two rows, RAM and LOW, each with four groups of eight characters.
    Photograph the whole page, sharp enough to read every character.
    If nothing appears within about 30 seconds, note that.
 8. Power off. Put the SD card back.
 9. On the computer: copy CONTROL/KUI/apps/games/
    retail-native-standalone.kui back to KUI/apps/games/ on the card
    before playing other games. VMU tools: "Use virtual VMU" On again.

One session is enough. A second one, with other races, makes the
answer firmer; it is up to you.

THE FILES
  KUI/apps/games/retail-native-standalone.kui
      the map build 51494846b661, 74,192 bytes, CRC 1ECE2350
  CONTROL/KUI/apps/games/retail-native-standalone.kui
      your reader now (e5af01888606 on screen), 73,988 bytes,
      CRC D2C26361
  INVENTORY.json, SHA256SUMS.txt
