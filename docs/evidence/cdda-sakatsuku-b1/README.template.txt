K-UI CD music, Sakatsuku with CD music On (option B, design B1):
a new K-UI and a new CD music reader, which go together

WHAT I NEED BACK
1. For each Sakatsuku disc you run: did it reach the game, did the CD
   music play, did the save work? If it stops anywhere, a photo of the
   page (or of the Diagnostics page right after a refusal).
2. One line for each no-change game: did it start and play as before?
No report file and no times this round.

WHAT THIS ROUND IS
With CD music On, both Sakatsuku discs are refused today (K-UI A2):
the game's memory pool starts at 8CE80000, inside the memory the CD
music reader runs in (8CE00000-8CF00000).

The new reader moves the five buffers it only needs before the game
sets up its memory pool to the top of its memory. What it still uses
once the game has its pool now ends at 8CE6F6E8, below 8CE80000, and
the reader checks the game's pool against that limit, 8CE80000. It
writes the limit into a small record in the file. The new K-UI reads
that record, and lets a game's pool start at the limit only with a
reader that carries it.

What changes:
1. A new K-UI (boot.kui and runtime.kui), build @BUILD@.
2. A new CD music reader, build @READER@.
Nothing else: no menu, start-up or updater change.

The two files go together. The new K-UI with the old reader, or the
old K-UI with the new reader, still refuses Sakatsuku before launch.

READ THIS FIRST
- BEFORE YOU COPY ANYTHING: cold boot your card as it is now, open
  Diagnostics on the Home screen and press UP until the top line. It
  should read
     Running K-UI 3.0 RC1 SD runtime build @OLDGUI@
  If it names another build, tell me which; then go on.
- Cold boot the K-UI CD every time (never Restart K-UI from the menu:
  that can start an older K-UI saved on the card).
- Virtual VMU is Off for these runs, as before. Put a real VMU in
  controller port A BEFORE you launch.
- A disc you do not have, or do not feel like running: leave it out.

WHAT TO DO
A. On the computer
 1. Copy from this archive's KUI folder over the card's, all three:
       KUI/boot.kui
       KUI/runtime.kui
       KUI/apps/games/retail-native-cdda.kui
    Keep the CONTROL folder on your computer.

B. On the console
 2. Cold boot. Diagnostics, top line:
       Running K-UI 3.0 RC1 SD runtime build @BUILD@
    Another build: stop and tell me.
 3. VMU tools: "Use virtual VMU" Off.
 4. Sakatsuku Tokudaigo (HDR-0126) and Sakatsuku Tokudaigo 2
    (HDR-0183), each one you have. In Games, Options:
       Background loading: On - New (X)
       CD music: On
    Launch it. Expect no refusal, the bootstrap, then the game.
    Play some minutes, save once, and note whether the CD music
    plays.
 5. No change expected (one launch each, CD music On, New):
    - POD SpeedZone (the menus, one race);
    - one game of round 2 that played with CD music (Donald Duck,
      L.O.L. or Yume no Tsubasa);
    - Time Stalkers, if you have it.
 6. If you have one of these, one launch with CD music On: Spec Ops:
    Omega Squad, Seimataisen, Jah Mong, The King of Fighters Dream
    Match, or MDK2. They hold a number that falls in the memory the
    reader now keeps after the game starts; whether they use it as an
    address was not traced.
 7. Back to normal play: VMU tools, "Use virtual VMU": On.

HOW I WILL READ THE RESULT
- Sakatsuku starts, plays and saves with CD music: done.
- Refused before launch: the K-UI or the reader on the card is not
  this one. The Diagnostics photo decides.
- A stop page after the bootstrap: the photo names the check; the
  reader's other checks (allocator shape, lease, budget, SCI route,
  read-ahead) had never run on these programs.
- It starts but crashes, hangs or has no music: note when. The game
  runs with the reader's share taken from its pool, as every game on
  the CD music reader does; whether Sakatsuku manages with the rest
  was not known before this run.
- A no-change game now different: tell me which.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build after the copy: stop and tell
  me.
- A stop page, a hang, a crash or a restart: note what you did just
  before. Power off.

GOING BACK
- Copy CONTROL/KUI/boot.kui, CONTROL/KUI/runtime.kui and
  CONTROL/KUI/apps/games/retail-native-cdda.kui over the card's
  files of the same names. Go back with all three together.

FILES IN THIS ARCHIVE
KUI/boot.kui and KUI/runtime.kui
  Replaced. K-UI build @BUILD@, the same file twice, @GUIBYTES@
  bytes, payload CRC32 @GUICRC@.
KUI/apps/games/retail-native-cdda.kui
  Replaced. The CD music reader, build @READER@, @READERBYTES@
  bytes, payload CRC32 @READERCRC@.
CONTROL/KUI/boot.kui and CONTROL/KUI/runtime.kui
  Not copied unless you go back. The K-UI on your card today, build
  @OLDGUI@ (A2), the same file twice, @OLDGUIBYTES@ bytes, payload
  CRC32 @OLDGUICRC@.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Not copied unless you go back. The CD music reader on your card
  today, build @OLDREADER@, @OLDREADERBYTES@ bytes, payload CRC32
  @OLDREADERCRC@.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
Every other reader and helper under KUI/apps, the report file,
updater packages, saved K-UI banks and their selection records,
settings, virtual VMU cards, saves and games.

Checked on the computer only: the reader's memory map and its link
check; the reader's own placement check on both Sakatsuku programs;
K-UI's check over your 426 programs (on the new pair it changes the
answer for the two Sakatsuku discs only); the launcher's tests with
the new reader. Not yet run on a console.
