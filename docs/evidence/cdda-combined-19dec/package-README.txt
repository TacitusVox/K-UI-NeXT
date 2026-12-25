CD music: combined round (Redline Racer, Viva Rock Vegas, and 19
games already ready on your CD music reader)

FIRST, BEFORE ANYTHING ELSE
After copying (step 2 below), cold boot and check the Diagnostics
top line as you always do. It should read:
   Running K-UI 3.0 RC1 SD runtime build 3b9385f0698b
If it names another build, stop and tell me which before running
anything. No photo is needed.

WHAT THIS ROUND IS
Nothing here has run on a console yet. Host checks only.
1. Redline Racer (J): kit L's reader is replaced by fix L1
   (c40c5bbee67a). Last round it stopped on the "allocator probe" page
   (phase 0A, detail 0D): the reader's copy of a search routine
   was built without a switch it needed. L1 adds that switch.
   Nothing else in kit L changed.
2. Viva Rock Vegas (PAL): a new trial reader V (eefb4ae97ab7), your
   CD music reader plus Viva's start-up. Viva reset at a race
   start on an older reader (17 December). Nothing in V aims at
   that reset; this run tells us if it is still there.
3. 19 games K-UI already sends to your CD music reader (78b9fec622e6),
   never run with CD music On: Jet Coaster Dream (J), MagForce
   Racing (US), and 17 copies of games you have already heard
   play. No reader or row was built for them.
Shutokou Battle (6107134) is not in this round. K-UI still
refuses it with CD music On, as before.

What changes:
1. A new K-UI (KUI/boot.kui and KUI/runtime.kui, the same file),
   build 3b9385f0698b. It replaces 0bc8f83d42a4.
2. KUI/apps/games/retail-native-cdda-l.kui is replaced (kit L
   fix L1).
3. A new file, KUI/apps/games/retail-native-cdda-v.kui (reader V).
4. A new blank report file.
Your CD music reader (78b9fec622e6), the Expendable reader
(1ad3ccc4bb61), the CART reader (be05b52800ec) and the kit files
C, D, F, G, H, I and J stay as they are. No menu, start-up or
updater change.

WHAT I NEED BACK, IN THIS ORDER
1. KUI/apps/games/launch-timing.txt from the card, as it is.
   Send this one first: it names the K-UI that ran each launch.
2. KUI/SURVEY/STREAM.TXT from the card, as it is, after the runs.
3. One line per run: did the game start, did music play, and what
   stopped it if anything.
4. If K-UI refuses a game: write down the refusal text exactly as
   the page shows it. Then on the Diagnostics page press Y to save
   the log, and send me that diagnostics.txt.
5. For a stop page only: a photo of the page. No videos.

READ THIS FIRST
- Cold boot the K-UI CD before every launch. Never use Restart K-UI
  from the menu: that can start an older K-UI saved on the card.
- One launch per game. No repeats, except Viva's second launch
  below if it resets. Skip any disc you do not have.
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots
  (ID below). Copy it over the old one as it is: do not open and
  save it in an editor.

SETTINGS
   Games, Options, Background loading: On - New (X)
   Games, Options, CD music: On
   Games, Options, RAM patches: Off
   VMU tools, "Use virtual VMU": Off
(Viva's second launch only, if it is needed: CD music Off and
Background loading Off.)

