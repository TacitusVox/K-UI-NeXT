K-UI CD music, group E round 1 - a new K-UI: Re-Volt with CD
music

FIRST, BEFORE ANYTHING ELSE
After copying (step 2 below), cold boot and check the Diagnostics
top line as you always do. It should read:
   Running K-UI 3.0 RC1 SD runtime build 2dd9a4d6d048
If it names another build, stop and tell me which before running
anything. No photo is needed.

WHAT I NEED BACK
1. KUI/SURVEY/STREAM.TXT from the card, as it is, after the runs.
2. KUI/apps/games/launch-timing.txt from the card, as it is, after
   the runs. Do not open or edit either file.
3. One line per run: did K-UI refuse it, did the game start, did the
   pad work, did the race play to its end with music, did the second
   race start, and what stopped it if anything.
4. For a stop page only: a photo of the page. No videos.

WHAT THIS ROUND IS
Until now K-UI refused Re-Volt with CD music On. Its checks could
not find one piece of the game's start-up code, because Re-Volt
places it in its own way. The new K-UI has one more rule that finds
it, and it lists the three Re-Volt discs (PAL, US and J) with their
start-up values, as it already lists Dave Mirra. The reader does not
change. Only these Re-Volt programs get a new answer; the computer
checks show every other game's answer unchanged.

What changes:
1. A new K-UI (KUI/boot.kui and KUI/runtime.kui, the same file),
   build 2dd9a4d6d048.
2. A new blank report file.
No reader change. No menu, start-up or updater change.

The CD music reader retail-native-cdda.kui (build 713ffc33dbcf, the
one on your card since fix S5) is in this archive as an exact copy,
so that the card matches. Copying it over the same file changes
nothing. The CART reader retail-native-cdda-cart.kui stays on the
card as it is; it is not in this archive.

THIS ARCHIVE HAS NO K-UI TO GO BACK TO
So back up your current K-UI first (step 1). Your backup is the
way back.

READ THIS FIRST
- Cold boot the K-UI CD before every launch. Never use Restart K-UI
  from the menu: that can start an older K-UI saved on the card.
- One launch per game. No repeats.
- If a game saves, put a real VMU in controller port A BEFORE you
  launch. Never plug or unplug a VMU while a game runs.
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots
  (ID below). If you ran CD music games since the last round, send
  me your current one first. Copy the new one over the old one as
  it is: do not open and save it in an editor.
- If KUI/apps/games/launch-timing.txt is already on the card, leave
  it there. New blocks are added after the old ones.

SETTINGS FOR EVERY RUN
   Games, Options, Background loading: On - New (X)
   Games, Options, CD music: On
   VMU tools, "Use virtual VMU": Off

THE STEPS
 1. Power off. Put the card in the computer. Copy the card's
    KUI/boot.kui and KUI/runtime.kui to a folder on the computer.
    Keep them: they are your way back.
 2. Copy these over the card's, both K-UI files together:
       KUI/boot.kui    -> KUI/boot.kui
       KUI/runtime.kui -> KUI/runtime.kui
       KUI/apps/games/retail-native-cdda.kui
                       -> KUI/apps/games/retail-native-cdda.kui
       KUI/SURVEY/STREAM.TXT -> KUI/SURVEY/STREAM.TXT
 3. Cold boot from the K-UI CD. Diagnostics, top line names build
    2dd9a4d6d048.
 4. The runs, one launch each, cold boot before each. Run the
    Re-Volt discs you have at hand; skip the others and tell me
    which.
    R1  Re-Volt (PAL, T8107D-50)
    R2  Re-Volt (US, T-8109N)
    R3  Re-Volt (J, T-8101M)
    C1  Dave Mirra Freestyle BMX (PAL, T8120D-50) - the control
    For each Re-Volt run, look for: no refusal from K-UI; the game
    starts; the pad works; a race played to its end with music;
    back to the menus; a second race starts.
    For C1: the game starts and plays with music, as before.
 5. End each run while the music plays: save the report (controller
    in port A, both triggers and A+B+X+Y for about three seconds;
    the two report pages say REPORT SAVED TO SD), then press Start.
 6. After the runs, power off and copy KUI/SURVEY/STREAM.TXT and
    KUI/apps/games/launch-timing.txt from the card to the computer.
    Send them to me with your one line per run.
 7. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off, as before. Keep the
    new K-UI on the card unless something below says otherwise.

The report file names the reader (its BUILD line) and the program
that ran (its BOOTCRC line):
   Re-Volt (PAL)                           73EB47AF
   Re-Volt (US)                            070F7850
   Re-Volt (J)                             778C5BF7
   Dave Mirra Freestyle BMX (PAL)          94735121

WHY C1 (THE ONE CONTROL)
Dave Mirra Freestyle BMX (PAL) is the accepted game of the same
kind as Re-Volt: K-UI lists it the same way. K-UI looks for its
saved launch record through the list of rules this round changes.
So it shows that a game which played before still plays. The computer
checks cover every other game's answer and every reader's bytes.

HOW I WILL READ THE RESULT
- The Re-Volt discs play with music, and C1 plays as before: round
  1 works for Re-Volt.
- K-UI still refuses Re-Volt: the wrong K-UI ran, or the wrong
  reader. I check the Diagnostics line and the report's BUILD line.
- A page at the start of Re-Volt: I read the page's lines before
  any change.
- Re-Volt starts, then hangs in play with no page: the reader's
  memory beside the game's. I study that before any change.
- C1 fails and Re-Volt plays: a fault in the shared list of rules
  or in the build. We go back to your backup K-UI and I compare.

WHAT IS EXPECTED, AND NOT A FAULT
- Re-Volt takes a while to start, about as long as Dave Mirra.
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 105; its BUILD line names the reader. K-UI's build is in
  the Diagnostics top line.
- Silence while a game loads from the disc, and music that stops at
  a load until the next track starts.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- SAVE FAILED on the report pages: photograph both pages and go on.
- A stop page, a hang, a crash, a restart, or music gone for good:
  note what you did just before. If the game still reacts, save the
  report first. Photograph a stop page. Tell me before playing
  anything else with this K-UI.

GOING BACK
- Power off. Copy your backup KUI/boot.kui and KUI/runtime.kui
  (step 1) back over the card's, both together. Cold boot.
  The reader stays as it is: it is the same file.

FILES IN THIS ARCHIVE
KUI/boot.kui, KUI/runtime.kui
  Copied in step 2. K-UI 2dd9a4d6d048, identical files, 4,011,560
  bytes each, payload CRC32 F6EDACC3.
KUI/apps/games/retail-native-cdda.kui
  Copied in step 2. The CD music reader 713ffc33dbcf (fix S5), the
  same file as on your card, 377,044 bytes, payload CRC32
  E9CBD75C.
KUI/SURVEY/STREAM.TXT
  Copied in step 2. A new blank report file, 154,112 bytes,
  ID 1FFCD76A2BF69E4A8C13C468F0C4749A. A report file, not software.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
The CART reader KUI/apps/games/retail-native-cdda-cart.kui (build
be05b52800ec), every other reader, adapter and helper under
KUI/apps, the Windows CE and Smash Pack modules, saved K-UI banks
and their selection records, settings, virtual VMU cards, saves and
games. No updater package. No CONTROL folder.
