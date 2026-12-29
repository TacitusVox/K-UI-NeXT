K-UI a4a604100142: MUSIC FOR FIRE PRO WRESTLING D
Prepared 26 December 2026, 14:57 CST.
Not run on a console; PC checks only.

WHAT THIS IS
  1. A new CD music reader file for six discs. Its one change is for
     Fire Pro Wrestling D: the game kept every sound channel for
     itself, so the music had none and stayed silent. It now asks
     for two fewer music voices (38 of 40), and the CD music gets
     those two channels. Its 24 sound effect channels stay.
  2. K-UI a4a604100142, which takes that file. It refuses the old one.
     Nothing else in K-UI changes.
  No other reader on the card changes. The Speed Devils and logo
  fixes stay.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge
  with the KUI folder there. It replaces three files:
      KUI/boot.kui                   4,113,552 bytes
      KUI/runtime.kui                the same file
      KUI/apps/games/retail-native-cdda-b1.kui
                                     375,760 bytes
  boot.kui and runtime.kui have the same size as the old ones. So
  check that the copy finished without an error.
  Start the console cold from the boot disc (power on, not Restart
  K-UI).

CONFIRM
  Diagnostics, first line: build a4a604100142.

GAME 1: FIRE PRO WRESTLING D (Japan, T18805M V1.002, BA71A856)
  Games, Options, Background loading: On - New (X)
  Games, Options, CD music: On
  Games, Options, RAM patches: Off
  VMU tools, "Use virtual VMU": Off
  Is there music in the menus? Then one match: music, and do the
  hits, voices and crowd still sound right?
  While music plays, hold both triggers with A, B, X and Y, without
  Start, until REPORT SAVED TO SD.
  Do not press A, B, X, Y and Start together: this reader cannot
  follow the game's own restart and stops.

GAME 2: ROADSTERS (Europe, T22901D 50 V1.010, 702D56A6)
  Nothing in this ZIP changes this game. It is a question.
  Set CD music Off and Background loading Off, the rest as above.
  Cold boot. Does it reach the main menu, or does the console
  restart after the loading screen as before?
  If it reaches the menu, start one race.

CONTROL: NONE
  Six discs use the changed file. The change acts on Fire Pro only;
  for the other five the checks and the reader's code are the same.
  Every other reader still builds to the bytes on your card.

BRING BACK
  After Fire Pro: KUI/apps/games/launch-timing.txt and
  KUI/SURVEY/STREAM.TXT, and a few words on how it sounds.
  For Roadsters: only what happened.

TO GO BACK
  Copy the KUI folder inside 2-BACK onto the card. That is K-UI
  8a5fbcc53b51 with the older file that belongs to it
  (375,692 bytes).

SIZE OF K-UI
  8a5fbcc53b51: 4,113,552 bytes. a4a604100142: 4,113,552 bytes
  (no change).

NOT IN THIS ZIP
  Other readers, banks, settings, cards, saves, games. No update
  package.
