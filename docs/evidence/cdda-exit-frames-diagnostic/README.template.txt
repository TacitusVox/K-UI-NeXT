K-UI CD music: third exit diagnostic for Kanon - CD music reader @BUILD@

WHAT I NEED BACK (one thing)
Photos of BOTH pages Kanon (T20105M, the one Kanon disc) shows when it
leaves at the start, with CD music On. The two pages swap about every
6 seconds; the last line says "PAGE 1 OF 2" or "PAGE 2 OF 2". Every
digit must be readable. Then power off.

READ THIS FIRST
Before you copy anything: cold boot, open Diagnostics on the Home
screen and press UP until the top line. It must read:
  Running K-UI 3.0 RC1 SD runtime build @GUI@
If it says anything else, stop and tell me. This file needs that K-UI.

WHAT TO COPY
Copy KUI/apps/games/retail-native-cdda.kui over the one on your card
(it replaces the second diagnostic). Nothing else. Do not touch
boot.kui, runtime.kui, banks or settings. Then cold boot from the
K-UI CD.

HOW TO RUN IT
Kanon, with CD music On and Background loading "On - New (X)", the
same way as the second diagnostic. Monaco: nothing needed this time.

WHAT THIS FILE IS
The second diagnostic's reader with its page changed. The second page
showed Kanon's message: one of its text lines used up all of its
character cells. This page shows which line and what is in it:
  GAME and R10 rows        - as before; FROM is now the address of
                             the bytes on that page
  page 1, seven byte rows  - Kanon's saved values at that moment: the
                             line, its number, its text set and the
                             screen that drew it
  page 2, seven byte rows  - the line itself, from 32 bytes before it
                             (or "LINE NOT IN RAM" and its address)
Before that moment nothing is different: every other game runs
exactly as with round 1's reader. Manual copy only; no updater entry.

GOING BACK
CONTROL/KUI/apps/games/retail-native-cdda.kui is round 1's reader
(@CTRL@), its exact bytes. Copy it the same way.

FILES
KUI/apps/games/retail-native-cdda.kui   @MAINBYTES@ bytes, build @BUILD@, CRC @MAINCRC@
CONTROL/KUI/apps/games/retail-native-cdda.kui   @CTRLBYTES@ bytes, build @CTRL@, CRC @CTRLCRC@
INVENTORY.json lists what changes and what stays; SHA256SUMS.txt has
every file's hash.
