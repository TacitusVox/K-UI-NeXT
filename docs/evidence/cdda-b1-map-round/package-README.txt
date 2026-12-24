CD music: the B1 RAM-map round (13 discs, CD music Off)
New standalone reader 51494846b661 (the Speed Devils map build)

FIRST, BEFORE ANYTHING ELSE
This round goes on top of the combined round's K-UI. Install that
ZIP first (KUI-CD-Music-Combined-19DEC2026-1258-CST-3b9385f0698b).
After copying (step 3 below), cold boot and check the Diagnostics
top line as you always do. It should read:
   Running K-UI 3.0 RC1 SD runtime build 3b9385f0698b
If it names another build, stop and tell me which before running
anything. No photo is needed.

WHAT THIS ROUND IS
Nothing here has run on a console in this form. Host checks only.
These 13 discs cannot run with CD music On today: the CD music
reader needs a home for its memory lease, and in these games the
usual place is taken. To pick a safe home, I need to know which
memory each game never writes. This round measures that.
The test reader is the one Speed Devils used on 7 December. Before
the game starts, it fills free memory with a pattern. When the
reader stops, it shows which 128 KiB pages the game wrote (the RAM
row). The game itself runs as it does now with CD music Off.

What changes:
1. KUI/apps/games/retail-native-standalone.kui only: the map build
   51494846b661 for this test (yours now is 116aa23527c4). Its stop page
   has no FN CMD and LBA COUNT DEST rows (your choice on 7 Dec).
2. Nothing else. K-UI stays 3b9385f0698b. No menu, start-up or updater
   change. The CD music reader and the other readers stay.

No control game this round. Only the standalone file changes, and
only for these runs. The map build is the one Speed Devils already
used. Your K-UI's own checks admit it as they admit your reader.

WHAT I NEED BACK, IN THIS ORDER
1. KUI/apps/games/launch-timing.txt from the card, as it is.
   Send this one first: it names the K-UI that ran each launch.
2. For each game: a photo of the whole stop page (GD STOP at the
   top, with its RAM row), sharp enough to read every character.
   Or: no page within about 30 seconds.
3. One line per game: did the stage show the RAM MAP line, and what
   did you play (modes, tracks, levels, a save and load).
4. If K-UI refuses a game: the refusal text exactly as the page
   shows it. Then on the Diagnostics page press Y to save the log,
   and send me that diagnostics.txt.

SETTINGS (every launch)
   Games, Options, Background loading: On - New (X)
   Games, Options, CD music: Off
   Games, Options, RAM patches: Off
   VMU tools, "Use virtual VMU": Off
If a game saves, put a real VMU in controller port A before you
launch it.

THE STEPS
 1. Power off. Put the card in the computer.
 2. Backup: copy KUI/apps/games/retail-native-standalone.kui from
    the card to a folder on the computer. It should be 74,476
    bytes. (This ZIP's CONTROL folder holds the same file.)
 3. Copy KUI/apps/games/retail-native-standalone.kui from this ZIP
    over the one on the card. Nothing else: not boot.kui, not
    runtime.kui. Do not copy the CONTROL folder to the card.
 4. Card check, still on the computer. These must be on the card
    with exactly these sizes (bytes):
       KUI/boot.kui                                 4,034,844
       KUI/runtime.kui                              4,034,844
       KUI/apps/games/retail-native-standalone.kui     74,192
    If a size differs, copy again before going on.
 5. Cold boot from the K-UI CD. Diagnostics, top line names build
    3b9385f0698b.
 6. The runs, one launch each, cold boot before each, with the
    settings above. For each game:
    a. Before the game, the stage screen must show
          RAM MAP TEST - FREE PAGES MARKED
       Without that line it is not a map run: stop and note it.
    b. Play about 10 to 15 minutes. Cover what the disc offers:
       the intro, the menus, each main mode once, the biggest
       track, level or match you can reach, and a save and load
       if the game has them.
    c. Start a load (a race, a level, a match). While it loads,
       take the SD card out.
    d. The reader should show GD STOP with a RAM row (and a LOW
       row; it is not used this round). Photograph the whole
       page. If nothing shows within about 30 seconds, note that.
    e. Power off. Put the card back.
    Do not end a game with a soft reset (A+B+X+Y+Start). The Tokyo
    Xtreme Racer games may restart in place, and then no page
    shows. Always end with the card pull and a power off.
 7. The games. Title, region, product and version, program CRC-32.
    Needed:
    1  Shutokou Battle (J, T30801M V1.007, 7B126775)
    2  Tokyo Xtreme Racer (US, T40202N V1.001, F129E73B)
    3  Deep Fighter (PAL, T17704D 05 V1.002, A0CB8AAD)
    4  Deep Fighter (US, T17705N V1.002, B30FAF5A)
    5  TrickStyle (PAL, T-8101D-50 V1.010, D5AAE6AC)
    6  TrickStyle (US, T-8102N V1.000, F62E4CAC)
    7  Test Drive V-Rally (US, T15110N V1.001, 4F65A454)
    8  V-Rally 2 Expert Edition (PAL, T15105D 50 V0.002,
       9AD00B70)
    9  Fire Pro Wrestling D (J, T18805M V1.002, BA71A856)
    Optional (each would otherwise borrow a sibling's map):
   10  Tokyo Highway Challenge (PAL, T40201D 50 V1.001, B74B25AB)
   11  Deep Fighter (PAL, T17704D 09 V1.002, 6244609A)
   12  Deep Fighter (PAL, T17704D 18 V1.001, 2C76F727)
   13  Virtual-On Oratorio Tangram (J, HDR-0040 V1.012, BB79F8CE)
    Skip any disc you do not have.
    Virtual-On has 58 tracks. If its data tracks are in more than
    6 pieces on the card, K-UI refuses it with "Background map
    exceeds 64 slots". Note the text and go on.
 8. After the last game, restore your reader: copy
    CONTROL/KUI/apps/games/retail-native-standalone.kui from this
    ZIP (or your backup from step 2) to KUI/apps/games/ on the card.
    It must be 74,476 bytes again. Do this before playing other
    games.

HOW THE RESULT IS READ
For each game I decode the RAM row and look for runs of pages the
game never wrote, outside the reader's own pages (8CE00000 to
8CF00000) and not at the very top of memory.
- 4 or more free pages in a row: that game gets a home for the CD
  music reader's lease there, with a spare page below as a guard.
- Exactly 3: it fits with no guard page. You decide.
- 2: only a smaller lease would fit. Later, if at all.
- Fewer, or no page shown: no home from this run. CD music stays
  Off for that game.
The map keeps the deepest use of the whole session, so a scene you
did not play may use more. That is why the play list is broad.

THE FILES
  KUI/apps/games/retail-native-standalone.kui
      the map build 51494846b661, 74,192 bytes, CRC 1ECE2350
  CONTROL/KUI/apps/games/retail-native-standalone.kui
      your reader now (116aa23527c4), 74,476 bytes, CRC BECA2782
  INVENTORY.json, SHA256SUMS.txt
