K-UI CD music, TMU2 reset round 1 - a new CD music reader only:
MagForce Racing's "press start" should wait about a minute

WHAT I NEED BACK (two things)
1. KUI/SURVEY/STREAM.TXT from the card, as it is, after the session.
2. One line per run. For MagForce: roughly how long "press start"
   stayed before the demo began (under a second, a few seconds, or
   about a minute), and whether the menu and a race worked with
   music. For KOF: whether it played as before. For EOS: whether it
   played, and anything that looked different from 9 December.
   Anything that stopped a run (a page, a hang, a restart): a photo
   of the page, or its PHASE and DETAIL lines copied by hand.
No stopwatch: count roughly in your head.

WHAT THIS ROUND IS
On 11 December MagForce Racing reached "press start" and went to its
demo at once, with CD music On and Off. The cause: the game times its
title screen with one of the console's timers (TMU2). It expects that
timer to count its full range. K-UI leaves the timer set to restart
every second, so the game's clock jumps about 5.7 minutes every
second, and the title's one-minute wait ends at once.

This reader puts that timer's count and restart value back to their
power-on values just before the game starts. Only the stage (the part
that starts the game) changes. The small readers in low memory, the
background worker and K-UI do not.

This fixes MagForce only with CD music On. With CD music Off another
reader runs, and it does not change in this round. The US disc still
has no CD music.

What changes:
1. A new CD music reader (retail-native-cdda.kui), build 5e4a7842d3c6.
2. A new blank report file.
K-UI does not change. No menu, start-up or updater change.

READ THIS FIRST
- Check the Diagnostics top line as you always do. It should name
  build 70cec325e38a:
     Running K-UI 3.0 RC1 SD runtime build 70cec325e38a
  If it names another build, stop and tell me which. This archive has
  no K-UI.
- Cold boot the K-UI CD every time (never Restart K-UI from the menu:
  that can start an older K-UI saved on the card).
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots (ID
  below). I have read your current one up to the two Sega Extreme
  Sports runs of 11 December; if you ran CD music games after that,
  send it to me first. Copy the new one over the old one as it is: do
  not open and save it in an editor.
- If a game saves, put a real VMU in controller port A BEFORE you
  launch (never plug or unplug a VMU while a game runs).

WHAT TO DO
A. On the computer
 1. Copy from this archive's KUI folder over the card's, both:
       KUI/apps/games/retail-native-cdda.kui
       KUI/SURVEY/STREAM.TXT
    Keep the CONTROL folder on your computer.

B. On the console
 2. Cold boot. Diagnostics, top line names build 70cec325e38a.
 3. Settings for every run:
       VMU tools, "Use virtual VMU": Off
       Games, Options, Background loading: On - New (X)
       Games, Options, CD music: On

 4. The runs, in this order. Cold boot before each disc. End each run
    by saving the report (controller in port A, both triggers and
    A+B+X+Y for about three seconds; the two report pages say REPORT
    SAVED TO SD), then press Start.

    1. The King of Fighters Dream Match 1999 (US).
       Control: it should play as before. A match.
    2. MagForce Racing (PAL).
       The game of this round.
       a. When "press start" appears, do not touch the controller.
          Count roughly how long it stays before the demo begins.
          Expected: about a minute. (Last time: under a second.)
       b. If you happen to notice: each of the two screens before
          the title should stay about 3 seconds.
       c. In the demo, press Start to go back to "press start", then
          press Start again: the menu. Then a race for a few minutes,
          with music, then save the report.
    3. EOS (PAL).
       It played music on 9 December. It uses the same timer in the
       same way as MagForce, so this change reaches it too. To the
       menu, then a race for a few minutes, then save the report.
       Tell me anything that looks different from 9 December, better
       or worse.

 5. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 105; its BUILD line names 5e4a7842d3c6 (the reader). K-UI's
  build is in the Diagnostics top line.
- "LOW AREA PUT BACK BEFORE HEAP HOOK" for about a second, then the
  game. Not a fault.
- MagForce's demo after about a minute at "press start": that is the
  game's own attract mode.
- Silence while a game loads from the disc.
- On the PAL disc, a picture that rolls or sits low on your TV: the
  TV's 50/60 Hz, not the reader. Judge the music by ear.

HOW I WILL READ THE RESULT
- "Press start" stays about a minute, then the demo: the cause was
  right and the fix works.
- The demo again within a second or two: the cause is not what I
  found, or the reader's setting did not hold. Tell me, and I will
  look again before anything else is built.
- KOF as before: nothing else changed.
- EOS as before, or better: the change is safe on a second game that
  uses this timer. EOS worse than on 9 December: tell me before you
  play anything else with this reader.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- K-UI refuses a game: Y on the Diagnostics page saves the log; send
  it with the report file.
- SAVE FAILED on the report pages: photograph both pages and go on.
- KOF or EOS behaves worse than last time: stop, copy the CONTROL
  file back (below), and tell me.
- A stop page, a hang, a crash, a restart, or music gone for good:
  note what you did just before. If the game still reacts, save the
  report first. Power off, then go on with the next run.

GOING BACK
- Copy the CONTROL file over the card's:
     CONTROL/KUI/apps/games/retail-native-cdda.kui
                       -> KUI/apps/games/retail-native-cdda.kui
  That is reader 4cb9553b3834, the one on your card today.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-cdda.kui
  Replaced. The CD music reader, build 5e4a7842d3c6, 364,140 bytes,
  payload CRC32 38C335E8.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  259D6E4C19B230B96349F191E714773B. A report file, not software.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Not copied unless you go back. The CD music reader on your card
  today, build 4cb9553b3834, 364,140 bytes, payload CRC32
  AE6C8BF6.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
K-UI (boot.kui and runtime.kui), every other reader and helper under
KUI/apps, updater packages, saved K-UI banks and their selection
records, settings, virtual VMU cards, saves and games.

Checked on the computer only: the new check on the built stage (the
two writes, in this order, are the last thing before the game's
bootstrap), K-UI 70cec325e38a's own admission run on this exact file,
and every other reader built from the new source is the same file
as before. The stage ends where it did, so its place beside your 426
programs is as before; that placement was not run again. Not yet run
on a console.
