K-UI 486945561b22: GUILTY GEAR X TAIKENBAN (SAMPLE DISC), CD MUSIC
Prepared 27 December 2026, 02:13 CST.
Not run on a console; PC checks only.

WHAT THIS IS
  The fix for the blue page (FAULT CODE 00000100) right after the
  second bootstrap. The game loads its first tune right up to where
  the reader began, and the reader refused to read that close to
  itself. The reader now sits 4 KB higher, and so does the memory
  behind it. No other game changes.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge
  with the KUI folder there. It replaces three files:
      KUI/boot.kui                   4,118,384 bytes
      KUI/runtime.kui                the same file
      KUI/apps/games/retail-native-cdda-ggs.kui
                                     377,744 bytes
  Copy all three. Start the console cold from the boot disc (power on,
  not Restart K-UI).

CONFIRM
  Diagnostics, first line: build 486945561b22.

SETTINGS
  Games, Options, Background loading: On - New (X)
  Games, Options, CD music: On
  Games, Options, RAM patches: Off
  VMU tools, "Use virtual VMU": Off

ONE LAUNCH
  Guilty Gear X Taikenban (Japan)  6107937 V1.001,  CRC-32 3D6E0E02
  1. Does it start and reach the title and the menu?
  2. Pick a fighter. On the character screen and the VERSUS screen: is
     the menu music there, and does it sound right?
  3. Play two or three fights, one of them to the end. Is there music?
     Any breaks or noise? Does the game run at its normal speed?
     Most music tracks on this disc are about ten seconds of filler,
     so one stage may be silent or odd where another is fine. Tell me
     which stage had what.
  4. Watch the pictures: any wrong colours or broken shapes, above all
     on the character, VERSUS and profile screens?
  5. While music plays, hold both triggers with A, B, X and Y, without
     Start, until REPORT SAVED TO SD. Take a photo of page 2/2.
     Do this even if there is no music.

IF IT FAILS
  - "MEMORY FIT: NOT APPLIED" during the start: stop there and tell
    me. The rest of that run would say nothing.
  - A page of text comes up: one photo with every line sharp.
  - It hangs with no page: tell me the screen or stage.
  - K-UI refuses to start it: a photo of the text.

CONTROL: NONE
  Only this one disc changes. Every other CD music reader still builds
  to the bytes on your card.

BRING BACK
  KUI/SURVEY/STREAM.TXT and KUI/apps/games/launch-timing.txt, the
  photo of page 2/2, and one line on what you heard.

TO GO BACK
  Copy the KUI folder inside 2-BACK onto the card: K-UI c720c8237f47.
  That is the K-UI on which the full game worked. The reader file
  may stay; that K-UI does not use it, and refuses this disc.

SIZE OF K-UI
  c720c8237f47: 4,117,896 bytes. 486945561b22: 4,118,384 bytes
  (+488 bytes).

NOT IN THIS ZIP
  Other readers, banks, settings, cards, saves, games. No update
  package.
