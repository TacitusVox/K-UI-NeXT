K-UI CD music, Unreal Tournament round 3: a lighter check on the
game's frees - CD music reader 1d6ac3d0ead4

WHAT I NEED BACK
1. PAL Unreal Tournament with CD music On: is the match about as fast
   as with CD music Off? Did a match of 10 minutes or more last?
2. How many level changes did you get through, and did one come right
   after the long match?
3. After the level changes, the RETURN page (both pages, photographed;
   how to get it is in step 7).
4. One line for each no-change game: did it start and play as before?
5. A photo of the Diagnostics page's first line (READ THIS FIRST).
No report file and no times this round.

WHAT THIS ROUND IS
With round 2 (859afe7b367c), the level change into a match worked
and the music played, but the match was very slow and then stopped
on a reader page (FAULT 0x30).
The likely reason: every time the game frees memory, the reader
checked the game's whole list of free memory. In a match that list
grows long, so each check got slower, and a list of 1,024 pieces or
more made the check stop the game. That is inferred from the page and
the code, not measured.

This reader no longer reads that list for Unreal Tournament. It still
checks the freed piece itself and the reader's own memory each time.
Every other game keeps the full check.

What changes:
1. The CD music reader, build 1d6ac3d0ead4 (yours is 859afe7b367c).
2. Nothing else. K-UI stays f6210a1bc96f. No menu, start-up or updater
   change.

Not known yet (only the console can tell):
- whether the check was the main cost of the slow match;
- whether a long match and later level changes hold.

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
    Launch it and start a match. Note the map. Is it about as fast as
    with CD music Off? Listen for the CD music.
 5. Play that match for 10 minutes or more.
 6. Right after it, start another match. Then do two more level
    changes (three or more in all). Count them.
 7. Then press A+B+X+Y+Start together. Expected: the RETURN page.
    Photograph both of its pages. HEAP RESTARTS should equal the
    number of level changes.
 8. If you can: the same map with CD music Off, for the speed
    comparison in step 4.
 9. No change expected (one launch each, same settings as before):
    POD SpeedZone with CD music On (the menus, one race), and one other
    game that played with CD music (Donald Duck, L.O.L. or Yume no
    Tsubasa).
10. Back to normal play: VMU tools, "Use virtual VMU": On.

HOW I WILL READ THE RESULT
- Matches about as fast as with CD music Off, the long match lasts,
  and HEAP RESTARTS matches your count: the change did what it was
  meant to.
- A page with FAULT CODE 00000030 again: the reader refused one of
  the game's frees. This reader names no reason on the page (there
  was no room for it); AT is the freed memory. Photograph it.
- A page with code 0x31 to 0x36, or 0x46 or 0x47: the reader's own
  memory changed. AT, VALUE, EXPECT and RESULT name what differed.
  Photograph it.
- Still slow with no page: the check was not the main cost. Tell me
  how slow compared with CD music Off.
- The game hangs or crashes inside a level, with no page: tell me
  which map and how long it ran.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- A stop page, a hang, a crash or a restart: note what you did just
  before. Power off.

GOING BACK
CONTROL/KUI/apps/games/retail-native-cdda.kui is the reader you have
now (859afe7b367c), its exact bytes. Copy it over the card's
KUI/apps/games/retail-native-cdda.kui the same way.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-cdda.kui
  Replaced. CD music reader build 1d6ac3d0ead4, 359,928 bytes,
  payload CRC32 9D5F85A9.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Not copied unless you go back. Build 859afe7b367c, 359,832 bytes,
  payload CRC32 A2C19641.
INVENTORY.json, SHA256SUMS.txt
  What changes and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
K-UI (boot.kui and runtime.kui stay f6210a1bc96f), every other
reader and helper under KUI/apps, the report file, updater packages,
saved K-UI banks and their selection records, settings, virtual VMU
cards, saves and games.

Checked on the computer only: the new check was compared with the old
one on every earlier test case and on lists of up to 1,500 pieces
made by the game's own code, for both discs; a level change after a
long list, every refusal, and random runs of the game's own memory
code were tried; every other reader's bytes are unchanged.
Not yet run on a console.
