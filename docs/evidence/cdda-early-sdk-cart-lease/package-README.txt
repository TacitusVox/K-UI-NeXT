K-UI CD music, CART lease - a new K-UI and a reader of its own for
CART Flag to Flag (US) and Super Speed Racing

FIRST, BEFORE ANYTHING ELSE
Check the Diagnostics top line as you always do. After copying this
archive it should name the new build d72ce8cbc8c1:
   Running K-UI 3.0 RC1 SD runtime build d72ce8cbc8c1
If it names another build, stop and tell me which.

WHAT THIS ROUND IS
CART and Super Speed Racing stopped at the reader's page because the
CD music reader's memory (its lease) left the game's own memory pool
too small for SOUND.BIN's buffer. On the computer, the start-up of
both programs was modelled: with a smaller lease (0x37000 in place of
0x47000) the game gets the same buffer it gets with no reader at all.

This round gives those two games, and only those two, a reader of
their own with that smaller lease. Its read-ahead holds 34 sectors in
place of 62. Every other game keeps the CD music reader you have now,
with its full read-ahead: nothing changes for them.

What changes:
1. A new K-UI, build d72ce8cbc8c1. It sends CART (US) and Super Speed
   Racing, with CD music On and Background loading New, to the new
   reader. Every other launch is as before.
2. A new reader file, retail-native-cdda-cart.kui, build be05b52800ec.
   It refuses any other program, with a page that says so. It keeps
   the last round's stop page.
3. The accepted CD music reader 2e92c839c1aa, re-supplied as it was, for
   every other CD music game.
4. A new blank report file.
No menu, start-up or updater change.

WHAT I NEED BACK
1. For each of the two games, one line: which row of the table
   below it matched, and where you got to.
2. If a stop page comes: photos of page 1 and page 2.
3. KUI/SURVEY/STREAM.TXT from the card, as it is, after the runs.

READ THIS FIRST
- Cold boot the K-UI CD (never Restart K-UI from the menu: that can
  start an older K-UI saved on the card).
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots (ID
  below). Copy it over the old one as it is: do not open and save it
  in an editor.

WHAT TO DO
A. On the computer
 1. Copy the archive's KUI folder over the card's KUI folder. That
    replaces or adds exactly these:
       KUI/boot.kui
       KUI/runtime.kui
       KUI/apps/games/retail-native-cdda-cart.kui   (new)
       KUI/apps/games/retail-native-cdda.kui
       KUI/SURVEY/STREAM.TXT

B. On the console
 2. Cold boot. Diagnostics, top line names build d72ce8cbc8c1.
 3. Settings:
       VMU tools, "Use virtual VMU": Off
       Games, Options, Background loading: On - New (X)
       Games, Options, CD music: On
 4. Launch CART Flag to Flag (US) once. Play past the start if it
    lets you; note whether music plays.
 5. Power off. Cold boot again, then launch Super Speed Racing once,
    the same way.
 6. Power off. Take KUI/SURVEY/STREAM.TXT off the card.
 7. Back to normal play: VMU tools, "Use virtual VMU": On, and for
    each game you play normally, CD music Off.

Optional control (only if you want one): one cold boot, the same
settings, and Wetrix+ (US) or POD SpeedZone (US). It uses the CD music
reader 2e92c839c1aa as before, with the new K-UI.

WHAT EACH RESULT MEANS
- The game plays past its start; music plays:
    the cause is confirmed and the fix works.
- The same stop page, destination 00048B40:
    the lease is still too big. Send the photos.
- A stop page for another request:
    the pool is no longer the cause; a new question. Send the photos.
- A hang later, with no page:
    a new study. Note where it hung.
- It plays, but loads slowly:
    the smaller read-ahead. Tell me; it is measured only if you ask.

WHAT IS EXPECTED, AND NOT A FAULT
- The page is headed TOY TEST 81 if one comes. K-UI's build is in the
  Diagnostics top line.
- "LOW AREA PUT BACK BEFORE HEAP HOOK" for about a second, then the
  game. Not a fault.

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- K-UI refuses the game: Y on the Diagnostics page saves the log;
  send it with the report file. A refusal naming
  retail-native-cdda-cart.kui means that file is missing or is not
  this round's.
- A page saying CART LEASE READER REFUSED THE PROGRAM: the new
  reader was given another program. Photograph it and tell me.
- A hang with no page, a crash or a restart: note what the screen
  showed just before, power off and tell me.

FILES IN THIS ARCHIVE
KUI/boot.kui and KUI/runtime.kui
  Replaced (step 1). K-UI build d72ce8cbc8c1, the same file twice,
  3,877,004 bytes each, payload CRC32 82D75FCF.
KUI/apps/games/retail-native-cdda-cart.kui
  New (step 1). The CART lease reader, build be05b52800ec,
  367,660 bytes, payload CRC32 248E4A31. Only CART (US) and
  Super Speed Racing use it.
KUI/apps/games/retail-native-cdda.kui
  Replaced (step 1) by the same accepted CD music reader, build
  2e92c839c1aa, 366,120 bytes, payload CRC32 0AFE03D3.
KUI/SURVEY/STREAM.TXT
  Replaced (step 1). A new blank report file, 154,112 bytes, ID
  A7C8AAA746A948F3F32D33CC7D6D185F. A report file, not software.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
Every other reader and helper under KUI/apps, updater packages, saved
K-UI banks and their selection records, settings, virtual VMU cards,
saves and games.

Checked on the computer only: with the new switch off every reader
recipe builds byte for byte as before; the new reader's memory layout
is fixed by checks in its build; the start-up model gives CART and
Super Speed Racing the same buffer as with no reader; and the new
K-UI's own admission ran on these exact two reader files. Not yet run
on a console.
