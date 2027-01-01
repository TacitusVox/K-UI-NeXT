K-UI 14a69ce948c1: PACK DISCS, STEP B (QUAKE III ON THE FAST READER)
Diagnostics, first line, must show build 14a69ce948c1 (no photo).
Prepared 01 January 2027, 15:28 CST.
Not run on a console; PC checks only.

WHAT THIS IS
  Quake III Arena (US) can now run on the New background reader, and
  stays on it from its launcher through the movies into the game.
  Before, K-UI stopped this. Your game image is not changed: K-UI
  puts a patched copy of one small file in a file of its own,
  pack-hook-session.bin. No other game is treated differently.
  This K-UI also keeps CD music and Background loading choices for
  more than 128 games.

COPY
  First save your own KUI/apps/games/retail-physical.kui on the PC
  if it is not the one from a K-UI release.
  Copy the KUI folder inside 1-COPY onto the card and let it merge.
  pack-hook-stop.txt and pack-hook-pass.txt in KUI/apps/games do
  nothing any more. Delete them if they are still there.
  Start cold from the boot disc (power on, not Restart K-UI), before
  each launch.

THE GAME, FOR BOTH LAUNCHES
  Quake III Arena (US)  MK-51061  1ST_READ.BIN 1D36993F
  Games, Options:
    CD music: Off
    RAM patches: Off
  VMU tools, "Use virtual VMU": Off
  Look at these just before each launch. Quake III needs them so each
  time. Saves go to a real VMU.

LAUNCH 1. Background loading: New (X)
  When you change the option, K-UI should say "Saved for this image."
  Power off and on once and look again: the choice should still be
  there. If Quake III kept its choices before, please do this with a
  game that did not.
  1. Let the opening movies run for about half a minute. Are picture
     and sound even?
  2. Start a single-player match on the first arena. Count the
     seconds from the last button press until you can move.
  3. Play about three minutes. Does it respond as it should?
  4. Hold A, B, X and Y and press Start: the main menu. Do the same
     again there. Expected: a K-UI page with rows of numbers.
     Please take one photo; it stays about 15 seconds.

LAUNCH 2, THE CONTROL. Background loading: Off
  The same movies, the same arena, the same count, a few minutes of
  play. No page is expected at the end; power off.

ONLY IF LAUNCH 1 FAILS
  That is a stop, a freeze, a restart, or movies that stutter when
  those of launch 2 do not. First save the files named below on the
  PC. Then copy the KUI folder inside 2-ONLY-IF-LAUNCH-1-FAILS and
  repeat launch 1 once. Afterwards delete
    KUI/apps/games/pack-hook-off.txt

BRING BACK
  The photo, the two counts, a line on movies and play for each
  launch, whether the choices were kept, and from KUI/apps/games:
    launch-timing.txt
    last-launch-a.txt and last-launch-b.txt
    every launch-settings*.bin

AFTERWARDS
  Copy the KUI folder inside 3-AFTER: it puts back the usual
  retail-physical.kui. Use your own saved file instead if you saved
  one. You can keep this K-UI. Quake III then uses the fast reader
  whenever it has the settings of launch 1.

IF THE REPORT SAYS "cannot write the hook file"
  Delete KUI/apps/games/pack-hook-session.bin and launch again.
  K-UI makes that file itself.

TO GO BACK
  Copy the KUI folder inside 4-BACK: K-UI 3a1d5ff7043f, the one from
  the last test. It shows default choices for games past the first
  128. Leave the launch-settings files on the card and nothing is
  lost: this K-UI reads them again.

SIZE OF K-UI
  3a1d5ff7043f: 4,144,584 bytes. This one: 4,144,232 bytes
  (-352 bytes).

NOT IN THIS ZIP
  Other readers, banks, settings, cards, saves, games. No update
  package. Every other file on the card is left as it is.
