K-UI CD music: PAL games at 60 Hz on a TV cable - CD music reader b3fd7835b486

WHAT I NEED BACK (four things)
1. A video of Giga Wing from the launch to the first stage.
2. A video of Monaco from the launch through the logos, the intro
   movie, the menus and into the first race.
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
replaces the hook put-back reader a33a7ad36e7e). Nothing else. Do not touch
boot.kui, runtime.kui, STREAM.TXT, banks or settings. Then power off
and on and start from the K-UI CD.

HOW TO RUN IT
Your usual TV cable. Every launch: CD music On, Background loading
"On - New (X)".
1. Giga Wing, T7008D 50, V1.000 (the PAL disc). Film from the launch.
   Among the reader's lines you should see
     PAL 60 HZ ON TV: T7008D  50
   Then I expect no
   50/60 question, a centred picture from the first screen, and normal
   speed. Note the speed and the music.
2. Monaco Grand Prix Racing Simulation 2 On-line, T-45006D50, V1.002
   (the PAL disc). Film from the launch. Line expected:
     PAL 60 HZ ON TV: T-45006D50
   Note whether the picture is centred and whole everywhere and the
   speed normal. If the picture is too tall or the bottom is cut off
   anywhere, say where: logo, intro, menu or race.
3. Toy Commander PAL, MK-5102050, V1.021: no PAL 60 HZ line, and it
   plays as before.
If you see
  PAL 60 HZ ON TV: NOT APPLIED - REGION xxxxx
photograph it: the five characters tell me where your console keeps
its region (a dot is a byte that is not a letter or digit).

WHAT THIS FILE IS
The hook put-back reader (a33a7ad36e7e, the one you have now) plus one change
in its start-up stage only: a short list of PAL games that start at
50 Hz on a TV cable. When one of them is loaded exactly (same disc
version, same program file) with a TV cable on an NTSC console, the
stage changes a few bytes of the game's program in memory before it
starts, so the game takes its own 60 Hz path:
- Giga Wing: its own 60 Hz mode, so it skips the 50/60 question.
- Monaco: its own NTSC timing, picture mode and intro movie. This
  covers both changes Derek described (NTSC start-up and the NTSC
  320x240 picture setting); in this game one value carries both.
With a VGA cable, on a European console, or for any other game,
nothing changes. No file on the disc or card changes. Manual copy
only; no updater entry.

GOING BACK
CONTROL/KUI/apps/games/retail-native-cdda.kui is the hook put-back
reader (a33a7ad36e7e), its exact bytes. Copy it the same way.

FILES
KUI/apps/games/retail-native-cdda.kui   357,248 bytes, build b3fd7835b486, CRC 6F3C8087
CONTROL/KUI/apps/games/retail-native-cdda.kui   356,508 bytes, build a33a7ad36e7e, CRC 66909380
INVENTORY.json lists what changes and what stays; SHA256SUMS.txt has
every file's hash.
