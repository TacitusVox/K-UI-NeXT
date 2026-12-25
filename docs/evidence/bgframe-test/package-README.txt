K-UI frame-cost row by Michael Goers - console test, Dead or Alive 2
Built 21 December 2026. Test modules 3140e3a8583f and 8d26082d18b4.
Your K-UI does not change. Your game files do not change.

WHAT THIS IS
Two launches, one on each module, each with a short video.

The wide tail build passed its read-time rule but you saw more lag. The
pages so far only measured read time. This page adds one row that
measures what each GD call costs the game's frames: how long the reader
holds the game in each call.

  1-BASELINE   the END split reader you ran this afternoon (no tail
               change), build 3140e3a8583f
  2-WIDE       the same with the wide tail change you rejected,
               build 8d26082d18b4
  RELEASE-COPY the release's stand-alone reader, build 5032d31d211d,
               only for putting back if your backup is lost

Neither build is a fix. The point is to see whether the new row shows
the lag you saw. If it does, every later change gets judged by it.

The new row (it replaces the EN row; numbers in hex):
  FR VBX OVER4 OVER8 MAXC
  VBX    GD calls during which the screen started a new frame (the
         call ran across a vertical blank)
  OVER4  GD calls longer than 4 ms
  OVER8  GD calls longer than 8 ms (half a frame)
  MAXC   the longest GD call, in ticks of 1.28 us (hex 1E85 is 10 ms)

WHICH K-UI
The one you have now (Diagnostics first line 8132389774cc, or the test
K-UI 90dc5a7618f5). Use the same K-UI for both launches.

SETTINGS FOR BOTH LAUNCHES
Dead or Alive 2: Background loading New (X), Virtual VMU Off, CD music Off.

THE VIDEO (one per launch)
Phone camera, 1080p at 60 fps, held still, the whole TV in frame.
Start just before the K.O. at the end of the FIRST fight and stop when
GET READY appears in the SECOND fight. Do not press any buttons between
the K.O. and GET READY, in either launch, so both clips show the same
thing. About 15-20 seconds. Name them baseline and wide.

BEFORE YOU START
1. Power off. Copy KUI/apps/games/retail-native-standalone.kui from your
   SD card to your computer, so you can put it back at the end.

LAUNCH 1 - BASELINE
2. Copy 1-BASELINE/KUI/apps/games/retail-native-standalone.kui onto the
   card over KUI/apps/games/retail-native-standalone.kui.
3. Cold boot and launch Dead or Alive 2.
4. Arcade mode, three fights, the character you will also pick in
   launch 2. Film the clip described above (fight 1's K.O. to fight 2's
   GET READY).
5. Press A+B+X+Y+Start to reach the return page (press again if the
   first press reaches the game's menu). Photograph the whole page. It
   should say BUILD 3140E3A8583F and show:
     SD DMA PIO CMD KEEP
     SD OVR CRC TOK FOR
     TM SECT WAIT CALL TCR
     RD N TOTAL DMA FETCH
     FR VBX OVER4 OVER8 MAXC
     ID START OK OVR END

LAUNCH 2 - WIDE
6. Power off. Copy 2-WIDE/KUI/apps/games/retail-native-standalone.kui
   onto the card over the same file.
7. Cold boot, launch Dead or Alive 2, same character, same three fights,
   and film the same clip.
8. A+B+X+Y+Start to the return page and photograph it. It should say
   BUILD 8D26082D18B4 and show the same rows.

AFTER
9. Power off and put your own retail-native-standalone.kui back.

WHAT TO SEND BACK
The two return-page photos and the two clips. Anything that felt
different in play, and where (title, fight start, fight end).

HOW IT IS READ (written before the run; docs/bgframe-test.md)
Each page counts only if: TCR 00000002; SECT at least 5,000 (hex 1388);
SD CRC + SD TOK at most 2; DMA + FETCH + START + OK + OVR + END equals
TOTAL; TOTAL within 10% of WAIT; RD N at least 100; OVER8 at most OVER4;
MAXC above 3,125 ticks exactly when OVER4 is not 0, and above 6,250
exactly when OVER8 is not 0.

Per 1,000 sectors (x 1000 / SECT), wide against baseline:
  ROW SEES IT    wide OVER8 at least twice the baseline's and at least
                 20 more calls in all, or wide VBX at least 1.25 times
                 the baseline's
  ROW MISSES IT  neither
The clips are scored for held frames in motion (hitches); the record
gives both clips' counts, and whether the row and the clips agree.

IF SOMETHING GOES WRONG
If K-UI shows a stop page, the game does not start, or the screen goes
black: photograph whatever is on screen, press the return combination
once and photograph any page that appears, then put your own file back.
Nothing else on the card changes.
