K-UI boot disc version 5, visit 1 of 3: the new start, from the card
Build dd67953ed0af. One visit, about 15 minutes. No game needed.
Nothing is burned yet. Today's boot disc (version 4) stays in the
drive for the whole visit.

WHAT THIS IS
The program that will go on the next CD, run from your card first, so
that a fault costs a file copy and not a CD. Today's disc starts it
when you press X. It has never run on a console. It was only checked
on a PC.

It never writes to the card. Only "Save log" at the very end writes
one report, through the new Card tools.

FIRST LINE OF K-UI'S DIAGNOSTICS PAGE
No K-UI file is in this ZIP and none is needed. In step 1 look at the
first line of K-UI's Diagnostics page as always. My record says
e842d183f6c4 (the CD Music All Fixes ZIP of 25 December). If it shows
another build, that is fine for this visit: tell me which.

ON THE COMPUTER
 1. Power off. Card in the computer.
 2. If the card has a file KUI/recovery.kui, rename it to
    KUI/recovery-mine.kui. That is your spare K-UI; it comes back at
    the end.
 3. Copy the KUI folder from 1-COPY onto the card's KUI folder. Three
    files:
      KUI/recovery.kui        912,128 bytes   the new program
      KUI/tools.kui         1,047,284 bytes   the new Card tools
      KUI/bootdisc-test.kui 4,404,288 bytes   a test file
    KUI/tools.kui replaces today's Card tools (or the measuring
    program, if that is still on the card). Do not copy 2-BACK.

ON THE CONSOLE
Today's boot disc in the drive, lid closed, card in.

 1. CONTROL. Power on and press nothing. K-UI starts as always. Look
    at the first line of its Diagnostics page. Power off.
    Why: it shows the card and K-UI are as before, so anything odd
    later belongs to the new program.

 2. Power on. While it says "Starting K-UI in 3...", press X.
    You should see a new menu: "K-UI Bootloader v5", "Started from
    the card", and at the top right "Build dd67953ed0af".
    (Or press B there and choose "Recovery": the same thing.)
    Every step below that says "X again" means: power off, power on,
    X at "Starting K-UI in 3...".

 3. Diagnostics, then Rehearsal, then "Start like the disc". Hands
    off. Watch: the picture stays, a bar fills, K-UI appears. There
    should be no noise and no torn or flashing picture.
    If K-UI does not appear within 20 seconds: X again, Rehearsal,
    press A on "Hand-over: new" so it says "Hand-over: as today",
    then "Start like the disc" again. Tell me which setting worked.

 4. X again. Rehearsal, "Start: test takeover". A menu comes back
    with the line "Started through takeover, as asked: stopped at
    this menu." Then choose "Start K-UI" in that menu: K-UI appears.

 5. X again. Rehearsal, "Fault drill". About half a minute, nothing
    to press. The log ends with "Fault drill ended: 4 of 4 as
    expected." Press B.

 6. Rehearsal, "Pull the card", two times:
    a) Take the card out FIRST, then press A. A page says what is
       wrong. Put the card back and choose "Try again". It should
       end with "Read whole. Nothing was started."
    b) Press A and take the card out while the bar is filling. Wait
       for the page. Put the card back and choose "Try again". Same
       ending.
    If a page says "Power off" instead, that is a result too: note
    at which of the two it came, power off, card back in, X again.

 7. Rehearsal, "Start like the disc", and press B while the bar is
    about half full. The menu should come back at once. Choose
    "Start K-UI": K-UI appears.

 8. X again. Diagnostics, "Check the card": wait for "Check ended",
    press B. Then Rehearsal, "Save log". Card tools starts by itself,
    saves the log and shows a line "Report saved: ..." with a folder
    name. Power off.

WHAT TO SEND BACK
- The file diagnostics.txt from the folder that step 8 names.
- For steps 3 and 7, a few words: did the picture stay, was there any
  noise. A phone video of step 3 helps if something looked wrong.
- If any step stopped: the step number and what the screen said.
  Y opens the log on every page; a photo of it is enough.

IF SOMETHING GOES WRONG
- X shows the old menu or "recovery.kui" could not be started: the
  copy did not land. Check the three file sizes above.
- A black screen for more than 30 seconds: power off. Nothing on the
  card can be harmed; the program does not write.
- Y during a start stops it and opens the log. B goes to the menu.

AFTERWARDS
 1. Delete KUI/recovery.kui and KUI/bootdisc-test.kui from the card.
 2. If you renamed your spare in the beginning, rename
    KUI/recovery-mine.kui back to KUI/recovery.kui.
 3. KUI/tools.kui can stay. To go back to today's Card tools, copy
    the KUI folder from 2-BACK onto the card's KUI folder (build
    f846ecf18e03).
While the new KUI/recovery.kui is on the card, the card has no spare
K-UI. A normal start without X is not changed by any of these files.

GAMES: NONE. CONTROL: ONE (step 1).
