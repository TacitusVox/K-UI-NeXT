CD music: C-L batch 2, three trial readers (kits C, J, L)

FIRST, BEFORE ANYTHING ELSE
After copying (step 2 below), cold boot and check the Diagnostics
top line as you always do. It should read:
   Running K-UI 3.0 RC1 SD runtime build 0bc8f83d42a4
If it names another build, stop and tell me which before running
anything. No photo is needed.

WHAT THIS ROUND IS
ChatGPT's C-L kits from 16 December, batch 2, ported onto batch 1's
K-UI 91be66b004e8. None of these three kits has run on a console.
Each kit keeps its own reader file, as in batch 1. K-UI 0bc8f83d42a4
sends each listed disc to its kit's file, after checking the whole
program (size, CRC-32 and SHA-256) and the reader's build and CRC.
Any mismatch refuses the launch; it never falls back to another
reader. Every other game keeps its usual reader.
  C  03257f9f6577  Lake Masters Pro (J)
  J  f9f17ea86b5e  Airforce Delta (J, US), Deadly Skies (EU)
  L  273f0f6037af  Redline Racer (J)
Batch 1's five kit files (D, F, G, H, I) stay on the card and keep
working with this K-UI. Kit D is unchanged; Yamazaki and Rogue
Spear run here with CD music Off, to confirm what the diagnosis
says: the CD music reader takes memory these two games need.

What changes:
1. A new K-UI (KUI/boot.kui and KUI/runtime.kui, the same file),
   build 0bc8f83d42a4. It replaces 91be66b004e8.
2. Three new reader files, KUI/apps/games/retail-native-cdda-c.kui,
   -j.kui and -l.kui (no file is replaced).
3. A new blank report file.
Your CD music reader (78b9fec622e6), the Expendable reader
(1ad3ccc4bb61), the CART reader (be05b52800ec) and batch 1's five
kit files stay as they are. No menu, start-up or updater change.

WHAT I NEED BACK
1. KUI/SURVEY/STREAM.TXT from the card, as it is, after the runs.
2. KUI/apps/games/launch-timing.txt from the card, as it is.
3. One line per run: did the game start, did music play, and what
   stopped it if anything. For runs 6 and 7: is the picture right,
   and does the game start.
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

SETTINGS
   Games, Options, Background loading: On - New (X)
   Games, Options, CD music: On for runs 1-5 and C,
                             Off for runs 6 and 7
   Games, Options, RAM patches: Off
   VMU tools, "Use virtual VMU": Off

THE STEPS
 1. Power off. Put the card in the computer. Keep a copy of
    KUI/boot.kui and KUI/runtime.kui (K-UI 91be66b004e8) in a folder on
    the computer. They are your way back.
 2. Copy these to the card:
       KUI/boot.kui    -> KUI/boot.kui
       KUI/runtime.kui -> KUI/runtime.kui
       KUI/apps/games/retail-native-cdda-c.kui, -j.kui, -l.kui
                       -> KUI/apps/games/
       KUI/SURVEY/STREAM.TXT -> KUI/SURVEY/STREAM.TXT
    Keep every other file on the card.
 3. Cold boot from the K-UI CD. Diagnostics, top line names build
    0bc8f83d42a4.
 4. The runs, one launch each, cold boot before each.
    CD music On:
    1  Lake Masters Pro (J, T42401M V1.002), kit C
       Fishing with music.
    2  Airforce Delta (J, T9502M V1.002), kit J
       A mission with music.
    3  Airforce Delta (US, T9501N V1.000), kit J
       A mission with music.
    4  Deadly Skies (EU, T9501N-50 V1.003), kit J
       A mission with music.
    5  Redline Racer (J, T15002M V1.001), kit L
       A race with music.
    C  Re-Volt (US, T-8109N) - the control.
       A race with music, as before.
    CD music Off:
    6  Yamazaki (J, HDR-0050 V1.005)
       Is the picture right (no repeated tile pattern)?
    7  Rogue Spear (EU, T45002D-05 V1.001)
       Does the game start past the black screen, or reboot?
 5. With CD music On, end each run while the music plays: save the
    report (controller in port A, both triggers and A+B+X+Y for
    about three seconds; the two report pages say REPORT SAVED TO
    SD), then press Start. Runs 6 and 7 write no report.
 6. After the runs, power off and send me the files above.

The report file names the reader (its BUILD line) and the program
that ran (its BOOTCRC line):
   1 Lake Masters Pro (J)        reader 03257f9f6577  C3C62BFC
   2 Airforce Delta (J)          reader f9f17ea86b5e  29AC1786
   3 Airforce Delta (US)         reader f9f17ea86b5e  AE3D4807
   4 Deadly Skies (EU)           reader f9f17ea86b5e  59A75104
   5 Redline Racer (J)           reader 273f0f6037af  48F9DCCB
   C Re-Volt (US)                reader 78b9fec622e6  070F7850
   6 Yamazaki (J), CD music Off                       D6A1CBD6
   7 Rogue Spear (EU), CD music Off                   6FD4BAEC

WHY C (THE ONE CONTROL)
The readers for every other game are unchanged. K-UI changed: it
now admits the three kits' start-up forms and routes the batch 2
discs. The host checks show the same launch decisions for the
other 421 programs. Re-Volt is the newest accepted game on the
standard reader, so it shows the new K-UI still sends an ordinary
game to your accepted reader and it still plays.

HOW I WILL READ THE RESULT
- A game plays with music: that kit works on your console.
- A game fails: that kit's own fix did not hold. The report and the
  page name where. The other kits are not affected.
- K-UI refuses with "C-L trial reader missing or unreadable": that
  kit's file is not in KUI/apps/games.
- K-UI refuses with "C-L trial game ... mismatch": that disc is not
  the pressing the kit was made for.
- 6 or 7 still fails with CD music Off: the cause is not the CD
  music reader's memory, and the diagnosis is wrong.
- C fails: we go back (below).

GOING BACK
Power off. Copy your backup KUI/boot.kui and KUI/runtime.kui back
over the card's. The three new reader files can stay: K-UI 91be66b004e8
does not read them. Cold boot.

FILES IN THIS ARCHIVE
KUI/boot.kui, KUI/runtime.kui
  K-UI 0bc8f83d42a4, identical files, 4,034,708 bytes each,
  payload CRC32 3FB25AAE.
KUI/apps/games/retail-native-cdda-c.kui, -j.kui, -l.kui
  The three kit readers; INVENTORY.json lists each one's build,
  size, CRC32 and SHA-256.
KUI/SURVEY/STREAM.TXT
  A new blank report file, 154,112 bytes,
  ID B93C476D0717915D11DF8B709C0F3603. A report file, not software.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
Batch 1's kit files retail-native-cdda-d.kui to -i.kui, the CD
music reader retail-native-cdda.kui (78b9fec622e6), the Expendable
reader (1ad3ccc4bb61), the CART reader (be05b52800ec), every other
reader, adapter and helper under KUI/apps, the Windows CE and
Smash Pack modules, saved K-UI banks and their selection records,
settings, virtual VMU cards, saves and games. No updater package.
