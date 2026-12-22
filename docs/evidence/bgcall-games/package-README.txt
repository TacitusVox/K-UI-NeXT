K-UI call rule on more games by Michael Goers - console test
Built 21 December 2026. Test modules 3140e3a8583f and 8ba142e721b5.
Your K-UI does not change. Your game files do not change.

WHAT THIS IS
The call rule passed your gate on Dead or Alive 2. This checks that it
holds on the one or two other games you chose. Two launches per game,
each with a 60 fps video. No new build: both files are exactly the ones
you already ran.

  1-BASELINE   today's single-block reader with the frame row, the
               1-BASELINE you ran in the frame-cost test (build
               3140e3a8583f). It is the one control: it gives each
               game's own OVER8, MAXC and read time to compare with
  2-CALLRULE   the run reader with the call rule, the 2-CALLRULE you
               ran on DOA2 (build 8ba142e721b5)
  RELEASE-COPY the release's stand-alone reader, build 5032d31d211d,
               only for putting back if your backup is lost

WHICH K-UI
The one you have now (Diagnostics first line 8132389774cc, or the test
K-UI 90dc5a7618f5). Use the same K-UI for every launch.

SETTINGS FOR EVERY LAUNCH
Background loading New (X), Virtual VMU Off, CD music Off. These are the
settings that use the stand-alone reader.

THE VIDEO (every launch)
Phone camera, 1080p at 60 fps, held as still as you can, the whole TV in
frame. Pick one stretch of each game where loading shows (for example
the loading screen into the first fight, race or level, or a spot you
know stutters) and film the same stretch on both launches, starting a
little before the load and stopping once play has run a few seconds.

BEFORE YOU START
1. Power off. Copy KUI/apps/games/retail-native-standalone.kui from your
   SD card to your computer, so you can put it back at the end.

FOR EACH GAME
2. Copy 1-BASELINE/KUI/apps/games/retail-native-standalone.kui onto the
   card over KUI/apps/games/retail-native-standalone.kui.
3. Cold boot, launch the game, film the stretch, then play for at least
   five minutes with plenty of loading (about as long as three DOA2
   fights).
4. Press A+B+X+Y+Start (again if the first press reaches the game's
   menu) and photograph the page. It should say BUILD 3140E3A8583F and
   show the rows SD, SD, TM, RD, FR, ID.
5. Power off. Copy 2-CALLRULE/KUI/apps/games/retail-native-standalone.kui
   over the same file.
6. Cold boot, the same game, the same stretch on film, the same play.
7. Return and photograph the page. It should say BUILD 8BA142E721B5 and
   show SD DMA PIO CMD KEEP, SD OVR CRC TOK FOR, RUN ARM SHORT BLK SKIP
   and TM SECT WAIT CALL TCR MAXC.

AFTER
8. Power off and put your own retail-native-standalone.kui back.

WHAT TO SEND BACK
For each game: its name, the two page photos and the two clips, and
anything that felt different in play.

HOW IT IS READ (written before the run; docs/bgcall-games-test.md)
A page counts if TCR is 00000002, SECT is at least 5,000 (hex 1388) and
SD CRC + SD TOK is at most 2.
Per game:
  PASS   call-rule MAXC at most 6,250 ticks (hex 0000186A, 8 ms), and the
         call-rule clip's longest held run in the stretch is no longer
         than the baseline clip's
  FAIL   either part not met
Beside the gate: call-rule wait per sector more than 10% over that
game's baseline makes a pass read "PASS, READS SLOWER".
If RUN BLK is under 20% of SD DMA, the game reads in pieces too small
for runs and the rule had little to act on; the record says so.

IF SOMETHING GOES WRONG
If K-UI shows a stop page, the game does not start, or the screen goes
black: photograph whatever is on screen, press the return combination
once and photograph any page that appears, then put your own file back.
Nothing else on the card changes.
