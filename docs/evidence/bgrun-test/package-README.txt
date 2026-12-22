K-UI run reader by Michael Goers - console test, Dead or Alive 2
Built 21 December 2026. Test module a3dd159b5f96. Your K-UI does not change.

WHAT THIS IS
The stand-alone New reader with "runs": while the game draws, the card
sends many blocks in one go straight into the game's own buffer, and the
game's calls only sort what has already arrived instead of waiting for
each block. It is aimed at the lag of about five seconds while the
fighters introduce themselves before each fight. Fights should play as
solidly as today. Every block is still CRC-checked.

Two launches, one on each module:
  1-CONTROL  SCI3 stage 1, build 2b6b9115bd54: exactly the file you ran
             on 20 December (folder 2-SCI3 of that package), byte for byte.
  2-RUNS     the run reader, build a3dd159b5f96: the same reader with
             runs switched on. With the switch off it rebuilds to the
             control's bytes.

WHICH K-UI
The one you have now: the Diagnostics page's first line shows build
8132389774cc (or the test K-UI 90dc5a7618f5, if that is still installed).
Either one runs both modules. Use the same K-UI for both launches.

SETTINGS FOR BOTH LAUNCHES
Dead or Alive 2: Background loading New (X), Virtual VMU Off, CD music Off.

BEFORE YOU START
1. Power off. Copy KUI/apps/games/retail-native-standalone.kui from your
   SD card to your computer, so you can put it back at the end.

LAUNCH 1 - CONTROL
2. Copy 1-CONTROL/KUI/apps/games/retail-native-standalone.kui onto the
   card over KUI/apps/games/retail-native-standalone.kui.
3. Cold boot. Start the video, then launch Dead or Alive 2.
4. Arcade mode. Pick the character you will also pick in launch 2.
   Play through three fights. Keep the video running through each
   introduction (from the stage appearing to "Fight!").
5. Press A+B+X+Y+Start to reach the return page (press again if the
   first press reaches the game's menu). Photograph the whole page. It
   should say BUILD 2B6B9115BD54 and show the three SD rows.

LAUNCH 2 - THE RUN READER
6. Power off. Copy 2-RUNS/KUI/apps/games/retail-native-standalone.kui
   onto the card over the same file.
7. Cold boot. Start the video, launch Dead or Alive 2, and play the same
   three fights with the same character, as in steps 4.
8. A+B+X+Y+Start to the return page and photograph it. It should say
   BUILD A3DD159B5F96 and show these rows (numbers in hex):
     SD DMA PIO CMD KEEP
     SD OVR CRC TOK FOR
     RUN ARM SHORT BLK SKIP
     RDR IRQ CALL WAIT

AFTER
9. Power off and put your own retail-native-standalone.kui back.
   (RELEASE-COPY/ holds the release's file, build 5032d31d211d, in case
   the backup is lost.)

WHAT TO SEND BACK
- The two videos. From them I time the three introductions of each
  launch. If you time them yourself with a stopwatch instead, send the
  six numbers.
- The two return-page photos.
- Anything that felt different in the fights themselves.

WHAT COUNTS AS A PASS
The introductions are clearly shorter on the run reader (the estimate is
about 2 seconds against about 5), the fights are as solid as on the
control, and on the run reader's page RUN BLK is most of the blocks and
SD CRC and SD TOK are 0.

IF SOMETHING GOES WRONG
This module also moves some of the reader's one-time start-up code into
memory it reuses later, to make room. If K-UI shows a stop page, the
game does not start, or the screen goes black: photograph whatever is on
screen, press the return combination once and photograph any page that
appears, then put your own file back. Nothing else on the card changes.
