Deep Fighter on the new background reader (f6419bb24044)
One launch first, with CD music Off.

FIRST, BEFORE ANYTHING ELSE
Cold boot and check the Diagnostics top line as you always do. It
should read:
   Running K-UI 3.0 RC1 SD runtime build 5ea69e1572cb
This ZIP brings no K-UI. If the line names another build, stop and
tell me which before running anything. No photo is needed.

WHY YOU GET IT AGAIN
The blue page with BUILD 51494846B661 is the RAM map tool, not Deep
Fighter. It is still on your card under the name of the normal reader
for CD music Off, so every game started that way shows such a page.
This ZIP takes its place. The reader is the one of 24 December.

WHAT THIS IS
On 19 December Deep Fighter got past its disc check, then stopped on
a GD STOP page while loading. Three of the four versions stopped at
the same read. The page did not say why.
This file is the background reader you use every day, with two
things added for Deep Fighter:
 a. The disc check fix from 19 December.
 b. A STEP line on the GD STOP page that names what stopped the read.
It reads the card in a different way from the reader of 19 December,
so the game may simply play. If it does not, the page tells me what
to fix next. Nothing here has run on a console yet. Host checks only.
It does not bring CD music to Deep Fighter. That is a later step.

This takes the place of the "Diag A" ZIP of 20 December. Do not use
that one: it would put an older reader on your card.

WHAT CHANGES
1. KUI/apps/games/retail-native-standalone.kui becomes reader
   f6419bb24044. It serves every game you start with Background
   loading New and CD music Off, so put your own back afterwards.
2. RESTORE/ holds your everyday reader, 8ba142e721b5. Do not copy it
   until you are done.

THE STEPS
 1. Power off. Put the card in the computer.
 2. Copy KUI/apps/games/retail-native-standalone.kui from this ZIP to
    KUI/apps/games/ on the card, replacing what is there. Do not copy
    RESTORE/. Keep every other file on the card.
 3. Card check: that file is now 76,040 bytes.
 4. Cold boot from the K-UI CD and check the Diagnostics top line.

SETTINGS
   Games, Options, Background loading: On - New (X)
   Games, Options, CD music: Off
   Games, Options, RAM patches: Off
   VMU tools, "Use virtual VMU": Off

THE RUN
 1  Deep Fighter disc 1 (Europe, T17704D 05 V1.002, CRC-32 A0CB8AAD)
    One launch from a cold boot. Look for: does it get further than
    last time? If it plays, go on into the first mission, about ten
    minutes.
    If a GD STOP page comes: one photo of the whole page, with every
    row readable. Then stop, and do not run the other versions.

ONLY IF IT PLAYS, ONE LAUNCH EACH
 2  Deep Fighter (Germany, T17704D 18 V1.001, CRC-32 2C76F727)
 3  Deep Fighter (US, T17705N V1.002, CRC-32 B30FAF5A)
Leave France (T17704D 09) out. It stopped for another reason, a read
from an empty part of the disc. This file does not change that.

CONTROL: NONE
Host checks show that nothing else on the card changes, and only this
one game is being asked about.
Only if Deep Fighter fails with NO page (black screen, restart or a
hang): run Star Wars Demolition (US, T23003N V1.001, CRC-32 9252350F)
once with CD music Off. It played on your everyday reader on
22 December, so it shows whether this file or the game is at fault.

WHAT TO SEND BACK
 1. KUI/apps/games/launch-timing.txt, as it is. Send this first.
 2. A photo of the whole stop page, if one comes.
 3. One line: how far you got (logos, menu, mission).
 4. If K-UI refuses the game: the text as shown, then press Y on the
    Diagnostics page and send diagnostics.txt.

WHEN YOU ARE DONE
Put your everyday reader back. Copy
RESTORE/KUI/apps/games/retail-native-standalone.kui to KUI/apps/games/
on the card. It is 76,232 bytes.

READING THE PAGE (for your interest; I will decode the photo)
The STEP row names the step that stopped the read. Its last two digits
say most of it:
   10        the card port was in use, or failed its first check
   29 or 49  the wanted place is not in the game's file on the card
   37        the card port itself reported a fault
   33 to 36  nine tries at one block failed. The last one: the card
             refused or stayed busy (33), sent no data (34), sent
             damaged data (35), or data was lost on the way (36)
   4C        the disc image itself has a wrong sector header there
   00        the reader refused the request; no card read failed
A large SD OVR number is normal.

The timing file should name reader f6419bb24044, payload CRC DDF490DE.
