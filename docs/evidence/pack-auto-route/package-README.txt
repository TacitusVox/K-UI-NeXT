K-UI de6b722b12a8: PACK GAMES WITHOUT SPECIAL SETTINGS
Diagnostics, first line, must show build de6b722b12a8 (no photo).
Prepared 01 January 2027, 19:32 CST.
Not run on a console; PC checks only.

WHAT THIS IS
  A disc whose menu starts other games fails on our fast readers. So
  far you had to turn Background loading and CD music off for each.
  This K-UI knows those discs by their product number and uses the
  pack reader for them, whatever the two settings say. It is the
  reader that ran Generator for you in December, now with a file name
  of its own. Your saved settings are not changed.
  Sega Smash Pack gets its own reader in the same way.
  This K-UI also holds everything of e6383b4df9b7: NFL Blitz,
  Arabian Nights, Lodoss War and Mr. Driller.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge:
    KUI/boot.kui and KUI/runtime.kui               4,146,848 bytes
    KUI/apps/games/retail-native-foreground.kui    73,728 bytes, new
    KUI/apps/games/retail-native-cdda-sm2.kui      378,228 bytes
  The last one is the file of the NFL Blitz ZIP. Copy all of it.
  Start cold from the boot disc (power on, not Restart K-UI).

SETTINGS, FOR THE THREE PACK DISCS
  Games, Options, on purpose the ones that failed before:
    Background loading: On - New (X)
    CD music for this game: On
    RAM patches: Off

THE TEST, IN THIS ORDER
  1. DreamOn 4 (Europe)   8320011 50   V1.000
       0DREAMON.BIN CRC-32 9E1636BD
     Start Toy Commander from its menu, the one that failed with
     both settings on. Play a minute.
  2. Dreamcast Generator (US)   51034   V1.002
       1ST_READ.BIN CRC-32 0DF1FD41
     Start any game from its menu. Play a minute.
  3. Sega Smash Pack (US)   MK-51146   V1.002
       1ST_READ.BIN CRC-32 C28E5F94
     VMU tools, "Use virtual VMU": Off. Press A: K-UI must refuse
     and say that it needs Virtual VMU On. Then set it On and start
     the disc. Start one game from its menu. Afterwards set the
     virtual VMU back to the way you had it.
  In 1 and 2 there is no CD music, and loading is slower. That is
  expected. Saves there go to a real memory card.

CONTROL: ONE ORDINARY GAME
  Any game you know well, with its usual settings. It must start as
  always. K-UI now looks at every disc for a moment before it picks
  the reader, so this shows that nothing else moved.

ONLY IF YOU LIKE
  Any other DreamOn, an Official Dreamcast Magazine disc or a
  Japanese demo disc. Only four such discs have ever been run, so
  each one more tells us something. A demo made with Windows CE
  probably does not start.

IF IT STOPS
  A page of text: one photo with every line sharp.
  A black or frozen screen: tell me the disc, which game you chose,
  and where you were.

BRING BACK
  One line on each disc, and from the card:
    KUI/apps/games/launch-timing.txt
    KUI/apps/games/last-launch-a.txt and last-launch-b.txt

TO GO BACK
  Copy the KUI folder inside 4-BACK: K-UI e6383b4df9b7. The new
  reader file may stay; that K-UI does not use it.

SIZE OF K-UI
  e6383b4df9b7: 4,145,196 bytes. This one: 4,146,848 bytes
  (+1652 bytes).

NOT IN THIS ZIP
  Other readers, banks, settings, cards, saves, games. No update
  package. Every other file on the card is left as it is.
