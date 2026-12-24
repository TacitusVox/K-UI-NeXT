CD music: every pending test in one archive
Part A: Star Gladiator 2 (x2), Plasma Sword (U), Looney Tunes Space
Race (EU), Viva Rock Vegas (PAL), with CD music On.
Part B: the RAM-map runs (13 discs, CD music Off).

FIRST, BEFORE ANYTHING ELSE
After copying (step 3 below), cold boot and check the Diagnostics
top line as you always do. It should read:
   Running K-UI 3.0 RC1 SD runtime build cc6766ddcea1
If it names another build, stop and tell me which before running
anything. No photo is needed.

WHAT THIS ROUND IS
Nothing here has run on a console yet. Host checks only.
The new K-UI cc6766ddcea1 carries everything at once:
 - the CD music work up to K-UI 3b9385f0698b (the combined round);
 - design M: a new reader for Star Gladiator 2 and Plasma Sword;
 - Looney Tunes round A: K-UI starts Space Race's game program
   directly, with CD music;
 - Viva reader V': Viva's stack moves to the top of memory, out of
   the reader's way (the stop page you sent on 19 December);
 - your trimmed SCI2 driver with the 5 second artwork-save wait,
   exactly as you tested it.
Part B is run B's RAM-map test, unchanged. If you already did some
of its discs, do not repeat them: send me what you have.

What changes:
1. A new K-UI (KUI/boot.kui and KUI/runtime.kui, the same file),
   build cc6766ddcea1.
2. A new file, KUI/apps/games/retail-native-cdda-m.kui (reader M).
3. KUI/apps/games/retail-native-cdda-v.kui is replaced by V'
   (639839a7adba). The old V (eefb4ae97ab7) is not used again.
4. KUI/apps/games/retail-native-standalone.kui: run B's map build
   51494846b661, the same file as run B's ZIP. It may already be on
   your card.
5. A new blank report file.
Your CD music reader (78b9fec622e6) and the kit files C, D, F, G, H,
I, J and L stay as they are. No menu, start-up or updater change
beyond the SCI2 driver you already tested.

WHAT I NEED BACK, IN THIS ORDER
1. KUI/apps/games/launch-timing.txt from the card, as it is.
   Send this one first: it names the K-UI that ran each launch.
2. KUI/SURVEY/STREAM.TXT from the card, as it is, after Part A.
3. Part A: one line per run: did the game start, did music play,
   and what stopped it if anything.
4. Part B: for each game, a photo of the whole GD STOP page with
   its RAM row (or "no page within 30 seconds"), and one line on
   what you played.
5. If K-UI refuses a game: write down the refusal text exactly as
   the page shows it. Then on the Diagnostics page press Y to save
   the log, and send me that diagnostics.txt.
6. For any other stop page: a photo of the page. No videos.

READ THIS FIRST
- Cold boot the K-UI CD before every launch. Never use Restart K-UI
  from the menu: that can start an older K-UI saved on the card.
- One launch per game. Skip any disc you do not have.
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots
  (ID below). Copy it over the old one as it is: do not open and
  save it in an editor.