THE STEPS
 1. Power off. Put the card in the computer. Keep a copy of
    KUI/boot.kui and KUI/runtime.kui (K-UI 0bc8f83d42a4) and of
    KUI/apps/games/retail-native-cdda-l.kui in a folder on the
    computer. They are your way back.
 2. Copy these to the card, replacing what is there:
       KUI/boot.kui    -> KUI/boot.kui
       KUI/runtime.kui -> KUI/runtime.kui
       KUI/apps/games/retail-native-cdda-l.kui
       KUI/apps/games/retail-native-cdda-v.kui
                       -> KUI/apps/games/
       KUI/SURVEY/STREAM.TXT -> KUI/SURVEY/STREAM.TXT
    Keep every other file on the card.
 3. Card check, still on the computer. These must be on the card
    with exactly these sizes (bytes):
       KUI/boot.kui                       4,034,844
       KUI/runtime.kui                    4,034,844
       KUI/apps/games/retail-native-cdda-l.kui   378,856
       KUI/apps/games/retail-native-cdda-v.kui   380,384
       KUI/apps/games/retail-native-cdda.kui     380,096
       KUI/apps/games/retail-native-cdda-c.kui   379,220
       KUI/apps/games/retail-native-cdda-d.kui   377,960
       KUI/apps/games/retail-native-cdda-f.kui   379,892
       KUI/apps/games/retail-native-cdda-g.kui   378,736
       KUI/apps/games/retail-native-cdda-h.kui   378,552
       KUI/apps/games/retail-native-cdda-i.kui   378,956
       KUI/apps/games/retail-native-cdda-j.kui   380,408
       KUI/SURVEY/STREAM.TXT              154,112
    Open a copy of STREAM.TXT on the computer (not the card's):
    its second line holds the ID D61409D9D31EF4D4B3093195657CA7D9.
    If a size differs or a file is missing, copy again before
    going on.
 4. Cold boot from the K-UI CD. Diagnostics, top line names build
    3b9385f0698b.
 5. The runs, one launch each, cold boot before each, with the
    settings above. Disc, region, product and version, program
    CRC-32, reader:
    1  Redline Racer (J, T15002M V1.001, 48F9DCCB), kit L1
       A race with music. Last time: the allocator probe page.
    2  Viva Rock Vegas (PAL, T-45003D50 V1.002, 148A42B9), V
       Menus with music. At the menu, save a report (step 6).
       Then start a race and drive at least one lap. Does the
       race load? Music in the race? Any reset, freeze or page?
       2b Only if run 2 resets or freezes at the race: one more
       launch of Viva with CD music Off and Background loading
       Off. Does a race start and run? (This tells a fault of
       the game or disc from one of the reader.) Set both back
       On afterwards.
    3  Jet Coaster Dream (J, T40902M V1.001, 8075A988)
    4  MagForce Racing (US, T40208N V1.001, FF1143D5)
    The 17 copies:
    5  ChuChu Rocket! (E, MK-5104950 V1.014, 5290AF8A)
    6  ChuChu Rocket! (J, HDR-0039 V1.003, A32DC695)
    7  ChuChu Tentou (J, 6107384 V1.003, 94BFD825)
    8  Mr. Driller (E, T7020D V1.001, 067C2441)
    9  Mr. Driller (J, T1402M V1.002, D9BF6FD9)
   10  KOF Dream Match 1999 (J, T3101M V1.004, 124B1E65)
   11  Sega GT (US, MK-51053 V1.003, F4119599)
   12  Sega GT Homologation Special Taikenban (J, 6107727
       V0.800, 6D46CE77)
   13  F1 World Grand Prix II (J, T3002M V1.002, 7EDB83CF)
   14  Formula 1 World Grand Prix (E, T3001D 50 V1.000,
       99D84A76)
   15  Sega Extreme Sports (J, HDR-0146 V1.003, CC5F7AFF)
   16  Xtreme Sports (US, T15126N V1.000, 17B15660)
   17  Kao the Kangaroo (US, T22903N V1.002, BE7612A8)
   18  Soul Fighter (US, T41401N V1.000, 359C1E31)
   19  Coaster Works (E, T44903D 50 V1.002, 08724EB5)
   20  Bakuretsu Muteki Bangaioh (J, T38702M V1.003, 971D106C)
   21  Wetrix+ (E, T40504D 50 V1.000, 1C7B4E2B)
    Runs 3 to 21 use your CD music reader. For each: does it
    reach play, and does CD music play in the menu and in play?
 6. End each run while the music plays: save the report
    (controller in port A, both triggers and A+B+X+Y for about
    three seconds; the two report pages say REPORT SAVED TO SD),
    then press Start. Viva's second launch (2b) writes no report.
 7. After the runs, power off and send me the files above,
    launch-timing.txt first.

The report file names the reader (its BUILD line) and the program
that ran (its BOOTCRC line), with the CRC-32 above:
   run 1        reader c40c5bbee67a
   run 2        reader eefb4ae97ab7
   runs 3-21    reader 78b9fec622e6

WHY THERE IS NO CONTROL
Only Redline Racer and Viva Rock Vegas take a changed route, and
each has its own reader file. The host checks ran K-UI's real
launch check over all 426 discs of your collection with the
packaged files: every other disc gets the same answer, the same
record and the same reader as on K-UI 0bc8f83d42a4, and every reader
file on the card rebuilds byte for byte. Runs 3 to 21 already
exercise your CD music reader with this K-UI.

HOW I WILL READ THE RESULT
- Redline plays with music: fix L1 works; kit L can be accepted.
- Redline stops on a page again: the page names the next check.
- Viva races with music: V can be accepted for Viva.
- Viva resets at the race and 2b races: the reader's part; a
  diagnosis comes next. Both reset: not a CD music fault.
- A copy, Jet Coaster Dream or MagForce fails: that disc goes to
  its own diagnosis; the others are not affected.
- K-UI refuses with "C-L trial reader missing or unreadable": that
  reader file is not in KUI/apps/games.
- K-UI refuses with "C-L trial game ... mismatch": that disc is not
  the pressing the reader was made for.

GOING BACK
Power off. Copy your backup KUI/boot.kui, KUI/runtime.kui and
KUI/apps/games/retail-native-cdda-l.kui back over the card's.
retail-native-cdda-v.kui can stay: K-UI 0bc8f83d42a4 does not read it.
Cold boot.

FILES IN THIS ARCHIVE
KUI/boot.kui, KUI/runtime.kui
  K-UI 3b9385f0698b, identical files, 4,034,844 bytes each,
  payload CRC32 DA9EA2B1.
KUI/apps/games/retail-native-cdda-l.kui
  Kit L fix L1, build c40c5bbee67a, payload CRC32 2C77BC47.
KUI/apps/games/retail-native-cdda-v.kui
  Reader V, build eefb4ae97ab7, payload CRC32 7B390BDC.
KUI/SURVEY/STREAM.TXT
  A new blank report file, 154,112 bytes,
  ID D61409D9D31EF4D4B3093195657CA7D9. A report file, not software.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
The kit files retail-native-cdda-c, -d, -f, -g, -h, -i and -j.kui,
the CD music reader retail-native-cdda.kui (78b9fec622e6), the
Expendable reader (1ad3ccc4bb61), the CART reader (be05b52800ec),
every other reader, adapter and helper under KUI/apps, the
Windows CE and Smash Pack modules, saved K-UI banks and their
selection records, settings, virtual VMU cards, saves and games.
No updater package.
