K-UI CD music, fix A: AUDIO64's music ring moved past the driver's
command history - CD music reader 1d54e56020a9

WHAT I NEED BACK
1. Spec Ops: Omega Squad (US): at each mission start, was there music
   before you touched the volume? In play, was the music continuous,
   and did sound effects still cut it?
2. Toy Commander (PAL): was the music clean and at the right pitch?
   Any lag?
3. If a reader page appears: the whole page, photographed (both of
   its pages), and what you did just before.
4. Afterwards: KUI/SURVEY/STREAM.TXT from the card, and your notes.

WHAT THIS ROUND IS
In the last round, Spec Ops' music was choppy and sound effects cut
it. The cause: the game's sound driver keeps a short list of its
recent commands, and after a movie that list grows by a few bytes
into the place where the reader kept the music. Each time it did,
the reader saw its marker overwritten and started the music again:
61 times in your run.

This reader keeps the music 64 bytes further along, past where that
list can reach. That is the only change: one number in the reader.
It applies to every game with this sound driver (AUDIO64), including
Toy Commander, so Toy Commander is played too, to check that its
music is unchanged.

What changes:
1. The CD music reader, build 1d54e56020a9 (yours is c542d3eebd59,
   round H1). Everything earlier rounds did stays.
2. Nothing else. K-UI stays 945f4e0a836c. No menu, start-up or updater
   change.

What this does not fix:
- Music missing at a mission start until you change the volume.
  That has another cause, not yet fixed.
- One restart of the music after each movie (a short break).
- Heisei Mahjong's choppy music.

READ THIS FIRST
- Cold boot: power the console off and on (not Restart K-UI), start
  from the K-UI CD, open Diagnostics on the Home screen and check
  that its first line reads:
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
 2. Cold boot. Diagnostics, first line: build 945f4e0a836c (as above).
 3. VMU tools: "Use virtual VMU" Off. A real VMU in port A if the
    game saves.
 4. In Games, Options, for both games:
       Background loading: On - New (X)
       CD music: On
 5. Spec Ops: Omega Squad (US, T-41704N), about 10 minutes. Go
    through two mission starts if you can (each plays a short movie
    first). At each mission start, note: music before you touch the
    volume? If not, does one volume change in the pause menu bring
    it in? In play, note: continuous music? Do effects cut it?
    Then, in a mission, save the report: hold both triggers and
    A+B+X+Y for about three seconds, then press Start. (Start
    restarts the console, so this ends the game.)
 6. Cold boot again. Toy Commander (PAL, MK-5102050), about five
    minutes of the first level. Save the report the same way while
    the music plays. Note: clean music, right pitch, any lag?
 7. Optional, only if Spec Ops had no music at a mission start in
    step 5: cold boot, start a mission, and if the music is missing,
    save the report AT ONCE, before touching the volume.
 8. Optional: Mr. Driller (T1402N) or JAH-MONG (T-43401M) for three
    minutes, saving the report while music plays. This is not about
    fix A: it shows whether this reader makes their music choppy.
 9. Afterwards: send the notes and KUI/SURVEY/STREAM.TXT.
10. Keep the new reader if Toy Commander's music is fine, or put
    CONTROL back (GOING BACK).

HOW I WILL READ THE RESULT
- The report shows the music at 0xD040: the new reader ran.
- Spec Ops: about one music restart per movie (1 to 3 in the run,
  against 61), and the music no longer cut by effects: fix A works.
- Restarts still coming steadily: the explanation was wrong or
  incomplete, and I will read the report before anything else is
  built.
- Toy Commander garbled or at the wrong pitch: the new place is the
  cause. Go back to CONTROL.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- A stop page, a hang, a crash or a restart: note what you did just
  before. Power off.

GOING BACK
CONTROL/KUI/apps/games/retail-native-cdda.kui is the reader you have
now (c542d3eebd59, round H1), its exact bytes. Copy it over the card's
KUI/apps/games/retail-native-cdda.kui the same way.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-cdda.kui
  Replaced. CD music reader build 1d54e56020a9, 361,576 bytes,
  payload CRC32 C6FFC64B.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Not copied unless you go back. Build c542d3eebd59, 361,576 bytes,
  payload CRC32 A99B790D.
INVENTORY.json, SHA256SUMS.txt
  What changes and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
K-UI (boot.kui and runtime.kui stay 945f4e0a836c), every other
reader and helper under KUI/apps, the report file, updater packages,
saved K-UI banks and their selection records, settings, virtual VMU
cards, saves and games.

Checked on the computer only: the reader differs from c542d3eebd59 in
that one number; each of the 18 AUDIO64 driver builds, started in a
model after a movie, writes no further than the old place; the
reader's other checks pass. Not yet run on a console.
