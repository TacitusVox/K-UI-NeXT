K-UI CD music - Roadsters: a new CD music reader that lets the
game's disc read go into sound memory

FIRST, BEFORE ANYTHING ELSE
Your card now has S5's K-UI (5e555cf70a86) and reader
(713ffc33dbcf). This archive brings round 2b's K-UI, fdec3387be2a
(the exact files from round 2b's archive; that K-UI is the one
that admits Roadsters), and the new reader. After copying (step 1
below), cold boot and check the Diagnostics top line as you always
do. It should read:
   Running K-UI 3.0 RC1 SD runtime build fdec3387be2a
If it names another build (for example S5's 5e555cf70a86), stop
and tell me which before running anything.

WHAT I NEED BACK
1. For each run, in a line or two: what happened. Did it start,
   did it go past its start with no page, did you hear the game's
   own sounds, did it reach the menus and a race, did the CD music
   play, and what stopped it if anything.
2. KUI/SURVEY/STREAM.TXT from the card, as it is, after the session.
3. Only if a stop page appears: a photograph of both pages.
No videos this round. Nothing is being timed.

WHAT THIS ROUND IS
Both Roadsters discs stopped at start-up on 14 December with the
0x100 page. At that point the game asks the disc drive to load its
sound catalogues straight into the console's sound memory. The CD
music reader only took reads into main memory, so it refused that
request and the game stopped.

This reader lets those reads go into sound memory. The disc bytes
are written there piece by piece through the sound chip's bus,
following its rules, and only into sound memory the CD music
player does not use. Any other address is refused as before. If a
write cannot be done safely, the reader stops on a page whose R8
cell reads 534D0001, 534D0002 or 534D0003 (534D is SM, for sound
memory; the last digit names the check), instead of writing.

What changes:
1. A new CD music reader (retail-native-cdda.kui), build
   75d195c74fd5: round 2b's reader 9d30e9155a1e with this
   change only.
2. K-UI round 2b's fdec3387be2a (KUI/boot.kui and KUI/runtime.kui,
   identical, exact copies of round 2b's delivered files, not
   rebuilt). S5's K-UI 5e555cf70a86 does not admit Roadsters.
3. A new blank report file.
No menu, start-up or updater change.

This reader is built on round 2b's reader, not on S5's. It does not
have S5's faster start for Dave Mirra and F1 Racing Championship.
See GOING BACK for returning to S5 after this round.

The CART reader retail-native-cdda-cart.kui (build be05b52800ec) is
not in this archive. Leave it on the card as it is.

READ THIS FIRST
- Cold boot the K-UI CD before every launch (never Restart K-UI from
  the menu: that can start an older K-UI saved on the card).
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots (ID
  below). If you ran CD music games since S5's run, send me your
  current one first. Copy the new one over the old one as it is: do
  not open and save it in an editor.
- If a game saves, put a real VMU in controller port A BEFORE you
  launch (never plug or unplug a VMU while a game runs).

SETTINGS FOR EVERY RUN
   VMU tools, "Use virtual VMU": Off
   Games, Options, Background loading: On - New (X)
   Games, Options, CD music: On
End each run, once the game plays (for Roadsters at the menus or in
a race), with a few seconds of play, then save the report while the
game runs (controller in port A, both triggers and A+B+X+Y for about
three seconds; the two report pages say REPORT SAVED TO SD), then
press Start. Cold boot before the next launch.

THE RUNS (one launch per game, no repeats)
 1. On the computer, copy these over the card's:
       KUI/boot.kui                          -> KUI/boot.kui
       KUI/runtime.kui                       -> KUI/runtime.kui
       KUI/apps/games/retail-native-cdda.kui
                       -> KUI/apps/games/retail-native-cdda.kui
       KUI/SURVEY/STREAM.TXT -> KUI/SURVEY/STREAM.TXT
 2. Cold boot. Diagnostics, top line names build fdec3387be2a.
 3. The runs, in this order, one launch each, cold boot before each:
    R1  Roadsters (PAL, T22901D 50)
    R2  Roadsters (US, T22901N), only if you have it at hand
    C1  Suzuki Alstare Extreme Racing (US, T17703N) - the control
 4. Back to normal play: see GOING BACK.

The report file names the reader (its BUILD line) and the program
that ran (its BOOTCRC line):
   Roadsters (PAL)                         702D56A6
   Roadsters (US)                          F918AAE8
   Suzuki Alstare Extreme Racing (US)      3F0D3574
