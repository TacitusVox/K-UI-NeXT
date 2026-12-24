K-UI wide tail trial by Michael Goers - console test, Dead or Alive 2
Built 21 December 2026. Test module bebd015399bc.
Your K-UI does not change. Your game files do not change.

WHAT THIS IS
One launch. The END split build you just ran (fee62d97fd11), with the same
page, plus one change to how the reader works.

The END split showed that 57% of reads have their last blocks taken by
the interrupt after the game's last GD call (6.8 blocks on average). Each
such read then waits 5.67 ms for the game's next call before it is
reported done.

The change: when a GD call (EXEC or CHECK) finds the read needs more
blocks than the call would wait for anyway, but at most 10 more, the call
waits for all of them, so the read is done before the call returns. A
call can now last up to 30 blocks (about 10 ms) instead of 20 (6.6 ms).
This is shared code, so it would apply to every game on Background
loading; this run checks it on DOA2 first.

  1-WIDE        the END split build with the wide tail change, build bebd015399bc
  RELEASE-COPY  the release's stand-alone reader, build 5032d31d211d,
                only for putting back if your backup is lost

No new control: the END split run you sent (fee62d97fd11) is the
baseline. It is the same build without the change.

WHICH K-UI
The one you have now. Before the run, check that the Diagnostics page's
first line shows 8132389774cc (or the test K-UI 90dc5a7618f5).

SETTINGS
Dead or Alive 2: Background loading New (X), Virtual VMU Off, CD music Off.

STEPS
1. Power off. Copy KUI/apps/games/retail-native-standalone.kui from your
   SD card to your computer, so you can put it back at the end.
2. Copy 1-WIDE/KUI/apps/games/retail-native-standalone.kui onto the card
   over KUI/apps/games/retail-native-standalone.kui.
3. Cold boot and launch Dead or Alive 2.
4. Arcade mode, three fights. Buttons and skipping do not matter. No
   video is needed. If you notice any stutter or hitch the last runs did
   not have, say so.
5. Press A+B+X+Y+Start to reach the return page (press again if the
   first press reaches the game's menu). Photograph the whole page. It
   should say BUILD BEBD015399BC and show the same rows as last time:
     SD DMA PIO CMD KEEP
     SD OVR CRC TOK FOR
     TM SECT WAIT CALL TCR
     RD N TOTAL DMA FETCH
     EN IRQN IRQT LEFT CALLS
     ID START OK OVR END
6. Power off and put your own retail-native-standalone.kui back.

WHAT TO SEND BACK
The return-page photo.

HOW THE PAGE IS READ (written before the run; docs/bgwide-test.md)
The page counts only if: TCR 00000002; SECT at least 5,000 (hex 1388);
SD CRC + SD TOK at most 2; DMA + FETCH + START + OK + OVR + END equals
TOTAL; TOTAL within 10% of WAIT; RD N at least 100; IRQN at most RD N;
IRQT at most END.

Baseline (fee62d97fd11): END per read 2,562 ticks; wait per sector
1,399.5 ticks (1,791.4 us). Wait per sector over five runs so far:
1,765.0 to 1,791.4 us.
  CONFIRMED  END / RD N at most 1,281 ticks (half) and WAIT / SECT at
             most 1,357 ticks (1,737 us, below every earlier run)
  REFUTED    END / RD N above 1,281 ticks
  NO GAIN    END halves but WAIT / SECT stays above 1,357 ticks
Also reported, not pass/fail: IRQN as a share of reads (57.3% before),
CALL per sector against 854.1 ticks, and any stutter you notice.

IF SOMETHING GOES WRONG
If K-UI shows a stop page, the game does not start, or the screen goes
black: photograph whatever is on screen, press the return combination
once and photograph any page that appears, then put your own file back.
Nothing else on the card changes.