THE STEPS
 1. Power off. Put the card in the computer. Keep a copy of the
    card's KUI/boot.kui and KUI/runtime.kui in a folder on the
    computer. They are your way back.
 2. Your standalone reader: if you kept run B's backup of
    KUI/apps/games/retail-native-standalone.kui, keep it, and do
    NOT back it up again now. The card may already hold the map
    build (74,192 bytes); a copy of that is not a backup.
    If you have no backup yet and the card's file is not
    74,192 bytes, copy it to the computer now.
 3. Copy these to the card, replacing what is there:
       KUI/boot.kui    -> KUI/boot.kui
       KUI/runtime.kui -> KUI/runtime.kui
       KUI/apps/games/retail-native-cdda-m.kui
       KUI/apps/games/retail-native-cdda-v.kui
       KUI/apps/games/retail-native-standalone.kui
                       -> KUI/apps/games/
       KUI/SURVEY/STREAM.TXT -> KUI/SURVEY/STREAM.TXT
    Keep every other file on the card.
 4. Card check, still on the computer. These must be on the card
    with exactly these sizes (bytes):
       KUI/boot.kui                       4,038,816
       KUI/runtime.kui                    4,038,816
       KUI/apps/games/retail-native-cdda-m.kui   380,372
       KUI/apps/games/retail-native-cdda-v.kui   380,760
       KUI/apps/games/retail-native-standalone.kui   74,192
       KUI/apps/games/retail-native-cdda.kui     380,096
       KUI/apps/games/retail-native-cdda-c.kui   379,220
       KUI/apps/games/retail-native-cdda-d.kui   377,960
       KUI/apps/games/retail-native-cdda-f.kui   379,892
       KUI/apps/games/retail-native-cdda-g.kui   378,736
       KUI/apps/games/retail-native-cdda-h.kui   378,552
       KUI/apps/games/retail-native-cdda-i.kui   378,956
       KUI/apps/games/retail-native-cdda-j.kui   380,408
       KUI/apps/games/retail-native-cdda-l.kui   378,856
       KUI/SURVEY/STREAM.TXT              154,112
    Open a copy of STREAM.TXT on the computer (not the card's):
    its second line holds the ID 4890D0F2FBCE5C8C03156B2EC464D4CB.
    If a size differs or a file is missing, copy again before
    going on.
 5. Cold boot from the K-UI CD. Diagnostics, top line names build
    cc6766ddcea1.

PART A: CD MUSIC ON (5 launches)
Settings:
   Games, Options, Background loading: On - New (X)
   Games, Options, CD music: On
   Games, Options, RAM patches: Off
   VMU tools, "Use virtual VMU": Off
Disc, region, product and version, program CRC-32, reader:
 A1  Star Gladiator 2 trial (J, 6107181 V1.000, 780DCABA), M
 A2  Star Gladiator 2 (J, T1204M V1.002, 3235BBF6), M
 A3  Plasma Sword (U, T1207N V1.001, 0B9BD71C), M
     For A1 to A3: K-UI prepares for about 24 seconds, then the
     game starts. Music in the menus, then one match with special
     moves and see-through effects. Any soft reset, hang, garbled
     screen or missing effect?
 A4  Looney Tunes Space Race (EU, T15108D V1.001, game program
     SPACERACE.BIN BDDED551), your CD music reader
     K-UI should start the game with no Infogrames movie. Music on
     the title? Start a race: does it load, play music and take
     the controls? Does the music change between screens? Then
     exit to K-UI. Note any silent screen. The picture may sit
     low (the known 50 Hz picture on your TV).
 A5  Viva Rock Vegas (PAL, T-45003D50 V1.002, 148A42B9), V'
     Start a new game, pass the VMU screen, choose a race type and
     a vehicle, start a race. Menus with music? Does the race load
     and play music? Any page, reset or freeze?
End each Part A run while the music plays: save the report
(controller in port A, both triggers and A+B+X+Y for about three
seconds; the two report pages say REPORT SAVED TO SD), then press
Start. For A1 to A3, save it at the menu after the match.

PART B: THE RAM MAP (CD music Off)
Settings:
   Games, Options, Background loading: On - New (X)
   Games, Options, CD music: Off
   Games, Options, RAM patches: Off
   VMU tools, "Use virtual VMU": Off
If a game saves, put a real VMU in controller port A before you
launch it. For each game:
 a. Before the game, the stage screen must show
       RAM MAP TEST - FREE PAGES MARKED
    Without that line it is not a map run: stop and note it.
 b. Play about 10 to 15 minutes. Cover what the disc offers: the
    intro, the menus, each main mode once, the biggest track,
    level or match you can reach, and a save and load if the game
    has them.
 c. Start a load (a race, a level, a match). While it loads, take
    the SD card out.
 d. The reader should show GD STOP with a RAM row (and a LOW row;
    it is not used). Photograph the whole page. If nothing shows
    within about 30 seconds, note that.
 e. Power off. Put the card back.
Do not end a game with a soft reset (A+B+X+Y+Start). The Tokyo
Xtreme Racer games may restart in place, and then no page shows.
Always end with the card pull and a power off.
Needed:
 B1  Shutokou Battle (J, T30801M V1.007, 7B126775)
 B2  Tokyo Xtreme Racer (US, T40202N V1.001, F129E73B)
 B3  Deep Fighter (PAL, T17704D 05 V1.002, A0CB8AAD)
 B4  Deep Fighter (US, T17705N V1.002, B30FAF5A)
 B5  TrickStyle (PAL, T-8101D-50 V1.010, D5AAE6AC)
 B6  TrickStyle (US, T-8102N V1.000, F62E4CAC)
 B7  Test Drive V-Rally (US, T15110N V1.001, 4F65A454)
 B8  V-Rally 2 Expert Edition (PAL, T15105D 50 V0.002, 9AD00B70)
 B9  Fire Pro Wrestling D (J, T18805M V1.002, BA71A856)
Optional (each would otherwise borrow a sibling's map):
 B10 Tokyo Highway Challenge (PAL, T40201D 50 V1.001, B74B25AB)
 B11 Deep Fighter (PAL, T17704D 09 V1.002, 6244609A)
 B12 Deep Fighter (PAL, T17704D 18 V1.001, 2C76F727)
 B13 Virtual-On Oratorio Tangram (J, HDR-0040 V1.012, BB79F8CE)
Virtual-On has 58 tracks. If its data tracks are in more than 6
pieces on the card, K-UI refuses it with "Background map exceeds
64 slots". Note the text and go on.

AFTER THE LAST RUN
Restore your standalone reader: copy your backup from step 2 to
KUI/apps/games/retail-native-standalone.kui on the card. It must
not be 74,192 bytes. Do this before playing other games
with CD music Off. Then power off and send me the files above,
launch-timing.txt first.

The report file names the reader (its BUILD line) and the program
that ran (its BOOTCRC line), with the CRC-32 above:
   A1 to A3   reader 914a28b493c2
   A4         reader 78b9fec622e6
   A5         reader 639839a7adba

WHY THERE IS NO CONTROL
Each Part A game takes its own reader file or its own K-UI row,
keyed to its program's CRC and hash. The host checks ran K-UI's
real launch check over all 426 discs of your collection: every
other disc gets the same answer, the same record and the same
reader as before. The SCI2 driver is the one you already tested.
Part B changes only the standalone file, and only for these runs.

HOW I WILL READ THE RESULT
- A1 to A3 play matches with music: design M works.
- K-UI refuses A1 to A3 with "C-L trial game checksum mismatch":
  that disc is another pressing. A different dump of the same
  game can instead show "C-L trial SDK check incomplete. Check
  the source and free memory." Both mean the disc is not the one
  M was made for; send me its CRC.
- A4 runs with music: round A works. If the music pieces seem one
  track off from the disc's own, tell me; that is a later fix.
- A5 races with music: V' fixes Viva's stack.
- A5 stops with "VIVA STACK WITHOUT ITS RECORD" or another page:
  photograph it; the page names the check.
- Part B: 4 or more free pages in a row in a game's RAM row give
  the CD music reader a home there. Fewer: CD music stays Off for
  that game for now.

GOING BACK
Power off. Copy your backup KUI/boot.kui and KUI/runtime.kui back
over the card's, and your standalone backup if not done yet.
retail-native-cdda-m.kui can stay. With the old K-UI, Viva is
refused with CD music On (V' replaced V); that is expected.
Cold boot.

FILES IN THIS ARCHIVE
KUI/boot.kui, KUI/runtime.kui
  K-UI cc6766ddcea1, identical files, 4,038,816 bytes each,
  payload CRC32 249766F7.
KUI/apps/games/retail-native-cdda-m.kui
  Reader M, build 914a28b493c2, payload CRC32 53B8770E.
KUI/apps/games/retail-native-cdda-v.kui
  Reader V', build 639839a7adba, payload CRC32 7584908E.
KUI/apps/games/retail-native-standalone.kui
  Run B's map build 51494846b661, payload CRC32 1ECE2350.
KUI/SURVEY/STREAM.TXT
  A new blank report file, 154,112 bytes,
  ID 4890D0F2FBCE5C8C03156B2EC464D4CB. A report file, not software.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
The kit files retail-native-cdda-c, -d, -f, -g, -h, -i, -j and
-l.kui, the CD music reader retail-native-cdda.kui (78b9fec622e6),
the combined module, every other reader, adapter and helper under
KUI/apps, the Windows CE and Smash Pack modules, saved K-UI banks
and their selection records, settings, virtual VMU cards, saves
and games. No updater package.
