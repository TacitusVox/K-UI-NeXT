K-UI CD music, Unreal Tournament: the game's stack at the top of
memory - CD music reader 0cdf4e4cd875

WHAT I NEED BACK
1. PAL Unreal Tournament with CD music On: how far it gets (menu?
   music?), and a photo or short video of what happens when you start
   a match. A RETURN page there is still EXPECTED this round.
2. One line for each no-change game: did it start and play as before?
3. A photo of the Diagnostics page's first line (READ THIS FIRST).
No report file and no times this round.

WHAT THIS ROUND IS
With round 1's K-UI, Unreal Tournament started with the CD music
reader, but the reader stopped at once on a blue page that said only
"BUILD B3FD7835B486". That page means the reader refused the game's
first memory-pool call. The reason: just before that call, the game
moves its whole stack (the memory it keeps for its calls) from the
usual place near the bottom of memory to the very top. The reader
accepted that call only from the usual place.

This reader also accepts the call from the top of memory, above
everything the reader itself uses at that moment, and only when the
game's memory pool ends below that area. Everything else is as before.

What changes:
1. The CD music reader, build 0cdf4e4cd875 (yours is b3fd7835b486).
2. Nothing else. K-UI stays f6210a1bc96f (round 1's). No menu,
   start-up or updater change. Of your 426 programs, only Unreal
   Tournament moves its stack this way; every other game takes the
   same path as before.

Round 1's plan still holds: the reader should now get UT to its menu
with CD music, and the game's second memory-pool start, when a match
loads, still shows a RETURN page. Carrying on there is round 2.

The US Unreal Tournament does not change: its disc boots a launcher
first, which K-UI still starts.

READ THIS FIRST
- Cold boot: power the console off and on (not Restart K-UI), start
  from the K-UI CD, open Diagnostics on the Home screen and press UP
  until the top line. It must read:
    Running K-UI 3.0 RC1 SD runtime build f6210a1bc96f
  If it names another build, stop and tell me. This file needs that
  K-UI.
- Cold boot the K-UI CD every time (never Restart K-UI from the menu:
  that can start an older K-UI saved on the card).
- Virtual VMU is Off for these runs. If a game saves, put a real VMU
  in controller port A BEFORE you launch.
- A disc you do not have, or do not feel like running: leave it out.

WHAT TO DO
A. On the computer
 1. Copy KUI/apps/games/retail-native-cdda.kui from this archive over
    the one on your card. Nothing else: not boot.kui, not runtime.kui.
    The CONTROL folder holds a file with the SAME NAME (the reader you
    have now). Keep CONTROL on your computer; copy it only to go back.

B. On the console
 2. Cold boot. Diagnostics, top line: build f6210a1bc96f (as above).
    Photograph it.
 3. VMU tools: "Use virtual VMU" Off.
 4. Unreal Tournament, PAL (T-15113D-50). In Games, Options:
       Background loading: On - New (X)
       CD music: On
    Launch it. Expected: the reader's start-up lines, then NO blue
    BUILD page: the intro and menu appear and the CD music plays. Stay
    in the menu a minute, move around it, listen for the music and the
    menu sounds. Then start a match (any mode). Expected: a RETURN
    page as the match loads. Photograph it.
 5. No change expected (one launch each, same settings as before):
    POD SpeedZone with CD music On (the menus, one race), and one game
    of round 2 that played with CD music (Donald Duck, L.O.L. or
    Yume no Tsubasa).
 6. Back to normal play: VMU tools, "Use virtual VMU": On.

HOW I WILL READ THE RESULT
- Menu with music, RETURN page at the match: as predicted; round 2
  (the reader carries on through the level change) is next.
- The blue page with only "BUILD 0CDF4E4CD875": the reader still
  refuses that call. Tell me how long after the launch it appears.
- The blue page with only "BUILD B3FD7835B486": the card still has the
  old reader; the copy did not take.
- A page with text and a number before the menu: one of the reader's
  later start-up checks, which round 1 never reached. The page
  decides.
- Menu with no music, or music without the game's own sound: tell me
  which.
- A RETURN page later than the first match (or none): also a new
  finding; tell me where.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- A stop page, a hang, a crash or a restart: note what you did just
  before. Power off.

GOING BACK
CONTROL/KUI/apps/games/retail-native-cdda.kui is the reader you have
now (b3fd7835b486), its exact bytes. Copy it over the card's
KUI/apps/games/retail-native-cdda.kui the same way.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-cdda.kui
  Replaced. CD music reader build 0cdf4e4cd875, 357,456 bytes,
  payload CRC32 138CFB0F.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Not copied unless you go back. Build b3fd7835b486, 357,248 bytes,
  payload CRC32 6F3C8087.
INVENTORY.json, SHA256SUMS.txt
  What changes and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
K-UI (boot.kui and runtime.kui stay f6210a1bc96f), every other
reader and helper under KUI/apps, the report file, updater packages,
saved K-UI banks and their selection records, settings, virtual VMU
cards, saves and games.

Checked on the computer only: the reader's new check with UT's own
numbers, in a model of the console's processor; the reader's next
start-up steps with UT's own memory-pool code; and every other
reader's bytes unchanged. Not yet run on a console.
