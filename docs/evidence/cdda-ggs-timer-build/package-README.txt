K-UI 280b03a9201e: GUILTY GEAR X TAIKENBAN (SAMPLE DISC), MUSIC GAPS
Prepared 27 December 2026, 09:57 CST.
Not run on a console; PC checks only.

WHAT THIS IS
  A fix for the short music gaps in the Taikenban. The reader now uses
  a spare timer of the console, so it recovers from a lost byte in
  about 3 ms instead of up to 17 ms. The disc left two timers free,
  but marked them in a way the reader took for "in use". That this is
  the cause of the gaps is likely, not proven: this run shows it.
  No other game changes.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge
  with the KUI folder there. It replaces three files:
      KUI/boot.kui                   4,119,836 bytes
      KUI/runtime.kui                the same file
      KUI/apps/games/retail-native-cdda-ggs.kui
                                     377,744 bytes
  Copy all three. Start the console cold from the boot disc (power on,
  not Restart K-UI).

CONFIRM
  Diagnostics, first line: build 280b03a9201e.

SETTINGS
  Games, Options, Background loading: On - New (X)
  Games, Options, CD music: On
  Games, Options, RAM patches: Off
  VMU tools, "Use virtual VMU": Off

ONE LAUNCH
  Guilty Gear X Taikenban (Japan)  6107937 V1.001,  CRC-32 3D6E0E02
  1. Play at least three fights, about four minutes of music or more.
     Last time the music dropped out in the second fight. Does it
     still drop out anywhere? If so: which fight, which stage?
  2. Does the game run at its normal speed, with no freeze?
  3. While music plays, hold both triggers with A, B, X and Y, without
     Start, until REPORT SAVED TO SD. If you hear a gap, do this right
     after it.

IF IT FAILS
  - A page of text comes up: one photo with every line sharp.
  - It hangs with no page: tell me the screen or stage.
  - K-UI refuses to start it: a photo of the text.

CONTROL: NONE
  Only this one disc changes. Every other reader still builds to the
  bytes on your card.

BRING BACK
  KUI/SURVEY/STREAM.TXT and KUI/apps/games/launch-timing.txt, and one
  line on what you heard.

TO GO BACK
  Copy the KUI folder inside 2-BACK onto the card: K-UI 9c5b7a5da889
  and the disc's reader before this one (it plays, with gaps).

SIZE OF K-UI
  9c5b7a5da889: 4,119,836 bytes. 280b03a9201e: 4,119,836 bytes
  (+0 bytes).

NOT IN THIS ZIP
  Other readers, banks, settings, cards, saves, games. No update
  package.
