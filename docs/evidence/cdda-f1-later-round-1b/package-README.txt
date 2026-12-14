K-UI CD music, F-1 later kinds round 1b - a new K-UI and a new CD
music reader, together: Vigilante 8: Second Offense

FIRST, BEFORE ANYTHING ELSE
After copying this archive, check the Diagnostics top line as you
always do. It should name the new build 8eec1e9b3db7:
   Running K-UI 3.0 RC1 SD runtime build 8eec1e9b3db7
If it names another build, stop and tell me which.

WHAT I NEED BACK (two things)
1. KUI/SURVEY/STREAM.TXT from the card, as it is, after the session.
2. One line per run: did K-UI start it or refuse it, did the game
   start, did the controller work, did its music play, where did the
   console go when you ended the run, and what stopped it if
   anything. For a stop page: a photo of the page, or its PHASE and
   DETAIL lines copied by hand (for a VMU FAILURE page also CHECK,
   AT, VALUE and EXPECT). If K-UI refuses a game, the refusal text.
   No times needed.

WHAT THIS ROUND IS
On 14 December both Vigilante 8: Second Offense discs stopped at
their first controller request (fault code 5 at 8C0305F8). The game
starts its controller code through an uncached address, a second
kind of start-up that K-UI did not know, so K-UI treated it as an
ordinary one. This round teaches K-UI and the reader that second
kind: K-UI now gives the two discs a record of the start-up kind
MDK2 (PAL) uses, and the reader's coherence gate guards it, as it
does for MDK2 (PAL) and Star Wars Demolition. Only with CD music
On, Background loading New and Virtual VMU Off. Every other game
gets the same answer as before.

What changes:
1. A new K-UI (boot.kui and runtime.kui), build 8eec1e9b3db7.
2. A new CD music reader (retail-native-cdda.kui), build
   ccc4bb8af0f3: the accepted reader 76ed0379abc9 with this change only.
