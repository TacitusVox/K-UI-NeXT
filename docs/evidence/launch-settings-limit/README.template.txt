K-UI @BUILD@: LAUNCH SETTINGS FOR MORE THAN 128 GAMES
Prepared @DATE@.
Not run on a console; PC checks only.

WHAT THIS IS
  Your K-UI 3a1d5ff7043f with one change: it remembers the options
  of up to 2,048 games. Until now the list was full at 128, and a
  new game's choices were not kept. No reader changes, so the tests
  you are running with 3a1d5ff7043f go on as they are.

COPY
  Copy the KUI folder inside 1-COPY onto the card and let it merge.
  It replaces KUI/boot.kui and KUI/runtime.kui only.
  Start the console cold from the boot disc (power on, not Restart
  K-UI).

CONFIRM
  Diagnostics, first line: build @BUILD@.

ONE CHECK, NO GAME HAS TO START
  1. Games: open a game whose choices were not kept until now.
     Options: change CD music or Background loading.
     Expected: "Saved for this image."
     Until now it said "Not saved."
  2. Power off and on, and open the same game's options again.
     Expected: your choice is still there.
  After that, use this K-UI for your other tests.

BRING BACK
  Every file in KUI/apps/games whose name starts with
  launch-settings. There should be a new one,
  launch-settings-2-a.bin. They hold game paths and options only.

TO GO BACK
  Copy the KUI folder inside 2-BACK: K-UI 3a1d5ff7043f. Your
  settings survive that. It shows the 128 games it already knew and
  the usual defaults for the newer ones, and it leaves their file
  alone. Leave the launch-settings files on the card, and this K-UI
  finds them all again.

SIZE OF K-UI
  3a1d5ff7043f: @BEFORE@ bytes. This one: @AFTER@ bytes
  (@DELTA@ bytes).

NOT IN THIS ZIP
  Readers, banks, settings, cards, saves, games. No update package.
  The fix for the read that never ends, which is a CD music reader
  file in Main, is not part of this either.
