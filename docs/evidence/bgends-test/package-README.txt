K-UI END split by Michael Goers - console test, Dead or Alive 2
Built 21 December 2026. Test module fee62d97fd11.
Your K-UI does not change. Your game files do not change.

WHAT THIS IS
One launch. The read-boundary build from earlier today (a5d7b9047a5d),
measuring only. The reader works exactly as it did there: the tail
change is not in this build.

The tail trial did not shorten END, the ~3 ms per read between a read's
last block and the report that it is done. This build splits END by
where each read's last block was taken: by the interrupt, or inside a
GD call. For reads the interrupt finished, it also counts how many
blocks the interrupt took after the game's last GD call, and it counts
the GD calls made during reads.

To make room, the RS row (restarts and lost blocks) gives way to a new
EN row. Restarts now count as FETCH time.

  1-ENDS        the read-boundary build with the END split, build fee62d97fd11
  RELEASE-COPY  the release's stand-alone reader, build 5032d31d211d,
                only for putting back if your backup is lost

WHICH K-UI
The one you have now. Before the run, check that the Diagnostics page's
first line shows 8132389774cc (or the test K-UI 90dc5a7618f5).

SETTINGS
Dead or Alive 2: Background loading New (X), Virtual VMU Off, CD music Off.

STEPS
1. Power off. Copy KUI/apps/games/retail-native-standalone.kui from your
   SD card to your computer, so you can put it back at the end.
2. Copy 1-ENDS/KUI/apps/games/retail-native-standalone.kui onto the card
   over KUI/apps/games/retail-native-standalone.kui.
3. Cold boot and launch Dead or Alive 2.
4. Arcade mode, three fights. Buttons and skipping do not matter. No
   video is needed.
5. Press A+B+X+Y+Start to reach the return page (press again if the
   first press reaches the game's menu). Photograph the whole page. It
   should say BUILD FEE62D97FD11 and show these rows (numbers in hex):
     SD DMA PIO CMD KEEP
     SD OVR CRC TOK FOR
     TM SECT WAIT CALL TCR
     RD N TOTAL DMA FETCH
     EN IRQN IRQT LEFT CALLS
     ID START OK OVR END
6. Power off and put your own retail-native-standalone.kui back.

WHAT TO SEND BACK
The return-page photo.

WHAT THE NEW ROW MEANS
  IRQN   reads whose last block the interrupt took
  IRQT   those reads' END ticks (TMU0, 1.28 microseconds a tick)
  LEFT   for those reads, the blocks the interrupt took after the
         game's last GD call before the read was reported done
  CALLS  GD calls that ended while a read was being followed

HOW THE PAGE IS READ (written before the run; docs/bgends-test.md)
The page counts only if: TCR 00000002; SECT at least 5,000 (hex 1388);
SD CRC + SD TOK at most 2; DMA + FETCH + START + OK + OVR + END equals
TOTAL; TOTAL within 10% of WAIT; RD N at least 100; IRQN at most RD N;
IRQT at most END.

S = IRQT / END, the share of END from reads the interrupt finished.
  S at least 75%: END is the interrupt-finished read waiting for the
     game's next call. LEFT / IRQN says how many blocks past its own
     wait a call would have to wait to catch the average such read.
  S at most 25%: END is inside the GD call that took the last block,
     between that block and the report. The call path is the next place
     to look.
  In between: both, each part reported per read.
Also reported: TOTAL / CALLS, the time between GD calls during reads.

IF SOMETHING GOES WRONG
If K-UI shows a stop page, the game does not start, or the screen goes
black: photograph whatever is on screen, press the return combination
once and photograph any page that appears, then put your own file back.
Nothing else on the card changes.
