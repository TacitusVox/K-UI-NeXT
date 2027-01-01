K-UI @GUI@: WINDOWS CE CD MUSIC, REPORTS SAVED TO THE CARD
Prepared @PREPARED@.
Not run on a console; PC checks only.

WHAT THIS IS
  The ZIP of 28 December 19:03 again, with one change: the 49 CD
  music readers (@LABEL@) save their own report to
  KUI/SURVEY/STREAM.TXT, as the regular games' readers do.
  Use this ZIP instead of that one. Keep that one: if a game
  misbehaves here, its readers show whether the saving is at fault.
  - 49 CD music readers: 27 for games that had none, and new builds
    of the 22 you already have.
  - The regular Windows CE loader, on the SCI3 card driver.
  - K-UI RC2 with the one change Nightmare Creatures II needs.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge
  with the KUI folder there. Start the console cold from the boot
  disc (power on, not Restart K-UI).
  Look for KUI/SURVEY/STREAM.TXT on the card. If there is none,
  copy the KUI folder inside 3-IF-NO-STREAM-FILE too. If there is
  one, keep it: each launch takes its next empty slot.

CONFIRM
  Diagnostics, first line: build @GUI@.

SETTINGS
  Games, Options, Background loading: On - New (X)
  Games, Options, CD music: On (Off for game 1). Set it for each
  game: K-UI starts most of these with it Off.
  Games, Options, RAM patches: Off
  VMU tools, "Use virtual VMU": Off

SAVING THE REPORT (games 2 to 7)
  When a game starts, the last lines before it say
    REPORT SAVES TO SLOT nnn
  At the end, in the game, hold both triggers and A, B, X and Y for
  three seconds, without Start. The game ends and a page comes up
  that says REPORT SAVED TO SD - POWER OFF. Then switch off.
  If nothing happens after five seconds, press A+B+X+Y+Start: that
  saves the report too. Tell me which games needed it. The hold only
  works once the game has asked for CD music.
  If the page says NOT SAVED, take one photo of it.

ONE LAUNCH OF EACH (US discs), a few minutes of play
  The code is the CRC-32 of the disc's 0WINCEOS.BIN.
@GAMES@
  For every game: does it start, is there music where it should be,
  are the other sounds right, and is there lag, a gap or a click?

CONTROL
  7. Worms World Party  T22904N V1.001  AC855330  CD music On
     It played well on an earlier build of this reader. It is here
     because the ZIP replaces the reader of every Windows CE game
     that already works. If it is wrong, the reader is at fault and
     not the new games.
  The regular games need no control: their readers are not in this
  ZIP and still build to the bytes on your card.

LATER, IF YOU LIKE
  Any other Windows CE game with CD music On, Greatest Arcade Hits
  2 among them. Rainbow Six has the least memory left beside the
  music. Some discs, such as Resident Evil 2, have one track and
  may play it only at the title or in menus.
  Five games have a reader but never ask for CD music: Atari
  Anniversary Edition, Hoyle Casino, StarLancer, Who Wants to Beat
  Up a Millionaire and Marionette Company 2. Skip those.

IF IT FAILS
  Tell me the screen you were on. If a page of text comes up by
  itself, take one photo with every line sharp: some of those pages
  are not saved.

BRING BACK
  KUI/SURVEY/STREAM.TXT, KUI/apps/games/launch-timing.txt, the one
  photo of game 1, and one line on each game.

TO GO BACK
  Copy the KUI folder inside 2-BACK onto the card: K-UI 3.0 RC2
  (a41ab75b56b9) and the Windows CE files that came with it. Then
  delete the 27 files listed in 2-BACK/NEW-FILES.txt from
  KUI/apps/games, or keep CD music Off for those games.

SIZE OF K-UI
  RC2 a41ab75b56b9: @OLDBYTES@ bytes. @GUI@: @GUIBYTES@
  bytes (@DELTA@). The same file as in the ZIP of 28 December.

NOT IN THIS ZIP
  Other readers, banks, settings, cards, saves, games. No update
  package. The virtual VMU for Windows CE stays Armada (US) only.
