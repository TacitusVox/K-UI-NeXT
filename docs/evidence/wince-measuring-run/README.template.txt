WINDOWS CE MEASURING RUN
Prepared @PREPARED@.
Not run on a console; PC checks only.

WHAT THIS IS
  A test version of ce-boot.kui, the reader for Windows CE games with
  CD music Off (@LABEL@). It reads the card as the normal one
  does and should not make any game better. It writes down where the
  game's time goes: waiting, working, or held up by the disc, and how
  many pictures it shows. It saves that to the card. No photos.
  No K-UI in this ZIP. It needs the one you have.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge.
  It needs 130 MB free and replaces any old
  KUI/WCEDATA/WCEDATA.BIN.
  Start the console cold from the boot disc (power on, not Restart
  K-UI).

CONFIRM
  Diagnostics, first line: build @GUI@.

SETTINGS
  Games, Options, Background loading: On - New (X)
  Games, Options, CD music: Off, for every game here
  Games, Options, RAM patches: Off
  VMU tools, "Use virtual VMU": Off

ONE LAUNCH OF EACH
  The code is the CRC-32 of the disc's 0WINCEOS.BIN.
@GAMES@

ENDING A GAME
  Only about the last two minutes are kept, so end the game soon
  after the part that matters. Press A+B+X+Y+Start. The screen turns
    blue     saving, about half a minute. Do not switch off.
    green    saved.
    red      the card did not take it. Tell me which game.
    yellow   nothing to save. Tell me which game.
  Let go, then press Start: the Dreamcast resets.
  If the colour stays after Start, switch off; a green one is saved.

CONTROL
@CONTROL@

ALSO, IF YOU LIKE
  KISS Psycho Circus (Europe), CD music Off: only whether it starts.
  Its Windows CE leaves no room for the notes, so it saves next to
  nothing.

BRING BACK
  KUI/WCEDATA/WCEDATA.BIN, zipped first (it is 134 MB and mostly
  empty), KUI/apps/games/launch-timing.txt, and one line on each game.

TO GO BACK
  Copy the KUI folder inside 2-BACK onto the card: the normal
  ce-boot.kui of the ZIP of 28 December 20:29, with the slowdown it
  had before the shorter one. WCEDATA.BIN can then be deleted.

NOT IN THIS ZIP
  K-UI, other readers, banks, settings, cards, saves, games. No
  update package. Do not use this reader for the Japanese discs that
  keep a play history: it may refuse to start them.
