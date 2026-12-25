CD music on SCI3, stage C1 (reader 0c3dccf39d6a)
Five launches, CD music On: three on SCI3, two controls.

FIRST, BEFORE ANYTHING ELSE
Cold boot and check the Diagnostics top line as you always do. It
should read:
   Running K-UI 3.0 RC1 SD runtime build 8132389774cc
This ZIP brings no K-UI. If the line names 90dc5a7618f5 (the SCI4
test K-UI), put your 8132389774cc boot.kui and runtime.kui back
first. If it names any other build, stop and tell me which before
running anything. No photo is needed.

WHAT THIS ROUND IS
Nothing here has run on a console yet. Host checks only.
The standard CD music reader with its SD card driver swapped for
SCI3. Nothing else changes: same music code, same rules. It frees
1,568 bytes of room in the reader's low memory, which had none.
The question: do settled titles play the same on SCI3?
This is also SCI3's first console run of the code that lends the
card to the report save, so every launch must save its report.
One known change: the lost-byte repair for the US Toy Commander's
movies is left out for this round. A lost byte there is read
again instead. Watch its intro movie for stutter.
Every other reader stays exactly as it is.

What is in this ZIP:
1. 1-SCI3/KUI/apps/games/retail-native-cdda.kui: reader 0c3dccf39d6a
   (373,808 bytes), the standard CD music reader on SCI3.
2. 1-SCI3/KUI/SURVEY/STREAM.TXT: a new blank report file.
3. 2-CONTROL/KUI/apps/games/retail-native-cdda.kui: reader
   78b9fec622e6 (380,096 bytes), the standard CD music reader
   you have now. It is the control, and it puts the accepted
   reader back at the end.

WHAT I NEED BACK, IN THIS ORDER
1. KUI/apps/games/launch-timing.txt from the card, as it is. Send
   this one first: it names the reader that ran each launch.
2. KUI/SURVEY/STREAM.TXT from the card, as it is.
3. One photo of report page 2/2 per launch. It must show the title
   line (ID1 or ID0) and the row SD BLOCKS PIO OVR CRC legibly.
4. One line per launch: music heard or not, how far you got, any
   stop page (a photo of it), any stutter or dropout in the music
   or a movie, and whether a load felt longer than on the control.
   If the music or the game stopped before the report, say so.
5. If K-UI refuses a game: the refusal text exactly as the page
   shows it. Then on the Diagnostics page press Y to save the log,
   and send me that diagnostics.txt.
No videos.

THE STEPS
 1. Power off. Put the card in the computer.
 2. Keep your own backup of the card's
    KUI/apps/games/retail-native-cdda.kui and
    KUI/SURVEY/STREAM.TXT if you want them.
 3. Copy the KUI folder inside 1-SCI3 onto the card's KUI folder,
    replacing the two files. Do not copy 2-CONTROL yet. Keep every
    other file on the card.
 4. Card check: KUI/apps/games/retail-native-cdda.kui is
    373,808 bytes.
 5. Cold boot from the K-UI CD. Diagnostics, top line names build
    8132389774cc.

THE RUNS (one launch each, cold boot from the K-UI CD before each)
Settings for all five:
   Games, Options, Background loading: On - New (X)
   Games, Options, CD music: On
   Games, Options, RAM patches: Off
   VMU tools, "Use virtual VMU": Off
At the end of each launch, open the report: both triggers fully
pressed with A, B, X and Y, held about three seconds. Both pages
must say REPORT SAVED TO SD. If one says SAVE FAILED / FILM BOTH
PAGES, photograph both pages. Photograph page 2/2. Start returns
to K-UI.
On SCI3 (reader 0c3dccf39d6a):
 S1  MagForce Racing (US, T40208N, CRC-32 FF1143D5): one race.
 S2  Jet Coaster Dream (Japan, T40902M, CRC-32 8075A988): one ride.
 S3  Toy Commander (US, executable CRC-32 CDC493B3): watch the intro
     movie to its end, do not skip it, then play one mission.
Then power off and copy the KUI folder inside 2-CONTROL onto the
card's KUI folder (one file). Card check: retail-native-cdda.kui
is 380,096 bytes. Do not replace STREAM.TXT.
On the control (reader 78b9fec622e6):
 C1  MagForce Racing again: one race.
 C2  Toy Commander again, as in S3.
Look for on every launch: music where it played before, no stop
page, no hang, and REPORT SAVED TO SD.

WHY THESE CONTROLS
C1: MagForce Racing played on reader 78b9fec622e6 on 19 December.
Its counters from this round, on the same card, are the
yardstick for SCI3's overruns and CRC errors.
C2: the US Toy Commander is the only game where the left-out
movie repair could run, and it has no recent run on this reader.
Without C2, stutter on SCI3 would have nothing to compare with.
Host checks show every other reader's bytes unchanged.

AFTER THE RUNS
The control reader is back on the card after C2, as before this
round. Keep it there until I read the result.

The timing file should name reader 0c3dccf39d6a, payload CRC C38D0BB1
for S1 to S3, and reader 78b9fec622e6, payload CRC CBA66E0A for C1
and C2.
