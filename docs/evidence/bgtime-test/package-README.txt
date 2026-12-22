K-UI read timer by Michael Goers - console test, Dead or Alive 2
Built 21 December 2026. Test modules f3cd81fdbd05 and 1c42658ecc3f.
Your K-UI does not change.

WHAT THIS IS
The same two readers as this morning, the control and the run reader,
each with a timer added. The timer only reads the game's own clock (TMU0,
1.28 microseconds a tick). It changes nothing the readers do. At the end,
the return page shows raw numbers instead of anything to time from video:
  SECT  sectors the reader delivered to the game
  WAIT  ticks the game waited for its reads, from the end of the call that
        asked for a read to the end of the call that found it done
  CALL  ticks the reader spent inside the game's GD calls (the game's
        processor time, with interrupts masked)
  TCR   the game's timer setting; 00000002 means 1.28 microseconds a tick
Button presses do not matter for these numbers. Skip scenes or not, as
you like.

Two launches, one on each module:
  1-CONTROL  SCI3 stage 1 with the timer, build f3cd81fdbd05
  2-RUNS     the run reader with the timer, build 1c42658ecc3f
To make room for the timer, both pages drop the "FN CMD" and
"LBA COUNT DEST" rows, and the timer's row takes the place of the last
SD row (control) or the RDR row (run reader).

WHICH K-UI
The one you have now (Diagnostics first line 8132389774cc, or the test
K-UI 90dc5a7618f5). Either one runs both modules. Use the same K-UI for
both launches.

SETTINGS FOR BOTH LAUNCHES
Dead or Alive 2: Background loading New (X), Virtual VMU Off, CD music Off.

BEFORE YOU START
1. Power off. Copy KUI/apps/games/retail-native-standalone.kui from your
   SD card to your computer, so you can put it back at the end.

LAUNCH 1 - CONTROL
2. Copy 1-CONTROL/KUI/apps/games/retail-native-standalone.kui onto the
   card over KUI/apps/games/retail-native-standalone.kui.
3. Cold boot and launch Dead or Alive 2.
4. Arcade mode, three fights, the character you will also pick in
   launch 2. No video is needed.
5. Press A+B+X+Y+Start to reach the return page (press again if the
   first press reaches the game's menu). Photograph the whole page. It
   should say BUILD F3CD81FDBD05 and show these rows (numbers in hex):
     SD DMA PIO CMD KEEP
     SD OVR CRC TOK FOR
     TM SECT WAIT CALL TCR

LAUNCH 2 - THE RUN READER
6. Power off. Copy 2-RUNS/KUI/apps/games/retail-native-standalone.kui
   onto the card over the same file.
7. Cold boot, launch Dead or Alive 2, and play the same three fights with
   the same character.
8. A+B+X+Y+Start to the return page and photograph it. It should say
   BUILD 1C42658ECC3F and show:
     SD DMA PIO CMD KEEP
     SD OVR CRC TOK FOR
     RUN ARM SHORT BLK SKIP
     TM SECT WAIT CALL TCR

AFTER
9. Power off and put your own retail-native-standalone.kui back.
   (RELEASE-COPY/ holds the release's file, build 5032d31d211d, in case
   the backup is lost.)

WHAT TO SEND BACK
The two return-page photos. Anything that felt different in play.

HOW THE PAGES ARE READ
From each page:
- wait per sector = WAIT x 1.28 / SECT microseconds;
- share of the card's wire speed the game got = 1024 x SECT / WAIT
  (0.50 is 50%; 100% would be every byte at the wire's 0.64
  microseconds, and no reader can pass about 87%, because the card holds
  2352-byte sectors for 2048 bytes of game data);
- time inside calls per sector = CALL x 1.28 / SECT microseconds.

WHAT COUNTS AS A PASS
Both pages have TCR 00000002, SD CRC and SD TOK 0, and SECT of at least
5,000 (hex 1388). Then:
- PASS: the run reader's wait per sector is at least 10% below the
  control's.
- NO GAIN: within 10% either way.
- SLOWER: more than 10% above.
Its calls per sector should also be no more than 10% above the
control's; if they are, the gain costs the game processor time, and the
result says so.

IF SOMETHING GOES WRONG
If K-UI shows a stop page, the game does not start, or the screen goes
black: photograph whatever is on screen, press the return combination
once and photograph any page that appears, then put your own file back.
Nothing else on the card changes.
