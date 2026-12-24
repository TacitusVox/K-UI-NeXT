CD music: the other readers with runs (K-UI 55e8593d95a2)
Four launches that matter, six short optional ones. CD music On.

WAIT FOR THE STANDARD READER FIRST
Use this ZIP only after Re-Volt, Star Wars Demolition, Marionette
Handler 2 and UEFA Dream Soccer have passed on the runs reader you
already have (5feb45896865). These readers carry the same run code.
If one of the four failed, stop and tell me.

WHAT THIS IS
Nothing here has run on a console yet. Host checks only.
1. 1-RUNS: K-UI 55e8593d95a2 and ten CD music readers rebuilt with
   SCI3 and runs. Each reader only serves the games listed for it.
   This K-UI takes both the new and the current file of each
   reader, so you can put one reader back without changing K-UI.
   It also has three small fixes from the menu work: idle pages
   stop repainting, a stereo menu song no longer stops K-UI, and
   looking at a card's history keeps the launch card.
2. 2-CURRENT: your readers and your K-UI (90dc5a7618f5) as they
   are today, to go back.
Your standard reader file (retail-native-cdda.kui) is not in this
ZIP and is not changed. Neither is STREAM.TXT: keep the one on the
card, the reports go on into its free slots.

THE STEPS
 1. Power off. Put the card in the computer. Send me the STREAM.TXT
    and launch-timing.txt from the first four games before copying,
    if you have not yet.
 2. Copy the KUI folder inside 1-RUNS onto the card's KUI folder,
    replacing files. Do not copy 2-CURRENT.
 3. Card check: KUI/boot.kui and KUI/runtime.kui are both
    4,039,408 bytes.
 4. Cold boot from the K-UI CD. The Diagnostics top line should now
    read:
      Running K-UI 3.0 RC1 SD runtime build 55e8593d95a2
    If it names another build, stop and tell me which. No photo is
    needed.

SETTINGS FOR EVERY LAUNCH (cold boot before each)
   Games, Options, Background loading: On - New (X)
   Games, Options, CD music: On
   Games, Options, RAM patches: Off
   VMU tools, "Use virtual VMU": Off

THE FOUR THAT MATTER, IN THIS ORDER
 1  CART Flag to Flag (US, MK-51007, FAB286DD). It has less memory
    for reading ahead and its own copy of the run code.
 2  Expendable (US, T15104N, 593BB9E7). Also less memory. If you
    only have the European copy (Millennium Soldier, T15101D-50,
    BE13080C), use that.
 3  Vanishing Point (US, T-8110N, 417459B1). It stands for the six
    optional readers below: same run code, and it had input lag.
 4  Airforce Delta (US, T9501N, AE3D4807; or Japan, T9502M,
    29AC1786). Last, because this reader has the least memory left.

OPTIONAL, BEFORE AIRFORCE DELTA, IF YOU HAVE TIME
They carry the same run code as Vanishing Point's reader and differ
in how they start their game, so reaching play with music is enough.
 a  Vigilante 8 Second Battle (Japan, T36501M, 6F076661)
 b  Disney's Magical Racing Tour (US, T36804N, F3C7105E)
 c  Cool Boarders Burrrn (Japan, T36901M, 9807B549)
 d  Redline Racer (Japan, T15002M, 48F9DCCB)
 e  Lake Masters Pro (Japan, T42401M, C3C62BFC)
 f  Viva Rock Vegas (Europe prototype, T-45003D50, 148A42B9)

IN EACH GAME
Reach real play with music for about two minutes, with at least one
load. Look for: music as you know it, no stop page, no hang, no
wrong graphics, no slower load. Say if Vanishing Point, Vigilante 8
or Disney feel less laggy than before.
At the end hold both triggers fully pressed with A, B, X and Y for
about three seconds. Both pages must say REPORT SAVED TO SD. Take a
photo of page 2/2. Start returns to K-UI.

CONTROLS: NONE
Each game already ran on its current reader (13 to 19 December), so
no control launches. Only if a game is worse than you remember: put
its current reader back from 2-CURRENT (one file) and run that game
once more. At most two of those; then stop and tell me.

WHEN TO STOP
Stop and tell me before anything else on wrong graphics or data, a
stop page (photo), a hang, or music worse than you remember.
If K-UI refuses a game, send the text exactly as shown, then press
Y on the Diagnostics page and send diagnostics.txt.

WHAT TO SEND BACK
 1. KUI/apps/games/launch-timing.txt, as it is.
 2. KUI/SURVEY/STREAM.TXT, as it is.
 3. The page 2/2 photos.
 4. One line per game: music, how it felt, how far you got.

GOING BACK
Copy the KUI folder inside 2-CURRENT onto the card's KUI folder.
That restores your K-UI and all ten readers.

FILES IN 1-RUNS (KUI/apps/games/)
...cdda-cart.kui        3f236a39e576  363,036 bytes
   CART, Super Speed Racing, payload CRC A7DE97A7
...cdda-exp.kui         64aaf27f67c3  374,128 bytes
   Expendable, payload CRC 41934C1B
...cdda-f.kui           5f4ca741dcf0  375,268 bytes
   Vanishing Point, payload CRC 663B1392
...cdda-h.kui           da3eaa4922b6  373,928 bytes
   Vigilante 8 2nd Battle, payload CRC CD9768A3
...cdda-i.kui           e9718a3d2e29  374,332 bytes
   Disney Racing Tour, payload CRC DBC91B77
...cdda-g.kui           7fafa36ce7f1  374,048 bytes
   Cool Boarders Burrrn, payload CRC F0BE0A8F
...cdda-l.kui           b8f5f7ae4986  374,232 bytes
   Redline Racer, payload CRC 688F3A2F
...cdda-c.kui           41f8a3f1c956  374,596 bytes
   Lake Masters Pro, payload CRC 0EEB469F
...cdda-v.kui           8a2a75445dff  376,104 bytes
   Viva Rock Vegas, payload CRC 1BA2E21D
...cdda-j.kui           4c43369e3437  375,752 bytes
   Airforce Delta, payload CRC 6980CDC9

NOT IN THIS ZIP
Looney Tunes Space Race: I have no result from you for its current
reader yet. Yamazaki, Rogue Spear, Star Gladiator 2: their current
readers do not work yet. K-UI treats all of these as before.
