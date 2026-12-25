K-UI call rule and intro recorder by Michael Goers - console test, Dead or Alive 2
Built 21 December 2026. Test modules 850609be5ffd, 8ba142e721b5 and ea58bb43cff8.
Your K-UI does not change. Your game files do not change.

WHAT THIS IS
Three launches, one on each module, each with a 60 fps video.

  1-BASELINE   today's single-block reader (the frame row's baseline)
               with a new intro recorder, build 850609be5ffd
  2-CALLRULE   the run reader with the call rule: while a run is
               bringing blocks, a game's GD call never waits for it.
               This is the change under test. Build 8ba142e721b5
  3-WIDE       the wide tail build you rejected, with the same
               recorder, build ea58bb43cff8. Only there to explain the
               intro freeze; it is not a candidate
  RELEASE-COPY the release's stand-alone reader, build 5032d31d211d,
               only for putting back if your backup is lost

The recorder (launches 1 and 3) keeps the last 12.6 seconds before you
press return, in steps of 168 ms (ten frames): how long the game sat
inside reader calls, how many blocks the calls and the reader's
interrupt brought, and how many reads started. Its second page shows
that ring. Comparing it with the video says why the wide build froze.

Launch 2 is judged by your gate: no GD call over 8 ms (MAXC at most
0000186A), and its first fight intro holds no longer than launch 1's.

WHICH K-UI
The one you have now (Diagnostics first line 8132389774cc, or the test
K-UI 90dc5a7618f5). Use the same K-UI for all three launches.

SETTINGS FOR ALL THREE LAUNCHES
Dead or Alive 2: Background loading New (X), Virtual VMU Off, CD music Off.

SAME FIGHT EVERY TIME
All three launches need the same mode, the same character and the same
first opponent on the same stage, so the three first-fight intros are
the same animation. How you get that is up to you. If it is easy, use
Leon on his stage as the opponent (the wide clip of 21 December): that
intro is the one that froze.

THE VIDEO (every launch)
Phone camera, 1080p at 60 fps, held still, the whole TV in frame.
Start filming on the loading screen before the FIRST fight.

BEFORE YOU START
1. Power off. Copy KUI/apps/games/retail-native-standalone.kui from your
   SD card to your computer, so you can put it back at the end.

LAUNCH 1 - BASELINE WITH THE RECORDER
2. Copy 1-BASELINE/KUI/apps/games/retail-native-standalone.kui onto the
   card over KUI/apps/games/retail-native-standalone.kui.
3. Cold boot and launch Dead or Alive 2. Set up the first fight as above.
4. Film from the loading screen. When GET READY of the first fight
   appears, press A+B+X+Y+Start (press again if the first press reaches
   the game's menu). A few seconds late does no harm.
5. Two pages follow, 15 seconds each. Keep filming until the second page
   has gone, and photograph each page if that is easy.
   Page 1 should say BUILD 850609BE5FFD and show:
     SD DMA PIO CMD KEEP
     SD OVR CRC TOK FOR
     TM SECT WAIT CALL TCR
     IN AT MARK NOW LV
   Page 2 is 15 lines of five hex numbers with no names.

LAUNCH 2 - THE CALL RULE
6. Power off. Copy 2-CALLRULE/KUI/apps/games/retail-native-standalone.kui
   onto the card over the same file.
7. Cold boot, launch Dead or Alive 2, the same first fight.
8. Film from the loading screen until GET READY of the first fight
   (longer is fine). Do NOT press return at the first fight.
9. Play the three fights as on 21 December, then press A+B+X+Y+Start and
   photograph the page. It should say BUILD 8BA142E721B5 and show:
     SD DMA PIO CMD KEEP
     SD OVR CRC TOK FOR
     RUN ARM SHORT BLK SKIP
     TM SECT WAIT CALL TCR MAXC

LAUNCH 3 - WIDE WITH THE RECORDER
10. Power off. Copy 3-WIDE/KUI/apps/games/retail-native-standalone.kui
    onto the card over the same file.
11. As launch 1 (steps 3 to 5): the same first fight, film from the
    loading screen, return at GET READY, keep filming through both
    pages. Page 1 should say BUILD EA58BB43CFF8.

AFTER
12. Power off and put your own retail-native-standalone.kui back.

WHAT TO SEND BACK
The three clips, and photos of the pages (two each for launches 1 and 3,
one for launch 2). Anything that felt different in play, and where.

HOW LAUNCH 2 IS READ (written before the run; docs/bgcall-test.md)
It counts only if: SD CRC and SD TOK are 0; TCR is 00000002; SECT is at
least 5,000 (hex 1388); RUN BLK is at least 60% of SD DMA.
  PASS   MAXC at most 6,250 ticks (hex 0000186A, 8 ms), and the first
         intro's longest held run is no longer than launch 1's
         (same opponent; 60 fps; the same threshold on both clips)
  FAIL   either part not met
Beside the gate: WAIT / SECT above 1,540 ticks makes a pass read
"PASS, READS SLOWER" and the trade goes to you.
Launches 1 and 3 are not pass or fail: their rings, set against the
clips, say what the intro's reads look like and why wide froze.

IF SOMETHING GOES WRONG
If K-UI shows a stop page, the game does not start, or the screen goes
black: photograph whatever is on screen, press the return combination
once and photograph any page that appears, then put your own file back.
Nothing else on the card changes.
