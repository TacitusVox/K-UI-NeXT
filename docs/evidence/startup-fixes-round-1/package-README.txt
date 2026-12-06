K-UI start-up fixes, round 1: six readers, build 6df3ccca1988

WHAT I NEED BACK (send these first)
1. A photo of the Diagnostics page's first line (READ THIS FIRST).
2. For Kanon and Monaco on each route: a photo or short video of the
   reader's screen before the game starts. It shows the two new lines.
3. KUI/apps/games/launch-timing.txt from the card, as it is, after
   the launches.
4. A word per launch: plays, exits, restarts, black screen, and so on.

READ THIS FIRST
Cold boot: power the console off and on (not Restart K-UI, which can
pick a saved bank), start from the K-UI CD, open Diagnostics on the
Home screen and press UP until the top line. It must read:
  Running K-UI 3.0 RC1 SD runtime build f178e0bc09d5
If it says anything else, stop and tell me. K-UI does not change in
this round.

WHAT TO COPY
The six files in KUI/apps/games/ over the ones on your card:
  retail-native-dual.kui
  retail-native-dual-a1.kui
  retail-physical.kui
  retail-native-standalone.kui
  zso-boot.kui
  lzo-boot.kui
Nothing else. Do not touch boot.kui, runtime.kui,
retail-native-cdda.kui (the CD music reader stays b3fd7835b486),
retail-boot.kui, banks or settings. Then power off and on and start
from the K-UI CD.

HOW TO RUN IT
CD music Off for every launch. Your usual TV cable. The games:
  Kanon, T20105M, V1.005
  Monaco Grand Prix Racing Simulation 2 On-line, T-45006D50, V1.002 (PAL)
  Giga Wing, T7008D 50, V1.000 (PAL)
  Toy Commander, MK-5102050, V1.021 (PAL)

1. Background loading Off, Virtual VMU Off (retail-physical):
   Kanon, Monaco, Giga Wing, Toy Commander.
2. Background loading "On - New (X)", Virtual VMU On (retail-native-dual):
   Kanon, Monaco, Giga Wing, Toy Commander. In Toy Commander open its
   load menu (your save should be listed), then soft-reset back to K-UI.
3. The same, with Toy Commander's Virtual VMU card set to A1
   (retail-native-dual-a1): Toy Commander, save listed, soft reset.
4. Background loading "On - New (X)", Virtual VMU Off: Kanon, Monaco
   (the dual reader, or the standalone when K-UI's log says so).
5. If you have any .zso or .lzo image on the card: one launch of each.

About 15 launches. On every launch the reader's screen should show
  LEFTOVER CLEARED BEGIN END VB
with three numbers under or beside it. On Monaco and Giga Wing it
should also show
  PAL 60 HZ ON TV: T-45006D50   (or T7008D  50)
The screen's BUILD line still shows the build of the reader's game-time
code (f8807cb16561, 9e3295bcfaec or e5af01888606): that code is the
same bytes as before. The new files are told apart by the LEFTOVER
line and by their CRC in launch-timing.txt (FILES below).

If you see
  LEFTOVER CLEAR BOUNDS FAILED
photograph it with its number and stop that route.

WHAT TO EXPECT
- Kanon: plays on every route (the clear fixed it in the CD music
  reader).
- Monaco and Giga Wing: start at 60 Hz with a centred picture, no 50/60
  question.
- Monaco on route 2 (virtual card) may still restart: its start-up
  writes over the part of these readers that runs at the game's first
  memory call. The CD music reader needed a separate "put-back" for
  that; these readers do not have it yet. If it restarts, say so; that
  is the next round.
- Toy Commander: plays as before, save listed.
- Each launch is about 0.17 s longer before the bootstrap screen.

WHAT THIS ROUND IS
Main's VGA builds of these six readers with two changes in their
start-up stage only, the same code the CD music reader runs:
- the leftover clear: the memory K-UI leaves between the game's program
  and the reader is zeroed before the game starts;
- the TV 60 Hz list: Giga Wing PAL and Monaco PAL take their own 60 Hz
  path on a TV cable with an NTSC console.
The code that runs during play, the virtual card's worker and their
tables are the same bytes as Main's VGA builds.

GOING BACK
CONTROL/KUI/apps/games/ holds Main's VGA builds of the same six files,
the readers without the two fixes. Copy them the same way. If a game
that worked before fails, copy the CONTROL file for that route back and
run the same game again.

FILES
KUI/apps/games/retail-native-dual.kui   314,852 bytes, build 6df3ccca1988, CRC 5E63D0B4
  CONTROL: 313,696 bytes, build 5032d31d211d, CRC 7874CE5D
KUI/apps/games/retail-native-dual-a1.kui   314,884 bytes, build 6df3ccca1988, CRC 5CFA2FAE
  CONTROL: 313,728 bytes, build 5032d31d211d, CRC 3BDAE0A6
KUI/apps/games/retail-physical.kui   102,252 bytes, build 6df3ccca1988, CRC 2582796C
  CONTROL: 101,072 bytes, build 5032d31d211d, CRC E6EC7B4D
KUI/apps/games/retail-native-standalone.kui   73,988 bytes, build 6df3ccca1988, CRC D2C26361
  CONTROL: 72,848 bytes, build 5032d31d211d, CRC C3E5A00E
KUI/apps/games/zso-boot.kui   63,484 bytes, build 6df3ccca1988, CRC 953B2817
  CONTROL: 62,240 bytes, build 5032d31d211d, CRC 916ECAD0
KUI/apps/games/lzo-boot.kui   64,256 bytes, build 6df3ccca1988, CRC 44177BB7
  CONTROL: 63,012 bytes, build 5032d31d211d, CRC 02FEBD3D
INVENTORY.json lists every file with its full hash, build, CRC, parent
and source; SHA256SUMS.txt has every file's hash.
