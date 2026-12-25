K-UI CD music, A+B revision 3 ported - ChatGPT's trial readers A, B
and compact on the current K-UI

FIRST, BEFORE ANYTHING ELSE
After copying (step 2 below), cold boot and check the Diagnostics
top line as you always do. It should read:
   Running K-UI 3.0 RC1 SD runtime build 85eb1c0e71b1
If it names another build, stop and tell me which before running
anything. No photo is needed.

WHAT THIS ROUND IS
ChatGPT's A+B revision 3 (its K-UI 07f863a119b8) was never run on
the console. This archive is that work on the current K-UI, as is:
- The new K-UI picks a trial reader by the disc's product, version
  and region, then checks the whole program's SHA-256 before launch.
  Six pressings take a trial reader. Every other game takes the
  reader it took before.
- The three trial readers are ChatGPT's files. Each was rebuilt
  here from its own source and is the same file, byte for byte.
- Your CD music reader d485bb93f67b (Re-Volt, accepted on 18 December)
  stays on the card and is not in this archive.
- The K-UI keeps everything in Main, including the Re-Volt fix.
The computer checks give every other game the same answer as the
K-UI you ran last (fc488c22a2ff).

What changes:
1. A new K-UI (KUI/boot.kui and KUI/runtime.kui, the same file),
   build 85eb1c0e71b1.
2. Three new files at new paths, the trial readers:
   retail-native-cdda-a3.kui    A        1523735084fd
   retail-native-cdda-b3.kui    B        65376f42d237
   retail-native-cdda-exp3.kui  compact  1ad3ccc4bb61
3. A new blank report file.
No menu, start-up or updater change.

WHAT I NEED BACK
1. KUI/SURVEY/STREAM.TXT from the card, as it is, after the runs.
2. KUI/apps/games/launch-timing.txt from the card, as it is, after
   the runs. Do not open or edit either file.
3. One line per run: did K-UI refuse it (its message), did the
   game start, did music play, and what stopped it if anything.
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
   Games, Options, RAM patches: Off
   VMU tools, "Use virtual VMU": Off

THE STEPS
 1. Power off. Put the card in the computer. Keep a copy of the
    card's KUI/boot.kui and KUI/runtime.kui in a folder on the
    computer (the backup you made last round is fine). They are
    your way back.
 2. Copy these to the card, all together:
       KUI/boot.kui    -> KUI/boot.kui
       KUI/runtime.kui -> KUI/runtime.kui
       KUI/apps/games/retail-native-cdda-a3.kui   (new file)
       KUI/apps/games/retail-native-cdda-b3.kui   (new file)
       KUI/apps/games/retail-native-cdda-exp3.kui (new file)
       KUI/SURVEY/STREAM.TXT -> KUI/SURVEY/STREAM.TXT
    Keep every other file on the card, including
    retail-native-cdda.kui and retail-native-cdda-cart.kui.
 3. Cold boot from the K-UI CD. Diagnostics, top line names build
    85eb1c0e71b1.
 4. The runs, one launch each, cold boot before each. First two:
    A1  Marionette Handler 2 (J, T2204M V1.004)
        Listen past the title through 60 seconds of play.
    B1  UEFA Dream Soccer (EU, MK-5109505 V1.003)
        The title after the bootstrap, kick-off, and music.
    If A1 fails, skip A2 to A4. If B1 fails, skip B2.
    Then:
    A2  Expendable (US, T15104N V1.000)
        The first level, its text, and music.
    B2  Rush 2049 (EU beta, 9D-0800-50 V1.000)
        The title, the first race, a steady picture, and music.
    A3  MagForce Racing (US, T40208N V1.001)
        Two minutes with many effects. Listen for effects that
        go missing in bursts, and for music dropouts.
    A4  Millennium Soldier (EU, T15101D-50 V1.000)
        Optional. Only if A2 worked.
    C1  Re-Volt (US, T-8109N) - the control.
        The game starts and a race plays with music, as before.
 5. End each run while the music plays: save the report (controller
    in port A, both triggers and A+B+X+Y for about three seconds;
    the two report pages say REPORT SAVED TO SD), then press Start.
    If the console resets, go on: the launch record is enough.
 6. After the runs, power off and copy KUI/SURVEY/STREAM.TXT and
    KUI/apps/games/launch-timing.txt from the card to the computer.
    Send them to me with your one line per run.
 7. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off, as before.

