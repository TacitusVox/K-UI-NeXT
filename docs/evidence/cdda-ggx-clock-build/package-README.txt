K-UI c720c8237f47: GUILTY GEAR X, MUSIC IN THE FIGHTS
Prepared 27 December 2026, 00:46 CST.
Not run on a console; PC checks only.

WHAT THIS IS
  Your last run showed that the game starts and plays, but the fights
  had no music. The cause: in every frame the game sets one of the
  console's clocks back to its start, and the music reader keeps its
  time by that clock. So its work was almost never due.
  This reader lets that clock run on. It changes two more values in
  the program as it starts, 53 in all. The game itself only measures
  differences between two times, so it does not miss the reset.
  No other game changes.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge
  with the KUI folder there. Three files are replaced:
      KUI/boot.kui                   4,117,896 bytes
      KUI/runtime.kui                the same file
      KUI/apps/games/retail-native-cdda-ggx.kui
                                     377,744 bytes
  Copy all three: this K-UI refuses the game with the old reader file.
  Start the console cold from the boot disc (power on, not Restart
  K-UI).

CONFIRM
  Diagnostics, first line: build c720c8237f47.

SETTINGS
  Games, Options, Background loading: On - New (X)
  Games, Options, CD music: On
  Games, Options, RAM patches: Off
  VMU tools, "Use virtual VMU": Off

ONE LAUNCH
  Guilty Gear X (Japan)  T-2402M V2.000,  CRC-32 8E04D305
  1. ARCADE: pick a fighter and play two fights, one of them to the
     end. Is there music in the fights? Any breaks or noise? Does the
     game run at its normal speed, with the round timer as always?
  2. On the character screen: do voices and sounds sound right?
  3. OPTION, SOUND TEST: play three or four tracks.
  4. Reset once with A+B+X+Y+Start, then one more fight.
  5. While music plays, hold both triggers with A, B, X and Y, without
     Start, until REPORT SAVED TO SD. Take a photo of page 2/2.
     Do this even if there is no music.
  Do not choose HOMEPAGE in the main menu: it leaves the game for a
  web browser that the reader does not cover.

IF IT FAILS
  - "MEMORY FIT: NOT APPLIED" during the start: stop there and tell
    me. The rest of that run would say nothing.
  - A page of text comes up: one photo with every line sharp.
  - It hangs with no page: tell me the stage and the two fighters.
  - K-UI refuses to start it: a photo of the text.

CONTROL: NONE
  Only this one disc changes. Every other CD music reader still builds
  to the bytes on your card.

BRING BACK
  KUI/SURVEY/STREAM.TXT and KUI/apps/games/launch-timing.txt, the
  photo of page 2/2, and one line on what you heard.

TO GO BACK
  Copy the KUI folder inside 2-BACK onto the card: K-UI 4608641b5551
  and its reader file.

SIZE OF K-UI
  4608641b5551: 4,117,896 bytes. c720c8237f47: 4,117,896 bytes
  (+0 bytes).

NOT IN THIS ZIP
  Other readers, banks, settings, cards, saves, games. The sample
  disc (Taikenban) is not covered yet: K-UI still refuses it. No
  update package.
