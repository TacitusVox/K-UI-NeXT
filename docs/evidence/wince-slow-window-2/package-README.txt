WINDOWS CE READERS: SHORTER SLOWDOWN, AND TWO EUROPEAN DISCS
Prepared 28 December 2026, 22:54 CST.
Not run on a console; PC checks only.

WHAT THIS IS
  1. Shorter slowdown. When a byte is lost, a Windows CE reader reads
     the card at half speed for a while. That was 16 blocks, up to
     64 when losses kept coming. Here it is 2 blocks, up to 16. It is
     the only change in the 49 CD music readers and in ce-boot.kui,
     the reader for CD music Off (96caf34c4214).
  2. New: CD music readers for the European discs of KISS Psycho
     Circus and Nightmare Creatures II. They keep the old slowdown,
     so their first run tests the disc support alone.
  No K-UI in this ZIP. It needs the one you have.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge.
  Start the console cold from the boot disc (power on, not Restart
  K-UI). Leave KUI/SURVEY/STREAM.TXT as it is: this round fills four
  of its slots.

CONFIRM
  Diagnostics, first line: build fd3df5a0f801. If it shows another
  build, copy the ZIP of 28 December 20:29 first, then this one.

SETTINGS
  Games, Options, Background loading: On - New (X)
  Games, Options, CD music: Off for Maximum Pool, On for the rest
  Games, Options, RAM patches: Off
  VMU tools, "Use virtual VMU": Off

SAVING THE REPORT (all but Maximum Pool)
  At the end, in the game, hold both triggers and A, B, X and Y for
  three seconds, without Start. Wait for REPORT SAVED TO SD - POWER
  OFF. If nothing happens after five seconds, press A+B+X+Y+Start.

ONE LAUNCH OF EACH, a few minutes of play
  The code is the CRC-32 of the disc's 0WINCEOS.BIN.
  1. Maximum Pool (US)  T11010N V1.004  CRC not on record
     CD music OFF (it has no CD music). It runs on ce-boot.kui. Is the
     opening smoother, are the menus quicker? At the end press
     A+B+X+Y+Start and take one photo of the page.
  2. Super Runabout (US)  T12509N V1.005  A24BB3E1
     It loses the most bytes. Loading and the music: quicker, the
     same or worse? Any gap in the music?
  3. KISS Psycho Circus (Europe)  T40506D 50 V1.100  808D6C27
     New reader. Does it start, with music and the right sounds?
  4. Nightmare Creatures II (Europe)  T-9502D-50 V1.004  2D849D78
     New reader. Does it start, with music and the right sounds?
     If K-UI refuses it, copy the disc's files to the card afresh:
     its data files may lie there in at most 6 pieces.

CONTROL
  5. Worms World Party (US)  T22904N V1.001  AC855330
     It played as normal on the last ZIP. Every Windows CE reader
     you have is replaced here; this shows whether they still work.

IF IT FAILS
  Tell me the screen you were on. If a page of text comes up by
  itself, take one photo with every line sharp.

BRING BACK
  KUI/SURVEY/STREAM.TXT, KUI/apps/games/launch-timing.txt, the one
  photo of Maximum Pool, and one line on each game.

TO GO BACK
  Copy the KUI folder inside 2-BACK onto the card: the 50 files of
  the ZIP of 28 December 20:29. The two European readers can stay;
  no other game uses them.

NOT IN THIS ZIP
  K-UI, other readers, banks, settings, cards, saves, games. No
  update package.
