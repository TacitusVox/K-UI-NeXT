K-UI CD music: the low reader put back at the heap hook - CD music reader 63fd1c547a91

WHAT I NEED BACK (four things)
1. A video of Monaco from the launch: the reader's lines, any
   LOW AREA PUT BACK lines (the four numbers readable), then the next
   30 seconds or the first race. Listen for music or menu sounds too.
2. One line each for Kanon and Toy Commander: did a LOW AREA PUT BACK
   line show, and did the game play as before?
3. KUI/SURVEY/STREAM.TXT from the card, as it is, after the launches.
4. A photo of the Diagnostics page's first line (READ THIS FIRST).

READ THIS FIRST
Cold boot: power the console off and on (not Restart K-UI), start from
the K-UI CD, open Diagnostics on the Home screen and press UP until the
top line. It must read:
  Running K-UI 3.0 RC1 SD runtime build f178e0bc09d5
If it says anything else, stop and tell me. This file needs that K-UI.

WHAT TO COPY
KUI/apps/games/retail-native-cdda.kui over the one on your card (it
replaces the leftover-clear reader da41b0f76480). Nothing else. Do not touch
boot.kui, runtime.kui, STREAM.TXT, banks or settings. Then power off
and on and start from the K-UI CD.

HOW TO RUN IT
Every launch: CD music On, Background loading "On - New (X)".
1. Monaco Grand Prix Racing Simulation 2 On-line, T-45006D50, V1.002
   (the PAL disc). Film from the launch.
   - LOW AREA PUT BACK BEFORE HEAP HOOK, then a line with four numbers
     (WORDS FIRST LAST VARIABLES), held about 1 second: these are what
     I need readable. I expect roughly 700-745, 8C0072EC-8C007340,
     8C007E8C, 32. Then tell me what the game does next.
   - LOW AREA PUT BACK FAILED - PHOTO THEN POWER OFF: photo, then
     power off.
   - No such line: tell me what happened instead.
   Under the other readers Monaco's picture distorted and went black
   on your set (its 50 Hz picture), so also say whether you hear music
   or menu sounds.
2. Kanon, T20105M, V1.005: to the title, plus a little play.
3. Toy Commander PAL, MK-5102050, V1.021: the first level, with the
   music.
Then put the CONTROL file back (GOING BACK).

WHAT THIS FILE IS
The leftover-clear reader (da41b0f76480, the one that fixed Kanon) plus one
change in its start-up stage only. Just before the game starts, the
stage copies the reader's own area (8C004000 up to 8C007E8F). When the
game first asks for memory, before the reader's code runs, the stage
compares that area with the copy and puts back what the game wrote
over it. Monaco's start fills that area with FF, which is why the
earlier check never ran. If nothing was written over, nothing shows
and the game goes on as before. Manual copy only; no updater entry.

GOING BACK
CONTROL/KUI/apps/games/retail-native-cdda.kui is the leftover-clear
reader (da41b0f76480), its exact bytes. Copy it the same way.

FILES
KUI/apps/games/retail-native-cdda.kui   356,508 bytes, build 63fd1c547a91, CRC 10642997
CONTROL/KUI/apps/games/retail-native-cdda.kui   355,112 bytes, build da41b0f76480, CRC 307800FA
INVENTORY.json lists what changes and what stays; SHA256SUMS.txt has
every file's hash.
