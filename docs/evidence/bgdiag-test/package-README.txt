K-UI read-pattern diagnostic by Michael Goers - console test, Dead or Alive 2
Built 21 December 2026. Test module d6f257fab025.
Your K-UI does not change. Your game files do not change.

WHAT THIS IS
One launch. The control reader from this morning's timer test (SCI3
stage 1 with the timer), plus counters that record HOW Dead or Alive 2
reads: how many reads, how many carry straight on from the last one, how
long the card sits idle between reads, how long each read takes, and how
long the reader's interrupt runs. It only reads the game's own clock
(TMU0, 1.28 microseconds a tick). It changes nothing the reader does.

The question it answers: could a reader that fetches the next sectors
while the card is idle (read-ahead) cut the game's wait by more than any
faster card path can (about 14%)? Or is the control already as fast as
2352-byte sectors allow?

  1-DIAG        the control with the diagnostic, build d6f257fab025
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
2. Copy 1-DIAG/KUI/apps/games/retail-native-standalone.kui onto the card
   over KUI/apps/games/retail-native-standalone.kui.
3. Cold boot and launch Dead or Alive 2.
4. Arcade mode, three fights, the same character as this morning if you
   can. Buttons and skipping do not matter. No video is needed.
5. Press A+B+X+Y+Start to reach the return page (press again if the
   first press reaches the game's menu). Photograph the whole page. It
   should say BUILD D6F257FAB025 and show these rows (numbers in hex):
     SD DMA PIO CMD KEEP
     SD OVR CRC TOK FOR
     TM SECT WAIT CALL TCR
     RD READ SEQ SEQSECT MAXSECT
     RD BUSY LAG HIDE HIDE16
     IRQ TICK N MAX NOSTAMP
6. Power off and put your own retail-native-standalone.kui back.

WHAT TO SEND BACK
The return-page photo. Anything that felt different in play.

WHAT THE NEW ROWS MEAN (all raw counts or TMU0 ticks)
  READ     reads the game asked for (PIOREAD or DMAREAD)
  SEQ      reads that start exactly where the last read ended
  SEQSECT  sectors in those reads
  MAXSECT  the largest read, in sectors
  BUSY     ticks from the call that accepted each read to the moment its
           last sector arrived
  LAG      ticks from that moment to the end of the call where the game
           noticed
  HIDE     for each SEQ read, the card's idle ticks before it, up to that
           read's own BUSY: the most a read-ahead could have hidden
  HIDE16   the same if the read-ahead buffer held only 16 sectors
  TICK     ticks inside the reader's interrupt
  N        how many interrupts
  MAX      the longest interrupt, in ticks
  NOSTAMP  reads that ended without the done moment being recorded
           (an abort); should be 0 or close to it

HOW THE PAGE IS READ (written before the run; docs/bgdiag-test.md)
The page counts only if: TCR 00000002; SECT at least 5,000 (hex 1388);
SD CRC + SD TOK at most 2; SEQ <= READ; HIDE16 <= HIDE <= BUSY;
LAG < WAIT. NOSTAMP must be at most READ / 100 for the read-ahead answer.

1. Read-ahead:
   - WORTH DESIGNING if HIDE16 x 5 >= WAIT (a 16-sector read-ahead could
     take at least a fifth off the game's wait).
   - ONLY WITH A BIG BUFFER if HIDE x 5 >= WAIT but HIDE16 x 5 < WAIT.
   - NO if HIDE x 5 < WAIT: even a perfect read-ahead could not take a
     fifth off the wait. The control is then close to what 2352-byte
     sectors allow for this game.
2. The reads themselves: BUSY x 1.28 / SECT microseconds per sector,
   against 1,505 (2352 bytes at the wire's 0.64 microseconds a byte).
   At most 1,731 (15% over): the reads run near the wire. More: time is
   lost between blocks, and where it goes is the next question.
3. The game's own checking: if LAG x 5 >= WAIT, at least a fifth of the
   wait is the game not having looked yet, which no reader can shorten.
4. The interrupt: TICK x 1.28 / SECT microseconds per sector, shown
   as measured. If MAX >= 13,021 ticks (hex 32DD, one 60 Hz frame), one
   interrupt can cost a whole frame, and that is flagged.

IF SOMETHING GOES WRONG
If K-UI shows a stop page, the game does not start, or the screen goes
black: photograph whatever is on screen, press the return combination
once and photograph any page that appears, then put your own file back.
Nothing else on the card changes.
