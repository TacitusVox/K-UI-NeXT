K-UI e6383b4df9b7: CD MUSIC IN NFL BLITZ 2000 AND 2001,
ARABIAN NIGHTS AND RECORD OF LODOSS WAR (JAPAN)
Diagnostics, first line, must show build e6383b4df9b7 (no photo).
Prepared 01 January 2027, 19:20 CST.
Not run on a console; PC checks only.

WHAT THIS IS
  NFL Blitz 2000 stopped on the blue page because it reads its sound
  files from the disc straight into the sound chip's memory, and our
  readers refuse that. One new reader file makes the game read them
  into its own memory first and copy them over, as Hydro Thunder has
  done since December.
  - NFL Blitz 2001 and Arabian Nights get the same change.
  - Arabian Nights and Lodoss War also ask for a little less memory,
    so that they fit beside the reader.
  - If the reader must still refuse a disc request, its page now
    prints that request.
  Mr. Driller (Japan) now starts with Background loading Off and CD
  music Off, unless you saved other options for it: with either one
  it does not get the memory that it asks for.
  No other game changes. The files of your games are not touched.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge:
    KUI/boot.kui and KUI/runtime.kui             4,145,196 bytes
    KUI/apps/games/retail-native-cdda-sm2.kui    378,228 bytes, new
  Copy all three. Start cold from the boot disc (power on, not
  Restart K-UI).

SETTINGS, FOR EACH GAME
  Games, Options:
    Background loading: On - New (X)
    CD music for this game: On     (not on by default, set it)
    RAM patches: Off
  VMU tools, "Use virtual VMU": Off.

ONE LAUNCH OF EACH, IN THIS ORDER
  The boot screen shows MEMORY FIT: and the disc's number. If that
  line is missing or says NOT APPLIED, stop there and tell me.
  1. NFL Blitz 2000 (US)   T-9703N   one of your two copies:
       V2.000   1ST_READ.BIN CRC-32 8781A65E
       V1.002   1ST_READ.BIN CRC-32 3209E0DF
     Title for a minute, main menu, then a kickoff and a few plays.
  2. Arabian Nights (US)   T41405N V1.001
       1ST_READ.BIN CRC-32 2555B9C2
     Title for a minute, then start the first level.
  3. NFL Blitz 2001 (US)   T9712N V1.001
       1ST_READ.BIN CRC-32 247C466E
     As NFL Blitz 2000.
  4. Record of Lodoss War (Japan)   T27903M V1.001
       1NOSDC.BIN CRC-32 55D54262
     Let the opening run, then the title, then start a game.
  In each: does it start, are voices and sound effects right, and on
  which screens is there CD music? After three minutes without music
  stop and say "none".
  While music plays, or before you stop, hold both triggers with A,
  B, X and Y, without Start, until REPORT SAVED TO SD.
  If one fails, go on with the next: their changes are separate.
  Known: single wrong frames while a screen loads, as in Hydro
  Thunder. Just say if you see them.

ONLY IF YOU LIKE
  Your other copy of NFL Blitz 2000, or the European one
  (T-9703D-50 V1.006, 1ST_READ.BIN CRC-32 F58D2338).
  Mr. Driller (Japan), T1402M V1.002, 1ST_READ.BIN CRC-32 D9BF6FD9:
  leave its options as K-UI shows them, both Off. Does it play?

CONTROL: NONE
  No other game takes the new file, and every other CD music reader
  still builds to the bytes on your card.

IF IT STOPS
  A page of text: one photo with every line sharp.
  A black or frozen screen: hold the six buttons above for three
  seconds, and tell me where you were.

BRING BACK
  One line on each game, and from the card:
    KUI/SURVEY/STREAM.TXT
    KUI/apps/games/launch-timing.txt
    KUI/apps/games/last-launch-a.txt and last-launch-b.txt

TO GO BACK
  Copy the KUI folder inside 4-BACK: K-UI a7c675bbcd79, the one you
  ran Quake III on. The new reader file may stay; that K-UI does not
  use it.

SIZE OF K-UI
  a7c675bbcd79: 4,144,712 bytes. This one: 4,145,196 bytes
  (+484 bytes).

NOT IN THIS ZIP
  Other readers, banks, settings, cards, saves, games. No update
  package. Every other file on the card is left as it is.