Tell me which disc you put in for each run. If a disc is not to
hand, skip its run and tell me which.

WHY THESE GAMES
- R1 and R2 Roadsters are the two discs that stopped on 14 December.
  The change is made for them.
- C1 Suzuki Alstare (US) is the one control. Once the reader is in
  place, every disc read of every game goes through the changed
  code, which hands main-memory reads on exactly as before. Suzuki
  US played with CD music on 14 December on the same K-UI, the
  CONTROL reader and the same settings. It must play as it did then,
  with its music. That shows ordinary reads and the CD music still
  work with the new code in place. The computer checks cover every
  other game's answers and every other reader's bytes.
- Not run: Rippin' Riders and other CD music games (the computer
  checks cover them), and repeat launches (the change acts the same
  on every launch).

WHAT IS EXPECTED, AND NOT A FAULT
- Roadsters may take a little longer to start than a game of its
  size (an estimate: well under a second more): its sound
  catalogues now go through the slower sound bus.
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 105; its BUILD line names the reader. K-UI's build is in
  the Diagnostics top line.
- Silence while a game loads from the disc, and music that stops at
  a load until the next track starts.

HOW I WILL READ THE RESULT
- R1 (and R2) reach the menus and a race with the game's own sounds;
  C1 plays as on 14 December: the change works.
- Roadsters stops on the same 0x100 page as on 14 December: the
  request was still refused. The report's BUILD line shows which
  reader ran (9d30e9155a1e means the old one); otherwise I trace why.
- A page whose R8 cell reads 534D0001, 534D0002 or 534D0003: the
  reader refused to write one piece into sound memory. The last
  digit names the check; R9 holds the address.
- Roadsters gets past its start, then a different page: the next
  thing Roadsters needs, not this change. I may ask for the same
  disc on the CONTROL reader.
- A hang or a black screen with no page: run the same disc once on
  the CONTROL reader, and tell me what each did.
- Roadsters plays but its sounds are wrong or missing: tell me which
  sounds and where.
- C1 does not play as on 14 December: stop, and run C1 on the
  CONTROL reader.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- K-UI refuses a game: Y on the Diagnostics page saves the log; send
  it with the report file.
- SAVE FAILED on the report pages: photograph both pages and go on.
- A stop page: photograph both pages.
- A hang, a crash, a restart, or music gone for good: note what you
  did just before. If the game still reacts, save the report first.
  Power off, and tell me before playing anything else with this
  reader.
- To run a disc on the CONTROL reader: copy
     CONTROL/KUI/apps/games/retail-native-cdda.kui
                       -> KUI/apps/games/retail-native-cdda.kui
  (round 2b's reader 9d30e9155a1e, with this K-UI), cold boot, launch.

GOING BACK
- To S5's state (the pair you accepted on 15 December): copy K-UI
  5e555cf70a86 (KUI/boot.kui and KUI/runtime.kui) and the reader
  713ffc33dbcf (KUI/apps/games/retail-native-cdda.kui) back
  from their own archive:
  KUI-CD-Music-s5bind-14DEC2026-2223-CST-5e555cf70a86-713ffc33dbcf.zip
  Then cold boot; the Diagnostics top line names 5e555cf70a86.
  The CART reader stays as it is.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-cdda.kui
  Copied in step 1. The CD music reader, build 75d195c74fd5,
  378,152 bytes, payload CRC32 1ED8FEB3.
KUI/boot.kui, KUI/runtime.kui
  Copied in step 1. K-UI fdec3387be2a (round 2b), identical files,
  3,906,576 bytes each, payload CRC32 61CF2061: exact copies of
  round 2b's delivered K-UI, not rebuilt.
KUI/SURVEY/STREAM.TXT
  Copied in step 1. A new blank report file, 154,112 bytes,
  ID 8909B2D9F18ED6CE58597D73A102E4C0. A report file, not software.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Only to run a disc on the old reader. The CD music reader
  9d30e9155a1e (round 2b), 377,272 bytes, payload CRC32
  AA7728D9.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
The CART reader KUI/apps/games/retail-native-cdda-cart.kui (build
be05b52800ec), S5's reader and K-UI, every other reader, adapter
and helper under KUI/apps, the Windows CE and Smash Pack modules,
saved K-UI banks and their selection records, settings, virtual VMU
cards, saves and games. No updater package.
