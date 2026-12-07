K-UI CD music, round D-1 - a new K-UI only:
two more ways to find a game's controller set-up (layout rules D2 and D1)

WHAT I NEED BACK (three things)
1. KUI/SURVEY/STREAM.TXT from the card, as it is, after the session.
2. One line per game: was it offered or refused, did it start, did it
   play CD music, and did the controller work in the game.
3. For a game K-UI refuses: a photo of the Diagnostics page right
   after the refusal (the lines at the bottom), or Y on that page to
   save the log, and the saved file.
No times and no stopwatch.

WHAT THIS ROUND IS
With CD music On and Background loading "On - New (X)", K-UI checks a
game's program before it starts it. One part of that check finds where
the game sets up its controllers, so the CD music reader can keep the
controllers working beside the music. In some of your CD music games
the game sets them up in an arrangement K-UI did not know, and K-UI
refused them.

This K-UI knows two more arrangements:
- D2: Speed Devils (E, J and U).
- D1: Heisei Mahjong (Japan), UFC (E, and the two US discs) and Space
  Channel 5 (the two Japanese discs).
It tries them only for a game that every older check refuses, only for
the CD music reader, and never with Virtual VMU On. Games that start
today are not touched: their check gives the same answer as before.

What changes:
1. A new K-UI (boot.kui and runtime.kui), build 945f4e0a836c.
2. A new blank report file.
Nothing else. The CD music reader stays the one on your card, build
1d6ac3d0ead4. It already accepts what this K-UI sends it.
No menu, start-up or updater change.

READ THIS FIRST
- BEFORE YOU COPY ANYTHING: cold boot your card as it is now, open
  Diagnostics on the Home screen and press UP until the top line. It
  should read
     Running K-UI 3.0 RC1 SD runtime build f6210a1bc96f
  If it names another build, tell me which; then go on.
- The CD music reader on your card must be build 1d6ac3d0ead4
  (359,928 bytes), the one you checked on POD, Toy Commander and
  KOF on 7 December.
- Cold boot the K-UI CD every time (never Restart K-UI from the menu:
  that can start an older K-UI saved on the card).
- Same TV and cable as before. If you use VGA, say so.
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots (ID
  below). Send me your current one first if it holds reports I have
  not seen. Copy the new one over the old one as it is: do not open
  and save it in an editor.
- Virtual VMU is Off for these runs. If a game saves, put a real VMU
  in controller port A BEFORE you launch (never plug or unplug a VMU
  while a game runs).

WHAT TO DO
A. On the computer
 1. Copy from this archive's KUI folder over the card's, all three:
       KUI/boot.kui
       KUI/runtime.kui
       KUI/SURVEY/STREAM.TXT
    Keep the CONTROL folder on your computer.

B. On the console
 2. Cold boot. Diagnostics, top line:
       Running K-UI 3.0 RC1 SD runtime build 945f4e0a836c
    Another build: stop and tell me.
 3. VMU tools: set "Use virtual VMU" to Off.
 4. For each game below, in Games, Options:
       Background loading: On - New (X)
       CD music: On

 5. The control, one launch: one disc that plays CD music today (POD
    SpeedZone, Toy Commander or KOF). Get to where it plays music and
    save the report: controller in port A, both triggers and A+B+X+Y
    for about three seconds. The two report pages say REPORT SAVED TO
    SD. Press Start: the console restarts into K-UI.

 6. The new games:
       Speed Devils (any region you have)
       Heisei Mahjong (Japan, T2202M)
    For each: launch it, play to where its music should be, and check
    that the controller works in the game (menus and play). Then save
    the report as in step 5.
    Optional: UFC (the PAL disc, T40203D 50), the same way.

 7. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 105; its BUILD line names 1d6ac3d0ead4 (the reader, which did
  not change). K-UI's build is in the Diagnostics top line.
- The first launch of a new game takes K-UI a moment longer before
  the game starts. A repeat launch does not.
- The line "Native reader: layout rule D2" (or D1) is in K-UI's log
  for every game it clears this way, but for a game that starts you
  will not see it: the log of that boot ends when the game starts.
  The game starting at all is the sign (the K-UI before this one
  refuses it).
- Silence while a game loads from the disc. A short break in the
  music now and then.
- Monaco Grand Prix and Viva Rock Vegas, Virtual-On and Fire Pro
  Wrestling D are still refused for other reasons; no need to try
  them.

HOW I WILL READ THE RESULT
- The game starts, plays its music, and the controller works: the
  reader runs on a controller set-up that only this K-UI's new rule
  found.
- The game starts but the controller does not answer, or the music
  never starts: the rule found the set-up but the reader does not run
  it as it should. I compare the report with the control's.
- The game is refused with "can't recognize this game's system
  library": most likely your copy of the program differs from the one
  I measured, or the K-UI on the card is not this one. The Diagnostics
  photo decides.
- A crash or a restart by itself: I switch the rule off and look at
  that program again.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build after the copy: stop and tell
  me.
- SAVE FAILED on the report pages: photograph both pages and go on.
- A stop page, a hang, a crash, a restart, a game at the wrong speed,
  or music gone for good: note what you did just before. If the game
  still reacts, save the report first. Power off.

GOING BACK
- To K-UI f6210a1bc96f: copy CONTROL/KUI/boot.kui and
  CONTROL/KUI/runtime.kui over the card's KUI/boot.kui and
  KUI/runtime.kui. The new games are then refused again; nothing this
  K-UI stored is used by that one.

FILES IN THIS ARCHIVE
KUI/boot.kui and KUI/runtime.kui
  Replaced. K-UI build 945f4e0a836c, the same file twice, 3,857,004
  bytes, payload CRC32 53EF35E9.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  ED040EE050B0FD3C6073424B03D795B3. A report file, not software.
CONTROL/KUI/boot.kui and CONTROL/KUI/runtime.kui
  Not copied unless you go back. The K-UI on your card today, build
  f6210a1bc96f, the same file twice, 3,856,924 bytes, payload CRC32
  99EB646E.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
The CD music reader (stays 1d6ac3d0ead4, payload CRC32 9D5F85A9),
every other reader and helper under KUI/apps, updater packages, saved
K-UI banks and their selection records, settings, virtual VMU cards,
saves and games.

Checked on the computer only: the two rules against your 426 programs
(every program outside the rules' rows gives the same answer and the
same record as before; 9 programs get a record, each replayed by the
reader and accepted by its controller binding), and every reader built
from the new source is the same file as before. Not yet run on a
console.
