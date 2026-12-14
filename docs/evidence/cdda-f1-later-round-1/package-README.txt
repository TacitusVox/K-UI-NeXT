K-UI CD music, F-1 later kinds round 1 - a new K-UI and a new CD
music reader, together: Vigilante 8: Second Offense and Star Wars
Demolition

FIRST, BEFORE ANYTHING ELSE
After copying this archive, check the Diagnostics top line as you
always do. It should name the new build e3690f642191:
   Running K-UI 3.0 RC1 SD runtime build e3690f642191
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
Vigilante 8: Second Offense (PAL and US) and Star Wars Demolition
(PAL and US) end their start-up file in a long run of empty bytes:
the memory of the game's first, temporary stack. The game later
hands that memory out as its own heap, and keeps its real stack at
the very top of memory. K-UI refused all four ("SDK not
recognized"). This round lets K-UI and the reader take the file
without those empty bytes as the program, from a reviewed list of
exactly these four files, and lets the reader accept a memory pool
that ends just under the game's own stack at the top of memory.
Only with CD music On, Background loading New and Virtual VMU Off.
Every other game runs as before.

What changes:
1. A new K-UI (boot.kui and runtime.kui), build e3690f642191.
2. A new CD music reader (retail-native-cdda.kui), build
   005d600b1889: the accepted reader 36dda6dc085a with this change only.
3. A new blank report file.
Copy both K-UI files and the reader: one without the other changes
nothing for these games. No menu, start-up or updater change.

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
 2. Cold boot. Diagnostics, top line names build e3690f642191.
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
 4. The four programs, all four pressings (you have both games;
    if a pressing is not to hand, skip it and tell me which):
    1. Vigilante 8: Second Offense (PAL, T13002D): a few minutes of
       play with music, into a match if it can.
    2. Vigilante 8: Second Offense (US, T13002N): the same.
    3. Star Wars Demolition (PAL, T13010D-05): the same, into a
       battle.
    4. Star Wars Demolition (US, T23003N): the same.
    Look for "VERIFIED ZERO TAIL" on the launch screen. The report
    file names the program that ran (its BOOTCRC line), so tell me
    which disc you put in for each run.
 5. Then the two controls:
    C1. Sega Extreme Sports (E): a few minutes of play with music,
        as before.
        Why: the reader's memory check at the game's first memory
        request is the changed line. Its new part is reached only
        by the four, but the line runs on every launch. Sega
        Extreme Sports takes today's part of it with its stack at
        the top of memory, on the same memory code as Star Wars
        Demolition. If Star Wars stops and C1 plays, the stop is in
        this round's new case or in that game. Its one stop on 11
        December is set aside: if it comes back, photograph the
        page, note what you did just before, and launch it once
        more.
    C2. POD SpeedZone (US): a race with music.
        Why: the reader is a new build, and its new step before the
        game's records are read runs on every launch. POD is an
        ordinary CD music game: it must play as before.
    Unreal Tournament, the earlier rounds' games, CART and Super
    Speed Racing are not run this round: the computer checks show
    their routes, records and the reader's answers unchanged, and
    CART and Super Speed Racing keep their own reader.
 6. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 105; its BUILD line names the reader. K-UI's build is in
  the Diagnostics top line.
- "VERIFIED ZERO TAIL" for the four, then "LOW AREA PUT BACK BEFORE
  HEAP HOOK" for about a second, then the game. Not a fault.
- K-UI's log names "reviewed zero tail" for the four. Y on the
  Diagnostics page saves the log; send it if a game is refused.
- Each launch of the four prepares its records again (they are not
  kept on the card), so it may take a moment longer than other
  games at every launch.
- Silence while a game loads from the disc, and music that stops at
  a load until the next track starts.
- Whether each game's music plays is open: their sound code was not
  read. Tell me either way.

HOW I WILL READ THE RESULT
- K-UI refuses one of the four before the game: check the
  Diagnostics line and that the new reader is in place, then send
  the log. "SDK not recognized" there means the list did not take
  that disc's file.
- A stop page with only the build line, before the game: a photo of
  the page.
- "NO MATCHING NATIVE CACHE - SCANNING", then a page: tell me
  whether "VERIFIED ZERO TAIL" came before it, and the page's
  numbers.
- A page with 3, 4 or 5 and an address, or 6 and 62: the start-up
  checks. A photo of the page, or its PHASE and DETAIL lines.
- A page with 10 and 6 or 7: the order of the game's start-up. The
  same.
- FAULT 0x30 during play: the reader refused one of the game's
  memory releases. A photo of the page, or its lines.
- A page with 0x100 during play: the game started its memory again.
  Note the page's values; then the same disc with CD music Off.
- The game runs but the controller is dead or wrong: tell me what
  the buttons do.
- A hang with no page: tell me where. If it happens, run that disc
  once more with Background loading Off: if it fails there too, it
  is the game's own.
- The console goes to the Dreamcast menu where K-UI is expected when
  you end a run: the exit code. Tell me.
- A control differs (other than C1's stop set aside above): stop,
  and run it on CONTROL/ (below). I read the page and the report
  before anything else is built.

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
  That is K-UI fb41effd8238 and reader 36dda6dc085a, the accepted
  ones on your card today. Both K-UI files and the reader go back
  together. The CART reader stays as it is in both cases.

FILES IN THIS ARCHIVE
KUI/boot.kui, KUI/runtime.kui
  Replaced. K-UI build e3690f642191, the same file twice, 3,896,756
  bytes, payload CRC32 01F791B1.
KUI/apps/games/retail-native-cdda.kui
  Replaced. The CD music reader, build 005d600b1889, 369,500
  bytes, payload CRC32 C5D54454.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  1F0D1BA7ACF8BD1B8E82D43C84A66033. A report file, not software.
CONTROL/KUI/boot.kui, CONTROL/KUI/runtime.kui
  Not copied unless you go back. The K-UI on your card today, build
  fb41effd8238, the same file twice, 3,896,312 bytes, payload CRC32
  6E9593C4.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Not copied unless you go back. The CD music reader on your card
  today, build 36dda6dc085a, 368,584 bytes, payload CRC32
  E09EB6B7.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
KUI/apps/games/retail-native-cdda-cart.kui (the CART reader, build
be05b52800ec), every other reader and helper under KUI/apps, updater
packages, saved K-UI banks and their selection records, settings,
virtual VMU cards, saves and games.

Checked on the computer only: K-UI's check against your 426
programs gives the four programs a record and changes no other
program's answer; the reader's start-up checks take the four and
give every other record the same answer as before; with the change
switched off the reader is the accepted reader byte for byte; every
other reader is the same file as before; the CART reader's route ran
in the new K-UI's own admission on its exact file. Not yet run on a
console.
