K-UI CD music, Sakatsuku with CD music On: the pool-watch test
(one run; B1's K-UI and B1's reader with one watch added)

WHAT I NEED BACK
1. A video of Sakatsuku 2 from the launch, or photos of the pages
   named below.
2. KUI/SURVEY/STREAM.TXT from the card, if a report was saved.
No times this round.

WHAT THIS RUN ANSWERS
With CD music On, B1's reader finished its install, and then
Sakatsuku hung on a white screen with stripes. The reader takes
290,880 bytes of the game's 1,572,864-byte memory pool. This run
asks one question: does the game ask its memory pool for more than
is left, and if so, by how much?

The test reader is B1's reader with one watch added. It watches the
one place where the game's memory pool says "nothing left". It
costs nothing while every request succeeds, so up to the first
failed request the game runs exactly as in your B1 run. At the
first failed request it stops the game and shows a page.

What changes on the card:
1. K-UI: B1's K-UI again, build 389f5acbe5d2 (boot.kui and runtime.kui).
2. The CD music reader: the pool-watch test reader, build 5b44639a2379.
Nothing else: no menu, start-up or updater change.

READ THIS FIRST
- This reader is a test for Sakatsuku only. Do not play other games
  with CD music On while it is on the card; go back afterwards.
- Cold boot the K-UI CD every time (never Restart K-UI from the
  menu: that can start an older K-UI saved on the card).
- Virtual VMU Off, as in your B1 run.

WHAT TO DO
A. On the computer
 1. Copy from this archive's KUI folder over the card's, all three:
       KUI/boot.kui
       KUI/runtime.kui
       KUI/apps/games/retail-native-cdda.kui
    Keep the CONTROL folder on your computer.

B. On the console
 2. Cold boot. Diagnostics, top line:
       Running K-UI 3.0 RC1 SD runtime build 389f5acbe5d2
    Another build: stop and tell me.
 3. VMU tools: "Use virtual VMU" Off.
 4. Sakatsuku Tokudaigo 2 (HDR-0183). In Games, Options:
       Background loading: On - New (X)
       CD music: On
    Start filming, then launch it.
    - The install's last page should end with a line
         POOL WATCH READY FREE ........ BIG ........
      A stop page instead (it says PROBE REFUSED, PHASE 9): photograph
      it and power off.
    - A page headed POOL WATCH / ALLOCATION FAILED: photograph it
      (all of it) and power off.
    - The same white screen as before, with no page: wait 30 s. Then,
      on the controller in port A, hold both triggers and A+B+X+Y
      together for about three seconds. Film what appears. If nothing
      appears within 10 s, power off.
 5. If there is time: the same with Sakatsuku Tokudaigo (HDR-0126).

GOING BACK (after the run)
 6. Copy CONTROL/KUI/boot.kui, CONTROL/KUI/runtime.kui and
    CONTROL/KUI/apps/games/retail-native-cdda.kui over the card's
    files of the same names, all three together. Cold boot.
    Diagnostics, top line:
       Running K-UI 3.0 RC1 SD runtime build 0d54cb6e4771
 7. VMU tools, "Use virtual VMU": back to how you play.
 8. Send the video or photos, and KUI/SURVEY/STREAM.TXT if a report
    was saved.

WHAT THE PAGE SAYS (for reference; just photograph it)
POOL WATCH / ALLOCATION FAILED
UNITS LARGEST FREE CALLER   what the game asked for, in 32-byte
                            units (32 of them bookkeeping), the largest
                            free block, all free bytes, where in the
                            game it asked
AFTER BLOCKS STATUS SP      the free block right after the reader's
                            share, the number of free blocks, 0 if the
                            pool's list read cleanly, the game's stack
LEASE N HEAP N              the reader's share and the pool

HOW I WILL READ THE RESULT
- An ALLOCATION FAILED page, and the request would fit if the reader's
  share were free: the reader's share is what the game runs out of.
  The page gives the shortfall. Next is a design question.
- An ALLOCATION FAILED page, but the request would not fit even
  without the reader's share: a failure the game meets anyway or
  expects. The CALLER says where; I read that place in the game.
- POOL WATCH READY, then the same hang with no page: no request
  failed, so the pool is very unlikely to be the cause. The report
  (if the hold brought it up) is the next thing to read.
- A stop page at install: the test itself failed; nothing is learned
  about the game. I fix the test.
- The game plays: not expected. Tell me as it is.

FILES IN THIS ARCHIVE
KUI/boot.kui and KUI/runtime.kui
  Replaced. K-UI build 389f5acbe5d2 (B1's, the same bytes as in the B1
  archive), the same file twice, 3,856,792 bytes, payload CRC32
  EC486583.
KUI/apps/games/retail-native-cdda.kui
  Replaced. The pool-watch test reader, build 5b44639a2379, 358,172
  bytes, payload CRC32 AC05EF70.
CONTROL/KUI/boot.kui and CONTROL/KUI/runtime.kui
  Only to go back. K-UI build 0d54cb6e4771 (A2), the same file twice,
  3,856,780 bytes, payload CRC32 B9451E92.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  Only to go back. The CD music reader b3fd7835b486, 357,248
  bytes, payload CRC32 6F3C8087.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
Every other reader and helper under KUI/apps, the report file,
updater packages, saved K-UI banks and their selection records,
settings, virtual VMU cards, saves and games.

Checked on the computer only: with the watch off, the readers build
to their earlier bytes; the watch's place in both Sakatsuku programs
and its veneer; the replay against the game's own code; the pool
list's walk; K-UI's admission and the reader's placement on both
programs; the VGA checks. Not yet run on a console.
