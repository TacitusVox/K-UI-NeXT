K-UI launch preparation speed-up - a new K-UI only: K-UI's checks
before the reader starts run much faster, and no videos are needed

FIRST, BEFORE EACH PART
After copying, cold boot and check the Diagnostics top line as you
always do. Part A should name the CONTROL K-UI:
   Running K-UI 3.0 RC1 SD runtime build 4a668b1a8459
Part B should name the new K-UI:
   Running K-UI 3.0 RC1 SD runtime build 58dc682931a2
If it names another build, stop and tell me which.

WHAT I NEED BACK (two things, no videos)
1. KUI/apps/games/launch-timing.txt from the card, copied once at
   the very end, after Part B. Do not open or edit it.
2. One line per launch: did the game reach its title with music
   (for Dave Mirra: did the refusal page appear), and what stopped
   it if anything. For a stop page: a photo of the page, or its
   PHASE, DETAIL, PR, FN, CMD and LBA lines copied by hand.

WHAT THIS ROUND IS
Before a game starts, K-UI reads its program and searches it many
times for the pieces the reader needs. On Vigilante 8, Star Wars
Demolition and Dave Mirra those searches take most of K-UI's time
(about 11 seconds on Vigilante 8, estimated).
The new K-UI makes one list of where each kind of piece sits in the
program, once, and the searches look only there. The answers are
the same. It also lists the card's saved-record folder once,
instead of asking the card for up to 12 names that are not there.

Both K-UIs in this archive write every launch's times into one
file, KUI/apps/games/launch-timing.txt, one block after another.
So you copy that file once at the end, and no video is needed.

What changes:
1. A new K-UI (KUI/boot.kui and KUI/runtime.kui, the same file),
   build 58dc682931a2: the faster searches, the folder list and the
   timing file.
2. The CONTROL K-UI (CONTROL/KUI/boot.kui and runtime.kui), build
   4a668b1a8459: the K-UI on your card today (5e555cf70a86),
   with round 2b's K-UI rows (fdec3387be2a, built earlier) merged
   in and the timing file added. It is the baseline for Part A.
No reader changes. No menu, start-up or updater change.

The CD music reader retail-native-cdda.kui (build 713ffc33dbcf, the
one on your card since fix S5) is in this archive as an exact
copy, so that the card matches. The CART reader be05b52800ec stays
on the card as it is; it is not in this archive.

READ THIS FIRST
- Cold boot the K-UI CD before every launch (never Restart K-UI from
  the menu: that can start an older K-UI saved on the card).
- One launch per game in each part.
- If a game saves, put a real VMU in controller port A BEFORE you
  launch (never plug or unplug a VMU while a game runs).
- Use the same game images, the same card and the same settings in
  both parts.
- If KUI/apps/games/launch-timing.txt is already on the card, leave
  it: the new blocks are added after the old one.

PART A: THE CONTROL K-UI (4a668b1a8459)
 1. On the computer, copy these over the card's:
       CONTROL/KUI/runtime.kui -> KUI/runtime.kui
       CONTROL/KUI/boot.kui    -> KUI/boot.kui
       KUI/apps/games/retail-native-cdda.kui
                               -> KUI/apps/games/retail-native-cdda.kui
 2. Cold boot. Diagnostics, top line names build 4a668b1a8459.
 3. The launches, in this order, one each (cold boot before each):
    A1  Vigilante 8: Second Offense (PAL, T13002D)
        CD music On, Background loading On - New (X),
        "Use virtual VMU" Off. Play until the title with music.
    A2  Star Wars Demolition (PAL, T13010D-05)
        The same settings. Play until the title with music.
    A3  Dave Mirra Freestyle BMX (PAL, T8120D-50)
        CD music Off, Background loading Off (Standard),
        "Use virtual VMU" On. K-UI refuses this launch with a page
        after its checks: that page is the expected result. Note
        its first line, then go back.