The report file names the reader (its BUILD line) and the program
that ran (its BOOTCRC line):
   A1 Marionette Handler 2 (J)     reader 1523735084fd  0C19FAEA
   B1 UEFA Dream Soccer (EU)       reader 65376f42d237  8F9E3F5F
   A2 Expendable (US)              reader 1ad3ccc4bb61  593BB9E7
   B2 Rush 2049 (EU beta)          reader 65376f42d237  4567201C
   A3 MagForce Racing (US)         reader 1523735084fd  FF1143D5
   A4 Millennium Soldier (EU)      reader 1ad3ccc4bb61  BE13080C
   C1 Re-Volt (US)                 reader d485bb93f67b  070F7850

WHY C1 (THE ONE CONTROL)
The new K-UI adds launch rules beside the ones Re-Volt uses, and
picks a reader per disc. Re-Volt (US) is the newest accepted game on
your standard CD music reader. It shows that a game which played
before still plays with the new K-UI. The computer checks cover
every other game's answer.

HOW I WILL READ THE RESULT
- A game plays with music: its trial reader works on the console.
- K-UI refuses a game with "A+B R3 reader missing" or "mismatch":
  a trial file was not copied, or not copied whole.
- K-UI refuses a game with another message: I read the message in
  launch-timing.txt.
- A stop page or a reset: I read the page's lines before any
  change. Nothing is rebuilt until then.
- C1 fails: a fault in the shared rules. We go back (below).

WHAT IS EXPECTED, AND NOT A FAULT
- Some input lag in Re-Volt, as on 18 December.
- MagForce Racing may drop an effect in a burst of about 20 sounds
  at once. Note it; it is a known limit.
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 105; its BUILD line names the reader. K-UI's build is in
  the Diagnostics top line.
- Silence while a game loads from the disc, and music that stops at
  a load until the next track starts.

NOT IN THIS ROUND
Viva Rock Vegas (its race-start reset is not explained), other
regions of these games, retail Rush 2049, and ChatGPT's groups C to
L. K-UI refuses Viva Rock Vegas with CD music On.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- SAVE FAILED on the report pages: photograph both pages and go on.
- A stop page, a hang, a crash or a restart: note what you did just
  before. If the game still reacts, save the report first.
  Photograph a stop page. Go on with the next game.

GOING BACK
- Power off. Copy your backup KUI/boot.kui and KUI/runtime.kui
  (step 1) back over the card's, both together. Cold boot.
- The three trial files can stay; the old K-UI never reads them.

FILES IN THIS ARCHIVE
KUI/boot.kui, KUI/runtime.kui
  K-UI 85eb1c0e71b1, identical files, 4,022,468 bytes each,
  payload CRC32 7A026ECC.
KUI/apps/games/retail-native-cdda-a3.kui
  Trial reader A 1523735084fd, payload CRC32 FAF01299.
KUI/apps/games/retail-native-cdda-b3.kui
  Trial reader B 65376f42d237, payload CRC32 7DE5171C.
KUI/apps/games/retail-native-cdda-exp3.kui
  The compact reader 1ad3ccc4bb61, payload CRC32 87521BD2.
KUI/SURVEY/STREAM.TXT
  A new blank report file, 154,112 bytes,
  ID 8C67EC92E54156097146F2656511B6D5. A report file, not software.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
The CD music reader KUI/apps/games/retail-native-cdda.kui (build
d485bb93f67b), the CART reader retail-native-cdda-cart.kui (build
be05b52800ec), every other reader, adapter and helper under
KUI/apps, the Windows CE and Smash Pack modules, saved K-UI banks
and their selection records, settings, virtual VMU cards, saves and
games. No updater package.
