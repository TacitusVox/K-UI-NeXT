K-UI CD music, group E round 1b ported - Re-Volt with CD music
on the current K-UI

FIRST, BEFORE ANYTHING ELSE
After copying (step 2 below), cold boot and check the Diagnostics
top line as you always do. It should read:
   Running K-UI 3.0 RC1 SD runtime build fc488c22a2ff
If it names another build, stop and tell me which before running
anything. No photo is needed.

WHAT THIS ROUND IS
Round 1 (K-UI 2dd9a4d6d048 with the reader S5) failed on Re-Volt:
PAL and J stopped before the bootstrap, and US showed a blue screen
right after it. ChatGPT had already found and fixed that failure in
its round 1b (build d485bb93f67b), and you ran that build with all
three Re-Volt discs playing music. This archive is that fix on the
current K-UI, with nothing else added:
- Re-Volt sets up its controller and its memory in two separate
  calls. Round 1 bound the controller to the wrong address. The new
  K-UI recognizes Re-Volt's two calls, and it refuses the old saved
  launch records for these three discs.
- The CD music reader is ChatGPT's round 1b reader, build d485bb93f67b.
  It is S5 plus the support for Re-Volt's two calls. The copy here
  was rebuilt from our tree and is the same file, byte for byte, as
  the one you ran.
- The K-UI keeps everything in Main, including the Virtual VMU work.
The computer checks give Re-Volt the same launch records as
ChatGPT's tested build. Every other game's answer is unchanged.

What changes:
1. A new K-UI (KUI/boot.kui and KUI/runtime.kui, the same file),
   build fc488c22a2ff.
2. The CD music reader retail-native-cdda.kui, build d485bb93f67b,
   in place of S5 (713ffc33dbcf).
3. A new blank report file.
No menu, start-up or updater change.

WHAT I NEED BACK
1. KUI/SURVEY/STREAM.TXT from the card, as it is, after the runs.
2. KUI/apps/games/launch-timing.txt from the card, as it is, after
   the runs. Do not open or edit either file.
3. One line per run: did K-UI refuse it, did the game start, did the
   pad work, did a race play to its end with music, back to the
   menus, did a second race start, and what stopped it if anything.
4. For a stop page only: a photo of the page. No videos.

READ THIS FIRST
- Cold boot the K-UI CD before every launch. Never use Restart K-UI
  from the menu: that can start an older K-UI saved on the card.
- One launch per game. No repeats.
- If a game saves, put a real VMU in controller port A BEFORE you
  launch. Never plug or unplug a VMU while a game runs.
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots
  (ID below). Copy it over the old one as it is: do not open and
  save it in an editor.
- If KUI/apps/games/launch-timing.txt is already on the card, leave
  it there. New blocks are added after the old ones.

SETTINGS FOR EVERY RUN
   Games, Options, Background loading: On - New (X)
   Games, Options, CD music: On
   VMU tools, "Use virtual VMU": Off

THE STEPS
 1. Power off. Put the card in the computer. Keep a copy of the
    card's KUI/boot.kui and KUI/runtime.kui in a folder on the
    computer (the backup you made last round is fine). They are
    your way back for K-UI.
 2. Copy these over the card's, all together:
       KUI/boot.kui    -> KUI/boot.kui
       KUI/runtime.kui -> KUI/runtime.kui
       KUI/apps/games/retail-native-cdda.kui
                       -> KUI/apps/games/retail-native-cdda.kui
       KUI/SURVEY/STREAM.TXT -> KUI/SURVEY/STREAM.TXT
    Do not copy the CONTROL folder.
 3. Cold boot from the K-UI CD. Diagnostics, top line names build
    fc488c22a2ff.
 4. The runs, one launch each, cold boot before each:
    R1  Re-Volt (PAL, T8107D-50)
    R2  Re-Volt (US, T-8109N)
    R3  Re-Volt (J, T-8101M)
    C1  Dave Mirra Freestyle BMX (PAL, T8120D-50) - the control
    For each Re-Volt run, look for: no refusal from K-UI; the game
    starts; the pad works; a race played to its end with music;
    back to the menus; a second race starts.
    For C1: the game starts and plays with music, as before.
 5. End each run while the music plays: save the report (controller
    in port A, both triggers and A+B+X+Y for about three seconds;
    the two report pages say REPORT SAVED TO SD), then press Start.
 6. After the runs, power off and copy KUI/SURVEY/STREAM.TXT and
    KUI/apps/games/launch-timing.txt from the card to the computer.
    Send them to me with your one line per run.
 7. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off, as before.

The report file names the reader (its BUILD line) and the program
that ran (its BOOTCRC line):
   Re-Volt (PAL)                           73EB47AF
   Re-Volt (US)                            070F7850
   Re-Volt (J)                             778C5BF7
   Dave Mirra Freestyle BMX (PAL)          94735121

WHY C1 (THE ONE CONTROL)
Dave Mirra Freestyle BMX (PAL) is the accepted game of the same
kind as Re-Volt. K-UI lists it the same way, and it runs on the new
reader. It shows that a game which played before still plays with
the new K-UI and reader. The computer checks cover every other
game's answer.

HOW I WILL READ THE RESULT
- Re-Volt plays with music, as in ChatGPT's build, and C1 plays as
  before: the port works.
- K-UI refuses Re-Volt: the wrong K-UI or the wrong reader ran. I
  check the Diagnostics line and the report's BUILD line.
- A stop page at Re-Volt's start: I read the page's lines before any
  change.
- C1 fails and Re-Volt plays: a fault in the shared rules or the new
  reader. We go back (below) and I compare.

WHAT IS EXPECTED, AND NOT A FAULT
- Some input lag in Re-Volt. It was there in ChatGPT's build too.
- Re-Volt takes a while to start, about as long as Dave Mirra.
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 105; its BUILD line names the reader. K-UI's build is in
  the Diagnostics top line.
- Silence while a game loads from the disc, and music that stops at
  a load until the next track starts.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- SAVE FAILED on the report pages: photograph both pages and go on.
- A stop page, a hang, a crash, a restart, or music gone for good:
  note what you did just before. If the game still reacts, save the
  report first. Photograph a stop page. Tell me before playing
  anything else with this K-UI.

GOING BACK
- Power off. Copy your backup KUI/boot.kui and KUI/runtime.kui
  (step 1) back over the card's, both together.
- Copy CONTROL/KUI/apps/games/retail-native-cdda.kui over the
  card's KUI/apps/games/retail-native-cdda.kui. That is S5.
- Cold boot.

FILES IN THIS ARCHIVE
KUI/boot.kui, KUI/runtime.kui
  Copied in step 2. K-UI fc488c22a2ff, identical files, 4,011,768
  bytes each, payload CRC32 5DAA3618.
KUI/apps/games/retail-native-cdda.kui
  Copied in step 2. The CD music reader d485bb93f67b, 377,960
  bytes, payload CRC32 74721B53.
KUI/SURVEY/STREAM.TXT
  Copied in step 2. A new blank report file, 154,112 bytes,
  ID 306B0977C22CC9239084AA986A319A65. A report file, not software.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Only for going back: the reader S5 713ffc33dbcf.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
The CART reader KUI/apps/games/retail-native-cdda-cart.kui (build
be05b52800ec), every other reader, adapter and helper under
KUI/apps, the Windows CE and Smash Pack modules, saved K-UI banks
and their selection records, settings, virtual VMU cards, saves and
games. No updater package.
