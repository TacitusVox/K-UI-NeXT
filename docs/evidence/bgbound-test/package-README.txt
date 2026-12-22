K-UI read-boundary timeline by Michael Goers - console test, Dead or Alive 2
Built 21 December 2026. Test module a5d7b9047a5d.
Your K-UI does not change. Your game files do not change.

WHAT THIS IS
One launch. The same control reader as the last three tests (SCI3 stage
1 with the timer). The last page found that blocks inside a read are
tight, but 3.55 seconds of the wait lie outside them. This build follows
each read from the GD call that accepted it until its last sector is
delivered, and puts every tick into one state: a block on the wire, a
fetch, a stream restart, waiting for the read's first fetch, the card
idle after a good block, idle after a lost block, and the last block's
check and copy. It only reads the game's own clock (TMU0, 1.28
microseconds a tick). It changes nothing the reader does.

  1-BOUNDS      the control with the read timeline, build a5d7b9047a5d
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
2. Copy 1-BOUNDS/KUI/apps/games/retail-native-standalone.kui onto the
   card over KUI/apps/games/retail-native-standalone.kui.
3. Cold boot and launch Dead or Alive 2.
4. Arcade mode, three fights. Buttons and skipping do not matter. No
   video is needed.
5. Press A+B+X+Y+Start to reach the return page (press again if the
   first press reaches the game's menu). Photograph the whole page. It
   should say BUILD A5D7B9047A5D and show these rows (numbers in hex):
     SD DMA PIO CMD KEEP
     SD OVR CRC TOK FOR
     TM SECT WAIT CALL TCR
     RD N TOTAL DMA FETCH
     RS N TICK OVRN LOST
     ID START OK OVR END
6. Power off and put your own retail-native-standalone.kui back.

WHAT TO SEND BACK
The return-page photo.

WHAT THE NEW ROWS MEAN (TMU0 ticks unless a count)
  RD N      reads followed; TOTAL their ticks; DMA ticks with a block on
            the wire; FETCH ticks inside fetches that carry the stream on
  RS N      stream restarts; TICK their ticks; OVRN blocks lost to an
            overrun; LOST those blocks' wire ticks
  ID START  ticks from the accepting call's start to the read's first
            fetch; OK the card idle after good blocks; OVR idle after lost
            blocks; END the last block's check and copy before the read is
            reported done

HOW THE PAGE IS READ (written before the run; docs/bgbound-test.md)
The page counts only if: TCR 00000002; SECT at least 5,000 (hex 1388);
SD CRC + SD TOK at most 2; DMA + FETCH + TICK + START + OK + OVR + END
equals TOTAL; TOTAL within 10% of WAIT; RD N at least 100.

Overhead: O = TOTAL - 257 x SD DMA (257 ticks is one block on the wire).
Its parts, each a TARGET if 4 x part >= O:
  NOTICE    DMA - LOST - 257 x SD DMA (blocks' ends noticed late)
  LOSS      LOST + OVR + TICK (what lost bytes and restarts cost)
  FETCH     FETCH
  START     START (a read waiting for its first fetch)
  OK        OK (the card idle between good blocks)
  END       END (the last block's check and copy)
The parts add up to O exactly. The largest target is named first, with
the general fix it points to (docs/bgbound-test.md).

IF SOMETHING GOES WRONG
If K-UI shows a stop page, the game does not start, or the screen goes
black: photograph whatever is on screen, press the return combination
once and photograph any page that appears, then put your own file back.
Nothing else on the card changes.
