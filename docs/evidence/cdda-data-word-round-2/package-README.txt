K-UI CD music, round 2 - a new K-UI only:
thirteen more CD music games recognized (the data-word proof)

WHAT I NEED BACK (three things)
1. KUI/SURVEY/STREAM.TXT from the card, as it is, after the session.
2. One line per game: was it offered or refused, did it start, did it
   play CD music, and what the soft reset did (only where the list
   below asks for one).
3. For a game K-UI refuses: a photo of the Diagnostics page right
   after the refusal (the lines at the bottom), or Y on that page to
   save the log, and the saved file.
No times and no stopwatch. If a start feels clearly longer than you
are used to, one word about it is enough.

WHAT THIS ROUND IS
With CD music On and Background loading "On - New (X)", K-UI checks a
game's program before it starts it. One part of that check makes sure
that nothing in the game can jump into the few places the CD music
reader changes. In thirteen of your CD music games that part saw what
looked like such a jump; each one is really a number stored in the
program, not an instruction. K-UI refused these games with "The CD
music reader can't recognize this game's system library".

This K-UI can now prove, for that kind of stored number, that the game
never runs it. It uses the proof only for a game that both today's
check and round 1's six rules refuse, only with the CD music reader,
and it then runs the same check again. Games that start today are
not touched: their check gives the same answer as before.

What changes:
1. A new K-UI (boot.kui and runtime.kui), build f7ed1419c4bc.
2. Nothing else. The CD music reader stays the one on your card,
   build b3fd7835b486 (the PAL 60 Hz on a TV cable reader). It already
   accepts what this K-UI sends it.
No menu, start-up or updater change.

Two choices I made for you, as the study recommended (you did not
answer them; tell me if you want either the other way):
- Rayblade Trial is included (a number read by one more kind of
  instruction counts as read).
- Giga Wing J and U stay on round 1's rule c, as they play today.

READ THIS FIRST
- BEFORE YOU COPY ANYTHING: cold boot your card as it is now, open
  Diagnostics on the Home screen and press UP until the top line. It
  should read
     Running K-UI 3.0 RC1 SD runtime build f178e0bc09d5
  If it names another build, tell me which; then go on.
- The CD music reader on your card must be build b3fd7835b486
  (357,248 bytes). If you went back to an older one, copy
  b3fd7835b486 back first.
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
- A disc you do not have, or do not feel like running: leave it out.

WHAT TO DO
A. On the computer
 1. Copy from this archive's KUI folder over the card's, all three:
       KUI/boot.kui
       KUI/runtime.kui
       KUI/SURVEY/STREAM.TXT
    Keep the CONTROL folder on your computer.

B. On the console
 2. Cold boot. Diagnostics, top line:
       Running K-UI 3.0 RC1 SD runtime build f7ed1419c4bc
    Another build: stop and tell me.
 3. VMU tools: set "Use virtual VMU" to Off.
 4. For each game below, in Games, Options:
       Background loading: On - New (X)
       CD music: On

 5. No change expected (one launch each): POD SpeedZone (the menus,
    one race), and one game from round 1 that played (Giga Wing,
    Toy Racer or Close To). Save the report WHILE MUSIC PLAYS:
    controller in port A, both triggers and A+B+X+Y for about three
    seconds. The two report pages say REPORT SAVED TO SD. Press
    Start: the console restarts into K-UI.

 6. The new games, each one you have. Launch it, get to where it plays
    CD music (or play two or three minutes if it never does), and save
    the report as in step 5.
       Donald Duck Goin' Quackers (T17714D50)
       Giga Wing, the Japanese disc numbered 6107358 (your other
         Giga Wing discs already play since round 1)
       L.O.L. (Japan, T2106M)
       POD 2 (the PAL disc, T-17710D50)
       Record of Lodoss War (Japan, T27903M)
       Shin Honkaku Hanafuda (Japan, T16601M)
       Tantei Shinshi Dash (Japan, T44401M)
       Unreal Tournament (US, T15125N)
       Yamazaki (Japan, HDR-0050)
       Yume no Tsubasa (Japan, T19706M)
       Sakatsuku Tokudaigo (Japan, HDR-0126)
       Sakatsuku Tokudaigo 2 (Japan, HDR-0183)
       Rayblade Trial (Japan, 6107747)
    Launch one of them a second time: it should start the same way
    (K-UI keeps its check from the first launch).

 7. The soft reset, on three or four of the new games: launch it
    again, get into the game, and press A+B+X+Y+Start. Many games go
    to their title screen first; press it again there. What should
    happen: the music stops and the reader's two report pages come
    up, as when you save a report. Press Start: the console restarts
    into K-UI.
    What I need to hear about: a page that says RETURN and a restart
    by itself, a black screen that stays, a hang, or the game
    starting over.

 8. Still refused, if you have one: Expendable, Spider-Man, Tony
    Hawk's Pro Skater or Tony Hawk's Skateboarding. K-UI should
    refuse it before launch, now with "This game's SDK pool covers
    its program; no lease for CD music." A photo of the Diagnostics page after the refusal: it
    should show the line
       Native reader: data-word proof
    just before the line about the SDK pool.

 9. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 105; its BUILD line names b3fd7835b486 (the reader, which did
  not change). K-UI's build is in the Diagnostics top line.
