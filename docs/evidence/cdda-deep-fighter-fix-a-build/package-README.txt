Deep Fighter fix A (standalone New reader 2397bf1951ca)
Two launches, CD music Off: Deep Fighter disc 1, then Speed Devils.

FIRST, BEFORE ANYTHING ELSE
Cold boot and check the Diagnostics top line as you always do. It
should read:
   Running K-UI 3.0 RC1 SD runtime build 8132389774cc
That is the K-UI from the Looney Tunes fix ZIP. This ZIP brings no
K-UI. If the line names another build, stop and tell me which
before running anything. No photo is needed.

WHAT THIS ROUND IS
Nothing here has run on a console yet. Host checks only.
On 19 December all four Deep Fighter discs showed the RET page right
at the start. The cause: Deep Fighter checks that disc 1 is in the
drive by reading the disc's header where a real Dreamcast leaves it
in memory. K-UI's reader answered the check but never put the
header there, so the game found no disc and quit to the menu.
Reader 2397bf1951ca is your installed standalone reader
5032d31d211d plus one change: when a game makes that check, the
reader also copies the disc's 256-byte header to that place, as
the Dreamcast does. Every other reader stays exactly as it is.

What changes:
1. KUI/apps/games/retail-native-standalone.kui is replaced by reader
   2397bf1951ca (72,884 bytes).
2. RESTORE/ holds a copy of your installed standalone reader
   5032d31d211d (72,848 bytes). Do not copy it now; it is your way back.

WHAT I NEED BACK, IN THIS ORDER
1. KUI/apps/games/launch-timing.txt from the card, as it is. Send
   this one first: it names the reader that ran each launch.
2. For each game, one line: did it start, how far did you play, and
   what stopped it if anything.
3. For any stop page (RET, GD STOP or another): a photo of the
   page. No videos.
4. If K-UI refuses a game: the refusal text exactly as the page
   shows it. Then on the Diagnostics page press Y to save the log,
   and send me that diagnostics.txt.

THE STEPS
 1. Power off. Put the card in the computer.
 2. The card's KUI/apps/games/retail-native-standalone.kui:
    - If you are still doing the RAM-map runs, it is the map build
      51494846b661 (74,192 bytes). Copy it to a folder on the computer
      (call it MAP) so you can put it back for the map runs.
    - Otherwise keep your own backup as it is.
 3. Copy KUI/apps/games/retail-native-standalone.kui from this ZIP
    to KUI/apps/games/ on the card, replacing what is there. Do not
    copy RESTORE/. Keep every other file on the card.
 4. Card check: KUI/apps/games/retail-native-standalone.kui is
    72,884 bytes.
 5. Cold boot from the K-UI CD. Diagnostics, top line names build
    8132389774cc.

THE RUNS (one launch each)
Settings for both:
   Games, Options, Background loading: On - New (X)
   Games, Options, CD music: Off
   Games, Options, RAM patches: Off
   VMU tools, "Use virtual VMU": Off
Cold boot from the K-UI CD before each launch.
 T1  Deep Fighter disc 1 (PAL, T17704D 05 V1.002, CRC-32 A0CB8AAD)
     Look for: no RET page at the start. Then the intro and menus,
     and play into the first mission if you can. Note how far you
     got and anything odd (a page, a freeze, a black screen).
 C1  Speed Devils (US, T17702N V1.004, CRC-32 5CC79176)
     The control. It played on your standalone reader on 7 December.
     Look for: it boots and races as before.

WHY THIS CONTROL
The new code runs only when a game makes the disc check, and Deep
Fighter is the test of it. But the change shifts a little of the
reader's memory for every game on this reader. Speed Devils played
on your installed standalone reader, and it works the reader hard,
so it shows the shifted layout still serves a game. Host checks show
every other reader's bytes unchanged.

AFTER THE RUNS
- If you are still doing the RAM-map runs: copy the map build back
  from your MAP folder before the next map run.
- If you are done with them: keep reader 2397bf1951ca until I read the
  result, or put back RESTORE/KUI/apps/games/retail-native-
  standalone.kui (or your own backup) if anything misbehaves.

The timing file should name reader 2397bf1951ca, payload CRC 26862E0F.
