K-UI CD music, CART stop page - a new CD music reader only:
a diagnostic page that says why the reader stopped CART

FIRST, BEFORE ANYTHING ELSE
Check the Diagnostics top line as you always do. It should name
build daa1ec0316e1:
   Running K-UI 3.0 RC1 SD runtime build daa1ec0316e1
If it names another build, stop and tell me which. This archive has
no K-UI. K-UI daa1ec0316e1 stays on your card.

WHAT THIS ROUND IS
In the last round CART Flag to Flag (US) and Super Speed Racing (J)
stopped before the game on a page with code 00000100. That page came
from the reader itself: it stopped the game on a failed disc image
read or a refused disc request, but its rows could not say which.
This reader changes only that page. When the reader stops the game
there, the page now shows which check stopped it, the disc call,
the request and the reader's state. Nothing else changes: no game
path, no check, no timing. It is not a fix; CART is expected to stop
again, this time with the reason on screen.

What changes:
1. A new CD music reader (retail-native-cdda.kui), build 990176ee5645.
2. A new blank report file.
K-UI does not change. No menu, start-up or updater change.

WHAT I NEED BACK
1. Two photos: page 1 and page 2 of the stop page (see step 5).
2. One line: what the screen showed just before the page (black,
   logo, movie, menu or race).
3. KUI/SURVEY/STREAM.TXT from the card, as it is, after the run. It
   names the reader that ran.
No other games are needed for this round.

READ THIS FIRST
- Cold boot the K-UI CD (never Restart K-UI from the menu: that can
  start an older K-UI saved on the card).
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots (ID
  below). Copy it over the old one as it is: do not open and save it
  in an editor.

WHAT TO DO
A. On the computer
 1. Copy these from this archive's KUI folder over the card's:
       KUI/apps/games/retail-native-cdda.kui
       KUI/SURVEY/STREAM.TXT
    Keep the CONTROL folder on your computer.

B. On the console (one run, as in the last round)
 2. Cold boot. Diagnostics, top line names build daa1ec0316e1.
 3. Settings:
       VMU tools, "Use virtual VMU": Off
       Games, Options, Background loading: On - New (X)
       Games, Options, CD music: On
 4. Launch CART Flag to Flag (US) once. Super Speed Racing (J) is the
    same program; a second launch of it is optional (cold boot
    first).
 5. When the stop page comes, photograph page 1 and page 2. They take
    turns every six seconds; the bottom line says PAGE 1 OF 2 or
    PAGE 2 OF 2. Page 1 has the line WHICH FN CMD RESULT ERROR near
    its top. Note what the screen showed just before the page.
 6. Power off. Then put the CONTROL reader back (GOING BACK, below).
 7. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off.

Controls (other games) are optional and not needed: this build only
changes the stop page.

WHAT IS EXPECTED, AND NOT A FAULT
- The stop page itself: this round expects it.
- The page is headed TOY TEST 81. K-UI's build is in the Diagnostics
  top line.
- "LOW AREA PUT BACK BEFORE HEAP HOOK" for about a second, then the
  game. Not a fault.
- If the page shows the old rows instead (GAME PR R14 R13 R12 R11),
  photograph both pages all the same: that answers the question too.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- K-UI refuses the game: Y on the Diagnostics page saves the log;
  send it with the report file.
- The game starts and plays instead of stopping: note where you got
  to, power off, and tell me before anything else.
- A hang with no page, a crash or a restart: note what the screen
  showed just before. Power off, put the CONTROL reader back, and
  tell me.

GOING BACK
- Copy the CONTROL file over the card's:
     CONTROL/KUI/apps/games/retail-native-cdda.kui
                       -> KUI/apps/games/retail-native-cdda.kui
  That is reader 2e92c839c1aa, the accepted one on your card before
  this round. Do this after the run in any case.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-cdda.kui
  Replaced (step 1). The CD music reader, build 990176ee5645,
  367,428 bytes, payload CRC32 83E41818.
KUI/SURVEY/STREAM.TXT
  Replaced (step 1). A new blank report file, 154,112 bytes, ID
  AC4138E69FFA37C3571CBDBBA4A5563C. A report file, not software.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Not copied unless you go back. The accepted CD music reader, build
  2e92c839c1aa, 366,120 bytes, payload CRC32 0AFE03D3.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
K-UI (boot.kui and runtime.kui), every other reader and helper under
KUI/apps, updater packages, saved K-UI banks and their selection
records, settings, virtual VMU cards, saves and games.

Checked on the computer only: with the page switched off the build
is the last round's reader 8f3c7caca525 byte for byte; the reader's
low resident, read-ahead part and card profile are the same bytes as
in that reader; only the page's worker grew (960 bytes); and K-UI
daa1ec0316e1's own admission ran on this exact reader. Not yet run on a
console.
