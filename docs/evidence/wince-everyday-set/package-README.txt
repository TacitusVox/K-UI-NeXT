WINDOWS CE READERS: THE WHOLE SET, REBUILT ONCE FOR 3.0
Prepared 01 January 2027, 17:49 CST. Build d39d3920a6c8.
Not run on a console. Checked on a PC only.

WHAT THIS IS
  62 files: every CD music reader for Windows CE games, and
  ce-boot.kui, the reader of every Windows CE game with CD music Off.
  - After a lost byte a reader now reads the card at half speed for
    2 blocks, 16 at most. That is new in ce-boot.kui (it was 16 and
    64), in the eight smaller music readers and in two European ones.
  - Resident Evil 2 is the file you tested, unchanged.
  - New: CD music for eight European and Japanese versions.
  - The other 42 differ from yours in their build label only.
  No K-UI in this ZIP, so a K-UI test build on the card stays.

BEFORE YOU COPY
  Finish the Quake III CD music round first. Copy its STREAM.TXT,
  launch-timing.txt, last-launch-a.txt and last-launch-b.txt off the
  card, so that the two rounds do not mix.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge.
  Leave KUI/SURVEY/STREAM.TXT as it is.
  Start the console cold (power on, not Restart K-UI).

SETTINGS
  Games, Options, Background loading: On - New (X)
  Games, Options, CD music: On, except for game 5
  Games, Options, RAM patches: Off
  VMU tools, "Use virtual VMU": Off

FIVE LAUNCHES, a few minutes of play each
  1. Super Runabout (Europe), T7014D 50 V1.002
     It loses the most bytes, so it tests the new slowdown hardest.
     Is loading quick? Any gap in the music, lag or a click?
  2. Sega Rally 2 (Europe), MK-5101950 V1.001
     New reader. Does it start? Is the music right, also after a
     race is started again?
  3. Rainbow Six (Europe), V1.001 or V1.002
     New reader. It has the least memory left. Play one mission.
  4. 4x4 Evolution (US), T41903N V1.001, CD music On
     It played well before with the smaller music reader, so it is
     the control: it should be as good as it was.
  5. 4x4 Evolution (US) again, CD music Off
     This runs on ce-boot.kui. Watch the intro, then one race. Sound
     effects, but no CD music.
  No 4x4 Evolution? Take Sno-Cross (US or Europe) for 4 and 5.

SAVING THE REPORT (games 1 to 4)
  At the end, in the game, hold both triggers and A, B, X and Y for
  three seconds, without Start. Wait for REPORT SAVED TO SD - POWER
  OFF. If nothing happens after five seconds, press A+B+X+Y+Start.

IF IT FAILS
  Tell me the screen you were on, and go on with the next game. If a
  page of text comes up by itself, take one photo with every line
  sharp.

BRING BACK
  KUI/SURVEY/STREAM.TXT, KUI/apps/games/launch-timing.txt, the build
  on the first line of Diagnostics, and a line on each game.

KNOWN ISSUES, not for this round
  - Resident Evil 2 with CD music Off: its movies can still stand
    still. Play it with CD music On.
  - KISS Psycho Circus (US) with CD music On stops for lack of
    memory. Use CD music Off.
  - KISS Psycho Circus (Europe): black screen, as it asks for a 50 Hz
    picture.
  - Wild Metal: no CD music reader fits.

TO GO BACK
  Copy the KUI folder inside 2-BACK onto the card: the last reader
  you were given for each game. Resident Evil 2 is not in it, as its
  file is the same. The eight files in 2-BACK/NEW-FILES.txt had none
  before: delete them from KUI/apps/games, or set CD music Off for
  those games.

NOT IN THIS ZIP
  K-UI, regular-game readers, Armada's virtual VMU reader, banks,
  settings, cards, saves, games. No update package.
