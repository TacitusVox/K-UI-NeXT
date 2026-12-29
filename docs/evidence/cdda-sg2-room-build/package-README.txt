K-UI 91586fca9239: THE LOGO FIX, MENU ORDER, SIX SONGS
Prepared 26 December 2026, 13:22 CST.
Not run on a console; PC checks only.

COPY THIS ONLY AFTER ROUND 2 OF THE CD MUSIC DISCS IS DONE.
Round 2 stays on K-UI e842d183f6c4, so that its results belong to one
K-UI. Skip Plasma Sword (Europe), disc 35, until this is on the card.

WHAT THIS IS
  1. A new CD music reader file for Star Gladiator 2 and Plasma
     Sword. The Capcom logo ran out of memory: 224 and 256 bytes too
     little. The game now has 32,768 bytes more there. In return one
     of the game's drawing lists is 5.3% smaller than on the disc; it
     was 4.8% smaller before.
  2. K-UI 91586fca9239, which takes that file. It refuses the old one.
  3. The menu changes you asked for on 25 December: "Refresh
     library" above the scan row, "Get game art and info", "Delete
     this game" second from the bottom, "New or unfinished" as the
     scan's first choice, six more songs, a random first song.
  No other reader on the card changes.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge
  with the KUI folder there. It replaces three files and adds six:
      KUI/boot.kui                   4,113,552 bytes
      KUI/runtime.kui                the same file
      KUI/apps/games/retail-native-cdda-m.kui
                                     376,980 bytes
      KUI/apps/music/breakwater-aica.wav      1,422,284 bytes
      KUI/apps/music/player-two-aica.wav      1,411,258 bytes
      KUI/apps/music/rain-check-aica.wav      1,378,184 bytes
      KUI/apps/music/afterimage-aica.wav      1,598,684 bytes
      KUI/apps/music/daybreak-run-aica.wav    1,664,834 bytes
      KUI/apps/music/glass-elevator-aica.wav  1,532,534 bytes
  The new reader file has the same size as the old one. So check
  that the copy finished without an error.
  Start the console cold from the boot disc (power on, not Restart
  K-UI).

CONFIRM
  Diagnostics, first line: build 91586fca9239.

SETTINGS FOR THE GAMES (cold boot before each)
  Games, Options, Background loading: On - New (X)
  Games, Options, CD music: On
  Games, Options, RAM patches: Off
  VMU tools, "Use virtual VMU": Off

GAMES, ONE LAUNCH EACH
  1. Plasma Sword (US, T1207N V1.001, CRC-32 0B9BD71C)
  2. Star Gladiator 2 (Japan, T1204M V1.002, CRC-32 3235BBF6)
  3. Plasma Sword (Europe, T7005D  50 V1.001, CRC-32 F28415D1),
     only if 1 plays. Get past its 50/60 Hz screen first.
  In each: does it get past the Capcom logo? Then the title, and one
  fight with music. Watch the special moves and other see-through
  effects: missing pieces there would come from the smaller list.
  At the end, while music plays, hold both triggers with A, B, X and
  Y, without Start, until REPORT SAVED TO SD.
  If a screen stands still, do the same there for up to a minute.
  Say if the start is still very slow, and at which screen. This fix
  does not change that.
  Do not press A+B+X+Y+Start in these games.

CONTROL: NONE
  Only these discs use the changed file. Every other reader still
  builds to the bytes on your card.

THE MENUS (when you like, no game needed)
  1. Games, START: the rows are in the order you asked for.
  2. Get game art and info: "Scan for" starts at New or unfinished.
  3. Power on three or four times: the first song should differ.
  4. Breakwater, Player Two, Rain Check, Afterimage, Daybreak Run and
     Glass Elevator play cleanly after Blue Hour.

BRING BACK
  KUI/apps/games/launch-timing.txt, KUI/SURVEY/STREAM.TXT, and a few
  words on each game and on the menus.

TO GO BACK
  Copy the KUI folder inside 2-BACK onto the card. That is K-UI
  e842d183f6c4 with the older file m that belongs to it. The songs may
  stay on the card.

SIZE OF K-UI
  e842d183f6c4: 4,112,636 bytes. 91586fca9239: 4,113,552 bytes
  (+916 bytes, from the menu work). The songs are files on the card
  and add 9,007,778 bytes there.

NOT IN THIS ZIP
  Other readers, banks, settings, cards, saves, games. No update
  package.
