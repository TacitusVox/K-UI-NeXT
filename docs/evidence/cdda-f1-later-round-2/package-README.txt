K-UI CD music, F-1 later kinds round 2 - a new K-UI and a new CD
music reader, together: Rippin' Riders, Snow Surfers and Spec Ops
II: Omega Squad

FIRST, BEFORE ANYTHING ELSE
After copying this archive, check the Diagnostics top line as you
always do. It should name the new build 31305dc93085:
   Running K-UI 3.0 RC1 SD runtime build 31305dc93085
If it names another build, stop and tell me which.

WHAT I NEED BACK (two things)
1. KUI/SURVEY/STREAM.TXT from the card, as it is, after the session.
2. One line per run: did K-UI start it or refuse it, did the game
   start, did the controller work, did its music play, where did the
   console go when you ended the run, and what stopped it if
   anything. For a stop page: a photo of the page, or its PHASE and
   DETAIL lines copied by hand. If K-UI refuses a game, the refusal
   text. No times needed.

WHAT THIS ROUND IS
Rippin' Riders (US), Snow Surfers (PAL) and Spec Ops II: Omega Squad
(PAL) set up their game memory twice: once at start-up, and once
more later through a second call of their own (at boot for the two
snowboard games, at the intro for Spec Ops II), as Unreal Tournament
does. K-UI refused all three ("SDK not recognized"). This round
lists exactly these three files: K-UI proves both calls, and the
reader sends the second call to the same handler Unreal Tournament
uses, which sets the memory up again and keeps the reader's share.
Only with CD music On, Background loading New and Virtual VMU Off.
Every other game runs as before.

What changes:
1. A new K-UI (boot.kui and runtime.kui), build 31305dc93085.
2. A new CD music reader (retail-native-cdda.kui), build
   76ed0379abc9: the accepted reader 005d600b1889 with this change only.
3. A new blank report file.
Copy both K-UI files and the reader: a new K-UI with the older
reader refuses the three before the game, and the new reader with
the older K-UI does too. No menu, start-up or updater change.

The CART reader retail-native-cdda-cart.kui (build be05b52800ec) is
not in this archive. Leave it on the card as it is: the new K-UI
still sends CART (US) and Super Speed Racing to it.

READ THIS FIRST
- Cold boot the K-UI CD every time (never Restart K-UI from the menu:
  that can start an older K-UI saved on the card).
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots (ID
  below). If you ran CD music games since the last round, send me
  your current one first. Copy the new one over the old one as it
  is: do not open and save it in an editor.
- If a game saves, put a real VMU in controller port A BEFORE you
  launch (never plug or unplug a VMU while a game runs).

WHAT TO DO
A. On the computer
 1. Copy these from this archive's KUI folder over the card's:
       KUI/boot.kui
       KUI/runtime.kui
       KUI/apps/games/retail-native-cdda.kui
       KUI/SURVEY/STREAM.TXT
    Keep the CONTROL folder on your computer.

B. On the console: settings for every run
 2. Cold boot. Diagnostics, top line names build 31305dc93085.
 3. Settings:
       VMU tools, "Use virtual VMU": Off
       Games, Options, Background loading: On - New (X)
       Games, Options, CD music: On

    End each run by saving the report while the music plays
    (controller in port A, both triggers and A+B+X+Y for about three
    seconds; the two report pages say REPORT SAVED TO SD), then press
    Start. Note where the console goes: K-UI, or the Dreamcast menu.
    Cold boot before each disc.

C. On the console: the runs, one launch each, in this order
 4. The three programs. Run the ones you have; if a disc is not to
    hand, skip it and tell me which:
    1. Rippin' Riders (US, MK-51010): past its boot to the title,
       then a run with music for a few minutes.
    2. Snow Surfers (PAL, MK-5101050): the same.
    3. Spec Ops II: Omega Squad (PAL, T45004D 50): the intro, the
       menu, a mission, and a second mission if it can. Its music
       may start very quiet: raise Music Volume in the pause menu
       before you judge the music.
    The second start comes at boot for 1 and 2, and at the intro for
    3: getting past it is what this round asks. The report file
    names the program that ran (its BOOTCRC line), so tell me which
    disc you put in for each run.
 5. Then the two controls:
    C1. Spec Ops: Omega Squad (US, T41704N): a mission, and a second
        one, as on 8 December. Raise Music Volume in the pause menu
        as before.
        Why: the reader's step that sends a game's second memory
        set-up to the handler is the changed code. Spec Ops (US)
        sets its memory up again at its intro and missions through
        the same handler, and its lookup runs first, before this
        round's new one. It must play as before. If Spec Ops II
        stops where C1 plays, the stop is in this round's new case
        or in that game.
    C2. POD SpeedZone (US): a race with music.
        Why: the reader is a new build, and its new search runs on
        every CD music launch. POD is an ordinary CD music game: it
        must play as before.
    Unreal Tournament, the earlier rounds' games, CART and Super
    Speed Racing are not run this round: the computer checks show
    their routes, records and the reader's answers unchanged, and
    CART and Super Speed Racing keep their own reader.
 6. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 105; its BUILD line names the reader. K-UI's build is in
  the Diagnostics top line.