3. A new blank report file.
Copy both K-UI files and the reader: a new K-UI with the older
reader refuses Vigilante 8 before the game ("Only standalone New
can take this game..."), and the older K-UI with the new reader
stops Vigilante 8 as on 14 December. No menu, start-up or updater
change.

The CART reader retail-native-cdda-cart.kui (build be05b52800ec) is
not in this archive. Leave it on the card as it is: the new K-UI
still sends CART (US) and Super Speed Racing to it.

READ THIS FIRST
- Cold boot the K-UI CD every time (never Restart K-UI from the menu:
  that can start an older K-UI saved on the card).
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots (ID
  below). If you ran CD music games since the last round, send me
  your current one first. Copy the new one over the old one as it
  is: do not open and save it in an editor.
- If a game saves, put a real VMU in controller port A BEFORE you
  launch (never plug or unplug a VMU while a game runs).

WHAT TO DO
A. On the computer
 1. Copy these from this archive's KUI folder over the card's:
       KUI/boot.kui
       KUI/runtime.kui
       KUI/apps/games/retail-native-cdda.kui
       KUI/SURVEY/STREAM.TXT
    Keep the CONTROL folder on your computer.

B. On the console: settings for every run
 2. Cold boot. Diagnostics, top line names build 8eec1e9b3db7.
 3. Settings:
       VMU tools, "Use virtual VMU": Off
       Games, Options, Background loading: On - New (X)
       Games, Options, CD music: On

    End each run by saving the report while the music plays
    (controller in port A, both triggers and A+B+X+Y for about three
    seconds; the two report pages say REPORT SAVED TO SD), then press
    Start. Note where the console goes: K-UI, or the Dreamcast menu.
    Cold boot before each disc.

C. On the console: the runs, one launch each, in this order
 4. The two discs. Run the ones you have; if a disc is not to
    hand, skip it and tell me which:
    1. Vigilante 8: Second Offense (PAL, T13002D): the launch
       screen should show VERIFIED ZERO TAIL and no page; then the
       title screen, the pad in the menus, and a match with music
       for a few minutes.
    2. Vigilante 8: Second Offense (US, T13002N): the same.
    The report file names the program that ran (its BOOTCRC line:
    8B124A00 for the PAL disc, 4553A3B1 for the US disc), so tell
    me which disc you put in for each run.
 5. Then the two controls:
    C1. MDK2 (PAL, T12501D-50): play with music, as on 9 December.
        Why: this round changes the start-up code that MDK2 (PAL)
        runs in K-UI and in the reader. It is the one other game of
        Vigilante 8's start-up kind on this route, and it runs the
        same guard. It must keep its record and play. If Vigilante 8
        fails at the guard while C1 plays, the cause is in the new
        start-up kind or in Vigilante 8's own set-up.
    C2. Star Wars Demolition (PAL, T13010D-05): play with music, as
        on 14 December.
        Why: the reader is a new build, and every CD music launch
        runs its changed start-up checks. Star Wars Demolition has
        Vigilante 8's other kind of start-up and the same guard; it
        is round 1's accepted game and must play as before.
    The other CD music games, CART and Super Speed Racing are not
    run this round: the computer checks show their routes, records
    and the reader's answers unchanged, and CART and Super Speed
    Racing keep their own reader.
 6. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 105; its BUILD line names the reader. K-UI's build is in
  the Diagnostics top line.
- K-UI's log names "controller start-up, second form" for the two
  Vigilante 8 discs. Y on the Diagnostics page saves the log; send
  it if a game is refused.
- Silence while a game loads from the disc, and music that stops at
  a load until the next track starts.
- Whether Vigilante 8's music plays is open: its sound code was not
  read. Tell me either way.

HOW I WILL READ THE RESULT
- K-UI refuses Vigilante 8 before the game ("Only standalone New
  can take this game, but it has no CD music..."): check the
  Diagnostics line and that the new reader is in place, then send
  the log.
- Fault code 5 at 8C0305F8, AC0305FC, FFFFFFFD, as on 14 December:
  the older K-UI ran. Check the Diagnostics line; copy both halves.
- VMU FAILURE / CACHE REFUSED with DETAIL 0002000n: the guard
  refused at the game's controller start-up. A photo of the page, or
  its CHECK, AT, VALUE and EXPECT lines.
- A page with 9 and 47: the reader could not install the guard. Tell
  me which disc.
- Page 2 after VERIFIED ZERO TAIL, or page 2 with 13: K-UI and the
  reader disagree. Check both builds; send the page.
- Fault code 5 with FFFFFFFC or FFFFFFFB, or at another address: a
  later step of the first controller request. A photo of the page.
- The game plays but there is no music: tell me; the report file has
  the music rows.
- A hang with no page: tell me where. If it happens, run that disc
  once more with Background loading Off: if it fails there too, it
  is the game's own.
- A page with 0x100 in play, or FAULT 0x30 in play: a photo of the
  page, or its lines.
- The game runs but the controller is dead or wrong: tell me what
  the buttons do.
- The console goes to the Dreamcast menu where K-UI is expected when
  you end a run: the exit code. Tell me.
- A control differs: stop, and run it on CONTROL/ (below). I read
  the page and the report before anything else is built.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- K-UI refuses a game: Y on the Diagnostics page saves the log; send
  it with the report file.
- SAVE FAILED on the report pages: photograph both pages and go on.
- A stop page, a hang, a crash, a restart, or music gone for good:
  note what you did just before. If the game still reacts, save the
  report first. Power off, copy the CONTROL files back, and tell me
  before playing anything else with this K-UI and reader.

GOING BACK
- Copy all three CONTROL files over the card's:
     CONTROL/KUI/boot.kui    -> KUI/boot.kui
     CONTROL/KUI/runtime.kui -> KUI/runtime.kui
     CONTROL/KUI/apps/games/retail-native-cdda.kui
                       -> KUI/apps/games/retail-native-cdda.kui
  That is K-UI 31305dc93085 and reader 76ed0379abc9, the ones on
  your card today. Both K-UI files and the reader go back together.
  The CART reader stays as it is in both cases.

FILES IN THIS ARCHIVE
KUI/boot.kui, KUI/runtime.kui
  Replaced. K-UI build 8eec1e9b3db7, the same file twice, 3,897,416
  bytes, payload CRC32 D04F8233.
KUI/apps/games/retail-native-cdda.kui
  Replaced. The CD music reader, build ccc4bb8af0f3, 371,516
  bytes, payload CRC32 2FDD2C84.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  1ABF1EB74EA4971879917266F0C5D507. A report file, not software.
CONTROL/KUI/boot.kui, CONTROL/KUI/runtime.kui
  Not copied unless you go back. The K-UI on your card today, build
  31305dc93085, the same file twice, 3,897,052 bytes, payload CRC32
  56A15702.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Not copied unless you go back. The CD music reader on your card
  today, build 76ed0379abc9, 369,944 bytes, payload CRC32
  AFCF90E8.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
KUI/apps/games/retail-native-cdda-cart.kui (the CART reader, build
be05b52800ec), every other reader and helper under KUI/apps, updater
packages, saved K-UI banks and their selection records, settings,
virtual VMU cards, saves and games.

Checked on the computer only: K-UI's check against your 426
programs gives the two Vigilante 8 discs the new record and changes
no other program's answer; the Japanese Vigilante 8 stays refused;
the reader's start-up checks replay the two records and give every
other record the same answer; in a model of the console, the first
controller request of both discs and both controls finds the lock
and its manager as the records say; with the change switched off
the reader is the accepted reader byte for byte; every other reader
is the same file as before; the CART reader's route ran in the new
K-UI's own admission on its exact file. Not yet run on a console.
