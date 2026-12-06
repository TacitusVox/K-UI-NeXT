K-UI CD music, Sakatsuku fix (option A2) - a new K-UI only:
Sakatsuku Tokudaigo 1 and 2 are refused before launch, not stopped

WHAT I NEED BACK
1. For each Sakatsuku disc you run: a photo of the refusal (the lines at
   the bottom of the Diagnostics page right after it), and one line:
   with CD music Off, did it start and play?
2. One line for each no-change game: did it start and play as before?
No report file and no times this round.

WHAT THIS ROUND IS
With CD music On, both Sakatsuku discs stopped on the CD music reader's
page after the bootstrap. The game's memory pool starts at 8CE80000,
inside the memory the reader itself still uses at that moment, so the
reader refuses to take its share from the pool and stops.

This K-UI checks that before launch, for either Background reader
(New, and the CD music reader). Where the reader's share of the game's
pool would land in 8CE00000-8CF00000, the memory every reader runs in,
it refuses the launch at once with a line that names the setting that
starts the game. On your 426 programs this only touches the two
Sakatsuku discs.

What changes:
1. A new K-UI (boot.kui and runtime.kui), build 0d54cb6e4771.
2. Nothing else. The CD music reader stays the one on your card,
   build b3fd7835b486. No menu, start-up or updater change.

Making Sakatsuku play WITH CD music is a later step (option B); this
K-UI only replaces the stop page with a clean refusal.

READ THIS FIRST
- BEFORE YOU COPY ANYTHING: cold boot your card as it is now, open
  Diagnostics on the Home screen and press UP until the top line. It
  should read
     Running K-UI 3.0 RC1 SD runtime build f7ed1419c4bc
  If it names another build, tell me which; then go on.
- Cold boot the K-UI CD every time (never Restart K-UI from the menu:
  that can start an older K-UI saved on the card).
- Virtual VMU is Off for these runs, as in round 2. If a game saves,
  put a real VMU in controller port A BEFORE you launch.
- A disc you do not have, or do not feel like running: leave it out.

WHAT TO DO
A. On the computer
 1. Copy from this archive's KUI folder over the card's, both:
       KUI/boot.kui
       KUI/runtime.kui
    Keep the CONTROL folder on your computer.

B. On the console
 2. Cold boot. Diagnostics, top line:
       Running K-UI 3.0 RC1 SD runtime build 0d54cb6e4771
    Another build: stop and tell me.
 3. VMU tools: "Use virtual VMU" Off.
 4. Sakatsuku Tokudaigo (HDR-0126) and Sakatsuku Tokudaigo 2
    (HDR-0183), each one you have. In Games, Options:
       Background loading: On - New (X)
       CD music: On
    Launch it. K-UI should refuse it at once, with no bootstrap, with
    one of these two lines:
       Only standalone New can take this game, but it has no CD music.
       Set CD music Off
    or
       This game's SDK pool lies where the CD music reader has to run.
       Set CD music Off and Background loading Off
    Photograph the Diagnostics page. Then do what the line says and
    launch again: it should start. Play a minute.
 5. No change expected (one launch each, same settings as round 2):
    POD SpeedZone with CD music On (the menus, one race), and one game
    of round 2 that played with CD music (Donald Duck, L.O.L. or
    Yume no Tsubasa).
 6. Back to normal play: VMU tools, "Use virtual VMU": On.

HOW I WILL READ THE RESULT
- Refused at once with one of the two lines, and it starts with the
  setting the line names: done; option B is the next step if you want
  their CD music.
- It still reaches the bootstrap and the reader's stop page: the K-UI
  on the card is not this one, or your copy of the program differs
  from the one I measured. The Diagnostics photo decides.
- A no-change game now refused or different: tell me which; I compare
  with round 2.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build after the copy: stop and tell
  me.
- A stop page, a hang, a crash or a restart: note what you did just
  before. Power off.

GOING BACK
- To K-UI f7ed1419c4bc: copy CONTROL/KUI/boot.kui and
  CONTROL/KUI/runtime.kui over the card's KUI/boot.kui and
  KUI/runtime.kui.

FILES IN THIS ARCHIVE
KUI/boot.kui and KUI/runtime.kui
  Replaced. K-UI build 0d54cb6e4771, the same file twice, 3,856,780
  bytes, payload CRC32 B9451E92.
CONTROL/KUI/boot.kui and CONTROL/KUI/runtime.kui
  Not copied unless you go back. The K-UI on your card today, build
  f7ed1419c4bc (round 2's), the same file twice, 3,856,104 bytes,
  payload CRC32 CD3D4E56.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
The CD music reader (stays b3fd7835b486, payload CRC32 6F3C8087,
357,248 bytes), every other reader and helper under KUI/apps,
the report file, updater packages, saved K-UI banks and their
selection records, settings, virtual VMU cards, saves and games.

Checked on the computer only: K-UI's new check against your 426
programs (only the two Sakatsuku discs are refused by it; every program
the readers accept today is still offered), and the launcher's tests.
Not yet run on a console.
