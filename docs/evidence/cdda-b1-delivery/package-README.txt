CD music: six games that were refused (K-UI 24bbf42dda98)
Six launches at most. CD music On.

WHAT THIS IS
K-UI refuses these six games with CD music On: it finds no memory in
them that the reader can borrow. Your memory maps of 19 December
showed a place in each game that stayed unused. This round puts the
reader there. It has never run on a console. Host checks only.
1. A new reader file, used by these six games and nothing else.
2. A new K-UI, 24bbf42dda98, that sends the six games to it. Every other
   game keeps its reader and its route.

THE STEPS
 1. Power off. Put the card in the computer.
 2. Copy the KUI folder from 1-NEW onto the card's KUI folder,
    replacing files. Do not copy 2-BACK. Keep every other file, and
    the STREAM.TXT on the card: it had room for 79 more reports when
    you last sent it.
 3. Card check, file sizes:
      KUI/boot.kui and KUI/runtime.kui     4,040,824 bytes each
      KUI/apps/games/retail-native-cdda-b1.kui   375,692 bytes
 4. Cold boot from the K-UI CD. The Diagnostics top line should now
    read:
      Running K-UI 3.0 RC1 SD runtime build 24bbf42dda98
    If it names another build, stop and tell me which. No photo is
    needed.

SETTINGS FOR EVERY LAUNCH (cold boot before each)
   Games, Options, Background loading: On - New (X)
   Games, Options, CD music: On
   Games, Options, RAM patches: Off
   VMU tools, "Use virtual VMU": Off

THE SIX GAMES, ONE LAUNCH EACH, IN THIS ORDER
 1  Tokyo Xtreme Racer (US, T40202N V1.001, CRC-32 F129E73B)
 2  TrickStyle (US, T-8102N V1.000, CRC-32 F62E4CAC)
 3  Fire Pro Wrestling D (Japan, T18805M V1.002, CRC-32 BA71A856)
 4  Shutokou Battle (Japan, T30801M V1.007, CRC-32 7B126775)
 5  Tokyo Highway Challenge (Europe, T40201D 50 V1.001,
    CRC-32 B74B25AB)
 6  TrickStyle (Europe, T-8101D-50 V1.010, CRC-32 D5AAE6AC)
If games 1 and 2 both fail in the same way, stop there: the cause is
shared and the others would only repeat it. If game 1 fails, leave
out 4 and 5. If game 2 fails, leave out 6. Fire Pro stands alone.

IN EACH GAME
Look for: it starts, music plays, and the game feels right. Play for
a few minutes, past the first race or match if it goes well. More
than one race is worth it in the racers: your map covered the first
race only, and a later one could use the reader's place.
At the end hold both triggers fully pressed with A, B, X and Y for
about three seconds. Both pages must say REPORT SAVED TO SD. Take a
photo of page 2/2. Start returns to K-UI.
In Fire Pro Wrestling D do not press A+B+X+Y+Start. It restarts the
game, and the reader then stops on its own page. After its report,
let go of A, B, X and Y before you press Start.
TrickStyle (Europe) showed the known PAL picture problem in your map
run. That is not part of this round; just say if it is different.

LOONEY TUNES AND DEEP FIGHTER
Their two ZIPs of 24 December can be run before or after this one:
this K-UI takes both files as well (host check). After this ZIP the
Diagnostics line shows 24bbf42dda98, not the build their READMEs
name. Go by this one.

CONTROL: NONE
Only these six games change. Host checks show the reader, the route
and the launch record of every other game unchanged.

WHEN SOMETHING GOES WRONG
- A page: one photo of the whole page.
- K-UI says to copy (or recopy) the game's own reader to
  KUI/apps/games: the new file is missing or is another one. It is
  KUI/apps/games/retail-native-cdda-b1.kui, 375,692 bytes.
- K-UI refuses the game in another way: send the text as shown, then
  press Y on the Diagnostics page and send diagnostics.txt.
- A hang or wrong graphics with no page: say where it happened. That
  most likely means the game used the reader's place after all.

WHAT TO SEND BACK
 1. KUI/apps/games/launch-timing.txt, as it is. Send this first.
 2. KUI/SURVEY/STREAM.TXT, as it is.
 3. The page 2/2 photos.
 4. One line per game: music, how it felt, how far you got.

GOING BACK
Copy the KUI folder from 2-BACK onto the card's KUI folder. That is
your K-UI of today, 9697e21d4a05. The new reader file can stay on the
card: that K-UI does not use it.

The timing file should name reader 9b45e89e94cc, payload CRC 75B6A64F.
