CD music: Looney Tunes Space Race fix (reader S)
One launch: Looney Tunes Space Race (EU) with CD music On.

FIRST, BEFORE ANYTHING ELSE
After copying (step 3 below), cold boot and check the Diagnostics
top line as you always do. It should read:
   Running K-UI 3.0 RC1 SD runtime build 8132389774cc
If it names another build, stop and tell me which before running
anything. No photo is needed.

WHAT THIS ROUND IS
Nothing here has run on a console yet. Host checks only.
On 19 December Space Race froze right after the bootstrap. The
cause: its first memory request asks for nearly all of the game's
memory, and with the CD music reader's block taken out the request
is about 260 KB short. The game does not check, and stops.
Reader S is your CD music reader 78b9fec622e6 plus one change for this
game only: as the game starts, S lowers that one request by 2%,
so it fits beside the reader. Every other game keeps its reader.

What changes:
1. A new K-UI (KUI/boot.kui and KUI/runtime.kui, the same file),
   build 8132389774cc. It is K-UI cc6766ddcea1 plus one row that sends
   Space Race (EU) to reader S. Nothing else changes.
2. A new file, KUI/apps/games/retail-native-cdda-s.kui (reader S,
   build 08d46058a9ed).
3. A new blank report file.
Every other reader stays as it is, including M, V' and the
standalone reader (still the map build, if Part B is not done).
The rest of Part B can be run with this K-UI as before.

WHAT I NEED BACK, IN THIS ORDER
1. KUI/apps/games/launch-timing.txt from the card, as it is.
   Send this one first: it names the K-UI and the reader.
2. KUI/SURVEY/STREAM.TXT from the card, as it is.
3. One line: did the game start, did music play, how far did you
   get, and what stopped it if anything.
4. If K-UI refuses the game: write down the refusal text exactly
   as the page shows it. Then on the Diagnostics page press Y to
   save the log, and send me that diagnostics.txt.
5. For any other stop page: a photo of the page. No videos.

READ THIS FIRST
- Cold boot the K-UI CD before the launch. Never use Restart K-UI
  from the menu: that can start an older K-UI saved on the card.
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots
  (ID below). Copy it over the old one as it is: do not open and
  save it in an editor. Send me the old one first if it holds
  reports you have not sent.

THE STEPS
 1. Power off. Put the card in the computer. Keep a copy of the
    card's KUI/boot.kui and KUI/runtime.kui in a folder on the
    computer. They are your way back.
 2. Copy these to the card, replacing what is there:
       KUI/boot.kui    -> KUI/boot.kui
       KUI/runtime.kui -> KUI/runtime.kui
       KUI/apps/games/retail-native-cdda-s.kui
                       -> KUI/apps/games/
       KUI/SURVEY/STREAM.TXT -> KUI/SURVEY/STREAM.TXT
    Keep every other file on the card.
 3. Card check, still on the computer. These must be on the card
    with exactly these sizes (bytes):
       KUI/boot.kui                              4,038,952
       KUI/runtime.kui                           4,038,952
       KUI/apps/games/retail-native-cdda-s.kui   380,164
       KUI/SURVEY/STREAM.TXT                     154,112
    Open a copy of STREAM.TXT on the computer (not the card's):
    its second line holds the ID 7A3CB3394F9C096D9893920F937CBE38.
    If a size differs or a file is missing, copy again.
 4. Cold boot from the K-UI CD. Diagnostics, top line names build
    8132389774cc.

THE RUN (CD music On, one launch)
Settings:
   Games, Options, Background loading: On - New (X)
   Games, Options, CD music: On
   Games, Options, RAM patches: Off (On is refused for this game)
   VMU tools, "Use virtual VMU": Off
Game: Looney Tunes Space Race (EU, T15108D V1.001, game program
SPACERACE.BIN, CRC-32 BDDED551). Same disc folder as on 19 Dec.
 a. On the bootstrap screen, look for the line
       MEMORY FIT: T15108D
    Note whether it shows.
 b. K-UI starts the game with no Infogrames movie. Is there a
    picture and music on the title?
 c. Start a race: does it load, play music and take the controls?
    If you can, play a second race on another track.
 d. End while the music plays: save the report (controller in
    port A, both triggers and A+B+X+Y for about three seconds; the
    two report pages say REPORT SAVED TO SD), then press Start.
The picture may sit low (the known 50 Hz picture on your TV).
If the game freezes with no page, note where (title, menu, race
load, in a race) and how long it had run.

The report file names the reader (BUILD 08d46058a9ed, payload CRC
8EA2F36E) and the program (BOOTCRC BDDED551).

WHY THERE IS NO CONTROL
Only Space Race (EU) is sent to reader S. The host checks ran
K-UI's real launch check over all 426 discs of your collection:
every other disc gets the same answer, the same record and the
same reader as before, and every accepted reader rebuilds to the
exact bytes you have.

HOW I WILL READ THE RESULT
- MEMORY FIT line, title and a race with music: the fix works.
- No MEMORY FIT line: reader S did not run; check the K-UI line
  and the file size above.
- Freeze in a race after a good start: the game may need the 2%
  it gave up. That is the known risk of this fix.
- K-UI build 8132389774cc, K-UI payload CRC 798849CA.
