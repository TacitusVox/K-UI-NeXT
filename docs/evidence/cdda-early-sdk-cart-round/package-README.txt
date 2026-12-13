K-UI CD music, early SDK CART fix - a new CD music reader only:
CART Flag to Flag and Super Speed Racing past the table check

FIRST, BEFORE ANYTHING ELSE
Check the Diagnostics top line as you always do. It should name
build daa1ec0316e1:
   Running K-UI 3.0 RC1 SD runtime build daa1ec0316e1
If it names another build, stop and tell me which. This archive has
no K-UI. K-UI daa1ec0316e1 stays on your card.

WHAT I NEED BACK (two things)
1. KUI/SURVEY/STREAM.TXT from the card, as it is, after the session.
2. One line per game: did it start, did the controller work, did its
   music play, and what stopped it if anything.
   - If a game stops on a page: the page's PHASE and DETAIL lines.
   - If the music stops while play goes on: say so.
   No times needed.

WHAT THIS ROUND IS
In the last round CART Flag to Flag (US) stopped before the game on
a page with PHASE 0A, DETAIL 07. The reader checks the game's table
of interrupt handlers before it starts. CART switches that table to
a second mode first, and the reader did not know that mode's setup
code. The new reader knows it. This fix changes only that one check
in the reader's start-up part. Super Speed Racing (J) is the same
game and stops the same way; it should now start too.

What changes:
1. A new CD music reader (retail-native-cdda.kui), build 8f3c7caca525.
2. A new blank report file.
K-UI does not change. No menu, start-up or updater change.

READ THIS FIRST
- Cold boot the K-UI CD every time (never Restart K-UI from the menu:
  that can start an older K-UI saved on the card).
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots (ID
  below). If you ran CD music games since the early SDK round, send
  me your current one first. Copy the new one over the old one as it
  is: do not open and save it in an editor.
- If a game saves, put a real VMU in controller port A BEFORE you
  launch (never plug or unplug a VMU while a game runs).

WHAT TO DO
A. On the computer
 1. Copy these from this archive's KUI folder over the card's:
       KUI/apps/games/retail-native-cdda.kui
       KUI/SURVEY/STREAM.TXT
    Keep the CONTROL folder on your computer.

B. On the console: settings for every run
 2. Cold boot. Diagnostics, top line names build daa1ec0316e1.
 3. Settings:
       VMU tools, "Use virtual VMU": Off
       Games, Options, Background loading: On - New (X)
       Games, Options, CD music: On

    End each run by saving the report while the music plays
    (controller in port A, both triggers and A+B+X+Y for about three
    seconds; the two report pages say REPORT SAVED TO SD), then press
    Start: the console restarts into K-UI. Cold boot before each disc.

C. On the console: one launch each, in this order
 4. Run 1. CART Flag to Flag (US): a race with music.
 5. Run 2. Super Speed Racing (J): a race with music.
 6. Controls, optional and quick. This fix changes only the reader's
    table check, so a short run of each is enough:
    C1. KOF Dream Match 1999 (US): a fight with music.
    C2. POD SpeedZone (US): a race with music.
    C3. Toy Commander (PAL): a minute with music.
    Optional: Wetrix+ again, a minute with music.
 7. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 105; its BUILD line names the reader. K-UI's build is in
  the Diagnostics top line.
- "LOW AREA PUT BACK BEFORE HEAP HOOK" for about a second, then the
  game. Not a fault.
- Silence while a game loads from the disc, and music that stops at
  a load until the next track starts.
- On a PAL disc, a picture that rolls or sits low on your TV: the
  TV's 50/60 Hz, not the reader. Judge the music by ear.

HOW I WILL READ THE RESULT
- The game starts, the controller works, music in a race: the fix
  holds for that disc.
- PHASE 0A, DETAIL 07 again: the new check did not take the game's
  table. Tell me; the report names the reader that ran.
- Another page before the game: a later check. Tell me its PHASE
  and DETAIL lines.
- The game starts, then hangs or stops in play: tell me where.
- The game plays with no music, or music stops while play goes on:
  say so; the report tells me why.
- A control behaves differently: put the CONTROL file back (below)
  and tell me before anything else.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- K-UI refuses a game: Y on the Diagnostics page saves the log; send
  it with the report file.
- SAVE FAILED on the report pages: photograph both pages and go on.
- A stop page, a hang, a crash, a restart, or music gone for good:
  note what you did just before. If the game still reacts, save the
  report first. Power off, copy the CONTROL file back, and tell me
  before playing anything else with this reader.

GOING BACK
- Copy the CONTROL file over the card's:
     CONTROL/KUI/apps/games/retail-native-cdda.kui
                       -> KUI/apps/games/retail-native-cdda.kui
  That is reader 2e92c839c1aa, the one on your card today.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-cdda.kui
  Replaced (step 1). The CD music reader, build 8f3c7caca525,
  366,372 bytes, payload CRC32 50288D09.
KUI/SURVEY/STREAM.TXT
  Replaced (step 1). A new blank report file, 154,112 bytes, ID
  D78737637878C88594BF7413328DD1C8. A report file, not software.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Not copied unless you go back. The CD music reader on your card
  today, build 2e92c839c1aa, 366,120 bytes, payload CRC32
  0AFE03D3.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
K-UI (boot.kui and runtime.kui), every other reader and helper under
KUI/apps, updater packages, saved K-UI banks and their selection
records, settings, virtual VMU cards, saves and games.

Checked on the computer only: the new check, run on the memory of
CART and Super Speed Racing at start-up, takes their table and
changes no other answer; with its switch off the build is the
earlier reader 87b0cf7e4123 byte for byte; every other reader is the
same file as before; K-UI daa1ec0316e1's own admission run on this
exact reader; and one separate read of the change. Not yet run on a
console.
