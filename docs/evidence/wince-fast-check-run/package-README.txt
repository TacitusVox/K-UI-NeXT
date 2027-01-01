WINDOWS CE FASTER CHECK TEST
Prepared 29 December 2026, 10:52 CST.
Not run on a console; PC checks only.

WHAT THIS IS
  A test version of ce-boot.kui, the reader for Windows CE games with
  CD music Off (b05740c75bb8). It checks each piece it reads from the
  card with much less work, which leaves the game more time. Like the
  last test it writes down where the time goes and saves that to the
  card. No photos. Your last run is the comparison.
  No K-UI in this ZIP. It needs the one you have.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge.
  Say yes to replacing: the old WCEDATA.BIN too, I have its contents.
  A new one needs 130 MB free.
  Start the console cold from the boot disc (power on, not Restart
  K-UI).

CONFIRM
  Diagnostics, first line: build fd3df5a0f801.

SETTINGS
  Games, Options, Background loading: On - New (X)
  Games, Options, CD music: Off, for every game here
  Games, Options, RAM patches: Off
  VMU tools, "Use virtual VMU": Off

ONE LAUNCH OF EACH
  The code is the CRC-32 of the disc's 0WINCEOS.BIN.
  1. Maximum Pool (US)  T11010N V1.004  AE900B00
     Let the whole intro play, then end it there. Does the sound still
     clip? Is the picture smoother?
  2. Sno-Cross (US)  T40207N V1.000  EEF7C104
     Let its movie play, then end it. Does it still chug? Tell me if
     the picture stands still for some seconds.

ENDING A GAME
  Only about the last two minutes are kept, so end the game right
  after the part that matters. Press A+B+X+Y+Start. The screen turns
    blue     saving, about half a minute. Do not switch off.
    green    saved.
    red      the card did not take it. Tell me which game.
    yellow   nothing to save. Tell me which game.
  Let go, then press Start: the Dreamcast resets.
  If the colour stays after Start, switch off; a green one is saved.

CONTROL
  3. Bust-A-Move 4 (US)  T-8117N V1.001  3F910BA6
     It ran smoothly last time and must still. A minute of play, then
     end it.

BRING BACK
  KUI/WCEDATA/WCEDATA.BIN, zipped first (it is 134 MB and mostly
  empty), and one line on each game.

TO GO BACK
  Copy the KUI folder inside 2-BACK onto the card: the normal
  ce-boot.kui of the ZIP of 28 December 20:29, with the slowdown it
  had before the shorter one. WCEDATA.BIN can then be deleted.

NOT IN THIS ZIP
  K-UI, other readers, banks, settings, cards, saves, games. No
  update package. Do not use this reader for the Japanese discs that
  keep a play history: it may refuse to start them.
