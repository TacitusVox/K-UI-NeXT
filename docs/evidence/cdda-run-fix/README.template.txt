CD music: three fixes in the run readers (K-UI @GUI@)
Four launches. CD music On. If they pass, this work goes to Main.

WHAT THIS IS
Two fresh readers went through the run code you accepted today and
found three rare faults. None showed in your 17 games. All three are
fixed here, in the same amount of memory:
 a. When K-UI gave up reading ahead in the middle of a long load, a
    game that used the data early could meet wrong data for a moment.
 b. If the card's port was stopped at one exact moment, a load could
    wait for ever. Now it is tried again.
 c. A game file stored in scattered pieces on the card lost the
    benefit of runs part way through a load.
Nothing here has run on a console yet. Host checks only.
1. 1-FIXED: K-UI @GUI@ and eleven CD music readers. This
   K-UI also takes the readers you have now, so you can put one back
   without changing K-UI. Its messages for a missing reader now say
   what to copy or switch off. Nothing else in K-UI changed.
2. 2-CURRENT: your readers and your K-UI (@OLDGUI@) as they
   are today, to go back.
STREAM.TXT is not in this ZIP: keep the one on the card, the reports
go on into its free slots.

THE STEPS
 1. Power off. Put the card in the computer.
 2. Copy the KUI folder inside 1-FIXED onto the card's KUI folder,
    replacing files. Do not copy 2-CURRENT.
 3. Card check: KUI/boot.kui and KUI/runtime.kui are both
    @GUIBYTES@ bytes.
 4. Cold boot from the K-UI CD. The Diagnostics top line should now
    read:
      Running K-UI 3.0 RC1 SD runtime build @GUI@
    If it names another build, stop and tell me which. No photo is
    needed.

SETTINGS FOR EVERY LAUNCH (cold boot before each)
   Games, Options, Background loading: On - New (X)
   Games, Options, CD music: On
   Games, Options, RAM patches: Off
   VMU tools, "Use virtual VMU": Off

THE FOUR GAMES, IN THIS ORDER
 1  UEFA Dream Soccer (Europe, 8F9E3F5F). It uses the standard
    reader, and it is the one game whose runs met bad blocks today,
    so it works the repaired parts hardest.
 2  CART Flag to Flag (US, MK-51007, FAB286DD). It made the most
    runs, on a reader with less memory for reading ahead.
 3  Expendable (US, T15104N, 593BB9E7). Also less memory.
 4  Airforce Delta (US, T9501N, AE3D4807). Last, because its reader
    has the least memory left.
The other seven readers carry the same run code and need no launch.

IN EACH GAME
Reach real play with music for about two minutes, with at least one
load. It should feel the same as earlier today: same music, same
response, no slower load, no wrong graphics, no stop page, no hang.
At the end hold both triggers fully pressed with A, B, X and Y for
about three seconds. Both pages must say REPORT SAVED TO SD. Take a
photo of page 2/2. Start returns to K-UI.

CONTROLS: NONE
Today's launches are the comparison. Only if a game is worse than
earlier today: put its reader back from 2-CURRENT (one file) and run
that game once more. At most two of those; then stop and tell me.

WHEN TO STOP
Stop and tell me before anything else on wrong graphics or data, a
stop page (photo), a hang, or music worse than earlier today.
If K-UI refuses a game, send the text exactly as shown, then press
Y on the Diagnostics page and send diagnostics.txt.

WHAT TO SEND BACK
 1. KUI/apps/games/launch-timing.txt, as it is.
 2. KUI/SURVEY/STREAM.TXT, as it is.
 3. The page 2/2 photos.
 4. One line per game: music, how it felt, how far you got.

GOING BACK
Copy the KUI folder inside 2-CURRENT onto the card's KUI folder.
That restores your K-UI and all eleven readers.

FILES IN 1-FIXED (KUI/apps/games/)
@TABLE@
NOT IN THIS ZIP
Looney Tunes Space Race: I have no result from you for its current
reader yet. Yamazaki, Rogue Spear, Star Gladiator 2: their current
readers do not work yet. K-UI treats all of these as before.
