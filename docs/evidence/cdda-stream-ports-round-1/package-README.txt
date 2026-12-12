K-UI CD music, stream ports round 1 - a new CD music reader only:
music for seven discs that were silent

WHAT I NEED BACK (two things)
1. KUI/SURVEY/STREAM.TXT from the card, as it is, after the session.
2. One line per game: did it start, did the CD MUSIC PORTS line show
   at launch, did it play its music, did the game's own sounds play
   as with CD music Off, did the controller work, and what stopped it
   if anything. For a stop page (a page, a hang, a restart): a photo
   of the page, or its PHASE and DETAIL lines copied by hand. No
   times needed.

WHAT THIS ROUND IS
Seven discs tell their sound driver to keep all 64 sound ports for
the game's own sounds. That leaves none for the CD music, so they
stay silent. For these seven exact programs, the new reader changes
that one request before the game starts: 62 ports for the game and
2 for the music.
- Coaster Works (US and PAL), Jet Coaster Dream 2 (J) and Boku no
  Tennis Jinsei (J) never use the last two ports, so they should
  lose nothing.
- Bangai-O (US and PAL) and Bakuretsu Muteki Bangaioh (J) use all
  64. The reader also has their sound engine rotate through 28
  voice pairs instead of 29. In a busy fight a sound could be cut
  short a little sooner.
Every other game runs as before: it has no row, and the reader does
nothing new for it. Jet Coaster Dream (the first one, J) is not one
of the seven; it should already play on the reader on your card.

What changes:
1. A new CD music reader (retail-native-cdda.kui), build 87b0cf7e4123.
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
  below). I have read your current one (room round 2, and Toy
  Commander on CONTROL); if you ran CD music games after that, send
  it to me first. Copy the new one over the old one as it is: do not
  open and save it in an editor.
- If a game saves, put a real VMU in controller port A BEFORE you
  launch (never plug or unplug a VMU while a game runs).

WHAT TO DO
A. On the computer, first
 1. Copy only the report file from this archive's KUI folder over
    the card's:
       KUI/SURVEY/STREAM.TXT
    Leave the reader on the card as it is (99d6c6eb6b93) for now.

B. On the console: settings for every run
 2. Cold boot. Diagnostics, top line names build 70cec325e38a.
 3. Settings:
       VMU tools, "Use virtual VMU": Off
       Games, Options, Background loading: On - New (X)
       Games, Options, CD music: On

    End each run by saving the report while the music plays
    (controller in port A, both triggers and A+B+X+Y for about three
    seconds; the two report pages say REPORT SAVED TO SD), then press
    Start: the console restarts into K-UI. Cold boot before each disc.

C. Run 0, on the reader already on your card
 4. Jet Coaster Dream (J): into a ride, a few minutes. Music is
    expected. No CD MUSIC PORTS line is expected.

D. On the computer, then
 5. Copy the new reader from this archive's KUI folder over the
    card's:
       KUI/apps/games/retail-native-cdda.kui
    Keep the CONTROL folder on your computer.

E. On the console: the new reader, one launch each, in this order
 6. The four that were silent:
    1. Coaster Works (US): a ride with music.
    2. Jet Coaster Dream 2 (J): a ride with music.
    3. Boku no Tennis Jinsei (J): a match with music.
    4. Bangai-O (US): a level with music, into a busy fight.
    Each should show the line CD MUSIC PORTS: and its product code at
    launch, for about a second, then the game.
 7. Optional, first runs of the other three: Coaster Works (PAL),
    Bangai-O (PAL), Bakuretsu Muteki Bangaioh (J).
 8. The three controls, to show nothing else changed:
    C1. ChuChu Rocket: a few minutes with music.
    C2. POD SpeedZone (US): a race with music.
    C3. Toy Commander (PAL): a few minutes with music.
    None of the three should show a CD MUSIC PORTS line.
 9. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 105; its BUILD line names the reader. K-UI's build is in
  the Diagnostics top line.
- "LOW AREA PUT BACK BEFORE HEAP HOOK" for about a second, then the
  game. Not a fault.
- Silence while a game loads from the disc, and music that stops at
  a load until the next track starts.
- On a PAL disc, a picture that rolls or sits low on your TV: the
  TV's 50/60 Hz, not the reader. Judge the music by ear.

HOW I WILL READ THE RESULT
- The line, the music, and the game's sounds as with CD music Off:
  that disc plays its music.
- No line on one of the seven: your copy is another pressing. It
  runs as today, silent. Tell me which.
- CD MUSIC PORTS: NOT APPLIED: should never show. Stop and tell me.
- One side of the music replaced by a game sound, or a game sound
  missing: tell me the sound and the scene. That disc's row is
  withdrawn before anything else.
- Bangai-O: sounds cut short in a busy fight. Tell me if you can
  hear it. You then choose: CD music Off for Bangai-O, or keep it.
- A control behaves differently, or a stop page: put the CONTROL
  file back (below) and tell me; I read the page and the report
  before anything else is built.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- K-UI refuses a game: Y on the Diagnostics page saves the log; send
  it with the report file.
- SAVE FAILED on the report pages: photograph both pages and go on.
- A stop page, a hang, a crash, a restart, or music gone for good:
  note what you did just before. If the game still reacts, save the
  report first. Power off, copy the CONTROL file back, and tell me
  before playing anything else with this reader.

GOING BACK
- Copy the CONTROL file over the card's:
     CONTROL/KUI/apps/games/retail-native-cdda.kui
                       -> KUI/apps/games/retail-native-cdda.kui
  That is reader 99d6c6eb6b93, the one on your card today.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-cdda.kui
  Replaced (step 5). The CD music reader, build 87b0cf7e4123,
  365,052 bytes, payload CRC32 941D4D47.
KUI/SURVEY/STREAM.TXT
  Replaced (step 1). A new blank report file, 154,112 bytes, ID
  D16B471AA63775C55D62B05EF572E16B. A report file, not software.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Not copied unless you go back. The CD music reader on your card
  today, build 99d6c6eb6b93, 364,140 bytes, payload CRC32
  066693A1.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
K-UI (boot.kui and runtime.kui), every other reader and helper under
KUI/apps, updater packages, saved K-UI banks and their selection
records, settings, virtual VMU cards, saves and games.

Checked on the computer only: with the change switched off the build
is reader 99d6c6eb6b93 byte for byte; only the stage changed, the part
that runs beside the game is the same; each of the seven rows matches
its program and its edit, read in the game's own code; K-UI 70cec325e38a's
own admission run on this exact file; every other reader is the same
file as before; and one separate read of the change found nothing
that would misbehave on a console. Not yet run on a console.
