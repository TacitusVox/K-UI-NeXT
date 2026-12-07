K-UI CD music, Unreal Tournament round 2: the reader carries on
through the level change - CD music reader 859afe7b367c

WHAT I NEED BACK
1. PAL Unreal Tournament with CD music On: does a match start and
   play? Does the CD music play in the match? How many level changes
   did you get through?
2. After the level changes, the RETURN page (both pages, photographed;
   how to get it is in step 6).
3. One line for each no-change game: did it start and play as before?
4. A photo of the Diagnostics page's first line (READ THIS FIRST).
No report file and no times this round.

WHAT THIS ROUND IS
With the stack fix (0cdf4e4cd875), Unreal Tournament reached its
menu with CD music, and starting a match showed a RETURN page, as
predicted.
The reason: at every level change the game starts its memory pool a
second time, which would hand the reader's own memory back to the
game. The reader stopped there rather than let that happen.

This reader lets the game start its pool again, using the game's own
code, and then puts its own memory back exactly where it was before
the match. It does this only for Unreal Tournament (the PAL disc and
the US UTDC.BIN, recognised by their exact bytes). Every other game
takes the same path as before.

What changes:
1. The CD music reader, build 859afe7b367c (yours is 0cdf4e4cd875).
2. Nothing else. K-UI stays f6210a1bc96f. No menu, start-up or updater
   change.

Not known yet (only the console can tell):
- whether the CD music keeps playing in a match. The game restarts
  its own sound at a level change, and that part was not read;
- whether the largest maps fit beside the reader's memory.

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
    Launch it. Start a match (any mode). Expected: the map loads, with
    no reader page. Play a minute: controls, the game's sounds and the
    announcer. Listen for the CD music.
 5. Leave or finish the match, go back to the menu and start another.
    Do this three or more times. If you can, try one of the largest
    maps once. Count the level changes.
 6. Then press A+B+X+Y+Start together. Expected: the RETURN page.
    Photograph both of its pages. HEAP RESTARTS should equal the
    number of level changes.
 7. No change expected (one launch each, same settings as before):
    POD SpeedZone with CD music On (the menus, one race), and one other
    game that played with CD music (Donald Duck, L.O.L. or Yume no
    Tsubasa).
 8. Back to normal play: VMU tools, "Use virtual VMU": On.

HOW I WILL READ THE RESULT
- Matches load and play, and HEAP RESTARTS matches your count: the
  reader carried on as designed.
- A reader page with a code from 0x31 to 0x36, or phase 9 with code
  0x57 to 0x59: the reader refused at the level change or at start-up.
  The page's AT, VALUE and EXPECT name what differed. Photograph it.
- A RETURN page as the first match loads, like last time: the card
  may still have the old reader. Check the build on that page.
- The game hangs or crashes inside a level, with no page: tell me
  which map and how long it ran. That may be the game's memory pool
  running short beside the reader.
- The music stops at a level change while the game plays on: tell me.
  That is the game's own sound restart, a separate question.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- A stop page, a hang, a crash or a restart: note what you did just
  before. Power off.

GOING BACK
CONTROL/KUI/apps/games/retail-native-cdda.kui is the reader you have
now (0cdf4e4cd875), its exact bytes. Copy it over the card's
KUI/apps/games/retail-native-cdda.kui the same way.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-cdda.kui
  Replaced. CD music reader build 859afe7b367c, 359,832 bytes,
  payload CRC32 A2C19641.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Not copied unless you go back. Build 0cdf4e4cd875, 357,456 bytes,
  payload CRC32 138CFB0F.
INVENTORY.json, SHA256SUMS.txt
  What changes and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
K-UI (boot.kui and runtime.kui stay f6210a1bc96f), every other
reader and helper under KUI/apps, the report file, updater packages,
saved K-UI banks and their selection records, settings, virtual VMU
cards, saves and games.

Checked on the computer only: the game's own level-change code, pool
code and the reader's built handler run together in a model of the
console's processor, through five level changes, for both discs;
every refusal was tried; every other reader's bytes are unchanged.
Not yet run on a console.
