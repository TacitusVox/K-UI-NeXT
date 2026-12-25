CD music: three fixes in the run readers (K-UI 9697e21d4a05)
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
1. 1-FIXED: K-UI 9697e21d4a05 and eleven CD music readers. This
   K-UI also takes the readers you have now, so you can put one back
   without changing K-UI. Its messages for a missing reader now say
   what to copy or switch off. Nothing else in K-UI changed.
2. 2-CURRENT: your readers and your K-UI (55e8593d95a2) as they
   are today, to go back.
STREAM.TXT is not in this ZIP: keep the one on the card, the reports
go on into its free slots.

THE STEPS
 1. Power off. Put the card in the computer.
 2. Copy the KUI folder inside 1-FIXED onto the card's KUI folder,
    replacing files. Do not copy 2-CURRENT.
 3. Card check: KUI/boot.kui and KUI/runtime.kui are both
    4,039,932 bytes.
 4. Cold boot from the K-UI CD. The Diagnostics top line should now
    read:
      Running K-UI 3.0 RC1 SD runtime build 9697e21d4a05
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
...cdda.kui             1897440c59f4  375,408 bytes
   every other game, payload CRC A06FCA2A
...cdda-cart.kui        39128c094353  363,036 bytes
   CART, Super Speed Racing, payload CRC 571751CA
...cdda-exp.kui         8bcc660ce96e  374,128 bytes
   Expendable, payload CRC 19FBF849
...cdda-f.kui           43846b92db87  375,268 bytes
   Vanishing Point, payload CRC 7C034775
...cdda-h.kui           74331c5ed4bb  373,928 bytes
   Vigilante 8 2nd Battle, payload CRC C007F0C5
...cdda-i.kui           e2ee7a3bd001  374,332 bytes
   Disney Racing Tour, payload CRC 9928BF9A
...cdda-g.kui           85afe0144d57  374,048 bytes
   Cool Boarders Burrrn, payload CRC AC7ACD9D
...cdda-l.kui           398ae0c8307d  374,232 bytes
   Redline Racer, payload CRC 43D3D59A
...cdda-c.kui           0c291a75ec0c  374,596 bytes
   Lake Masters Pro, payload CRC 2A2A8947
...cdda-v.kui           c957e13a1490  376,104 bytes
   Viva Rock Vegas, payload CRC 18F6C7AE
...cdda-j.kui           c8cc4d6aa6c2  375,752 bytes
   Airforce Delta, payload CRC 8A8857D4

NOT IN THIS ZIP
Looney Tunes Space Race: I have no result from you for its current
reader yet. Yamazaki, Rogue Spear, Star Gladiator 2: their current
readers do not work yet. K-UI treats all of these as before.
