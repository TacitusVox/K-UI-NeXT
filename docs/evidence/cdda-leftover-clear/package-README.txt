K-UI CD music: a reader that clears K-UI's leftover memory - CD music reader da41b0f76480

WHAT I NEED BACK (three things)
1. KUI/SURVEY/STREAM.TXT from the card, as it is, after the session.
2. One line per launch below: did it start, did the CD music play,
   anything different from round 1.
3. A photo of the Diagnostics page's first line (see READ THIS FIRST).
If Kanon leaves at the start again: photos of BOTH pages it shows
(they swap about every 6 seconds; every digit must be readable).

READ THIS FIRST
Before you copy anything: cold boot, open Diagnostics on the Home
screen and press UP until the top line. It must read:
  Running K-UI 3.0 RC1 SD runtime build f178e0bc09d5
If it says anything else, stop and tell me. This file needs that K-UI.

WHAT TO COPY
1. KUI/apps/games/retail-native-cdda.kui over the one on your card
   (it replaces the third diagnostic).
2. KUI/SURVEY/STREAM.TXT over the one on your card: a new, blank
   report file for this round. Save the old one first if you want it.
Nothing else. Do not touch boot.kui, runtime.kui, banks or settings.
Then cold boot from the K-UI CD.

HOW TO RUN IT
CD music On, Background loading "On - New (X)", as in round 1.
1. Kanon (T20105M, V1.005): start it, and once more after that. Does
   it pass the start, reach its title with CD music, and play a few
   minutes?
2. Toy Commander, the PAL disc (MK-5102050), with a real VMU in port
   A: start it twice, each time to where the music plays.
3. Giga Wing, the US disc: start it twice, each time to where the
   music plays.
For 2 and 3: anything different from round 1 - the start's length,
the music, play?
Optional, only if you want it answered: Monaco Grand Prix Racing
Simulation 2 (the PAL disc), one launch.

WHAT THIS FILE IS
The third diagnostic's reader plus one change. Kanon left at its start
because one of its text lines has a length the game never sets: the
memory there still held K-UI's own bytes (part of a disc image path).
This reader zeroes the memory between the game's program and the
reader before the game starts. While it loads you see one more line:
  LEFTOVER CLEARED  begin  end  VB
VB is how many screen refreshes the clear took (one each 1/60 s on
NTSC). The report file records the same as a CLEAR line. Everything
else is the third diagnostic's reader, which is round 1's with a page
for a caught exit. Manual copy only; no updater entry.

GOING BACK
CONTROL/KUI/apps/games/retail-native-cdda.kui is round 1's reader
(f178e0bc09d5), its exact bytes. Copy it the same way.

FILES
KUI/apps/games/retail-native-cdda.kui   355,112 bytes, build da41b0f76480, CRC 307800FA
KUI/SURVEY/STREAM.TXT   154,112 bytes, blank, ID 8B5A3862413A5BED900D9560EC0A64D9
CONTROL/KUI/apps/games/retail-native-cdda.kui   353,464 bytes, build f178e0bc09d5, CRC ABE8FA2E
INVENTORY.json lists what changes and what stays; SHA256SUMS.txt has
every file's hash.
