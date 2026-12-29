K-UI 34d0631a92ed: CD MUSIC FOR FOUR MORE DISCS
Prepared 26 December 2026, 18:47 CST.
Not run on a console; PC checks only.

WHAT THIS IS
  Reel Fishing Wild, South Park Rally (US) and both Virtual-On discs
  get their CD music. Their reader lives in memory that your four
  memory maps showed unused.
  Roadsters gets its reader without the crash page. That page came
  up when you pressed Start after the report.
  Every other game keeps the file it has.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge
  with the KUI folder there. Three files are replaced, one is new:
      KUI/boot.kui                   4,114,592 bytes
      KUI/runtime.kui                the same file
      KUI/apps/games/retail-native-cdda-rd.kui
                                     378,044 bytes
      KUI/apps/games/retail-native-cdda-b2.kui   (new)
                                     376,064 bytes
  Start the console cold from the boot disc (power on, not Restart
  K-UI).

CONFIRM
  Diagnostics, first line: build 34d0631a92ed.

SETTINGS
  Games, Options, Background loading: On - New (X)
  Games, Options, CD music: On
  Games, Options, RAM patches: Off
  VMU tools, "Use virtual VMU": Off

START EACH GAME ONCE, IN THIS ORDER
  1. South Park Rally (US)    T-8116N V1.001,  CRC-32 0DE05EEF
     Menus, then one whole race. If a page of text comes, it is most
     likely right at the start: take a photo.
  2. Reel Fishing Wild (US)   T44303N V1.001,  CRC-32 E83BBCDA
     Fish at one place until you land something. Then go on to
     another place, a big or late one if you can. This game has the
     least room to spare, so play it a little longer than the rest.
  3. Virtual-On (US)          T13004N V1.000,  CRC-32 C1D17DBD
     Menus, one whole match, then one other mode.
  4. Virtual-On (Japan)       HDR-0040 V1.012, CRC-32 BB79F8CE
     The same. The fuller the screen, the better the test.
  5. Roadsters, one version, either one, a minute is enough.

  In each: does the music play? Does it drop out? Is any picture
  garbled?
  Then, while music plays, hold both triggers with A, B, X and Y,
  without Start, until REPORT SAVED TO SD.
  After the report press Start: the console should restart into
  K-UI. In Roadsters that is the thing to check.

  If one game fails, go on with the next. They do not depend on each
  other.

IF ONE FAILS
  - A page of text comes up: one photo with every line sharp.
  - It hangs, or the picture goes wrong, with no page: tell me where
    in the game. That is an answer too.
  - K-UI refuses to start it: a photo of the text.

CONTROL: NONE
  Only these four discs and the two Roadsters discs use the changed
  files. Every other CD music reader still builds to the bytes on
  your card, and K-UI still gives every other disc the same file.

BRING BACK
  KUI/SURVEY/STREAM.TXT and KUI/apps/games/launch-timing.txt, once,
  after the last game. And what you heard and saw, for each game.

THE MEMORY MAP FILE
  Is KUI/apps/games/retail-native-standalone.kui still the map file
  (74,192 bytes)? Then put your own back (76,232 bytes).

TO GO BACK
  Copy the KUI folder inside 2-BACK onto the card. That is K-UI
  8e4523f98fcf and the Roadsters file that belongs to it. The new b2
  file can stay; that K-UI does not use it.

SIZE OF K-UI
  8e4523f98fcf: 4,113,720 bytes. 34d0631a92ed: 4,114,592 bytes
  (+872 bytes).

NOT IN THIS ZIP
  Other readers, banks, settings, cards, saves, games. No update
  package.
