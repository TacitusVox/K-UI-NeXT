K-UI CD music, pd 1.07 round 4 - a new K-UI only: Godzilla
Generations (J) and Monaco Grand Prix Racing Simulation 2 (J)

FIRST, BEFORE ANYTHING ELSE
After copying this archive, check the Diagnostics top line as you
always do. It should name the new build fb41effd8238:
   Running K-UI 3.0 RC1 SD runtime build fb41effd8238
If it names another build, stop and tell me which.

WHAT I NEED BACK (two things)
1. KUI/SURVEY/STREAM.TXT from the card, as it is, after the session.
2. One line per run: did K-UI start it or refuse it, did the game
   start, did the controller work, did its music play, where did the
   console go when you ended the run, and what stopped it if
   anything. For a stop page: a photo of the page, or its PHASE and
   DETAIL lines copied by hand. If K-UI refuses a game, the refusal
   text. No times needed.

WHAT THIS ROUND IS
Round 3 let five of the ten pd 1.07 programs play with CD music.
Two were still refused, with "SDK not recognized":
- Godzilla Generations (J) starts its memory pool through a small
  helper routine, which K-UI could not follow. K-UI now reads that
  helper's exact form.
- Monaco Grand Prix Racing Simulation 2 (J) sets up the controller
  in the form K-UI already reads for Monaco (US) and (PAL), and its
  memory pool call is one K-UI could not follow on its own. K-UI now
  takes that form for these programs too, and has a reviewed entry
  for this one program's pool.
Only with CD music On, Background loading New and Virtual VMU Off.
Every other game runs as before.

What changes:
1. A new K-UI (boot.kui and runtime.kui), build fb41effd8238.
2. A new blank report file.
The CD music reader stays as it is on your card (build 36dda6dc085a,
from round 3): it is not in this archive, and it does not change.
No menu, start-up or updater change.

The CART reader retail-native-cdda-cart.kui (build be05b52800ec) is
not in this archive either. Leave it on the card as it is.

READ THIS FIRST
- Cold boot the K-UI CD every time (never Restart K-UI from the menu:
  that can start an older K-UI saved on the card).
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots (ID
  below). If you ran CD music games since round 3, send me your
  current one first. Copy the new one over the old one as it is: do
  not open and save it in an editor.
- If a game saves, put a real VMU in controller port A BEFORE you
  launch (never plug or unplug a VMU while a game runs).

WHAT TO DO
A. On the computer
 1. Copy these from this archive's KUI folder over the card's:
       KUI/boot.kui
       KUI/runtime.kui
       KUI/SURVEY/STREAM.TXT
    Keep the CONTROL folder on your computer.

B. On the console: settings for every run
 2. Cold boot. Diagnostics, top line names build fb41effd8238.
 3. Settings:
       VMU tools, "Use virtual VMU": Off
       Games, Options, Background loading: On - New (X)
       Games, Options, CD music: On

    End each run by saving the report while the music plays
    (controller in port A, both triggers and A+B+X+Y for about three
    seconds; the two report pages say REPORT SAVED TO SD), then press
    Start. Note where the console goes: K-UI, or the Dreamcast menu.
    Cold boot before each disc.

C. On the console: the runs, one launch each, only the discs you have
 4. 1. Godzilla Generations (J), if you have it: a few minutes of
       play with music, past the first loading screen, into a stage
       if it can.
    2. Monaco Grand Prix Racing Simulation 2 (J), if you have it: the
       same, into a race.
    If you have neither disc, there is nothing to run this round.
    The report file names the program that ran (its BOOTCRC line),
    so tell me which disc you put in for each run.
 5. No controls this round. Why: the change reaches only these two
    programs. The computer checks show every other program's route
    and record unchanged against your 426 programs, and every
    reader's bytes unchanged, the CD music reader included.
 6. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 105; its BUILD line names the reader. K-UI's build is in
  the Diagnostics top line.
- "LOW AREA PUT BACK BEFORE HEAP HOOK" for about a second, then the
  game. Not a fault.
- K-UI's log names "controller pd 1.07" and "ends 32 bytes past main
  RAM (1.01's last unit)" for both; "start-up call through a
  wrapper" for Godzilla; "layout rule D2" and "reviewed start-up
  pool" for Monaco. Y on the Diagnostics page saves the log; send it
  if a game is refused.
- K-UI prepares these two games afresh on every launch (it does not
  keep their record), so each launch may take a little longer.
- Silence while a game loads from the disc, and music that stops at
  a load until the next track starts.
- Monaco's music may drop out now and then, as Monaco (US) and (PAL)
  do: that game keeps the spare timer for its own clock. Note it.
- Whether Godzilla's music plays is open: its sound code was not
  read. Tell me either way.

HOW I WILL READ THE RESULT
- K-UI refuses one of them before the game: check the Diagnostics
  line, then send the log. "SDK not recognized" there means the new
  form or entry did not match.
- A stop page with only the build line, before the game: the game's
  start-up values differ from K-UI's record. A photo of the page.
- "NO MATCHING NATIVE CACHE - SCANNING", then a page: tell me the
  page's numbers.
- A page with 4, or 6 and 62, or 10 and 6 or 7: the start-up memory
  checks. A photo of the page, or its PHASE and DETAIL lines.
- FAULT 0x30 during play: the reader refused one of the game's
  memory releases. A photo of the page, or its lines.
- The game runs but the controller is dead or wrong: tell me what
  the buttons do.
- Monaco's music stops for good after its intro: tell me; the report
  shows why.
- A hang with no page: tell me where. If it happens, run that disc
  once more with Background loading Off: if it fails there too, it
  is the game's own.
- The console goes to the Dreamcast menu where K-UI is expected when
  you end a run: the exit code. Tell me.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- K-UI refuses a game: Y on the Diagnostics page saves the log; send
  it with the report file.
- SAVE FAILED on the report pages: photograph both pages and go on.
- A stop page, a hang, a crash, a restart, or music gone for good:
  note what you did just before. If the game still reacts, save the
  report first. Power off, copy the CONTROL files back, and tell me
  before playing anything else with this K-UI.

GOING BACK
- Copy both CONTROL files over the card's:
     CONTROL/KUI/boot.kui    -> KUI/boot.kui
     CONTROL/KUI/runtime.kui -> KUI/runtime.kui
  That is K-UI 98e7183e1f40, the accepted one on your card today.
  Both K-UI files go back together. The readers stay as they are.

FILES IN THIS ARCHIVE
KUI/boot.kui, KUI/runtime.kui
  Replaced. K-UI build fb41effd8238, the same file twice, 3,896,312
  bytes, payload CRC32 6E9593C4.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  D2CD195C1495D094F739066F356B785F. A report file, not software.
CONTROL/KUI/boot.kui, CONTROL/KUI/runtime.kui
  Not copied unless you go back. The K-UI on your card today, build
  98e7183e1f40, the same file twice, 3,896,288 bytes, payload CRC32
  1A03FAF3.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
KUI/apps/games/retail-native-cdda.kui (the CD music reader, build
36dda6dc085a), KUI/apps/games/retail-native-cdda-cart.kui (the CART
reader, build be05b52800ec), every other reader and helper under
KUI/apps, updater packages, saved K-UI banks and their selection
records, settings, virtual VMU cards, saves and games.

Checked on the computer only: K-UI's check against your 426
programs gives the two programs a record and changes no other
program's answer; the CD music reader rebuilt from this round's
source is the reader on your card byte for byte; every other reader
is the same file as before; the CART reader's route ran in the new
K-UI's own admission on its exact file. Not yet run on a console.
