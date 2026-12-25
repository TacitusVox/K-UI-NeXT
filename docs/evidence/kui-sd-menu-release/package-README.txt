K-UI: free the menu music before an SD game launch

FIRST, BEFORE ANYTHING ELSE
After copying (step 2 below), cold boot and check the Diagnostics
top line as you always do. It should read:
   Running K-UI 3.0 RC1 SD runtime build 7a8042b1d4e0
If it names another build, stop and tell me which before running
anything. No photo is needed.

WHAT THIS ROUND IS
On 18 December K-UI refused Expendable and Millennium Soldier with
"A+B R3 SDK check incomplete". Before launching them, K-UI checks
the game's 4.9 MB program, and that check needs the whole program
in RAM at once. An SD launch kept the menu music in RAM (2.5 MB in
your log) until after the check, so the program did not fit. A disc
launch already freed the music first.

This K-UI frees the menu music before it prepares any SD game. That
is the only change. If K-UI then refuses the launch, the menu music
comes back as before. The readers do not change: the three trial
readers and your CD music reader d485bb93f67b stay on the card
as they are.

What changes:
1. A new K-UI (KUI/boot.kui and KUI/runtime.kui, the same file),
   build 7a8042b1d4e0. It replaces 85eb1c0e71b1.
2. A new blank report file.
No reader, menu, start-up or updater change.

WHAT I NEED BACK
1. KUI/SURVEY/STREAM.TXT from the card, as it is, after the runs.
2. KUI/apps/games/launch-timing.txt from the card, as it is.
3. One line per run: did K-UI refuse it (its message), did the
   game start, did music play, and what stopped it if anything.
4. If K-UI refuses a game: on the Diagnostics page press Y to save
   the log, and send me that diagnostics.txt, as you did on 18
   December.
5. For a stop page only: a photo of the page. No videos.

READ THIS FIRST
- Keep menu music On as you normally have it. The round is about
  launching with the music in RAM.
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
    card's KUI/boot.kui and KUI/runtime.kui (K-UI 85eb1c0e71b1)
    in a folder on the computer. They are your way back.
 2. Copy these to the card:
       KUI/boot.kui    -> KUI/boot.kui
       KUI/runtime.kui -> KUI/runtime.kui
       KUI/SURVEY/STREAM.TXT -> KUI/SURVEY/STREAM.TXT
    Keep every other file on the card, including the three trial
    readers retail-native-cdda-a3.kui, -b3.kui and -exp3.kui.
 3. Cold boot from the K-UI CD. Diagnostics, top line names build
    7a8042b1d4e0.
 4. The runs, one launch each, cold boot before each:
    A2  Expendable (US, T15104N V1.000)
        Let the menu music play for a moment, then launch. The
        first level, its text, and music.
    A4  Millennium Soldier (EU, T15101D-50 V1.000)
        The same.
    C1  Re-Volt (US, T-8109N) - the control.
        The game starts and a race plays with music, as before.
 5. End each run while the music plays: save the report (controller
    in port A, both triggers and A+B+X+Y for about three seconds;
    the two report pages say REPORT SAVED TO SD), then press Start.
 6. After the runs, power off and send me the files above.

The report file names the reader (its BUILD line) and the program
that ran (its BOOTCRC line):
   A2 Expendable (US)            reader 1ad3ccc4bb61  593BB9E7
   A4 Millennium Soldier (EU)    reader 1ad3ccc4bb61  BE13080C
   C1 Re-Volt (US)               reader d485bb93f67b  070F7850

WHY C1 (THE ONE CONTROL)
The change runs on every SD game launch, not only these two. Re-Volt
(US) is the newest accepted game on your standard CD music reader.
It shows that an ordinary launch still works when the music is freed
earlier.

HOW I WILL READ THE RESULT
- Expendable starts: the refusal is gone, and the compact reader
  gets its first console run. What it does in the game is the
  reader's own result.
- K-UI still refuses with "SDK check incomplete": the freed music
  did not leave one block big enough. The saved log shows the free
  memory just before and after the music was freed.
- C1 fails: we go back (below).

GOING BACK
Power off. Copy your backup KUI/boot.kui and KUI/runtime.kui back
over the card's, both together. Cold boot.

FILES IN THIS ARCHIVE
KUI/boot.kui, KUI/runtime.kui
  K-UI 7a8042b1d4e0, identical files, 4,022,564 bytes each,
  payload CRC32 85B6C1E5.
KUI/SURVEY/STREAM.TXT
  A new blank report file, 154,112 bytes,
  ID 1824FE553DF37D0101EEFA2F18B3CCC9. A report file, not software.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
Every reader, adapter and helper under KUI/apps (including the
three trial readers and the CD music reader d485bb93f67b), the
Windows CE and Smash Pack modules, saved K-UI banks and their selection
records, settings, virtual VMU cards, saves and games. No updater
package.
