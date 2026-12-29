K-UI 51b1fc82c79d: FIRE PRO MUSIC FIX, ROADSTERS CRASH PAGE
Prepared 26 December 2026, 15:59 CST.
Not run on a console; PC checks only.

WHAT THIS IS
  1. Fire Pro Wrestling D: a reader file of its own that should stop
     the gaps in the music. A damaged piece of music is now read
     again at once, where it used to wait for the next video frame
     or two. Every piece is still checked.
  2. Roadsters (Europe, US): a TEST reader. It does not fix the
     game. Where the console used to restart after LOADING, it
     should now stop on a page headed GAME CRASH.
  3. K-UI 51b1fc82c79d, which gives those three discs these files.
     Every other game keeps the file it has.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge
  with the KUI folder there. Two files are replaced, two are new:
      KUI/boot.kui                   4,113,720 bytes
      KUI/runtime.kui                the same file
      KUI/apps/games/retail-native-cdda-fp.kui
                                     375,824 bytes (new)
      KUI/apps/games/retail-native-cdda-rd.kui
                                     381,556 bytes (new)
  Start the console cold from the boot disc (power on, not Restart
  K-UI).

CONFIRM
  Diagnostics, first line: build 51b1fc82c79d.

SETTINGS FOR BOTH GAMES
  Games, Options, Background loading: On - New (X)
  Games, Options, CD music: On
  Games, Options, RAM patches: Off
  VMU tools, "Use virtual VMU": Off

GAME 1: FIRE PRO WRESTLING D (Japan, T18805M V1.002, BA71A856)
  Play one match with music, at least a minute of it.
  Does the music still drop out? Does the game run as well as before?
  While music plays, hold both triggers with A, B, X and Y, without
  Start, until REPORT SAVED TO SD.
  Do not press A, B, X, Y and Start together: this reader cannot
  follow the game's own restart and stops.

GAME 2: ROADSTERS, ONE VERSION, WHICHEVER YOU LIKE
  US (T22901N V1.007, F918AAE8) or
  Europe (T22901D 50 V1.010, 702D56A6)
  Start it and let it load as before. Do not hold any buttons.
  - A page headed GAME CRASH: take one photo with every line sharp,
    down to the last row of numbers. Then switch off.
  - It restarts as before, with no page: tell me. That is an answer
    too.
  - It reaches the menu: start a race and tell me how far it gets.

CONTROL: NONE
  Both new files are used by these three discs only. Every other
  reader still builds to the bytes on your card, and K-UI still
  gives every other disc the same file.

BRING BACK
  After Fire Pro: KUI/SURVEY/STREAM.TXT and
  KUI/apps/games/launch-timing.txt, and a few words on the sound.
  For Roadsters: the photo, or what happened.

TO GO BACK
  Copy the KUI folder inside 2-BACK onto the card. That is K-UI
  a4a604100142. It uses the files that are still on the card.

SIZE OF K-UI
  a4a604100142: 4,113,552 bytes. 51b1fc82c79d: 4,113,720 bytes
  (+168 bytes).

NOT IN THIS ZIP
  Other readers, banks, settings, cards, saves, games. No update
  package.
