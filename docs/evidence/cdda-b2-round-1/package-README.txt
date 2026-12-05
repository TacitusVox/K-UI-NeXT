K-UI CD music, round 1 - a new K-UI and CD music reader:
fourteen more games recognized, and the US Toy Commander's route

WHAT I NEED BACK (three things)
1. KUI/SURVEY/STREAM.TXT from the card, as it is, after the session.
2. One line per game: did it start, did it play CD music, and what the
   soft reset did (only where the list below asks for one).
3. For a game K-UI refuses: a photo of the Diagnostics page right
   after the refusal (the lines at the bottom).
No times and no stopwatch. If a start feels clearly longer than you
are used to, one word about it is enough.

WHAT THIS ROUND IS
With CD music On and Background loading "On - New (X)", K-UI checks a
game's program before it starts it. One part of that check is how the
game leaves (its exit). Thirty-nine of your CD music games failed
that part, and K-UI refused them: "The CD music reader can't
recognize this game's system library".

This round adds six rules for six more ways a game's exit is built.
They recognize fourteen of those thirty-nine programs (the list is in
step 7). The other twenty-five still refuse, as today.

What changes:
1. A new K-UI (boot.kui and runtime.kui), build f178e0bc09d5. It runs
   the six rules, only for a game today's check refuses, and only
   with the new reader file on the card.
2. A new CD music reader file, build f178e0bc09d5. It is Test 105's
   reader and accepts the six new kinds of record from K-UI. The
   music code is Test 105's, byte for byte.
3. The US Toy Commander, with Virtual VMU Off, now takes the CD music
   reader like your PAL copy, instead of its old own file. With
   Virtual VMU On it keeps its old file, as today.
4. One Diagnostics line is corrected: it now says "music plays with
   MANATEE, NAMIHEI or AUDIO64 drivers only".
Nothing else in K-UI changes: no menu, start-up or updater change.

READ THIS FIRST
- BEFORE YOU COPY ANYTHING: cold boot your card as it is now, open
  Diagnostics on the Home screen and press UP until the top line. It
  should read
     Running K-UI 3.0 RC1 SD runtime build 8e1161da2808
  If it names another build, tell me which; then go on.
- Cold boot the K-UI CD every time (never Restart K-UI from the menu:
  that can start an older K-UI saved on the card).
- Same TV and cable as before. If you use VGA, say so.
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots (ID
  below). Copy it over the old one as it is: do not open and save it
  in an editor. You have sent me the old one already.
- Virtual VMU is Off for these runs. If a game saves, put a real VMU
  in controller port A BEFORE you launch (never plug or unplug a VMU
  while a game runs).
- A disc you do not have, or do not feel like running: leave it out.
  Each rule is judged by its own discs.

WHAT TO DO
A. On the computer
 1. Copy from this archive's KUI folder over the card's, all four:
       KUI/boot.kui
       KUI/runtime.kui
       KUI/apps/games/retail-native-cdda.kui
       KUI/SURVEY/STREAM.TXT
    Keep the CONTROL folder on your computer.

B. On the console
 2. Cold boot. Diagnostics, top line:
       Running K-UI 3.0 RC1 SD runtime build f178e0bc09d5
    Another build: stop and tell me.
 3. VMU tools: set "Use virtual VMU" to Off.
 4. For each game below, in Games, Options:
       Background loading: On - New (X)
       CD music: On

 5. The three you know (one launch each, a few minutes): are they as
    in Test 105? Save the report WHILE MUSIC PLAYS: controller in
    port A, both triggers and A+B+X+Y for about three seconds. The
    two report pages say REPORT SAVED TO SD. Press Start: the console
    restarts into K-UI.
    a. POD SpeedZone: the menus, one race. Report during the race.
    b. PAL Toy Commander, a real VMU in port A: the title screen, the
       menus, a mission.
    c. ChuChu Rocket.

 6. The US Toy Commander, if you want to hear it on the reader: one
    launch, as 5b. It should behave like your PAL copy.

 7. The new games. For each one you run: launch it, get to where it
    plays CD music (or play two or three minutes if it never does),
    and save the report as in step 5.
    Rule a:  Monaco Grand Prix Racing Simulation 2 (the PAL disc)
             Seimataisen
             Boku no Tennis Jinsei
             Kanon
             Gundam Battle Online, or its Trial disc
    Rule b:  Close To
    Rule c:  Giga Wing, each region you have
    Rule d:  Toy Racer. Music with drop-outs is expected here: its
             sound needs a rule of its own, in a later round.
    Rule e:  F1 World Grand Prix for Dreamcast (the Japanese disc,
             T3001M)
    Rule f:  Boku Doraemon. It has one short audio track; it may
             never play it. Starting and running is the result.

 8. One game that should still be refused: Motto Pro Yakyuu Team wo
    Tsukurou. K-UI should refuse it before launch with "Only
    standalone New can take this game, but it has no CD music." Its
    program is now recognized, but it leaves too little memory for
    the reader. A photo of the Diagnostics page after the refusal
    tells me the new rule ran.

 9. The soft reset, once per rule (six launches): launch one game of
    each rule again, get into the game, and press A+B+X+Y+Start.
    Many games go to their title screen first; press it again there.
    What should happen: the music stops and the reader's two report
    pages come up, as when you save a report. Press Start: the
    console restarts into K-UI.
    What I need to hear about: a page that says RETURN and a restart
    by itself, a black screen that stays, a hang, or the game
    starting over.

10. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81. The saved report
  still says TEST 105; its BUILD line names f178e0bc09d5. The CONTROL
  file's names 0b7ba38f8142.
- The first launch of a new game takes K-UI a moment longer before
  the game starts: it runs its check a second time with the new
  rules. A repeat launch does not.
- Silence while a game loads from the disc (Test 102's rule).
- A short break in the music now and then.
- A game of the fourteen that has music but plays none: its sound
  driver may be one the reader does not play yet. Tell me; the
  report shows which driver it is.
- With Virtual VMU On, K-UI refuses a game whose CD music is On and
  names the setting (as before). The US Toy Commander is the
  exception: it starts with its old file, as today.

HOW I WILL READ THE RESULT
- Every disc of a rule starts, plays and leaves by the report pages:
  the rule holds and stays.
- A disc of the fourteen is refused before launch: the sentence on
  screen is the same for every cause, so the Diagnostics photo
  decides. Most likely your copy of the program differs from the one
  I measured, or the K-UI and reader on the card are not this pair.
- A game starts and stops right after its first loading screen with
  a text page: photograph it. K-UI and the reader disagreed about
  that program.
- A soft reset restarts the console by itself or leaves a black
  screen: that rule missed one of the game's exits. I withdraw that
  rule and look at the program again.
- One of the three you know differs from Test 105: that is the new
  reader file, not a rule (the rules never run for those games).
  Please run that game once with CONTROL (below).

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build after the copy: stop and tell
  me.
- SAVE FAILED on the report pages: photograph both pages and go on.
- A stop page, a hang, a crash, a restart, a game at the wrong speed,
  or music gone for good: note what you did just before. If the game
  still reacts, save the report first. Power off.
- For one of the three games of step 5 only: copy
  CONTROL/KUI/apps/games/retail-native-cdda.kui over the card's,
  launch that game once more the same way, and tell me both results.
  Then copy this archive's KUI/apps/games/retail-native-cdda.kui
  back.

GOING BACK
- The reader alone, to Test 105: copy
  CONTROL/KUI/apps/games/retail-native-cdda.kui over the card's. It
  works with the new K-UI and the old one. The fourteen games are
  then refused again.
- The K-UI, to build 8e1161da2808: copy CONTROL/KUI/boot.kui and
  CONTROL/KUI/runtime.kui over the card's KUI/boot.kui and
  KUI/runtime.kui. The new reader file works with that K-UI as Test
  105's did (the fourteen games are then refused again).

FILES IN THIS ARCHIVE
KUI/boot.kui and KUI/runtime.kui
  Replaced. K-UI build f178e0bc09d5, the same file twice, 3,847,860
  bytes, payload CRC32 ADDF6248.
KUI/apps/games/retail-native-cdda.kui
  Replaced. The CD music reader, build f178e0bc09d5, payload CRC32
  ABE8FA2E, 353,464 bytes. Its saved report says TEST 105.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  53D8118E04A469AC74D910B0BC1EA01E. A report file, not software.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Not copied unless something is wrong. Test 105's delivered file,
  the one on your card today: build 0b7ba38f8142, payload CRC32
  078F71A7, 353,260 bytes.
CONTROL/KUI/boot.kui and CONTROL/KUI/runtime.kui
  Not copied unless you go back. The K-UI on your card today, build
  8e1161da2808 (Test 91's), the same file twice, 3,847,644 bytes,
  payload CRC32 5A44A8E5.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
Every other reader and helper under KUI/apps (your own New reader,
Toy Commander's and MDK2's own CD music files, the Windows CE and
Smash Pack files), updater packages, saved K-UI banks and their
selection records, settings, virtual VMU cards, saves and games.

Checked on the computer only: the six rules against your 426 programs
(the same 14 new ones as the study, each by exactly one rule, and no
other program's result changed), the reader built without the new
part is Test 105's file byte for byte. Not yet run on a console.
