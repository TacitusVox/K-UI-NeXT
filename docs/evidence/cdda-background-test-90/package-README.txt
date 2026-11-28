K-UI Test 90 - CD music: how fast the sound chip's timers count

WHAT TEST 89 SHOWED (your report file of 28 November)
- Every game played its music as under Test 88. King of Fighters and
  Tetsuman Menkyokaiden now place the music's two sides where the game
  sets them.
- The sound chip has two timers that no sound driver of these games
  uses. Read from the console's side, both change, but every first
  reading was 00, and one of them did not behave like a steady count in
  King of Fighters and Tetsuman.
- Quake III Arena restarting the console was not this test: that
  game's start-up program copies the real game over the memory the
  background reader uses. It has been known since October, and I should
  not have suggested it. Leave it out.

WHAT TEST 90 CHANGES
Nothing you can hear. The music is exactly Test 89's.
In the report only: the console reads the chip's three timers twice
in every look at the music, with the console's own timer beside each
reading, and works out how fast each one counts. That tells me whether
one of them can keep time for the next kind of sound driver (AUDIO64:
MDK2, Toy Commander and many other games), which keeps no clock
of its own.
The report drops one row of Test 89's (why King of Fighters' stream
breaks, which Test 89 answered) to make room.
And, as you asked: the automatic VGA fix from K-UI's main line (your
work with the other chat) is merged in. With a VGA cable connected the
reader applies it to the 64 games of its list; King of Fighters Dream
Match 1999 (US) is one of them. The merge changed the start-up part of
the file and nothing else: the music and the timers' study are byte for
byte the same as without it.

READ THIS FIRST
- This is a TEST FILE, not an update. It goes in the place of
  KUI/apps/games/retail-native-dual.kui, where your card now has the
  Test 89 file. Your own file is the one you kept on your computer:
  put it back when you are done, as before.
- K-UI: the first line of Settings, Diagnostics must read
     K-UI 3.0 RC1 SD runtime aaaba0ea3640  or
     K-UI 3.0 RC1 SD runtime 53a33ec708ab
  Both are right for this test. With any other build, stop and tell
  me.
- Your own file: if your card now has the newer reader with the VGA
  fix, that is the one to keep on your computer and put back after.
- For every game, in Games / Options, as in Tests 88 and 89:
     Background loading: On - New (X)
     CD music: Off
  and Virtual VMU Off. "CD music: Off" is right: the music here comes
  from this file.
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots (its
  ID is below). Copy it over the old one, as it is: do not open and
  save it in an editor. You have sent me the old one already.
- Keep a short list as you go: for each launch, in order, the game
  and which file was on the card.

WHICH GAMES TO TRY (in this order; the first two matter most)
 1. Mr. Driller                         (one kind of sound driver)
 2. King of Fighters Dream Match 1999   (the other kind)
 3. ChuChu Rocket
 4. Tetsuman Menkyokaiden
Each needs about two minutes where its CD music plays without a
break in the middle: the measurement takes about 30 seconds of music
to finish, and a little more is safer.
On a VGA cable: if a game shows no picture, skip it or play it on
the other TV. Sega GT can stand in
for Mr. Driller or ChuChu Rocket (the first kind of driver), and POD
SpeedZone for Tetsuman (the second kind); King of Fighters is on the
VGA list.

WHAT TO DO
1. Power off. Merge this archive's KUI folder into the card's KUI
   folder. It replaces two files: KUI/apps/games/retail-native-dual.kui
   and KUI/SURVEY/STREAM.TXT. Leave the IF-NEEDED folder on your
   computer.
2. Cold boot the K-UI CD (not Restart K-UI from the menu). Check the
   Diagnostics line (above).
3. Games, the first game of the list, the options above, launch.
   The launch line says SURVEY ON / REPORT SAVES TO SLOT 000 (001 on
   the next launch, and so on).
4. Play about two minutes where the game has CD music.
5. Save the report while music plays: controller in port A, both
   triggers and A+B+X+Y for about three seconds. Two pages headed TOY
   TEST 81 take turns (the heading is Test 81's; the saved report says
   TEST 90), each with REPORT SAVED TO SD. Press Start: the console
   restarts into K-UI.
6. The same with the next game of the list, from step 3.
7. When you are done: power off, copy KUI/SURVEY/STREAM.TXT to your
   computer and send it as it is, with your list.

WHAT TO LISTEN FOR
Only that nothing changed: the music, the game's own sounds and its
speed as under Test 89. And if you did not say last time: in King of
Fighters and Tetsuman, does anything sound as if left and right were
swapped?

IF NEEDED (one more file in the IF-NEEDED folder; only for this)
A game hangs, crashes, runs badly, or its own sounds go wrong: if the
game still reacts, save the report first (hold the buttons for up to
ten seconds). Then copy
  IF-NEEDED/no-sound/KUI/apps/games/retail-native-dual.kui
over the card's file and run that game once more, with a report.
This file reads the music from the card but never writes to the
sound chip, so it is silent: it tells me whether the reading or the
sound is the cause. Put the main file back afterwards (this
archive's KUI/apps/games/retail-native-dual.kui).

Do not leave either file installed for normal use: no virtual VMU,
no prefetch.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-dual.kui
  Changed for the test only. Test 90, build 43d9c8be4c02, payload CRC32
  D4EB83AF, 348,876 bytes. The saved report says TEST 90; the launch
  record above it in the file still says SURVEY 83 and BUILD
  43d9c8be4c02 (that line's text is Test 83's).
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes of text, ID
  aceb41265c5baf27614da72358e831c5.
IF-NEEDED/no-sound/KUI/apps/games/retail-native-dual.kui
  Do not copy this now. The same build without the sound output, with
  Test 84's read-only look at the sound chip: payload CRC32 A7190F80,
  343,020 bytes. Its saved report says TEST 85.
INVENTORY.json
  The files above with their full hashes, and what stays on the card.

Nothing else is in this archive. Your K-UI, every other reader, your
games, saves and settings are retained. No updater package, game
data or save data is included.

This build passed its host and linked checks, and its one change was
read by an independent reviewer. The sound output was run on a model
of the sound chip, its bus, its driver's clock and the card, and the
output as built for this file over the memory each of your 27 driver
files leaves after its own start-up. It has not run on a console. It
writes to the card only inside STREAM.TXT, as Tests 83 to 89. It
writes to the sound chip only what Test 89 writes; it reads one more
of the chip's registers than Test 89 and writes to none of the three.

SHA256SUMS.txt verifies every file in this archive.
