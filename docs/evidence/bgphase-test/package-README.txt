K-UI reader phase breakdown by Michael Goers - console test, Dead or Alive 2
Built 21 December 2026. Test module 2f81c5abe7ef.
Your K-UI does not change. Your game files do not change.

WHAT THIS IS
One launch. The same control reader as the last two tests (SCI3 stage 1
with the timer). This time the counters time each step of every card
block, to find where the reader's spare time goes: about 60 microseconds
a block beyond the data on the wire, and 182 microseconds a sector in the
reader's interrupt. They only read the game's own clock (TMU0, 1.28
microseconds a tick). They change nothing the reader does.

  1-PHASES      the control with the phase timers, build 2f81c5abe7ef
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
2. Copy 1-PHASES/KUI/apps/games/retail-native-standalone.kui onto the
   card over KUI/apps/games/retail-native-standalone.kui.
3. Cold boot and launch Dead or Alive 2.
4. Arcade mode, three fights. Buttons and skipping do not matter. No
   video is needed.
5. Press A+B+X+Y+Start to reach the return page (press again if the
   first press reaches the game's menu). Photograph the whole page. It
   should say BUILD 2F81C5ABE7EF and show these rows (numbers in hex):
     SD DMA PIO CMD KEEP
     SD OVR CRC TOK FOR
     TM SECT WAIT CALL TCR
     BK CONT CYCLE BETW FETCH
     END FINN FIN IRQEND IRQLAT
     RST N TICK WAIT IRQN
     CPU TAKE FEED IRQOTH IRQT
6. Power off and put your own retail-native-standalone.kui back.

WHAT TO SEND BACK
The return-page photo. Anything that felt different in play.

WHAT THE NEW ROWS MEAN (TMU0 ticks unless a count)
One block: the reader finds the card's start token and starts the DMA;
514 bytes cross the wire (329 us, 257 ticks); the block's end is noticed
by the interrupt or by a GD call and the reception is finished; the next
block is started at once; then the block just received is checked (CRC)
and copied while the next one is on the wire.
  CONT    blocks that carried on the stream within one GD read
  CYCLE   for those, DMA start to the next DMA start
  BETW    for those, end of the last block to the start of this fetch
  FETCH   for those, the token search and the DMA start
  FINN    receptions ended by a poll, and FIN their finish ticks
  IRQEND  of those, the ones ended in the interrupt, and IRQLAT the
          ticks from their DMA start to that poll
  RST N   stream restarts (stop, CMD18, first token), and TICK theirs
  WAIT    ticks in GD calls waiting for a block to end
  IRQN    interrupts
  TAKE    ticks checking blocks (CRC), FEED ticks copying them
  IRQOTH  interrupt ticks outside all of the above, IRQT all interrupt
          ticks

HOW THE PAGE IS READ (written before the run; docs/bgphase-test.md)
The page counts only if: TCR 00000002; SECT at least 5,000 (hex 1388);
SD CRC + SD TOK at most 2; CONT at least half of SD DMA; CYCLE at least
257 x CONT; FETCH + BETW below CYCLE; IRQLAT at least 257 x IRQEND;
IRQEND <= FINN; IRQOTH <= IRQT.

Overhead to explain: O = WAIT - 1,176 x SECT ticks (1,176 ticks is one
2352-byte sector on the wire). Each part below is a TARGET if 4 x part
>= O (a quarter or more of the overhead):
  END   (CYCLE - FETCH - BETW - 257 x CONT): noticing a block's end and
        finishing it
  FETCH the token search and the DMA start
  BETW  work between a block's end and the next start
  RST   stream restarts (TICK)
If all four together are under O / 2, most of the overhead lies outside
the blocks of a read, and that is said.

The interrupt: IRQT x 1.28 / SECT us a sector. If IRQOTH x 10 >= IRQT x 3
(30% or more), the interrupt's own entry, exit and bookkeeping are the
target. Otherwise the target is the largest of: TAKE / blocks, FEED /
blocks, FIN / FINN, FETCH / CONT (blocks = SD DMA + SD PIO).

IF SOMETHING GOES WRONG
If K-UI shows a stop page, the game does not start, or the screen goes
black: photograph whatever is on screen, press the return combination
once and photograph any page that appears, then put your own file back.
Nothing else on the card changes.
