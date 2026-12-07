K-UI CD music, Unreal Tournament round 1 - a new K-UI only:
the PAL Unreal Tournament may start with CD music On

WHAT I NEED BACK
1. PAL Unreal Tournament with CD music On: how far it gets (menu?
   music?), and a photo or short video of what happens when you start
   a match. A RETURN page there is EXPECTED this round.
2. One line for each no-change game: did it start and play as before?
No report file and no times this round.

WHAT THIS ROUND IS
K-UI used to refuse CD music for Unreal Tournament: its memory pool
check could not prove the game's heap, because the game starts its
heap twice. This K-UI recognises the two exact UT programs (the PAL
disc's, and the US game program) and accepts the first start.

The second start comes every time UT changes level: when a match
starts from the menu, and when a match ends. Today's CD music reader
stops the game there with a RETURN page, to protect its own memory.
Making the reader carry on there is the next step (round 2). This
round checks everything before it: that the game starts with the CD
music reader, reaches its menu, and plays the CD music beside its own
sound.

What changes:
1. A new K-UI (boot.kui and runtime.kui), build f6210a1bc96f.
2. Nothing else. The CD music reader stays the one on your card,
   build b3fd7835b486. No menu, start-up or updater change. On your 426
   programs only the PAL Unreal Tournament gets a different result.

The US Unreal Tournament does not change this round: its disc boots
a launcher first, which K-UI still starts. That needs its own step.

READ THIS FIRST
- BEFORE YOU COPY ANYTHING: cold boot your card as it is now, open
  Diagnostics on the Home screen and press UP until the top line.
  Note which build it names (the pool-watch K-UI 389f5acbe5d2, or
  A2 0d54cb6e4771).
- Cold boot the K-UI CD every time (never Restart K-UI from the menu:
  that can start an older K-UI saved on the card).
- Virtual VMU is Off for these runs. If a game saves, put a real VMU
  in controller port A BEFORE you launch.
- A disc you do not have, or do not feel like running: leave it out.

WHAT TO DO
A. On the computer
 1. Copy from this archive's KUI folder over the card's, both:
       KUI/boot.kui
       KUI/runtime.kui
    Keep the CONTROL folder on your computer.

B. On the console
 2. Cold boot. Diagnostics, top line:
       Running K-UI 3.0 RC1 SD runtime build f6210a1bc96f
    Another build: stop and tell me.
 3. VMU tools: "Use virtual VMU" Off.
 4. Unreal Tournament, PAL (T-15113D-50). In Games, Options:
       Background loading: On - New (X)
       CD music: On
    Launch it. Expected: it starts (no refusal line), the intro and
    menu appear, and the CD music plays. Stay in the menu a minute,
    move around it, listen for the music and the menu sounds.
    Then start a match (any mode). Expected: a RETURN page as the
    match loads. Photograph it.
 5. No change expected (one launch each, same settings as before):
    POD SpeedZone with CD music On (the menus, one race), and one game
    of round 2 that played with CD music (Donald Duck, L.O.L. or
    Yume no Tsubasa).
 6. Back to normal play: VMU tools, "Use virtual VMU": On.

HOW I WILL READ THE RESULT
- Menu with music, RETURN page at the match: as predicted; round 2
  (the reader carries on through the level change) is next.
- Menu with no music, or music without the game's own sound: the
  reader and UT's sound need work before round 2; tell me which.
- A stop page or hang before the menu: something in the reader's
  start-up does not fit UT. The page decides.
- K-UI still refuses it: the K-UI on the card is not this one, or
  your copy of the program differs from the one I measured. The
  Diagnostics photo decides.
- A RETURN page later than the first match (or none): also a new
  finding; tell me where.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build after the copy: stop and tell
  me.
- A stop page, a hang, a crash or a restart: note what you did just
  before. Power off.

GOING BACK
- To K-UI 0d54cb6e4771 (A2): copy CONTROL/KUI/boot.kui and
  CONTROL/KUI/runtime.kui over the card's KUI/boot.kui and
  KUI/runtime.kui.

FILES IN THIS ARCHIVE
KUI/boot.kui and KUI/runtime.kui
  Replaced. K-UI build f6210a1bc96f, the same file twice, 3,856,924
  bytes, payload CRC32 99EB646E.
CONTROL/KUI/boot.kui and CONTROL/KUI/runtime.kui
  Not copied unless you go back. K-UI build 0d54cb6e4771 (A2), the same
  file twice, 3,856,780 bytes, payload CRC32 B9451E92.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
The CD music reader (stays b3fd7835b486, payload CRC32 6F3C8087,
357,248 bytes), every other reader and helper under KUI/apps,
the report file, updater packages, saved K-UI banks and their
selection records, settings, virtual VMU cards, saves and games.

Checked on the computer only: K-UI's records for your 426 programs
before and after (only the PAL Unreal Tournament changes), every
reader's bytes unchanged, and the launcher's tests. Not yet run on a
console.
