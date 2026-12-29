K-UI 8e4523f98fcf: ROADSTERS FIX
Prepared 26 December 2026, 17:21 CST.
Not run on a console; PC checks only.

WHAT THIS IS
  Roadsters and our reader used the same piece of memory. The game
  keeps its drawing data at a fixed address, and the end of the
  reader's memory lay over it. The first busy screen then restarted
  the console. Now the game's drawing data start just above the
  reader. That leaves 1.8% (US) or 2.7% (Europe) less room for them.
  K-UI 8e4523f98fcf gives the two Roadsters discs the new file.
  Every other game keeps the file it has.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge
  with the KUI folder there. Three files are replaced:
      KUI/boot.kui                   4,113,720 bytes
      KUI/runtime.kui                the same file
      KUI/apps/games/retail-native-cdda-rd.kui
                                     381,612 bytes
  Start the console cold from the boot disc (power on, not Restart
  K-UI).

CONFIRM
  Diagnostics, first line: build 8e4523f98fcf.

SETTINGS
  Games, Options, Background loading: On - New (X)
  Games, Options, CD music: On
  Games, Options, RAM patches: Off
  VMU tools, "Use virtual VMU": Off

START EACH VERSION ONCE
  US:      T22901N V1.007, CRC-32 F918AAE8
  Europe:  T22901D 50 V1.010, CRC-32 702D56A6
  1. Do the logos run at normal speed? The US ones were very slow.
  2. Press Start at the title. Does the main menu come up?
  3. Run one race. Does the music play?
  4. In the race, does anything flicker or go missing, most of all
     with many cars in view?
  5. In the race, with music playing, hold both triggers with A, B,
     X and Y, without Start, until REPORT SAVED TO SD.
  6. Go back to the main menu.
  Do not press A, B, X, Y and Start together: with this reader that
  ends on a page, not in K-UI.

IF IT STILL FAILS
  - A page of text comes up: take one photo with every line sharp.
  - It restarts with no page: tell me on which screen.

CONTROL: NONE
  Only the two Roadsters discs use the changed file. Every other CD
  music reader still builds to the bytes on your card, and K-UI
  still gives every other disc the same file.

BRING BACK
  KUI/SURVEY/STREAM.TXT and KUI/apps/games/launch-timing.txt, once,
  after both versions. And what you saw, for each version.

TO GO BACK
  Copy the KUI folder inside 2-BACK onto the card. That is K-UI
  51b1fc82c79d and the Roadsters file that belongs to it.

SIZE OF K-UI
  51b1fc82c79d: 4,113,720 bytes. 8e4523f98fcf: 4,113,720 bytes
  (+0 bytes).

NOT IN THIS ZIP
  Other readers, banks, settings, cards, saves, games. No update
  package.
