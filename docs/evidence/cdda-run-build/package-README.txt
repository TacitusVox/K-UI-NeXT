CD music reader with runs (reader 5feb45896865)
Six launches, CD music On: three with runs, three on your reader.

WAIT FOR C1 FIRST
Run this ZIP only after the C1 round (the SCI3 reader 0c3dccf39d6a)
has passed on your console. This reader is C1 plus runs. If C1 has
not passed, this round cannot say anything.

FIRST, BEFORE ANYTHING ELSE
Cold boot and check the Diagnostics top line as you always do. It
should read:
   Running K-UI 3.0 RC1 SD runtime build 8132389774cc
This ZIP brings no K-UI. If it names any other build, stop and
tell me which before running anything. No photo is needed.

WHAT THIS ROUND IS
Nothing here has run on a console yet. Host checks only.
The C1 reader (SCI3) with one change: when the game asks for 3 or
more sectors that the reader reads from the card, the card now
streams them in one run, and the game's disc call no longer waits
for the blocks one by one. The low memory SCI3 freed stays free:
all 1,568 bytes. The run code sits in the reader's helper and its
worker.
The report gets one new row, the last one:
   RUN ARM SHORT BLK BAD
ARM is runs started, SHORT runs that brought under 4 blocks, BLK
blocks that came by runs, BAD runs ended by a bad block.
Every other reader stays exactly as it is.

What is in this ZIP:
1. 1-RUNS/KUI/apps/games/retail-native-cdda.kui: reader 5feb45896865
   (375,408 bytes), the CD music reader with runs.
2. 1-RUNS/KUI/SURVEY/STREAM.TXT: a new blank report file.
3. 2-CONTROL/KUI/apps/games/retail-native-cdda.kui: reader
   78b9fec622e6 (380,096 bytes), the CD music reader you have now.
   It is the control, and it puts your reader back at the end.

WHAT I NEED BACK, IN THIS ORDER
1. KUI/apps/games/launch-timing.txt from the card, as it is. Send
   this one first: it names the reader that ran each launch.
2. KUI/SURVEY/STREAM.TXT from the card, as it is.
3. One video per launch, as you always film them.
4. One line per launch: music heard or not, how far you got, any
   stop page (a photo of it), any stutter, freeze or dropout in
   the music or a movie, and whether a load or the intro felt
   longer than on the control.
5. If K-UI refuses a game: the refusal text exactly as the page
   shows it. Then on the Diagnostics page press Y to save the log,
   and send me that diagnostics.txt.

THE STEPS
 1. Power off. Put the card in the computer.
 2. Keep your own backup of the card's
    KUI/apps/games/retail-native-cdda.kui and
    KUI/SURVEY/STREAM.TXT if you want them.
 3. Copy the KUI folder inside 1-RUNS onto the card's KUI folder,
    replacing the two files. Do not copy 2-CONTROL yet. Keep every
    other file on the card.
 4. Card check: KUI/apps/games/retail-native-cdda.kui is
    375,408 bytes.
 5. Cold boot from the K-UI CD. Diagnostics, top line names build
    8132389774cc.

THE RUNS (one launch each, cold boot from the K-UI CD before each)
Settings for all six:
   Games, Options, Background loading: On - New (X)
   Games, Options, CD music: On
   Games, Options, RAM patches: Off
   VMU tools, "Use virtual VMU": Off
At the end of each launch, open the report: both triggers fully
pressed with A, B, X and Y, held about three seconds. Both pages
must say REPORT SAVED TO SD. If one says SAVE FAILED / FILM BOTH
PAGES, photograph both pages. Start returns to K-UI.
With runs (reader 5feb45896865):
 R1  MagForce Racing (US, T40208N, CRC-32 FF1143D5): one race.
 R2  Jet Coaster Dream (Japan, T40902M, CRC-32 8075A988): one ride.
 R3  Toy Commander (US, executable CRC-32 CDC493B3): watch the intro
     movie to its end, do not skip it, then play one mission.
Then power off and copy the KUI folder inside 2-CONTROL onto the
card's KUI folder (one file). Card check: retail-native-cdda.kui
is 380,096 bytes. Do not replace STREAM.TXT.
On the control (reader 78b9fec622e6):
 C1  MagForce Racing again: one race.
 C2  Jet Coaster Dream again: one ride.
 C3  Toy Commander again, as in R3.
Look for on every launch: music where it played before, no stop
page, no hang, and REPORT SAVED TO SD.

PASS, AND WHEN TO STOP
Pass: play and music as on the control, no stop page, and no
intro freeze or load longer than on the control.
Stop and tell me before anything else if you see wrong graphics
or data, any stop page, or music worse than on the control.

WHY THIS CONTROL
C1-C3: reader 78b9fec622e6 is the one you play on today, so its videos
are the baseline for freezes and loads, and it puts your reader
back at the end. The C1 round already compared SCI3 with it on
these games; its report file there is the second comparison (C1
with runs switched off), so no C1 launches are needed again.
Host checks show every other reader's bytes unchanged.

WHAT THIS ROUND CANNOT SHOW
The report has no row for the longest disc call, so the 8 ms
goal cannot be read from this round: only your eye and the
videos. Your images keep the data track raw, and on raw tracks
the reader's movie window may take most reads first. So
ARM may stay 0 in all three games; if it does, the round says
nothing about runs and I will tell you so.

AFTER THE RUNS
The control reader is back on the card after C3, as before this
round. Keep it there until I read the result.

The timing file should name reader 5feb45896865, payload CRC 4969CA4F
for R1 to R3, and reader 78b9fec622e6, payload CRC CBA66E0A for C1
to C3.
