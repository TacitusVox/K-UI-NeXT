K-UI Freestyle Scooter (PAL): keep the readers' low area
Seven readers, build 116aa23527c4. No K-UI change.

WHAT I NEED BACK
1. For each Freestyle launch: did the reader's screen show
     LOW AREA KEPT: T40214D 50
   (or LOW AREA KEPT: NOT APPLIED - T40214D 50), and what happened:
   title, menu, a run, a restart (when), a black screen, a page.
2. The picture on each Freestyle launch: 50 or 60 Hz if you can tell,
   and on route 3 whether the game's music played.
3. A word on each control game: plays as before, or not.
4. KUI/apps/games/launch-timing.txt from the card, as it is, after
   the launches.

READ THIS FIRST
Cold boot from the K-UI CD (never Restart K-UI from the menu: it can
start an older K-UI saved on the card). Check the Diagnostics page's
first line as you always do. It should name build 2ef39f4e2f3c:
  Running K-UI 3.0 RC1 SD runtime build 2ef39f4e2f3c
If it names another build, stop and tell me which. K-UI does not
change in this round.

WHAT TO COPY
The seven files in this archive's KUI/apps/games/ over the ones on
your card:
  retail-physical.kui
  retail-native-standalone.kui
  retail-native-dual.kui
  retail-native-dual-a1.kui
  zso-boot.kui
  lzo-boot.kui
  retail-native-cdda.kui   (the CD music reader)
Nothing else. Do not touch boot.kui, runtime.kui, retail-boot.kui,
banks, settings or STREAM.TXT. Keep the CONTROL folder on your
computer.

About the standalone: on 7 December the Speed Devils map build
(51494846b661) replaced retail-native-standalone.kui for one test.
If it is still on your card, this new file replaces it too. The new
one is built on the start-up fixes round's standalone (848e0346084c),
not on the Speed Devils one.

HOW TO RUN IT
Virtual VMU Off for every launch. Your usual TV and cable. Freestyle
Scooter (PAL, T40214D 50, V1.000), first launch on each route:

  1. Background loading Off, CD music Off (retail-physical).
  2. Background loading "On - New (X)", CD music Off (the dual or
     the standalone reader; K-UI picks).
  3. Background loading "On - New (X)", CD music On (the CD music
     reader).

On each launch the reader's screen should show
  LOW AREA KEPT: T40214D 50
before the game starts. Then play: title, menu, one run.

A control on each route, first launch only, after the Freestyle
launch on that route:
  routes 1 and 2: Kanon (it played on both in the start-up fixes
  round);
  route 3: Ms. Pac-Man Maze Madness (US) (it played with music in
  the last round).
A control shows no LOW AREA KEPT line and should play as before.

WHAT TO EXPECT
- Freestyle: the game no longer clears the memory where the reader
  lives, so it should not restart at its first disc read after the
  title. Whether anything else stops it under K-UI is not known yet:
  this run answers that.
- The picture: on your US console the game picks 60 Hz from the
  console's region. Whether this PAL program runs well that way is
  not known.
- Every other game: the readers are the same as before apart from
  this list, so nothing else should change.

WHAT THIS ROUND IS
The reader's start-up stage now knows this one program. When it sees
it (exact name, version, region, size and checksum), it checks one
instruction and turns it off before the game starts: the call that
would wipe 16,128 bytes at 8C004100-8C007FFF, where every reader keeps
its running code. If any check fails it changes nothing and shows the
NOT APPLIED line. The code that runs during play, the virtual card's
worker and their tables are the same bytes as before (only the build
label inside them differs, in the CD music reader).

Not covered: Standard with Virtual VMU On (retail-boot) and GD Play
have no such list; Freestyle still restarts there.

GOING BACK
CONTROL/KUI/apps/games/ holds the seven files these replace: the
start-up fixes round's six readers (build 6df3ccca1988) and the CD
music reader 36d3b303a1cd. Copy them the same way. If a game that
worked before fails, copy the CONTROL file for that route back and
run the same game again.

FILES
KUI/apps/games/retail-physical.kui   102,716 bytes, build 116aa23527c4, CRC EDCD8F83
  CONTROL: 102,252 bytes, build 6df3ccca1988, CRC 2582796C
KUI/apps/games/retail-native-standalone.kui   74,476 bytes, build 116aa23527c4, CRC BECA2782
  CONTROL: 73,988 bytes, build 6df3ccca1988, CRC D2C26361
KUI/apps/games/retail-native-dual.kui   315,348 bytes, build 116aa23527c4, CRC 09526B2C
  CONTROL: 314,852 bytes, build 6df3ccca1988, CRC 5E63D0B4
KUI/apps/games/retail-native-dual-a1.kui   315,380 bytes, build 116aa23527c4, CRC 204979BB
  CONTROL: 314,884 bytes, build 6df3ccca1988, CRC 5CFA2FAE
KUI/apps/games/zso-boot.kui   63,964 bytes, build 116aa23527c4, CRC F4D40562
  CONTROL: 63,484 bytes, build 6df3ccca1988, CRC 953B2817
KUI/apps/games/lzo-boot.kui   64,736 bytes, build 116aa23527c4, CRC 77E1ADE5
  CONTROL: 64,256 bytes, build 6df3ccca1988, CRC 44177BB7
KUI/apps/games/retail-native-cdda.kui   363,232 bytes, build 116aa23527c4, CRC CFA8F7E1
  CONTROL: 362,864 bytes, build 36d3b303a1cd, CRC AD1D95F1
INVENTORY.json lists every file with its full hash, build, CRC and
what it replaces; SHA256SUMS.txt has every file's hash.