- No new line on the launch screen: this round adds none. A game
  that plays past its second start shows that the handler ran.
- K-UI's log names "reviewed second heap start" and "second heap
  call" for the three. Y on the Diagnostics page saves the log;
  send it if a game is refused.
- Silence while a game loads from the disc, and music that stops at
  a load until the next track starts.
- Whether each game's music plays is open: their sound code was not
  read. Tell me either way.

HOW I WILL READ THE RESULT
- K-UI refuses one of the three before the game ("Only standalone
  New can take this game, but it has no CD music..."): check the
  Diagnostics line and that the new reader is in place, then send
  the log.
- A page with 9 and 5C: the second call on the disc is not the
  listed one. Tell me which disc; I compare its CRC first.
- A page with 9 and 58 or 59: the handler's set-up. A photo of the
  page, or its PHASE and DETAIL lines.
- A page with 0x100 at boot (Rippin' Riders, Snow Surfers) or at the
  intro (Spec Ops II): the game set its memory up by a way the
  reader did not send to the handler. Note the page's GAME PR.
- FAULT 0x31 with HEAP RESTARTS 0: the handler refused the second
  call. A photo of the page, or its AT, VALUE and EXPECT lines.
- FAULT 0x32 to 0x36: the memory after the second set-up. The same.
- FAULT 0x30 during play: the reader refused one of the game's
  memory releases. The same.
- A hang with no page: tell me where. If it happens, run that disc
  once more with Background loading Off: if it fails there too, it
  is the game's own.
- The game runs but the controller is dead or wrong: tell me what
  the buttons do.
- The console goes to the Dreamcast menu where K-UI is expected when
  you end a run: the exit code. Tell me.
- A control differs: stop, and run it on CONTROL/ (below). I read
  the page and the report before anything else is built.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- K-UI refuses a game: Y on the Diagnostics page saves the log; send
  it with the report file.
- SAVE FAILED on the report pages: photograph both pages and go on.
- A stop page, a hang, a crash, a restart, or music gone for good:
  note what you did just before. If the game still reacts, save the
  report first. Power off, copy the CONTROL files back, and tell me
  before playing anything else with this K-UI and reader.

GOING BACK
- Copy all three CONTROL files over the card's:
     CONTROL/KUI/boot.kui    -> KUI/boot.kui
     CONTROL/KUI/runtime.kui -> KUI/runtime.kui
     CONTROL/KUI/apps/games/retail-native-cdda.kui
                       -> KUI/apps/games/retail-native-cdda.kui
  That is K-UI e3690f642191 and reader 005d600b1889, the ones on
  your card today. Both K-UI files and the reader go back together.
  The CART reader stays as it is in both cases.

FILES IN THIS ARCHIVE
KUI/boot.kui, KUI/runtime.kui
  Replaced. K-UI build 31305dc93085, the same file twice, 3,897,052
  bytes, payload CRC32 56A15702.
KUI/apps/games/retail-native-cdda.kui
  Replaced. The CD music reader, build 76ed0379abc9, 369,944
  bytes, payload CRC32 AFCF90E8.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  4489218C0229692FDB9C5CD55C4D034D. A report file, not software.
CONTROL/KUI/boot.kui, CONTROL/KUI/runtime.kui
  Not copied unless you go back. The K-UI on your card today, build
  e3690f642191, the same file twice, 3,896,756 bytes, payload CRC32
  01F791B1.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Not copied unless you go back. The CD music reader on your card
  today, build 005d600b1889, 369,500 bytes, payload CRC32
  C5D54454.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
KUI/apps/games/retail-native-cdda-cart.kui (the CART reader, build
be05b52800ec), every other reader and helper under KUI/apps, updater
packages, saved K-UI banks and their selection records, settings,
virtual VMU cards, saves and games.

Checked on the computer only: K-UI's check against your 426
programs gives the three programs a record and changes no other
program's answer; the reader's start-up checks take the three, and
in a model of the console each program's second call runs through
the handler with the memory as at the first set-up; with the change
switched off the reader is the accepted reader byte for byte; every
other reader is the same file as before; the CART reader's route ran
in the new K-UI's own admission on its exact file. Not yet run on a
console.
