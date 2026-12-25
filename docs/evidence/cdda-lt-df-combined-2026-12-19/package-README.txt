Looney Tunes fix (reader S) and Deep Fighter fix A, one ZIP
Three launches: Looney Tunes with CD music On, then Deep Fighter and
Speed Devils with CD music Off.

This ZIP holds the same files, byte for byte, as the two ZIPs of
19 December 21:56 (Looney Tunes) and 22:58 (Deep Fighter). Use this
one instead of those two.

FIRST, BEFORE ANYTHING ELSE
After copying (THE STEPS below), cold boot and check the Diagnostics
top line as you always do. It should read:
   Running K-UI 3.0 RC1 SD runtime build 8132389774cc
If it names another build, stop and tell me which before running
anything. No photo is needed.

WHAT THIS ROUND IS
Nothing here has run on a console yet. Host checks only.
1. Looney Tunes Space Race (EU) froze right after the bootstrap on
   19 December. Its first memory request asks for nearly all the
   game's memory and, beside the CD music reader, comes up about
   260 KB short. Reader S is your CD music reader 78b9fec622e6 plus
   one change for this game only: it lowers that request by 2%.
2. All four Deep Fighter discs showed the RET page at the start. The
   game checks for disc 1 by reading the disc's header where a real
   Dreamcast leaves it in memory, and the reader never put it there.
   Reader 2397bf1951ca is your standalone reader 5032d31d211d plus
   one change: on that check it also copies the 256-byte header.

What changes on the card:
1. A new K-UI (KUI/boot.kui and KUI/runtime.kui, the same file),
   build 8132389774cc: K-UI cc6766ddcea1 plus one row that sends
   Space Race (EU) to reader S.
2. A new file, KUI/apps/games/retail-native-cdda-s.kui (reader S,
   build 08d46058a9ed).
3. KUI/apps/games/retail-native-standalone.kui is replaced by reader
   2397bf1951ca.
4. A new blank report file, KUI/SURVEY/STREAM.TXT.
RESTORE/ holds a copy of your standalone reader 5032d31d211d. Do not
copy it now; it is your way back. Every other reader stays as it is.

WHAT I NEED BACK, IN THIS ORDER
1. KUI/apps/games/launch-timing.txt from the card, as it is.
   Send this one first: it names the K-UI and each reader.
2. KUI/SURVEY/STREAM.TXT from the card, as it is.
3. One line per game: did it start, music (Looney Tunes), how far
   you got, and what stopped it if anything.
4. If K-UI refuses a game: write down the refusal text exactly as
   the page shows it. Then on the Diagnostics page press Y to save
   the log, and send me that diagnostics.txt.
5. For any stop page (RET, GD STOP or another): a photo of the
   page. No videos.

READ THIS FIRST
- Cold boot the K-UI CD before each launch. Never use Restart K-UI
  from the menu: that can start an older K-UI saved on the card.
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots
  (ID below). Copy it over the old one as it is: do not open and
  save it in an editor. Send me the old one first if it holds
  reports you have not sent.
- The nine needed RAM-map runs are done (please still send the
  V-Rally 2 photo). For any later map run, put the map build from
  step 2 back first.

THE STEPS
 1. Power off. Put the card in the computer. Keep a copy of the
    card's KUI/boot.kui and KUI/runtime.kui in a folder on the
    computer. They are your way back.
 2. Copy the card's KUI/apps/games/retail-native-standalone.kui to
    a folder on the computer (call it MAP). It is the map build
    51494846b661 (74,192 bytes) if you have not changed it since the
    map runs.
 3. Copy these from this ZIP to the card, replacing what is there:
       KUI/boot.kui    -> KUI/boot.kui
       KUI/runtime.kui -> KUI/runtime.kui
       KUI/apps/games/retail-native-cdda-s.kui
                       -> KUI/apps/games/
       KUI/apps/games/retail-native-standalone.kui
                       -> KUI/apps/games/
       KUI/SURVEY/STREAM.TXT -> KUI/SURVEY/STREAM.TXT
    Do not copy RESTORE/. Keep every other file on the card.
 4. Card check, still on the computer. These must be on the card
    with exactly these sizes (bytes):
       KUI/boot.kui                                  4,038,952
       KUI/runtime.kui                               4,038,952
       KUI/apps/games/retail-native-cdda-s.kui         380,164
       KUI/apps/games/retail-native-standalone.kui      72,884
       KUI/SURVEY/STREAM.TXT                           154,112
    Open a copy of STREAM.TXT on the computer (not the card's):
    its second line holds the ID 7A3CB3394F9C096D9893920F937CBE38.
    If a size differs or a file is missing, copy again.
 5. Cold boot from the K-UI CD. Diagnostics, top line names build
    8132389774cc.

THE RUNS (one launch each, cold boot before each)
Always:
   Games, Options, Background loading: On - New (X)
   Games, Options, RAM patches: Off
   VMU tools, "Use virtual VMU": Off

 T1  Looney Tunes Space Race (EU, T15108D V1.001, game program
     SPACERACE.BIN, CRC-32 BDDED551). CD music: On.
     a. On the bootstrap screen, look for the line
           MEMORY FIT: T15108D
        Note whether it shows.
     b. Is there a picture and music on the title?
     c. Start a race: does it load, play music and take the
        controls? If you can, play a second race on another track.
     d. End while the music plays: save the report (controller in
        port A, both triggers and A+B+X+Y for about three seconds;
        the two report pages say REPORT SAVED TO SD), then press
        Start.
     The picture may sit low (the known 50 Hz picture on your TV).
     If it freezes with no page, note where and how long it ran.

 T2  Deep Fighter disc 1 (PAL, T17704D 05 V1.002, CRC-32 A0CB8AAD).
     CD music: Off.
     Look for: no RET page at the start. Then the intro and menus,
     and play into the first mission if you can. Note how far you
     got and anything odd (a page, a freeze, a black screen).

 C1  Speed Devils (US, T17702N V1.004, CRC-32 5CC79176).
     CD music: Off. The control.
     Look for: it boots and races as it did on 7 December.

WHY ONE CONTROL, AND WHY THIS ONE
- Reader S: only Space Race (EU) is sent to it. The host checks ran
  K-UI's real launch check over all 426 discs of your collection:
  every other disc gets the same answer, record and reader as
  before. So it needs no control.
- Reader 2397bf1951ca: the new code runs only when a game makes the
  disc check, and Deep Fighter tests that. But the change shifts a
  little of the standalone reader's memory for every game that uses
  it. Speed Devils played on your standalone reader on 7 December
  and works the reader hard, so it shows the shifted layout still
  serves a game.

AFTER THE RUNS
Keep everything until I read the result. If something misbehaves,
put back RESTORE/KUI/apps/games/retail-native-standalone.kui (or
your own backup), and your saved boot.kui and runtime.kui.

HOW I WILL READ THE RESULT
- launch-timing.txt must name K-UI 8132389774cc (payload CRC
  798849CA), reader S 08d46058a9ed (8EA2F36E) for T1 and the
  standalone reader 2397bf1951ca (26862E0F) for T2 and C1.
- T1: MEMORY FIT line, title and a race with music means the fix
  works. A freeze in a race after a good start means the game may
  need the 2% it gave up: the known risk of this fix.
- T2: no RET page means the header copy works. What Deep Fighter
  does after its disc check is not known yet.
