K-UI CD music: the low-area check and put-back - CD music reader e224d4a93bf9

WHAT I NEED BACK (three things)
1. Photos of the page this reader shows during Monaco's start (every
   digit readable). If no such page comes, say so.
2. One line: what happened after the page (game started? music?
   restart? when?).
3. KUI/SURVEY/STREAM.TXT from the card, as it is, after the launch,
   and a photo of the Diagnostics page's first line (READ THIS FIRST).

READ THIS FIRST
Before you copy anything: cold boot, open Diagnostics on the Home
screen and press UP until the top line. It must read:
  Running K-UI 3.0 RC1 SD runtime build f178e0bc09d5
If it says anything else, stop and tell me. This file needs that K-UI.

WHAT TO COPY
KUI/apps/games/retail-native-cdda.kui over the one on your card (it
replaces the leftover-clear reader da41b0f76480). Nothing else. Do not touch
boot.kui, runtime.kui, STREAM.TXT, banks or settings. Then cold boot
from the K-UI CD.

HOW TO RUN IT
CD music On, Background loading "On - New (X)".
One launch: Monaco Grand Prix Racing Simulation 2 On-line,
T-45006D50, V1.002 (the PAL disc).
- If the page says LOW AREA CHANGED BEFORE HEAP HOOK: take the photo
  in the 10 seconds it holds (or take several). Then the reader puts
  its code back, shows PUT BACK - CHANGED NOW and two zeros, and the
  game goes on. Tell me what the game does next.
- If it says LOW AREA UNCHANGED AT HEAP HOOK (3 seconds), photo it if
  you can, and tell me what happens next.
- If it stops on LOW AREA REPAIR FAILED: photo, then power off.
If you want, other games run as before (the check only shows its one
line and goes on when nothing changed).

WHAT THIS FILE IS
The leftover-clear reader (da41b0f76480, the one that fixed Kanon) plus two
changes in its start-up stage only:
1. Just before the game starts, it copies its own code area
   (8C004000 up). When the game first asks for memory, it compares
   that area with the copy and shows the page above. Monaco's start
   is predicted to have written over part of it.
2. The fix you asked to try: after the page, it puts its code back
   from the copy and lets the game go on.
Nothing else changes. Manual copy only; no updater entry.

GOING BACK
CONTROL/KUI/apps/games/retail-native-cdda.kui is the leftover-clear
reader (da41b0f76480), its exact bytes. Copy it the same way.

FILES
KUI/apps/games/retail-native-cdda.kui   356,416 bytes, build e224d4a93bf9, CRC B9885A17
CONTROL/KUI/apps/games/retail-native-cdda.kui   355,112 bytes, build da41b0f76480, CRC 307800FA
INVENTORY.json lists what changes and what stays; SHA256SUMS.txt has
every file's hash.
