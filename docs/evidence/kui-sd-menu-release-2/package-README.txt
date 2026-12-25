K-UI: free the menu music only when a game does not fit

FIRST, BEFORE ANYTHING ELSE
After copying (step 2 below), cold boot and check the Diagnostics
top line as you always do. It should read:
   Running K-UI 3.0 RC1 SD runtime build 05328bcd4355
If it names another build, stop and tell me which before running
anything. No photo is needed.

WHAT THIS ROUND IS
K-UI 7a8042b1d4e0 let Expendable and Millennium Soldier start, but
it stopped the menu music at the start of every SD game launch.
Main K-UI keeps the music playing through a launch, and you had
that fixed before. My change undid it. I am sorry about that.

This K-UI puts that back. The menu music plays on through every SD
launch, as on Main. K-UI frees the music only when the game's
program does not fit in RAM for its check (Expendable and
Millennium Soldier, 4.9 MB). Then it tries the check once more.
That is the only change from 7a8042b1d4e0. The readers do not
change: the three trial readers and your CD music reader
d485bb93f67b stay on the card as they are.

What changes:
1. A new K-UI (KUI/boot.kui and KUI/runtime.kui, the same file),
   build 05328bcd4355. It replaces 7a8042b1d4e0.
2. A new blank report file.
No reader, menu, start-up or updater change.

WHAT I NEED BACK
1. KUI/SURVEY/STREAM.TXT from the card, as it is, after the runs.
2. KUI/apps/games/launch-timing.txt from the card, as it is.
3. One line per run: did the menu music keep playing into the
   launch, did the game start, did music play, and what stopped it
   if anything.
4. If K-UI refuses a game: on the Diagnostics page press Y to save
   the log, and send me that diagnostics.txt.
5. For a stop page only: a photo of the page. No videos.

READ THIS FIRST
- Keep menu music On as you normally have it.
- Cold boot the K-UI CD before every launch. Never use Restart K-UI
  from the menu: that can start an older K-UI saved on the card.
- One launch per game. No repeats.
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots
  (ID below). Copy it over the old one as it is: do not open and
  save it in an editor.

SETTINGS FOR EVERY RUN
   Games, Options, Background loading: On - New (X)
   Games, Options, CD music: On
   Games, Options, RAM patches: Off
   VMU tools, "Use virtual VMU": Off

THE STEPS
 1. Power off. Put the card in the computer. Keep a copy of the
    card's KUI/boot.kui and KUI/runtime.kui (K-UI 7a8042b1d4e0)
    in a folder on the computer. They are your way back.
 2. Copy these to the card:
       KUI/boot.kui    -> KUI/boot.kui
       KUI/runtime.kui -> KUI/runtime.kui
       KUI/SURVEY/STREAM.TXT -> KUI/SURVEY/STREAM.TXT
    Keep every other file on the card, including the three trial
    readers retail-native-cdda-a3.kui, -b3.kui and -exp3.kui.
 3. Cold boot from the K-UI CD. Diagnostics, top line names build
    05328bcd4355.
 4. The runs, one launch each, cold boot before each:
    A2  Expendable (US, T15104N V1.000) - the change.
        Let the menu music play, then launch. The music may stop
        during the launch: that is this game only. The first
        level, its text, and music.
    C1  Re-Volt (US, T-8109N) - the control.
        Let the menu music play, then launch. The menu music
        should keep playing through the launch, as on Main. A race
        plays with music, as before.
 5. End each run while the music plays: save the report (controller
    in port A, both triggers and A+B+X+Y for about three seconds;
    the two report pages say REPORT SAVED TO SD), then press Start.
 6. After the runs, power off and send me the files above.

The report file names the reader (its BUILD line) and the program
that ran (its BOOTCRC line):
   A2 Expendable (US)            reader 1ad3ccc4bb61  593BB9E7
   C1 Re-Volt (US)               reader d485bb93f67b  070F7850

WHY C1 (THE ONE CONTROL)
C1 is the launch this change fixes: an ordinary SD game whose
program fits. Its menu music must keep playing into the launch,
and the game must play as before.

HOW I WILL READ THE RESULT
- Re-Volt keeps the menu music and Expendable starts: the fix is
  done. Millennium Soldier takes the same path as Expendable.
- Re-Volt's menu music still stops early: tell me where it stops
  (on pressing launch, or later on the loading screen).
- K-UI refuses Expendable: the saved log names the step.
- C1 fails: we go back (below).

GOING BACK
Power off. Copy your backup KUI/boot.kui and KUI/runtime.kui back
over the card's, both together. Cold boot.

FILES IN THIS ARCHIVE
KUI/boot.kui, KUI/runtime.kui
  K-UI 05328bcd4355, identical files, 4,022,628 bytes each,
  payload CRC32 02DF1DD2.
KUI/SURVEY/STREAM.TXT
  A new blank report file, 154,112 bytes,
  ID 535FCC48E464B6DB114AEAE2E8C9F1C5. A report file, not software.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
Every reader, adapter and helper under KUI/apps (including the
three trial readers and the CD music reader d485bb93f67b), the
Windows CE and Smash Pack modules, saved K-UI banks and their selection
records, settings, virtual VMU cards, saves and games. No updater
package.
