CD music: Yamazaki (Japan), K-UI 805766aa1783
One launch. CD music On.

WHAT THIS IS
In your last run Yamazaki's music played, but the picture was a
repeated tile. The game asks for one block of memory that is twice as
large as it can use. With the reader in memory there was no room for
it, and the game drew from the wrong place. This reader has the game
ask for a little less, so everything fits. It also has room for the
longer list of file pieces this 99-track disc needs. It has never run
on a console. Host checks only.
1. A new reader file, used by Yamazaki and nothing else.
2. A new K-UI, 805766aa1783, that sends Yamazaki to it. Every other
   game keeps its reader and its route.
3. The reader of the six-game ZIP, the same file. If you have not
   copied that ZIP yet, copy this one instead: it does both. The
   list of the six games is in that ZIP's README.

THE STEPS
 1. Power off. Put the card in the computer.
 2. Copy the KUI folder from 1-NEW onto the card's KUI folder,
    replacing files. Do not copy 2-BACK. Keep every other file.
 3. Card check, file sizes:
      KUI/boot.kui and KUI/runtime.kui     4,040,904 bytes each
      KUI/apps/games/retail-native-cdda-y.kui    375,472 bytes
      KUI/apps/games/retail-native-cdda-b1.kui   375,692 bytes
 4. Cold boot from the K-UI CD. The Diagnostics top line should now
    read:
      Running K-UI 3.0 RC1 SD runtime build 805766aa1783
    If it names another build, stop and tell me which. No photo is
    needed.

SETTINGS
   Games, Options, Background loading: On - New (X)
   Games, Options, CD music: On
   Games, Options, RAM patches: Off
   VMU tools, "Use virtual VMU": Off

THE GAME
   Yamazaki (Japan, HDR-0050 V1.005, CRC-32 D6A1CBD6)
1. On the bootstrap screen look for this line:
      MEMORY FIT: HDR-0050
   It shows that the change was made.
2. Let the opening movie run. Then play a few minutes, into the first
   3D scenes and through at least two pieces of music.
3. Look for a right picture, music without breaks, and a game that
   feels right.
4. At the end hold both triggers fully pressed with A, B, X and Y for
   about three seconds. Both pages must say REPORT SAVED TO SD. Take
   a photo of page 2/2. Let go of A, B, X and Y before you press
   Start, which returns to K-UI.
Do not press A+B+X+Y+Start in the game. It leaves the game for the
console's menu, and that was not checked beside this reader.

CONTROL: NONE
Only Yamazaki changes. Host checks show the reader, the route and the
launch record of every other game unchanged.

LOONEY TUNES, DEEP FIGHTER AND THE SIX GAMES
Their ZIPs of 24 December can be run before or after this one: this
K-UI takes their files as well (host check). After this ZIP the
Diagnostics line shows 805766aa1783, not the build their READMEs
name. Go by this one.

WHEN SOMETHING GOES WRONG
- The repeated tile again: say whether the MEMORY FIT line was there.
- Wrong shapes in one place only: say where in the game.
- A page: one photo of the whole page.
- K-UI says to copy (or recopy) the game's own reader to
  KUI/apps/games: retail-native-cdda-y.kui is missing or is another
  file. It has 375,472 bytes.
- K-UI says the map exceeds 224 slots: the disc is in too many pieces
  on the card. Copy the disc to the card again.
- K-UI refuses the game in another way: send the text as shown, then
  press Y on the Diagnostics page and send diagnostics.txt.
- A hang with no page: say where it happened.

WHAT TO SEND BACK
 1. KUI/apps/games/launch-timing.txt, as it is. Send this first.
 2. KUI/SURVEY/STREAM.TXT, as it is.
 3. The page 2/2 photo.
 4. One line: the picture, the music, how it felt, how far you got.

GOING BACK
Copy the KUI folder from 2-BACK onto the card's KUI folder. That is
K-UI 9697e21d4a05, the last one your console has run. The reader files
can stay on the card: that K-UI does not use them. With it, Yamazaki
goes back to its earlier reader, with the repeated tile.

The timing file should name reader 091554d03891, payload CRC 0FCF14DC.
