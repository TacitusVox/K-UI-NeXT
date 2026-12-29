K-UI 4608641b5551: CD MUSIC FOR GUILTY GEAR X (JAPAN)
Prepared 26 December 2026, 23:02 CST.
Not run on a console; PC checks only.

WHAT THIS IS
  Guilty Gear X had no CD music for four reasons, all handled here:
  1. It lists its controllers in an unusual way, so K-UI refused it.
  2. It fills with zeros the memory that the music reader uses in
     other games. The reader gets another place, which K-UI frees by
     changing 51 values in the program as it starts.
  3. It has a sound driver of its own. The reader now knows it.
  4. In fights it asks for music in an unusual form.
  No other game changes.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge
  with the KUI folder there. Two files are replaced, one is new:
      KUI/boot.kui                   4,117,896 bytes
      KUI/runtime.kui                the same file
      KUI/apps/games/retail-native-cdda-ggx.kui      (new)
                                     377,728 bytes
  Start the console cold from the boot disc (power on, not Restart
  K-UI).

CONFIRM
  Diagnostics, first line: build 4608641b5551.

SETTINGS
  Games, Options, Background loading: On - New (X)
  Games, Options, CD music: On
  Games, Options, RAM patches: Off
  VMU tools, "Use virtual VMU": Off

ONE LAUNCH
  Guilty Gear X (Japan)  T-2402M V2.000,  CRC-32 8E04D305
  1. Let the title screen run a little. Is the menu music right?
  2. ARCADE: pick a fighter and play two fights, one of them to the
     end. Is there music in the fights? Any breaks, noise, or torn or
     missing graphics? On the character screen: do voices and sounds
     still sound right?
  3. OPTION, SOUND TEST: play three or four tracks.
  4. Reset once with A+B+X+Y+Start, then one more fight.
  5. While music plays, hold both triggers with A, B, X and Y, without
     Start, until REPORT SAVED TO SD. Take a photo of page 2/2.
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
  Copy the KUI folder inside 2-BACK onto the card: K-UI 5ea69e1572cb.
  The new reader file may stay; that K-UI does not use it.

SIZE OF K-UI
  5ea69e1572cb: 4,117,624 bytes. 4608641b5551: 4,117,896 bytes
  (+272 bytes).

NOT IN THIS ZIP
  Other readers, banks, settings, cards, saves, games. The sample
  disc (Taikenban) is not covered yet. No update package.