PART B: THE NEW K-UI (58dc682931a2)
 4. On the computer, copy these over the card's:
       KUI/runtime.kui -> KUI/runtime.kui
       KUI/boot.kui    -> KUI/boot.kui
    Do not delete or copy launch-timing.txt.
 5. Cold boot. Diagnostics, top line names build 58dc682931a2.
 6. The same three, in the same order and with the same settings:
    B1  Vigilante 8: Second Offense (PAL)
    B2  Star Wars Demolition (PAL)
    B3  Dave Mirra Freestyle BMX (PAL), the refusal page again
 7. Then the control, once:
    C1  Suzuki Alstare Extreme Racing (PAL, T17703D-50)
        CD music On, Background loading On - New (X),
        "Use virtual VMU" Off. Play until the title with music.
        Why: it takes the new K-UI's saved-record path (the folder
        list, then a saved record or a first save) and plays with CD
        music. The computer checks cover every other program's
        answers and every reader's bytes.
 8. Copy KUI/apps/games/launch-timing.txt from the card to the
    computer and send it to me with your one line per launch.
 9. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off, as before. Keep the
    new K-UI on the card unless something below says otherwise.

WHY THESE LAUNCHES
- Vigilante 8 and Star Wars Demolition (PAL) spend the longest in
  K-UI's searches and never keep a saved record, so Part B searches
  as Part A did and the two can be compared.
- Dave Mirra with the virtual VMU On is the launch without CD music.
  K-UI refuses it after its searches, as today: the refusal page is
  the expected result. Its time is still in the timing file.
- Suzuki Alstare is the one control.

WHAT IS EXPECTED, AND NOT A FAULT
- Vigilante 8: K-UI's time to the reader about 21 to 22 seconds in
  Part A, about 10 to 12 seconds in Part B (estimates from computer
  counts). Star Wars Demolition: about 7 to 8 seconds shorter in
  Part B.
  Dave Mirra: the refusal page about a second sooner.
- The time after the reader's first screen the same in both parts:
  the reader does not change.
- Each game reaches its title with music as before; Dave Mirra
  shows the same refusal page in both parts.
- Silence while a game loads from the disc, and music that stops at
  a load until the next track starts.

HOW I WILL READ THE RESULT
- The timing file has one block per launch, each with its K-UI
  build. Part B shorter, every game as in Part A: the change works.
- A different result or page in Part B than in Part A: an answer
  changed. Stop, copy the CONTROL files back, and tell me.
- Suzuki does not reach its title, or no music: stop, copy the
  CONTROL files back, and tell me.
- The Diagnostics line names another build: run that part again.

IF SOMETHING GOES WRONG
- A stop page, a hang, a crash or a restart: note what you did just
  before. Power off, copy the CONTROL files back, and tell me before
  playing anything else with this K-UI.

GOING BACK
- The K-UI you had before this round is 5e555cf70a86. The CONTROL
  K-UI is that K-UI with round 2b's rows and the timing file
  added; to go back, copy the CONTROL files over the card's:
     CONTROL/KUI/runtime.kui -> KUI/runtime.kui
     CONTROL/KUI/boot.kui    -> KUI/boot.kui
  The readers stay as they are.

FILES IN THIS ARCHIVE
KUI/runtime.kui, KUI/boot.kui
  Copied in Part B. The new K-UI, build 58dc682931a2, 3,914,804
  bytes each, payload CRC32 86CB1131. The two files are the same.
CONTROL/KUI/runtime.kui, CONTROL/KUI/boot.kui
  Copied in Part A, and to go back. The CONTROL K-UI, build
  4a668b1a8459, 3,906,616 bytes each, payload CRC32
  4DAD7298. The two files are the same.
KUI/apps/games/retail-native-cdda.kui
  Copied in Part A. The CD music reader 713ffc33dbcf, 377,044
  bytes, payload CRC32 E9CBD75C: the same file as on your card
  since fix S5.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
Every other reader and helper under KUI/apps (the CART reader
be05b52800ec included), updater packages, saved K-UI banks and
their selection records, settings, virtual VMU cards, saves, the
timing file and games.

Checked on the computer only: with the two new parts switched off,
the new K-UI's sources build the CONTROL K-UI byte for byte; the
new K-UI gives every one of your 426 programs the same answer, log
lines and saved records with the CD music reader 713ffc33dbcf, with
the virtual VMU On and Off; every reader is the same file as before.
Not yet run on a console. Every time above is an estimate.
