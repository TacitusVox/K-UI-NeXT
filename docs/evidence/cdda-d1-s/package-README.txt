K-UI CD music, fix S: Speed Devils' mode change -
CD music reader 8e900dc4b1a8

WHAT I NEED BACK
1. A photo of the Diagnostics page's first line (READ THIS FIRST).
2. Speed Devils (US): did it get past the intro into the menus, and
   how many mode changes (menu, race, menu) did it get through?
3. Did the controls work, and did the music come back after each
   mode change? Roughly how long was it silent each time?
4. If any reader page appears: both of its pages, photographed.
5. E or J Speed Devils, if you have one: the same three answers.
No report file and no times this round.

WHAT THIS ROUND IS
In round D-1 the US Speed Devils started, showed the Sofdec intro and
then stopped on the CD music reader's page (FAULT CODE 1).
The likely reason: when the game changes mode it shuts its
controller driver down and starts it again. The reader was waiting
for the end of a controller transfer the driver had started; that
end never came, and the next start looked wrong to the reader.
That is read from the page and the game's program, not measured on a
console.

This reader notices that case. When the driver is running again and
the controller transfer is idle, it lets go of the transfer that
never ended and goes on. It counts each time (DRIVER RESTARTS, on
the reader's page). If anything about that moment looks wrong, it
still stops as before, and the page's RESULT names which check
failed (00070001 to 00070007).

What changes:
1. The CD music reader, build 8e900dc4b1a8 (yours is 1d6ac3d0ead4).
2. Nothing else. K-UI stays 945f4e0a836c. No menu, start-up or updater
   change.

Not known yet (only the console can tell):
- whether this was the only thing stopping Speed Devils;
- how long the music is silent around a mode change.

READ THIS FIRST
- Cold boot: power the console off and on (not Restart K-UI), start
  from the K-UI CD, open Diagnostics on the Home screen and press UP
  until the top line. It must read:
    Running K-UI 3.0 RC1 SD runtime build 945f4e0a836c
  If it names another build, stop and tell me. This file needs that
  K-UI (the one from round D-1). No log of yours has named it yet,
  so this photo matters.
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
 2. Cold boot. Diagnostics, top line: build 945f4e0a836c (as above).
    Photograph it.
 3. VMU tools: "Use virtual VMU" Off.
 4. Speed Devils, US (T-17702N). In Games, Options:
       Background loading: On - New (X)
       CD music: On
    Launch it. Does it get past the Sofdec intro into the menus?
 5. Menu, race, menu: three times or more. Each time, do the
    controls work, and does the music come back? Count them.
 6. If a reader page appears at any point: photograph both of its
    pages (it switches between them by itself), then power off.
 7. If you have the E or J disc: steps 4 to 6 again with it.
 8. Back to normal play: VMU tools, "Use virtual VMU": On.

A clean run shows no page, so there is no count to photograph: the
DRIVER RESTARTS row is only on the reader's stop page. The game
getting through the mode changes is the answer.

HOW I WILL READ THE RESULT
- Through the mode changes with working controls and music after
  each: the change did what it was meant to.
- A page with FAULT CODE 00000001 and RESULT 00070001 to 00070007:
  the reader saw the restart but one of its checks failed; the last
  digit says which, and AT, VALUE and EXPECT what it read.
- FAULT CODE 00000001 with RESULT 0: code 1 for another reason.
  DRIVER RESTARTS says how many restarts it got through first.
- FAULT CODE 00000047: a controller transfer ended while the driver
  was shut down. Photograph it.
- No page, the music gone and the game hung: tell me where. That is
  a different problem from this one.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- A stop page, a hang, a crash or a restart: note what you did just
  before. Power off.

GOING BACK
CONTROL/KUI/apps/games/retail-native-cdda.kui is the reader you have
now (1d6ac3d0ead4), its exact bytes. Copy it over the card's
KUI/apps/games/retail-native-cdda.kui the same way.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-cdda.kui
  Replaced. CD music reader build 8e900dc4b1a8, 360,344 bytes,
  payload CRC32 59BA5558.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Not copied unless you go back. Build 1d6ac3d0ead4, 359,928 bytes,
  payload CRC32 9D5F85A9.
INVENTORY.json, SHA256SUMS.txt
  What changes and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
K-UI (boot.kui and runtime.kui stay 945f4e0a836c), every other
reader and helper under KUI/apps, the report file, updater packages,
saved K-UI banks and their selection records, settings, virtual VMU
cards, saves and games.

Checked on the computer only: Speed Devils' own controller driver,
shutdown and restart code was run in a model with this reader's own
code: ordinary frames are unchanged, the mode change that stopped
in round D-1 now goes on, five mode changes in a row hold, and every
failed check stops as described. The E and J programs have the same
driver code as the US one. Every other reader's bytes are unchanged.
Not yet run on a console.
