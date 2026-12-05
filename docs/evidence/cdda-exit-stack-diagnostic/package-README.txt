K-UI CD music: exit diagnostic for Kanon - CD music reader 2980b8725376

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
Copy KUI/apps/games/retail-native-cdda.kui over the one on your card.
Nothing else. Do not touch boot.kui, runtime.kui, banks or settings.
Then cold boot from the K-UI CD.

HOW TO RUN IT
Kanon, with CD music On and Background loading "On - New (X)", as in
round 1. Monaco: nothing needed this time.

WHAT THIS FILE IS
Round 1's CD music reader with one diagnostic added. When a game
leaves by an exit the reader caught (the page with FAULT CODE
00000100, the one Kanon showed), that page now also shows where the
exit was called from (EXIT PR), the game's stack pointer (SP), and
256 bytes of the game's memory at that moment, 128 on each page. They
should hold Kanon's own error message. Before that moment nothing is
different: every other game runs exactly as with round 1's reader.
Manual copy only; no updater entry.

GOING BACK
CONTROL/KUI/apps/games/retail-native-cdda.kui is round 1's reader
(f178e0bc09d5), its exact bytes. Copy it the same way.

FILES
KUI/apps/games/retail-native-cdda.kui   353,944 bytes, build 2980b8725376, CRC 9AF03444
CONTROL/KUI/apps/games/retail-native-cdda.kui   353,464 bytes, build f178e0bc09d5, CRC ABE8FA2E
INVENTORY.json lists what changes and what stays; SHA256SUMS.txt has
every file's hash.
