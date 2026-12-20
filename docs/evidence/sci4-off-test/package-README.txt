K-UI SCI4 by Michael Goers - console test (Standard reader, Virtual VMU Off)
Built 20 December 2026. Modules ed076f3bb0fb. Your K-UI does not change.

WHAT THIS TESTS
SCI4 is SCI3 (the smaller SD driver) plus the speed step: the console
receives the card's bytes in the order they are sent, and the block's
check is worked out while the block arrives instead of afterwards. Here it
is built into the Standard reader that K-UI loads with Virtual VMU OFF:
KUI/apps/games/retail-physical.kui. That is the reader of this morning's
Dead or Alive 2 photo (COST16 1,104).

Only that one file changes on the card. Keep Virtual VMU Off: with it On,
K-UI loads a different reader and these files are not used at all.

WHICH K-UI
Your own K-UI 8132389774cc is the one to use (it ran this morning): the
Diagnostics page's first line shows build 8132389774cc. If the test K-UI
of the Virtual VMU On package (90dc5a7618f5) is still installed, that
works too. Both accept all three modules here. Use the same K-UI for all
launches.

SETTINGS FOR EVERY LAUNCH
Background loading Off (Standard). Virtual VMU Off. CD music Off.
No VMU needed.

BEFORE YOU START
1. Power off. Copy KUI/apps/games/retail-physical.kui from your SD card
   to your computer. You put it back at the end.

LAUNCH 1 - CONTROL (today's driver), Dead or Alive 2
2. Copy 1-CONTROL/KUI/apps/games/retail-physical.kui onto the card over
   KUI/apps/games/retail-physical.kui.
3. Cold boot. Launch Dead or Alive 2 and play into a match as this
   morning.
4. Return with the usual combination and photograph the whole return page.

LAUNCH 2 - SCI4, Dead or Alive 2
5. Power off. Copy 2-SCI4/KUI/apps/games/retail-physical.kui onto the
   card over the same file.
6. Cold boot, launch Dead or Alive 2 and play the same way.
7. Return and photograph the whole return page.

LAUNCH 3 - SCI3 ALONE: ONLY IF LAUNCH 2 STOPPED, HUNG OR WENT BLACK
8. Power off. Copy 3-SCI3-ONLY-IF-ASKED/KUI/apps/games/retail-physical.kui
   onto the card over the same file.
9. Cold boot, launch Dead or Alive 2, play the same way, return and
   photograph the return page.

IF A SCREEN GOES BLACK
Press the return combination once and say whether the return page
appears. If the reader's own page appears (dark blue, with numbers),
photograph it.

AFTER
10. In K-UI, save one diagnostics file. It names the module that ran at
    each launch that came back to K-UI.
11. Power off. Put your own retail-physical.kui back from your computer.
    If you have no backup, RESTORE-IF-NO-BACKUP holds the copy that
    K-UI's release ships (its return page says BUILD F8807CB16561, as
    this morning's did).

WHAT TO SEND BACK
- The return-page photos, in launch order. All three modules show the
  same BUILD line, so the order tells them apart.
- The diagnostics file.
- Any stop page, black screen or refusal message, and what the return
  combination did.
- Videos, if you film as usual.

WHY LAUNCH 1 IS THERE (THE ONE CONTROL)
The card was rewritten today (fresh copies, 60 GB free), and the time a
sector takes depends on where the game lies on the card. So this
morning's 1,104 is a second reference, not the baseline. Launch 1 is the
same reader, built from the same source on the same day, with today's
driver: a change in launch 2 can be put down to the driver alone.
Launch 3 is not a control; it only runs if launch 2 fails, to tell
SCI3's base from SCI4's step.

WHAT COUNTS AS A PASS
Launch 2 plays like launch 1, with no stop page. The gain shows in
COST16: lower than launch 1's. At 1,048 or below the reader reads 4
sectors at a time on moving screens instead of 3. The estimate for SCI4
is about 950 to 985; it has not been measured. A COST16 far above launch
1's (about 1,250 or more) means the console did not deliver the bytes in
the new order; that needs a diagnosis, and nothing is wrong with your
data. If launch 1 itself does not play like your installed reader, stop
there: that is today's source, not SCI4.

Nothing else on your card is changed by this test.
