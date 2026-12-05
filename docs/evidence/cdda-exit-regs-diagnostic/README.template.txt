K-UI CD music: second exit diagnostic for Kanon - CD music reader @BUILD@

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
(it replaces the first diagnostic, or round 1's reader). Nothing else.
Do not touch boot.kui, runtime.kui, banks or settings. Then cold boot
from the K-UI CD.

HOW TO RUN IT
Kanon, with CD music On and Background loading "On - New (X)", the
same way as the first diagnostic. Monaco: nothing needed this time.

WHAT THIS FILE IS
The first diagnostic's reader with its page changed. The first page
showed that Kanon left by its own exit call, but not which one. The
page for that exit (FAULT CODE 00000100) now shows:
  GAME PR R14 R13 R12 R11  - where in Kanon the exit was called from,
                             and the values Kanon kept at that moment
  R10 R9 R8 SP FROM        - the rest, and which half of the bytes
  seven rows of bytes      - 128 bytes per page of the memory Kanon's
                             error routine writes its message into
The FRAME row is left out to make room. Before that moment nothing is
different: every other game runs exactly as with round 1's reader.
Manual copy only; no updater entry.

GOING BACK
CONTROL/KUI/apps/games/retail-native-cdda.kui is round 1's reader
(@CTRL@), its exact bytes. Copy it the same way.

FILES
KUI/apps/games/retail-native-cdda.kui   @MAINBYTES@ bytes, build @BUILD@, CRC @MAINCRC@
CONTROL/KUI/apps/games/retail-native-cdda.kui   @CTRLBYTES@ bytes, build @CTRL@, CRC @CTRLCRC@
INVENTORY.json lists what changes and what stays; SHA256SUMS.txt has
every file's hash.
