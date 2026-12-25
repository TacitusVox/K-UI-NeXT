CD music: Looney Tunes Space Race (Europe) on the new reader
One launch, CD music On. One file. No control.

FIRST, BEFORE ANYTHING ELSE
Cold boot and check the Diagnostics top line. It should read:
   Running K-UI 3.0 RC1 SD runtime build 9697e21d4a05
That is the K-UI you have now. This ZIP does not bring one. If the
line names another build, stop and tell me which. No photo needed.

WHAT THIS IS
Space Race has a CD music reader of its own. Its first memory request
is about 260 KB too big beside the reader, so this reader makes that
one request 2% smaller. That fix is from 19 December, and I have no
result from you for it yet.
The file here has the same fix, on the card driver and the runs of
the readers you accepted today. So one launch tests both.
Nothing here has run on a console yet. Host checks only.

THE STEPS
 1. Power off. Put the card in the computer.
 2. Copy the KUI folder of this ZIP onto the card's KUI folder. It
    adds or replaces one file. Do not copy IF-NEEDED.
 3. Card check:
      KUI/apps/games/retail-native-cdda-s.kui is 375,476 bytes.
 4. Cold boot from the K-UI CD. Never use Restart K-UI from the
    menu: that can start an older K-UI saved on the card.

SETTINGS
   Games, Options, Background loading: On - New (X)
   Games, Options, CD music: On
   Games, Options, RAM patches: Off (On is refused for this game)
   VMU tools, "Use virtual VMU": Off

THE GAME
Looney Tunes Space Race (Europe, T15108D V1.001, game program
SPACERACE.BIN, CRC-32 BDDED551).
 a. On the bootstrap screen, look for the line
       MEMORY FIT: T15108D
    Note whether it shows.
 b. K-UI starts the game with no Infogrames movie. Is there a
    picture and music on the title?
 c. Start a race. Does it load, play music and take the controls? If
    you can, play a second race on another track.
 d. End while the music plays: hold both triggers fully pressed with
    A, B, X and Y for about three seconds. Both pages must say
    REPORT SAVED TO SD. Take a photo of page 2/2. Start returns to
    K-UI.
The picture may sit low (the known 50 Hz picture on your TV).
If the game freezes with no page, note where (title, menu, race
load, in a race) and how long it had run.

ONLY IF IT FAILS
Put the older reader back: copy the KUI folder inside IF-NEEDED onto
the card's KUI folder (one file, 380,164 bytes), and run the game
once more the same way. That tells me whether the new card driver or
the game's memory is the cause. Then stop and tell me.

WHY THERE IS NO CONTROL
Only this game uses this file. Every other game keeps its reader and
its K-UI, byte for byte.

WHAT TO SEND BACK
 1. KUI/apps/games/launch-timing.txt, as it is. Send this first.
 2. KUI/SURVEY/STREAM.TXT, as it is.
 3. The page 2/2 photo.
 4. One line: did it start, did music play, how far did you get, how
    did it feel.
If K-UI refuses the game, send the text exactly as shown, then press
Y on the Diagnostics page and send diagnostics.txt. For any other
stop page, a photo. No videos.

HOW I WILL READ IT
- MEMORY FIT line, title and a race with music: it works.
- No MEMORY FIT line: this reader did not run. Check the K-UI line
  and the file size.
- Freeze in a race after a good start: the game may need the 2% it
  gave up. That is the known risk.
The report names the reader: BUILD 5708ddc599b8, payload CRC 23B04C67.

GOING BACK
To take it off the card again, delete the one file. Only this game
needs it.
