CD music: C-L batch 1, five trial readers (kits D, F, G, H, I)

FIRST, BEFORE ANYTHING ELSE
After copying (step 2 below), cold boot and check the Diagnostics
top line as you always do. It should read:
   Running K-UI 3.0 RC1 SD runtime build 91be66b004e8
If it names another build, stop and tell me which before running
anything. No photo is needed.

WHAT THIS ROUND IS
ChatGPT's C-L kits from 16 December, batch 1, ported onto your
accepted K-UI 080868ab4032. None of these kits has run on a console.
Each kit keeps its own reader file, as the R3 trials did. K-UI
91be66b004e8 sends each listed disc to its kit's file, after checking
the whole program (size, CRC-32 and SHA-256) and the reader's
build and CRC. Any mismatch refuses the launch; it never falls
back to another reader. Every other game keeps its usual reader.
  D  1926a68fb9b8  Yamazaki (J), Rogue Spear (EU): a longer
                   track map (224 slots) for 98-99 track discs
  F  0ccfad3329b7  Vanishing Point (US, EU)
  G  b3ece7eaa825  Cool Boarders Burrrn! (J)
  H  b945d92b2d6a  Vigilante 8 Second Battle (J)
  I  3a739b73687d  Disney Magical Racing (US, EU), Centipede (US)

What changes:
1. A new K-UI (KUI/boot.kui and KUI/runtime.kui, the same file),
   build 91be66b004e8. It replaces 080868ab4032.
2. Five new reader files, KUI/apps/games/retail-native-cdda-d.kui
   to -i.kui (no file is replaced).
3. A new blank report file.
Your CD music reader (78b9fec622e6), the Expendable reader
(1ad3ccc4bb61) and the CART reader (be05b52800ec) stay as they are.
No menu, start-up or updater change.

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
- One launch per game. No repeats. Skip any disc you do not have.
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots
  (ID below). Copy it over the old one as it is: do not open and
  save it in an editor.

SETTINGS FOR EVERY RUN
   Games, Options, Background loading: On - New (X)
   Games, Options, CD music: On
   Games, Options, RAM patches: Off
   VMU tools, "Use virtual VMU": Off

THE STEPS
 1. Power off. Put the card in the computer. Keep a copy of
    KUI/boot.kui and KUI/runtime.kui (K-UI 080868ab4032) in a folder on
    the computer. They are your way back.
 2. Copy these to the card:
       KUI/boot.kui    -> KUI/boot.kui
       KUI/runtime.kui -> KUI/runtime.kui
       KUI/apps/games/retail-native-cdda-d.kui to -i.kui (five)
                       -> KUI/apps/games/
       KUI/SURVEY/STREAM.TXT -> KUI/SURVEY/STREAM.TXT
    Keep every other file on the card.
 3. Cold boot from the K-UI CD. Diagnostics, top line names build
    91be66b004e8.
 4. The runs, one launch each, cold boot before each:
    1  Yamazaki (J, HDR-0050 V1.005), kit D
       Play until music has played for a while.
    2  Vanishing Point (US, T-8110N V1.001), kit F
       A race with music.
    3  Vanishing Point (EU, T-8110D-50 V1.002), kit F
       A race with music.
    4  Cool Boarders Burrrn! (J, T36901M V1.002), kit G
       A run with music.
    5  Vigilante 8 Second Battle (J, T36501M V1.002), kit H
       A match with music.
    6  Disney Magical Racing (US, T36804N V1.001), kit I
       A race with music.
    7  Disney Magical Racing (EU, T36809D 50 V1.000), kit I
       A race with music.
    8  Centipede (US, T40602N V1.004), kit I
       A level with music.
    9  Rogue Spear (EU, T45002D-05 V1.001), kit D. Optional.
       Only its first program could be checked here: does the game
       start, and does music play in a mission?
    C  Re-Volt (US, T-8109N) - the control.
       A race with music, as before.
 5. End each run while the music plays: save the report (controller
    in port A, both triggers and A+B+X+Y for about three seconds;
    the two report pages say REPORT SAVED TO SD), then press Start.
 6. After the runs, power off and send me the files above.

The report file names the reader (its BUILD line) and the program
that ran (its BOOTCRC line):
   1 Yamazaki (J)                reader 1926a68fb9b8  D6A1CBD6
   2 Vanishing Point (US)        reader 0ccfad3329b7  417459B1
   3 Vanishing Point (EU)        reader 0ccfad3329b7  B0499FC2
   4 Cool Boarders Burrrn! (J)   reader b3ece7eaa825  9807B549
   5 Vigilante 8 2nd Battle (J)  reader b945d92b2d6a  6F076661
   6 Disney Magical Racing (US)  reader 3a739b73687d  F3C7105E
   7 Disney Magical Racing (EU)  reader 3a739b73687d  35B5983A
   8 Centipede (US)              reader 3a739b73687d  711A898A
   9 Rogue Spear (EU)            reader 1926a68fb9b8  6FD4BAEC
   C Re-Volt (US)                reader 78b9fec622e6  070F7850

WHY C (THE ONE CONTROL)
The readers for every other game are unchanged. K-UI changed: it
now admits two new start-up families and routes the trial discs.
The host checks show the same launch decisions for the other 417
programs. Re-Volt is the newest accepted game on the standard
reader, so it shows the new K-UI still sends an ordinary game to
your accepted reader and it still plays.

HOW I WILL READ THE RESULT
- A game plays with music: that kit works on your console.
- A game fails: that kit's own fix did not hold. The report and the
  page name where. The other kits are not affected.
- K-UI refuses with "C-L trial reader missing or unreadable": that
  kit's file is not in KUI/apps/games.
- K-UI refuses with "C-L trial game ... mismatch": that disc is not
  the pressing the kit was made for.
- C fails: we go back (below).

GOING BACK
Power off. Copy your backup KUI/boot.kui and KUI/runtime.kui back
over the card's. The five reader files can stay: K-UI 080868ab4032 does
not read them. Cold boot.

FILES IN THIS ARCHIVE
KUI/boot.kui, KUI/runtime.kui
  K-UI 91be66b004e8, identical files, 4,033,104 bytes each,
  payload CRC32 54C30849.
KUI/apps/games/retail-native-cdda-d.kui to -i.kui
  The five kit readers; INVENTORY.json lists each one's build,
  size, CRC32 and SHA-256.
KUI/SURVEY/STREAM.TXT
  A new blank report file, 154,112 bytes,
  ID CBC3810984281AA5ABEFC080D52B89EC. A report file, not software.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
The CD music reader retail-native-cdda.kui (78b9fec622e6), the
Expendable reader (1ad3ccc4bb61), the CART reader (be05b52800ec),
every other reader, adapter and helper under KUI/apps, the Windows
CE and Smash Pack modules, saved K-UI banks and their selection
records, settings, virtual VMU cards, saves and games. No updater
package.
