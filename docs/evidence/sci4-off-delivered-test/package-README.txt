K-UI SCI4 by Michael Goers - console test (Standard reader, Virtual VMU Off)
Built 20 December 2026. New module 9209cc9e1e42. Your K-UI does not change.

WHAT THIS IS
The reader K-UI's release ships for Virtual VMU Off,
KUI/apps/games/retail-physical.kui, with one part exchanged: the SD driver
of its SCI resident is now SCI4, the code that played Skies of Arcadia's
opening FMV and gave COST16 936 on Dead or Alive 2 this evening. Every
other byte is the release's file, except the addresses that moved because
SCI4 is 788 bytes smaller. The start-up fixes, PAL 60 Hz and the low keep,
which this evening's test module also carried, are not in it: apart from
the driver it is the release's reader.

Only that one file changes on the card. Keep Virtual VMU Off: with it On,
K-UI loads a different reader and these files are not used at all.

WHICH K-UI
Your own K-UI 8132389774cc: the Diagnostics page's first line shows build
8132389774cc. If the test K-UI 90dc5a7618f5 is still installed, that works
too. Both accept the new module as they accept the release's. Check that
line first, and use the same K-UI for all three launches.

SETTINGS FOR EVERY LAUNCH
Background loading Off (Standard). Virtual VMU Off. CD music Off.
No VMU needed.

BEFORE YOU START
1. Power off. Copy KUI/apps/games/retail-physical.kui from your SD card
   to your computer. You can put it back at the end.

LAUNCH 1 - CONTROL (the release's reader), Dead or Alive 2
2. Copy CONTROL/KUI/apps/games/retail-physical.kui onto the card over
   KUI/apps/games/retail-physical.kui.
3. Cold boot. Launch Dead or Alive 2 and play into a match as this
   morning.
4. Return with the usual combination and photograph the whole return
   page. It should say BUILD F8807CB16561.

LAUNCH 2 - THE NEW MODULE, Dead or Alive 2
5. Power off. Copy KUI/apps/games/retail-physical.kui from this package
   onto the card over the same file.
6. Cold boot, launch Dead or Alive 2 and play the same way.
7. Return and photograph the whole return page. It should say
   BUILD 9209CC9E1E42. If it says BUILD F8807CB16561, the copy did not
   land: copy again and repeat this launch.

LAUNCH 3 - THE NEW MODULE, Skies of Arcadia
8. No copy: the new module stays on the card. Cold boot, launch Skies of
   Arcadia and watch the opening FMV.
9. Note whether the FMV plays to its end. Then return and photograph the
   whole return page (BUILD 9209CC9E1E42).

IF A SCREEN GOES BLACK
Press the return combination once and say whether the return page
appears. If the reader's own page appears (dark blue, with numbers),
photograph it.

WHAT TO SEND BACK
- The three return-page photos, in launch order.
- Whether Skies of Arcadia's FMV played to its end.
- Any stop page, black screen or refusal message.
- A diagnostics file is welcome, not needed.

WHY LAUNCH 1 IS THERE (THE ONE CONTROL)
The time a sector takes depends on where the game lies on the card, and
the card was rewritten today after this morning's 1,104 was photographed.
So 936 against 1,104 is not yet a fair comparison. Launch 1 runs the
release's own reader on the same card on the same day, so launch 2 is
compared with it alone. There is no control on Skies of Arcadia: the
release's reader freezes in that FMV, as you know.

WHAT COUNTS AS A PASS
- Launch 2 plays like launch 1 with no stop page, and its COST16 is at
  most 1,048 and below launch 1's. At 1,048 or below the reader reads 4
  sectors at a time on moving screens instead of 3. Expected: launch 1
  near 1,104, launch 2 near 936.
- Launch 3 plays the FMV to its end, as SCI4 did this evening (COST16 near
  867). One freeze there does not by itself mean the swap failed: SCI4
  stalled about two seconds at that place this evening.

AFTER
The new module can stay on the card. Otherwise put back your own copy,
or CONTROL's file: it is the release's retail-physical.kui, byte for byte.

Nothing else on your card is changed by this test.
