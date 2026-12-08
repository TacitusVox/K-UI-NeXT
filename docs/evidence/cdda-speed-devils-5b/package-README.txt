K-UI CD music, fix 5b: Speed Devils asks for less memory -
CD music reader 5aeb3aa09710

WHAT I NEED BACK
1. A photo of the Diagnostics page's first line (READ THIS FIRST).
2. A photo of the stage screen's MEMORY FIT line (step 4).
3. Speed Devils (US): for each race, did it load, play to its end,
   and have music? For each race: the car, the time of day and the
   direction.
4. The attract demo: did it run?
5. If a reader page appears: the whole page, photographed (both of
   its pages).
6. Afterwards: KUI/SURVEY/STREAM.TXT from the card.

WHAT THIS ROUND IS
With CD music On, the reader keeps part of the game's memory for
itself. Speed Devils then loaded its intro and menus, but a race did
not fit. This reader changes two numbers in the game's own program,
in memory only, before the game starts: the race's block asks for
256 KiB less, and the start-up block for 2 KiB less. The space it
gives back is what the race was missing. That is read from the
game's program, not measured on a console.

The reader only does this for the exact Speed Devils programs it
knows (US, PAL and JP), and only if every number it changes reads
exactly as expected. It shows one line before the game starts:
  MEMORY FIT: T17702N             the change is made
  MEMORY FIT: NOT APPLIED - ...   it found the game but not the
                                  expected numbers, and changed
                                  nothing
No line at all: it did not recognise the game, and changed nothing.

What changes:
1. The CD music reader, build 5aeb3aa09710 (yours is 8e900dc4b1a8,
   fix S). Everything fix S did stays.
2. Nothing else. K-UI stays 945f4e0a836c. No menu, start-up or updater
   change. Nothing on the disc or the card's games changes: the
   edit is made in memory each time the game starts.

Not known yet (only the console can tell):
- whether every race fits now, for every car, time of day and
  direction;
- PAL and JP: run them only after the US result is in.

READ THIS FIRST
- Cold boot: power the console off and on (not Restart K-UI), start
  from the K-UI CD, open Diagnostics on the Home screen and press UP
  until the top line. It must read:
    Running K-UI 3.0 RC1 SD runtime build 945f4e0a836c
  If it names another build, stop and tell me.
- Cold boot the K-UI CD every time (never Restart K-UI from the menu:
  that can start an older K-UI saved on the card).
- Virtual VMU is Off for these runs. If the game saves, put a real
  VMU in controller port A BEFORE you launch.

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
 4. Speed Devils, US (T-17702N). In Games, Options:
       Background loading: On - New (X)
       CD music: On
    Launch it. Before the game, the stage screen must show
       MEMORY FIT: T17702N
    Photograph it. Without that line the change did not run: stop
    and tell me.
 5. Watch the intro to its end and visit the menus. Then race each
    race to its end, back to the menu between races:
       Nevada, Aspen winter, Canada Autumn and Hollywood.
    For each, write down the car, the time of day and the direction.
 6. Back at the menu, let the attract demo run once.
 7. For each part, note: music or none, and any break in it; and
    where anything stopped: before any race, as a race loaded, or
    during a race. If a reader page appears, photograph the whole
    page (it switches between two pages by itself), then power off.
 8. Afterwards: send the photos, the notes and
    KUI/SURVEY/STREAM.TXT.
 9. Then put CONTROL back (GOING BACK), or keep the new reader if
    every race ran.

HOW I WILL READ THE RESULT
- Every race loads and plays, with music: the change works for the
  races played. Then PAL and JP with the same reader, if you like.
- It stops before any race (intro or menus): not expected. Only the
  start-up block's change acts before a race. The next round would
  leave that one out.
- It stops as a race loads, or during a race: the space was still
  short for that race. CD music Off stays for Speed Devils, and you
  choose the next step.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- No MEMORY FIT line, or NOT APPLIED: stop and tell me which.
- A stop page, a hang, a crash or a restart: note what you did just
  before. Power off.

GOING BACK
CONTROL/KUI/apps/games/retail-native-cdda.kui is the reader you have
now (8e900dc4b1a8, fix S), its exact bytes. Copy it over the card's
KUI/apps/games/retail-native-cdda.kui the same way.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-cdda.kui
  Replaced. CD music reader build 5aeb3aa09710, 360,940 bytes,
  payload CRC32 A82DCFB4.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Not copied unless you go back. Build 8e900dc4b1a8, 360,344 bytes,
  payload CRC32 59BA5558.
INVENTORY.json, SHA256SUMS.txt
  What changes and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
K-UI (boot.kui and runtime.kui stay 945f4e0a836c), every other
reader and helper under KUI/apps, the report file, updater packages,
saved K-UI banks and their selection records, settings, virtual VMU
cards, saves and games.

Checked on the computer only: the change was applied to copies of
the three Speed Devils programs. Only the listed numbers change, and
any other program, or any unexpected number, is left untouched. The
changed numbers are well away from every place in the game the
reader hooks or checks. The reader's other checks pass, and the
reader without this change rebuilds to fix S's exact bytes. Not yet
run on a console.
