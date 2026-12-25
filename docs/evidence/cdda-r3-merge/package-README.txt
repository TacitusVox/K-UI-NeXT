CD music: the three R3 trial readers merged into one

FIRST, BEFORE ANYTHING ELSE
After copying (step 2 below), cold boot and check the Diagnostics
top line as you always do. It should read:
   Running K-UI 3.0 RC1 SD runtime build a95d29752500
If it names another build, stop and tell me which before running
anything. No photo is needed.

WHAT THIS ROUND IS
Last round, three trial readers played MH2 (J), UEFA (EU), Rush 2049
(EU beta) and Expendable (US). Each lived in its own file, and K-UI
picked one per disc. This round folds them back into the normal
readers, so there is one maintained CD music reader again:
- The CD music reader (retail-native-cdda.kui) is now 78b9fec622e6.
  It is your accepted reader d485bb93f67b plus trial A's MH2
  and MagForce fixes and trial B's UEFA and Rush fixes. Each fix
  only acts on its own game's exact program.
- Expendable and Millennium Soldier keep their own reader, because
  they need a smaller memory share. It is the same file you ran
  (1ad3ccc4bb61, byte for byte), now at retail-native-cdda-exp.kui.
- K-UI a95d29752500 no longer looks for the trial files. It picks the
  Expendable reader by the program's checksum, as it already
  does for the CART games.

What changes:
1. A new K-UI (KUI/boot.kui and KUI/runtime.kui, the same file),
   build a95d29752500. It replaces 05328bcd4355.
2. KUI/apps/games/retail-native-cdda.kui: reader 78b9fec622e6.
   It replaces d485bb93f67b.
3. KUI/apps/games/retail-native-cdda-exp.kui: reader 1ad3ccc4bb61
   (the same bytes as retail-native-cdda-exp3.kui).
4. A new blank report file.
No menu, start-up or updater change. The menu music change from
last round (05328bcd4355) is kept.

WHAT I NEED BACK
1. KUI/SURVEY/STREAM.TXT from the card, as it is, after the runs.
2. KUI/apps/games/launch-timing.txt from the card, as it is.
3. One line per run: did the game start, did music play, and what
   stopped it if anything.
4. If K-UI refuses a game: on the Diagnostics page press Y to save
   the log, and send me that diagnostics.txt.
5. For a stop page only: a photo of the page. No videos.

READ THIS FIRST
- Cold boot the K-UI CD before every launch. Never use Restart K-UI
  from the menu: that can start an older K-UI saved on the card.
- One launch per game. No repeats.
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots
  (ID below). Copy it over the old one as it is: do not open and
  save it in an editor.

SETTINGS FOR EVERY RUN
   Games, Options, Background loading: On - New (X)
   Games, Options, CD music: On
   Games, Options, RAM patches: Off
   VMU tools, "Use virtual VMU": Off

THE STEPS
 1. Power off. Put the card in the computer. Keep a copy of these
    in a folder on the computer. They are your way back:
       KUI/boot.kui and KUI/runtime.kui (K-UI 05328bcd4355)
       KUI/apps/games/retail-native-cdda.kui (reader d485bb93f67b)
 2. Copy these to the card:
       KUI/boot.kui    -> KUI/boot.kui
       KUI/runtime.kui -> KUI/runtime.kui
       KUI/apps/games/retail-native-cdda.kui
                       -> KUI/apps/games/retail-native-cdda.kui
       KUI/apps/games/retail-native-cdda-exp.kui
                       -> KUI/apps/games/retail-native-cdda-exp.kui
       KUI/SURVEY/STREAM.TXT -> KUI/SURVEY/STREAM.TXT
    Keep every other file on the card. Leave the three trial files
    (retail-native-cdda-a3.kui, -b3.kui, -exp3.kui) where they are
    until this round is accepted: the new K-UI ignores them, and
    the old K-UI needs them if you go back.
 3. Cold boot from the K-UI CD. Diagnostics, top line names build
    a95d29752500.
 4. The runs, one launch each, cold boot before each:
    1  Marionette Handler 2 (J, T2204M V1.004)
       Trial A's game, now on the merged reader. A battle with
       music.
    2  UEFA Dream Soccer (EU, MK-5109505 V1.003)
       Trial B's game. A match with music.
    3  Rush 2049 (EU beta, 9D-0800-50 V1.000)
       Trial B's other game. A race with music.
    4  Expendable (US, T15104N V1.000)
       The Expendable reader at its new path. The menu music
       stops during the launch, as last round. The first level
       with music.
    C  Re-Volt (US, T-8109N) - the control.
       A race with music, as before.
 5. End each run while the music plays: save the report (controller
    in port A, both triggers and A+B+X+Y for about three seconds;
    the two report pages say REPORT SAVED TO SD), then press Start.
 6. After the runs, power off and send me the files above.

The report file names the reader (its BUILD line) and the program
that ran (its BOOTCRC line):
   1 Marionette Handler 2 (J)    reader 78b9fec622e6  0C19FAEA
   2 UEFA Dream Soccer (EU)      reader 78b9fec622e6  8F9E3F5F
   3 Rush 2049 (EU beta)         reader 78b9fec622e6  4567201C
   4 Expendable (US)             reader 1ad3ccc4bb61  593BB9E7
   C Re-Volt (US)                reader 78b9fec622e6  070F7850

WHY C (THE ONE CONTROL)
Every game that used reader d485bb93f67b now uses 78b9fec622e6.
The fixes added only act on MH2, MagForce, UEFA and Rush, and the
host checks show the same launch decisions for all 426 programs.
Re-Volt is the newest accepted game on the standard reader, so it
shows the standard reader still plays an ordinary game.

HOW I WILL READ THE RESULT
- All five play with music: the merge is done, and the trial
  files can be deleted.
- One of runs 1 to 3 fails: that game's fix did not carry over.
  The report and page name where.
- K-UI refuses Expendable with "Expendable reader missing": the
  file is not at KUI/apps/games/retail-native-cdda-exp.kui.
- C fails: we go back (below).

GOING BACK
Power off. Copy your backup KUI/boot.kui, KUI/runtime.kui and
KUI/apps/games/retail-native-cdda.kui back over the card's, all
three together. Keep the trial files. Cold boot.

FILES IN THIS ARCHIVE
KUI/boot.kui, KUI/runtime.kui
  K-UI a95d29752500, identical files, 4,021,924 bytes each,
  payload CRC32 C634826A.
KUI/apps/games/retail-native-cdda.kui
  CD music reader 78b9fec622e6, 380,096 bytes,
  payload CRC32 CBA66E0A.
KUI/apps/games/retail-native-cdda-exp.kui
  Expendable reader 1ad3ccc4bb61, 378,784 bytes,
  payload CRC32 87521BD2.
KUI/SURVEY/STREAM.TXT
  A new blank report file, 154,112 bytes,
  ID D12816641FD6C2192A3EDCEF3D5D715F. A report file, not software.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
The CART reader retail-native-cdda-cart.kui (be05b52800ec), the
three trial files, every other reader, adapter and helper under
KUI/apps, the Windows CE and Smash Pack modules, saved K-UI banks
and their selection records, settings, virtual VMU cards, saves and
games. No updater package.