- The first launch of a new game takes K-UI a moment longer before
  the game starts: it runs its check a third time with the proof. A
  repeat launch does not.
- The line "Native reader: data-word proof" is in K-UI's log for every
  game it clears this way, but for a game that starts you will not see
  it: the log of that boot ends when the game starts. The game
  starting at all is the sign (this K-UI's predecessor refuses it).
- Silence while a game loads from the disc. A short break in the
  music now and then.
- A new game that has music but plays none: its sound driver may be
  one the reader does not play yet. Tell me; the report shows which.
- Unreal Tournament starts a second program of its own later on. What
  the reader does then is not known yet; whatever happens, tell me.

HOW I WILL READ THE RESULT
- Each new game starts, plays and leaves by the report pages as round
  1's games do: the proof holds and stays.
- A new game is refused with "can't recognize this game's system
  library": most likely your copy of the program differs from the one
  I measured, or the K-UI on the card is not this one. The Diagnostics
  photo decides.
- A game crashes or restarts by itself while playing, or on its soft
  reset: I switch the proof off in K-UI and look at that program again.
- A game of step 5 differs from before: that is not the proof (it
  never runs for those games); I compare with round 1.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build after the copy: stop and tell
  me.
- SAVE FAILED on the report pages: photograph both pages and go on.
- A stop page, a hang, a crash, a restart, a game at the wrong speed,
  or music gone for good: note what you did just before. If the game
  still reacts, save the report first. Power off.

GOING BACK
- To K-UI f178e0bc09d5: copy CONTROL/KUI/boot.kui and
  CONTROL/KUI/runtime.kui over the card's KUI/boot.kui and
  KUI/runtime.kui. The thirteen games are then refused again; nothing
  this K-UI stored is used by that one.

FILES IN THIS ARCHIVE
KUI/boot.kui and KUI/runtime.kui
  Replaced. K-UI build f7ed1419c4bc, the same file twice, 3,856,104
  bytes, payload CRC32 CD3D4E56.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  ECEC49C881335D20866DFE28F9D35A78. A report file, not software.
CONTROL/KUI/boot.kui and CONTROL/KUI/runtime.kui
  Not copied unless you go back. The K-UI on your card today, build
  f178e0bc09d5 (round 1's), the same file twice, 3,847,860 bytes,
  payload CRC32 ADDF6248.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
The CD music reader (stays b3fd7835b486, payload CRC32 6F3C8087),
every other reader and helper under KUI/apps, updater packages, saved
K-UI banks and their selection records, settings, virtual VMU cards,
saves and games.

Checked on the computer only: the proof against your 426 programs
(every one of the 136 records of today gives the same record; 18 more
programs pass, 13 of them offered to the CD music reader, the other 5
still refused by the SDK pool rule), and every reader built from the
new source is the same file as before. Not yet run on a console.
