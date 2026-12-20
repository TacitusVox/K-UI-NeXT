K-UI SCI4 by Michael Goers - console test (Standard reader, Virtual VMU On)
Built 20 December 2026. Test K-UI 90dc5a7618f5, modules 0f22e1181db5.

WHAT THIS TESTS
SCI4 is SCI3 (the smaller SD driver) plus the speed step: the card sends
each byte in the order the console stores it, and the block's check is
worked out while the block arrives. It is built into the Standard reader
that K-UI uses with Virtual VMU On (KUI/apps/games/retail-boot.kui).

All three launches run with Virtual VMU ON. With Virtual VMU Off, K-UI
loads a different reader (retail-physical.kui) that still has today's
driver, so a VMU Off launch would not run SCI4 at all. This also means
this morning's Dead or Alive 2 photo (VMU Off) is a different reader and
is not the baseline: launch 1 is.

Why there is one control (launch 1): the test module is built from
today's source, not the one your installed reader came from. Launch 1 is
the same reader from the same source with today's driver, so a change in
launch 2 can be put down to the driver and nothing else. It is the only
control. Launch 3 has none.

Why a test K-UI: with Virtual VMU On, K-UI only starts Standard modules it
knows byte for byte. Your installed K-UI (8132389774cc) refuses both test
modules. The test K-UI is your installed K-UI's code plus two entries
that accept exactly these two modules. Every module your K-UI already
accepts is still accepted.

BEFORE YOU START
1. Power off. Back up from your SD card:
     KUI/boot.kui
     KUI/runtime.kui
     KUI/apps/games/retail-boot.kui
   You put all three back at the end. (A copy of your installed K-UI is
   also in RESTORE-K-UI-8132389774cc, in case you need it.)
2. Copy KUI/boot.kui and KUI/runtime.kui from this ZIP onto the card,
   over the old ones. Both files are the same; copy both.
3. Cold boot from CD. Check the Diagnostics page's first line: it should
   show K-UI build 90dc5a7618f5.
4. Set Virtual VMU to On. Background loading Off (Standard) and CD music
   Off, as for the Standard reader.

LAUNCH 1 - CONTROL (today's driver), Dead or Alive 2
5. Power off. Copy 1-CONTROL/KUI/apps/games/retail-boot.kui onto the
   card over KUI/apps/games/retail-boot.kui.
6. Cold boot. Start recording, launch Dead or Alive 2, play into a match
   as this morning.
7. Return with the usual combination and photograph the whole return page.

LAUNCH 2 - SCI4, Dead or Alive 2
8. Power off. Copy 2-SCI4/KUI/apps/games/retail-boot.kui onto the card
   over KUI/apps/games/retail-boot.kui.
9. Cold boot. Record, launch Dead or Alive 2, play the same way.
10. Return and photograph the whole return page.

LAUNCH 3 - SCI4, Skies of Arcadia (same files as launch 2)
11. Launch Skies of Arcadia. Play to the second fight and the save point.
12. Save. Power off.
13. Power on, cold boot, launch Skies again and load the save.

AFTER
14. Power off. Put back your three backed-up files (boot.kui, runtime.kui,
    apps/games/retail-boot.kui). Set Virtual VMU back to how you had it.

WHAT TO SEND BACK
- The return-page photos of launches 1 and 2 (STEP, SECT, PACE, COST16).
- The videos of launches 1 and 2, if you film them as usual.
- For launch 3: did the save work, and did it load after the power cycle.
- Any stop page or refusal message (a photo of it).

WHAT COUNTS AS A PASS
Launches 2 and 3 play like launch 1, the save loads after the power cycle,
no stop page. The gain shows in COST16: lower than launch 1's. At 1,048 or
below the reader reads 4 sectors at a time on moving screens. A COST16 far
above launch 1's (about 1,250 or more) means the card did not take up the
new byte order; that needs a diagnosis, nothing is wrong with your data.
If launch 1 itself does not play, stop there: that is today's source, not
SCI4.

If K-UI says "Standard virtual VMU module does not match this K-UI build",
the Diagnostics line is not 90dc5a7618f5: copy both K-UI files again.
A K-UI from any other build refuses these modules with Virtual VMU On.

If anything fails, put the three backed-up files back and send what you
saw. Nothing else on your card is changed by this test.
