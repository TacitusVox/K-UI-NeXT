K-UI CD music, fix H2-A: games that run their whole start again -
CD music reader 201d5199b434

WHAT I NEED BACK
1. Boku Doraemon: after a soft reset in play, did the game come back,
   and could you play on? Any page?
2. Sengoku Turb F.I.D: the same.
3. Rayblade: did play go on through the game's own return to its
   title (game over or the ending) and into a new game? Any page?
4. For each: was there music before the soft reset or the return to
   the title, and after it?
5. If a reader page appears: the whole page, photographed (both of
   its pages), and what you did just before.
6. Afterwards: KUI/SURVEY/STREAM.TXT from the card, and your notes.

WHAT THIS ROUND IS
Four games run their whole start-up again during play: Boku
Doraemon, Rayblade (and its trial) and Sengoku Turb F.I.D. A soft
reset does it in Doraemon and Sengoku; Rayblade does it on its own.
Each time, the game sets up its memory pool again, and the reader
stopped with a page (0x100), because it could not keep its own part
of that pool.

This reader lets those four games set up their pool again and keeps
its part in the same place, as it already does for Unreal
Tournament, Heisei Mahjong and Spec Ops. Every other game is as
before.

What to expect with the music: the start-up also resets the
console's interrupt table, which the CD music needs. So after the
soft reset (or Rayblade's return to its title) the music will most
likely stop for good, while play goes on. That is expected and is
the next fix (H2-B). This round answers only whether play carries
through.

What changes:
1. The CD music reader, build 201d5199b434 (yours is 1d54e56020a9,
   fix A). Everything earlier rounds did stays.
2. Nothing else. K-UI stays 945f4e0a836c. No menu, start-up or updater
   change.

READ THIS FIRST
- Cold boot: power the console off and on (not Restart K-UI), start
  from the K-UI CD, open Diagnostics on the Home screen and check
  that its first line reads:
    Running K-UI 3.0 RC1 SD runtime build 945f4e0a836c
  If it names another build, stop and tell me.
- Cold boot the K-UI CD every time (never Restart K-UI from the menu:
  that can start an older K-UI saved on the card).
- Virtual VMU is Off for these runs. If a game saves, put a real VMU
  in controller port A BEFORE you launch.

WHAT TO DO
A. On the computer
 1. Copy KUI/apps/games/retail-native-cdda.kui from this archive over
    the one on your card. Nothing else: not boot.kui, not runtime.kui.
    The CONTROL folder holds a file with the SAME NAME (the reader you
    have now). Keep CONTROL on your computer; copy it only to go back.

B. On the console
 2. Cold boot. Diagnostics, first line: build 945f4e0a836c (as above).
 3. VMU tools: "Use virtual VMU" Off. A real VMU in port A if the
    game saves.
 4. In Games, Options, for each game:
       Background loading: On - New (X)
       CD music: On
 5. Boku Doraemon (T-41802M). Play into a stage, then soft reset:
    hold A+B+X+Y and press Start. Note whether the game comes back,
    then play for a few minutes. If it goes back to K-UI instead,
    you were too early in the game: try again later in play.
 6. Cold boot. Sengoku Turb F.I.D (T-38805M). The same: in play,
    A+B+X+Y+Start, then play on. Use a VGA or composite cable for
    this one: with RGB the game does not start again.
 7. Cold boot. Rayblade (T-42201M). Play until the game returns to
    its title (game over or the ending), then start a new game and
    play for a few minutes.
 8. Note for each: music before and after; any page.
 9. Afterwards: send the notes and KUI/SURVEY/STREAM.TXT.
10. Keep the new reader, or put CONTROL back (GOING BACK).

HOW I WILL READ THE RESULT
- The game comes back after the soft reset with no page, and plays
  on: H2-A works for that game.
- Doraemon passes and Sengoku fails: the game that does not shut its
  controller down first needs its own look.
- A page with 0x100 at the soft reset: either it was an exit to
  K-UI (too early in the game), or the new reader did not take the
  game. The page tells which.
- Music gone after the start again, play going on: expected (H2-B).

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- A stop page, a hang, a crash or a restart: note what you did just
  before. Power off.

GOING BACK
CONTROL/KUI/apps/games/retail-native-cdda.kui is the reader you have
now (1d54e56020a9, fix A), its exact bytes. Copy it over the card's
KUI/apps/games/retail-native-cdda.kui the same way.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-cdda.kui
  Replaced. CD music reader build 201d5199b434, 362,084 bytes,
  payload CRC32 3B02955D.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Not copied unless you go back. Build 1d54e56020a9, 361,576 bytes,
  payload CRC32 C6FFC64B.
INVENTORY.json, SHA256SUMS.txt
  What changes and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
K-UI (boot.kui and runtime.kui stay 945f4e0a836c), every other
reader and helper under KUI/apps, the report file, updater packages,
saved K-UI banks and their selection records, settings, virtual VMU
cards, saves and games.

Checked on the computer only: each of the four games' own start-up
code, run in a model, takes the reader's handler four times in a
row and leaves the reader's memory as it was; the reader without
this change is byte for byte 1d54e56020a9; the reader's other checks
pass. Not yet run on a console.
