K-UI CD music, round H1: two games that start their memory again -
CD music reader c542d3eebd59

WHAT I NEED BACK
1. A photo of the Diagnostics page's first line (READ THIS FIRST).
2. Heisei Mahjong (JP): did it get past its first screen, and could
   you play a whole hand, with music and working controls?
3. Spec Ops: Omega Squad (US): did it get into a mission, with music,
   and play for 10 minutes?
4. If a reader page appears: the whole page, photographed (both of
   its pages), and what you did just before.
5. Afterwards: KUI/SURVEY/STREAM.TXT from the card.

WHAT THIS ROUND IS
With CD music On, the reader keeps part of each game's memory for
itself. Some games set up their memory a second time after they have
started. Unreal Tournament does this, and the reader already handles
it for Unreal Tournament. Heisei Mahjong and Spec Ops do the same
thing in a slightly different way, so until now the reader stopped
them with a page.

This reader handles their way too. Before the game starts, it checks
the game's program in memory, exactly as on your disc, and only then
redirects the one step where the game sets up its memory again. The
reader then keeps its own part out of the way, as it does for Unreal
Tournament. Any other program is left unchanged.

What changes:
1. The CD music reader, build c542d3eebd59 (yours is 5aeb3aa09710,
   fix 5b). Everything fix S and fix 5b did stays.
2. The reader's stop page loses one line, DRIVER RESTARTS, to make
   room. Its count is still kept inside the reader.
3. Nothing else. K-UI stays 945f4e0a836c. No menu, start-up or updater
   change. Nothing on the disc or on the card's games changes.

Not known yet (only the console can tell):
- whether both games now play with CD music On;
- whether anything else either game does a second time trips the
  reader (that is checked on the computer for the memory only).

READ THIS FIRST
- Cold boot: power the console off and on (not Restart K-UI), start
  from the K-UI CD, open Diagnostics on the Home screen and press UP
  until the top line. It must read:
    Running K-UI 3.0 RC1 SD runtime build 945f4e0a836c
  If it names another build, stop and tell me.
- Cold boot the K-UI CD every time (never Restart K-UI from the menu:
  that can start an older K-UI saved on the card).
- Virtual VMU is Off for these runs. If a game saves, put a real VMU
  in controller port A BEFORE you launch.

WHAT TO DO
A. On the computer
 1. Copy KUI/apps/games/retail-native-cdda.kui from this archive over
    the one on your card. Nothing else: not boot.kui, not runtime.kui.
    The CONTROL folder holds a file with the SAME NAME (the reader you
    have now). Keep CONTROL on your computer; copy it only to go back.

B. On the console
 2. Cold boot. Diagnostics, top line: build 945f4e0a836c (as above).
    Photograph it.
 3. VMU tools: "Use virtual VMU" Off. A real VMU in port A if the
    game saves.
 4. In Games, Options, for both games:
       Background loading: On - New (X)
       CD music: On
 5. Heisei Mahjong (JP, T-2202M). Launch it. Get past its first
    screen and play one whole hand. Note: music or none, and whether
    the controls work.
 6. Cold boot again. Spec Ops: Omega Squad (US, T-41704N). Launch
    it, start a mission and play for 10 minutes. Note: music or none.
 7. If a reader page appears, photograph the whole page (it switches
    between two pages by itself), note what you did just before, then
    power off.
 8. Afterwards: send the photos, the notes and
    KUI/SURVEY/STREAM.TXT.
 9. Keep the new reader if both games played, or put CONTROL back
    (GOING BACK).

HOW I WILL READ THE RESULT
- Both games play, with music: the change works for them.
- A page at the launch, naming 5A: the reader's check refused the
  program. Your disc's program differs from the one checked here.
- A page during play: its codes tell me which step stopped. Send the
  whole page.
- A hang with no page: that points elsewhere (the reader's part of
  memory), and I will read it before anything else is built.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- A stop page, a hang, a crash or a restart: note what you did just
  before. Power off.

GOING BACK
CONTROL/KUI/apps/games/retail-native-cdda.kui is the reader you have
now (5aeb3aa09710, fix 5b), its exact bytes. Copy it over the card's
KUI/apps/games/retail-native-cdda.kui the same way. If you went back
to fix S's reader after the Speed Devils result, keep the CONTROL
file anyway: for every game but Speed Devils the two behave the same.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-cdda.kui
  Replaced. CD music reader build c542d3eebd59, 361,576 bytes,
  payload CRC32 A99B790D.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Not copied unless you go back. Build 5aeb3aa09710, 360,940 bytes,
  payload CRC32 A82DCFB4.
INVENTORY.json, SHA256SUMS.txt
  What changes and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
K-UI (boot.kui and runtime.kui stay 945f4e0a836c), every other
reader and helper under KUI/apps, the report file, updater packages,
saved K-UI banks and their selection records, settings, virtual VMU
cards, saves and games.

Checked on the computer only: on copies of both games' programs, the
reader's check accepts them and refuses four changed copies; the
game's own code then sets up its memory again several times over in
a model of the processor, and the reader's part stays out of the way.
Unreal Tournament's handling is unchanged, and the reader's other
checks pass. Not yet run on a console.
