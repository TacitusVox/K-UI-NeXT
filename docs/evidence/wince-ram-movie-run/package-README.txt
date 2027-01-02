WINDOWS CE RAM MOVIE TEST
Prepared 29 December 2026, 15:15 CST.
Not run on a console; PC checks only.

WHAT THIS IS
  A test version of ce-boot.kui (25716576308a) for one game, Maximum
  Pool. It loads each of the four opening movies into spare RAM first
  and plays it from there, so the card rests while a movie plays.
  It answers one question: is our reading what spoils that intro, or
  does the game's own movie player do that?
  No K-UI in this ZIP. It needs the one you have.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge.
  Say yes to replacing: the old WCEDATA.BIN too, I have its contents.
  Start the console cold from the boot disc (power on, not Restart
  K-UI).

CONFIRM
  Diagnostics, first line: build fd3df5a0f801.

SETTINGS
  Games, Options, Background loading: On - New (X)
  Games, Options, CD music: Off
  Games, Options, RAM patches: Off
  VMU tools, "Use virtual VMU": Off

ONE LAUNCH, ONE GAME
  Maximum Pool (US), T11010N V1.004, 0WINCEOS.BIN CRC-32 AE900B00.
  Touch nothing and let all four opening movies play once. End it
  when the title screen shows.
  EXPECT A PAUSE OF 2 TO 4 SECONDS BEFORE EACH MOVIE. That is the
  loading, not a fault. No pause at all means the test did not work:
  tell me.
  What matters is the movies themselves, once they run:
    Does the sound still clip?
    Is the picture smooth, better than before, or the same?
  Do not play a game with this reader; it is only for the intro.

ENDING IT
  Press A+B+X+Y+Start. The screen turns
    blue     saving, under a minute. Do not switch off.
    green    saved.
    red      the card did not take it. Tell me.
    yellow   nothing to save. Tell me.
  Let go, then press Start: the Dreamcast resets.
  If the colour stays after Start, switch off; a green one is saved.

CONTROL
  None. This change acts on this one disc only; PC checks show that
  the normal reader is unchanged with it.

BRING BACK
  KUI/WCEDATA/WCEDATA.BIN, zipped first (51 MB), and a line on
  the sound and one on the picture.

TO GO BACK
  Copy the KUI folder inside 2-BACK onto the card: the normal
  ce-boot.kui of the ZIP of 28 December 20:29. Do this before playing
  other Windows CE games. WCEDATA.BIN can then be deleted.

NOT IN THIS ZIP
  K-UI, other readers, banks, settings, cards, saves, games. No
  update package.
