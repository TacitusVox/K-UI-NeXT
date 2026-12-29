K-UI boot disc version 5, visit 2 of 3: K-UI from the disc's folder
Build @BUILD@. One visit, about 15 minutes. No game needed.
Nothing is burned yet. Today's boot disc (version 4) stays in the
drive for the whole visit. If this visit passes, you get the CD image.

WHAT THIS IS
The final programs of the new CD, run from your card once more. New
since visit 1:
- your four pictures; each start picks one of them;
- the page "K-UI on this disc": start K-UI from the disc without one
  on the card, put it on a card, compare, check the disc;
- a stick push moves one row in one direction, as in K-UI.
The new CD will carry a whole K-UI folder. Today's CD has none, so a
small test file on the card stands in for it. Whatever it installs
goes into a folder of its own, KUITEST, never into KUI.
All of this was checked on a PC only.

FIRST LINE OF K-UI'S DIAGNOSTICS PAGE
No K-UI file is copied. In steps 1, 2 and 5 the first line of K-UI's
Diagnostics page should name @KUI@ (your Mortal Kombat Gold
ZIP). In step 2 it must: that K-UI comes out of the test file. If
step 1 shows another build, that is fine: tell me which.

ON THE COMPUTER
 1. Power off. Card in the computer.
 2. If the card has a file KUI/recovery.kui, rename it to
    KUI/recovery-mine.kui. That is your spare K-UI; it comes back at
    the end. (If it is still visit 1's file, just replace it.)
 3. Copy the KUI folder from 1-COPY onto the card's KUI folder. Four
    files:
      KUI/recovery.kui      @DISC@ bytes   the new program
      KUI/tools.kui         @TOOLS@ bytes   the new Card tools
      KUI/bootdisc-test.kui @TEST@ bytes   a test file, step 5
      KUI/disc-pack.bin     @PACK@ bytes   the folder's test file
    Do not copy 2-BACK. The card needs about 25 MB of free space.

ON THE CONSOLE
Today's boot disc in the drive, lid closed, card in. "X" below means:
power off, power on, press X at "Starting K-UI in 3...". That opens
the new menu, with "Build @BUILD@" at the top right.

 1. CONTROL. Power on and press nothing. K-UI starts as always. Look
    at the first line of its Diagnostics page. Power off.
    Why: it shows the card and K-UI are as before, so anything odd
    later belongs to the new programs.

 2. X. Diagnostics, Rehearsal, "Folder: test file". The page shows
    the test file's K-UI, @FILES@ files, and your card's K-UI.
    Choose "Start this K-UI". K-UI appears. Look at its Diagnostics
    line.

 3. X. Diagnostics, Rehearsal, "Folder: test file", "Put K-UI on the
    card". Card tools starts and compares by itself. It should say
    "@FILES@ files: 0 match, @FILES@ missing" and name "KUITEST".
    Choose "Put K-UI on this card", then A. It copies, reads back and
    ends with "All @FILES@ files match."

 4. On the same page:
    a) "Spoil the test folder". It moves one file away and changes
       one byte of another.
    b) "Compare": "@FILES@ files: 2 match, 1 missing, 1 damaged, 0 differ".
    c) "Repair", then A: "All @FILES@ files match."
    d) "Compare again": all match, "Nothing to do."
    e) "Card tools menu", then "Save log to card", then A. Power off.

 5. X. Diagnostics, Rehearsal, "Start like the disc". Hands off. The
    picture stays, a bar fills, K-UI appears, without a noise or a
    torn picture. (If it does not appear within 20 seconds: X again,
    Rehearsal, press A on "Hand-over: new", then try again, and tell
    me.) Power off. X again, Rehearsal, "Start: test takeover": a menu
    comes back with "Started through takeover, as asked: stopped at
    this menu." Choose "Start K-UI" there: K-UI appears.

 6. X. Diagnostics, Rehearsal, "Fault drill": about half a minute,
    "4 of 4 as expected". Then B back to the first menu.

 7. "K-UI on this disc": it says that this disc carries no K-UI
    folder. That is right for today's CD. Choose "Check this disc".
    Card tools starts and reads the disc. At the end: "Program copies:
    all good. K-UI folder: none on this disc."
    Then B to the Card tools menu, "Save log to card", A. Power off.

WHAT TO SEND BACK
- The two diagnostics.txt files from steps 4e and 7. The screen names
  their folders ("Report saved: ..."). They are the last ones made in
  each of those steps; Card tools also saves one by itself after
  every job that wrote something.
- Steps 2 and 5 leave no log. Tell me in a few words: did K-UI
  appear, did the picture stay, was there any noise.
- If any step stopped: its number and what the screen said. Y opens
  the log on every page; a photo of it is enough.

IF SOMETHING GOES WRONG
- "Card port" says Auto and a row does nothing: press Left or Right
  until it says "SCI2 card port".
- A black screen for more than 30 seconds: power off.
- Only Card tools writes (steps 3, 4 and 7), and only into KUITEST
  and the folder for logs.

AFTERWARDS
 1. Delete from the card: the folder KUITEST (at the card's top, next
    to KUI), KUI/disc-pack.bin, KUI/recovery.kui and
    KUI/bootdisc-test.kui.
 2. If you renamed your spare, rename KUI/recovery-mine.kui back to
    KUI/recovery.kui.
 3. KUI/tools.kui can stay. To go back to today's Card tools, copy
    the KUI folder from 2-BACK onto the card's KUI folder (build
    f846ecf18e03).
A normal start without X is not changed by any of these files.

GAMES: NONE. CONTROL: ONE (step 1).
