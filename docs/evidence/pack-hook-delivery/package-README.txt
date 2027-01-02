K-UI 3a1d5ff7043f: PACK DISCS, STEP A (THE HAND-OVER TEST)
Prepared 31 December 2026, 22:34 CST.
Not run on a console; PC checks only.

WHAT THIS IS
  Quake III and Generator are pack discs: a small launcher starts
  the next program through a transfer file. This K-UI gives the
  launcher a copy of that file with a short test of ours in it, and
  the test checks that it runs and can read the disc there. That is
  what a full reader inside these games will need. It does not make
  them faster yet. Your game images are not changed: the copy is in
  a small file of K-UI's own, pack-hook-session.bin.

COPY
  First save your own KUI/apps/games/retail-physical.kui on the PC
  if it is not the one from a K-UI release.
  Copy the KUI folder inside 1-COPY onto the card and let it merge.
  Start the console cold from the boot disc (power on, not Restart
  K-UI).

CONFIRM
  Diagnostics, first line: build 3a1d5ff7043f.

SETTINGS, FOR EACH OF THE THREE GAMES
  Games, Options:
    Background loading: Off
    CD music: Off (it may start On; look just before each launch)
    RAM patches: Off
  VMU tools, "Use virtual VMU": Off

PART 1: STOP MODE (the card as copied)
  1. Quake III Arena (US)  MK-51061  1ST_READ.BIN 1D36993F
     Expected: instead of the game, a page "GD STOP".
  2. Power off and on. Dreamcast Generator, the disc you ran on
     11 December. Go on until it starts something.
     Expected: the same page.
  Take one photo of each page, or write down its LAST row, three
  numbers. A good page has 8CFD0020 as the first of the three.
  If a game simply starts with no page, say so and go on.

PART 2: PASS MODE
  In K-UI's File Manager, or on the PC, delete this one file:
    KUI/apps/games/pack-hook-stop.txt
  3. The King of Fighters, the disc you ran on 11 December.
     Expected: as always. It is the one control: an ordinary game
     on the same reader and the new K-UI.
  4. Quake III Arena, into a match. Expected: it plays as on 11
     December, slow moments included. The screen may turn green for
     about half a second each time a program starts.
  5. Dreamcast Generator, start a game. Expected: the same.
  If a red or green screen stays, or it hangs, tell me where.

BRING BACK
  The two photos (or rows), one line on each game, whether you saw
  green, and these two files, copied right after step 5:
    KUI/apps/games/last-launch-a.txt
    KUI/apps/games/last-launch-b.txt

AFTERWARDS
  Copy the KUI folder inside 2-AFTER onto the card: it puts back
  the usual retail-physical.kui. Use your own saved file instead if
  you saved one. Then delete KUI/apps/games/pack-hook-pass.txt (and
  pack-hook-stop.txt if it is still there).
  You can keep this K-UI: with neither file on the card it does
  nothing new, and it holds everything of fd3df5a0f801.

IF THE REPORT SAYS "cannot write the hook file"
  Delete KUI/apps/games/pack-hook-session.bin and launch again.
  K-UI makes that file itself.

TO GO BACK
  Copy the KUI folder inside 3-BACK: K-UI 3.0 RC2 (a41ab75b56b9).
  For fd3df5a0f801 use the ZIP of 28 December.

SIZE OF K-UI
  RC2 a41ab75b56b9: 4,134,440 bytes. This one: 4,144,584
  bytes (+10144 bytes).

NOT IN THIS ZIP
  Other readers, banks, settings, cards, saves, games. No update
  package. Every other file on the card is left as it is.
