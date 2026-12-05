K-UI CD music: third exit diagnostic for Kanon - CD music reader c6cac9e5d0d9

WHAT I NEED BACK (one thing)
Photos of BOTH pages Kanon (T20105M, the one Kanon disc) shows when it
leaves at the start, with CD music On. The two pages swap about every
6 seconds; the last line says "PAGE 1 OF 2" or "PAGE 2 OF 2". Every
digit must be readable. Then power off.

READ THIS FIRST
Before you copy anything: cold boot, open Diagnostics on the Home
screen and press UP until the top line. It must read:
  Running K-UI 3.0 RC1 SD runtime build f178e0bc09d5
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
(f178e0bc09d5), its exact bytes. Copy it the same way.

FILES
KUI/apps/games/retail-native-cdda.kui   354,488 bytes, build c6cac9e5d0d9, CRC 2FBAB25B
CONTROL/KUI/apps/games/retail-native-cdda.kui   353,464 bytes, build f178e0bc09d5, CRC ABE8FA2E
INVENTORY.json lists what changes and what stays; SHA256SUMS.txt has
every file's hash.
