K-UI call-finishes-tail trial by Michael Goers - console test, Dead or Alive 2
Built 21 December 2026. Test module f8f5f7ff62ad.
Your K-UI does not change. Your game files do not change.

WHAT THIS IS
One launch. The same reader and the same page as the read-boundary test
you just ran (a5d7b9047a5d), with one change to how the reader works.

That page found the biggest piece of the wait was END: about 3 ms per
read between the read's last block arriving and the game being told
the read is done. The interrupt receives blocks, but only a GD call from
the game reports a read done, so when the interrupt brings the last
block, the read waits for the game's next call.

The change: when a GD call (EXEC or CHECK) finds the read in its last
four sectors, the call waits for them, so the read is done before the
call returns. A call never waits longer than a call already can (20
blocks, about 6.6 ms). This is shared code, so it would apply to every
game on Background loading; this run checks it on DOA2 first.

  1-TAIL        the read-boundary build with the tail change, build f8f5f7ff62ad
  RELEASE-COPY  the release's stand-alone reader, build 5032d31d211d,
                only for putting back if your backup is lost

No new control: the read-boundary run you sent (a5d7b9047a5d) is the
baseline. It is the same build without the change.

WHICH K-UI
The one you have now. Before the run, check that the Diagnostics page's
first line shows 8132389774cc (or the test K-UI 90dc5a7618f5).

SETTINGS
Dead or Alive 2: Background loading New (X), Virtual VMU Off, CD music Off.

STEPS
1. Power off. Copy KUI/apps/games/retail-native-standalone.kui from your
   SD card to your computer, so you can put it back at the end.
2. Copy 1-TAIL/KUI/apps/games/retail-native-standalone.kui onto the card
   over KUI/apps/games/retail-native-standalone.kui.
3. Cold boot and launch Dead or Alive 2.
4. Arcade mode, three fights. Buttons and skipping do not matter. No
   video is needed. If you notice any stutter or hitch the last run did
   not have, say so.
5. Press A+B+X+Y+Start to reach the return page (press again if the
   first press reaches the game's menu). Photograph the whole page. It
   should say BUILD F8F5F7FF62AD and show the same rows as last time:
     SD DMA PIO CMD KEEP
     SD OVR CRC TOK FOR
     TM SECT WAIT CALL TCR
     RD N TOTAL DMA FETCH
     RS N TICK OVRN LOST
     ID START OK OVR END
6. Power off and put your own retail-native-standalone.kui back.

WHAT TO SEND BACK
The return-page photo.

HOW THE PAGE IS READ (written before the run; docs/bgtail-test.md)
The page counts only if: TCR 00000002; SECT at least 5,000 (hex 1388);
SD CRC + SD TOK at most 2; DMA + FETCH + TICK + START + OK + OVR + END
equals TOTAL; TOTAL within 10% of WAIT; RD N at least 100.

Baseline (a5d7b9047a5d): END per read 2,332 ticks (2,985 us); wait per
sector 1,378.9 ticks (1,765.0 us).
  CONFIRMED  END / RD N at most 1,748 ticks (25% less) and WAIT / SECT
             at most 1,357 ticks (1,737 us, 1.5% less)
  REFUTED    END / RD N above 1,748 ticks: the change did not shorten END
  NO GAIN    END falls but WAIT / SECT stays above 1,357 ticks: the time
             went elsewhere, and the record says where
Also reported, not a pass/fail: CALL per sector against 837.2 ticks, the
time the game spends inside GD calls (the cost of longer calls).

IF SOMETHING GOES WRONG
If K-UI shows a stop page, the game does not start, or the screen goes
black: photograph whatever is on screen, press the return combination
once and photograph any page that appears, then put your own file back.
Nothing else on the card changes.
