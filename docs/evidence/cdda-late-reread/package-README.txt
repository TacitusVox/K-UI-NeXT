TOY COMMANDER: THE FIX FOR A READ THAT NEVER ENDS
Reader 39945c20773a. Prepared 31 December 2026, 23:02 CST.
One launch. Not run on a console yet; PC checks only.

WHAT THIS IS
If a block from the card arrives damaged during a Toy Commander
movie, and the card then answers late, the CD music reader could
ask for the wrong block for ever. This reader asks for the right
one. Nothing else in it changed: it is 8 bytes of code longer.
Only Toy Commander's movies use that part of the reader.

COPY
 1. Copy the KUI folder inside 1-FIXED onto the card and let it
    merge. It replaces one file:
      KUI/apps/games/retail-native-cdda.kui, now 375,472 bytes
 2. Do not copy 2-CURRENT or 3-BLANK-REPORT now.
 3. Start the console cold from the K-UI CD.
This ZIP has no K-UI. Any of these will do: 3.0 RC2 a41ab75b56b9,
fd3df5a0f801, or the pack games test's 3a1d5ff7043f.

THE GAME
   Toy Commander (US), MK-57020, CRC CDC493B3, GDI
SETTINGS
   Games, Options, Background loading: On - New (X)
   Games, Options, CD music: On
   Games, Options, RAM patches: Off
   VMU tools, "Use virtual VMU": Off
The last one matters: with it On, this game uses another reader
and the launch tests nothing. Saves then need a real VMU.

THE RUN
 1. Let the opening movies play to the end. Do not skip them.
 2. Play one mission with music.
 3. Hold both triggers fully pressed with A, B, X and Y for about
    three seconds. Take a photo of both pages. The pages should
    say BUILD 39945C20773A and REPORT SAVED TO SD.
    Start returns to K-UI.

WHAT TO LOOK FOR
 - movies as smooth as on 24 December, picture and sound
 - music and controls as before
 - no freeze, stop page or wrong graphics
The damaged block cannot be made to happen on purpose. So a good
run shows that the fix does no harm. It does not show the fault
being cured; that is shown on the PC only.

NO SECOND RUN
Your launch of 24 December is the comparison. Only if this one is
worse: copy the KUI folder inside 2-CURRENT (reader 1897440c59f4)
onto the card, run the game once more the same way, and tell me.

IF THE LAUNCH SCREEN SAYS "FILE FULL - COPY A BLANK ONE"
Play on; the two photos are enough. Afterwards save the card's
KUI/SURVEY/STREAM.TXT on your PC, then copy 3-BLANK-REPORT's KUI
folder onto the card.

BRING BACK
 1. The two photos.
 2. KUI/SURVEY/STREAM.TXT
 3. KUI/apps/games/launch-timing.txt
 4. One line: movies, music, how it felt.

WITH THE PACK GAMES TEST (K-UI 3a1d5ff7043f)
The two ZIPs replace different files, so both can be on the card.
Run Toy Commander first. The pack games test needs its
last-launch files copied right after its own last game.

AFTERWARDS
If it was fine you can leave this reader on the card. To go back,
copy the KUI folder inside 2-CURRENT.
