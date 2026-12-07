<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Speed Devils with CD music: measuring the lease's room with a RAM map (spec)

Status: **spec, 7 December 2026. Built and delivered the same day:
[delivery](cdda-speed-devils-ram-map-delivery.md). There was no room for a
second row; the owner chose to drop the stop page's FN CMD and LBA COUNT
DEST rows in this build.**
Asked by the owner: "It does work with CD Music off. Write option 2 spec."
Option 2 is in [the result](cdda-d1-s-result.md): move the lease, unchanged,
out of the pool into RAM the game never writes. Written on the session
model, not the strongest model. No independent review.

The tags are the result's:
- [console]: the owner's report;
- [program]: the game's machine code, read statically;
- [code]: this repository;
- [record]: an earlier record;
- [inference]: a conclusion not read directly.

The addresses are the US program's unless a region is named.

## In short

- **With CD music Off, the race loads** [console]. This matches the
  result's prediction: the lease alone stops the race.
- **Option 2 has no home in Speed Devils.**
  - The game's pool runs from the end of its program to the end of RAM.
    There is no RAM outside it [program, record].
  - At a race, the game leaves two stretches unwritten, both inside the
    pool [program, inference]:
    - the gap at the pool's bottom. It is at most 212,928 bytes, less than
      the 290,880-byte lease.
    - the top of channel 1, the part a race does not use. The game owns
      that memory. A lease there would be wiped by the first race that used
      more of channel 1.
- **The same measurement serves two safer fixes.**
  - **Option 5: channel 1 asks for less.** The race is 77,952 bytes short
    (US). If races never use the top of channel 1, the game can ask for
    about 96 KiB less, and the delivered lease stays where it is.
  - **Option 3: a smaller lease.** Without its read-ahead buffer, the lease
    is about 145,000 bytes [inference]. It fits if the game leaves that
    much free at the pool's bottom.
- **A RAM map measures both,** with one new row: 8 KiB pages over the
  pool's bottom. The existing row already covers channel 1.
- **Speed Devils never shows the map by itself.**
  - The reader shows its rows when the game returns to the console menu, or
    when a disc read fails.
  - The game returns to the console menu only after disc errors, and the
    reader never reports one.
  - So the run ends with the SD card being taken out. The next read then
    fails, and the reader stops and shows the rows. The code has this path;
    it has not been tried on a console.
- **Cost:**
  - one build at high effort: the new row, its host test and the decoder;
  - one console session of about 30 minutes, US only.

## The owner's answer

The owner, 7 December 2026 [console]: "It does work with CD Music off."

- **The race loads without the lease,** as the result predicted.
- **The owner did not say** which Background setting was used.
- **Either way, no reader lease was in the pool** [code, inference]:
  - **With New (X):** K-UI gave the game the standalone New reader. That
    reader lives in low RAM and takes no lease from the pool. The combined
    module cannot take the game, because only a reader that publishes the
    rule record `KUIXRL01` gets rule D2 (`kui_native_exit_rules_allowed`,
    `native_cache_standalone`; [D-1](cdda-d1-round.md)).
  - **With Background loading Off:** no lease is taken at all.

## Where the lease could live

| Range (US) | What | Who writes it |
|---|---|---|
| `8C000000`–`8C010000` | System area; the readers' low parts sit here | The console and the reader |
| `8C010000`–`8C3763C6` | The program, 3,564,486 bytes. Its zeroed data runs `8C122044`–`8C3763C0` | The game |
| `8C3763E0`–`8D000000` | The SDK pool, 13,147,168 bytes | Every byte is the allocator's to hand out |

- **There is no RAM outside the pool.** The pool begins 26 bytes after the
  program and runs to the end of RAM [program, record].
- **The zeroed data has no spare object.**
  - The largest object is an 11-record array at `8C26AAB0`, 562,456 bytes.
    Code at `8C0BAB3E` uses it.
  - No unused object near the lease's size was found [program, one
    reading].
- **The precedents do not apply.**
  - **The House of the Dead 2:** its arena is RAM that no allocator hands
    out. That game links no SDK allocator.
  - **Sakatsuku's home 1** looks for unused RAM between the program and the
    reader's stage ([design](cdda-small-lease.md)). In Speed Devils, the
    pool covers all of it.
- **What a race leaves unwritten** [program, inference]:
  - **The gap below channel 1:** at most 212,928 bytes (US). That is less
    than the lease.
  - **Channel 1's unused top.** Channel 1's pieces grow upward from its
    start, and each is cleared as it is handed out. So whatever a race does
    not use is at the top.
- **Option 2, taken literally, puts the lease in channel 1's unused top.**
  - The game's allocator gives that memory to channel 1.
  - A race that used more of channel 1 would clear the reader to zeros.
  - The reader would stop, or worse, a damaged worker would write wrong
    data to the card [inference].
  - Not recommended.

## Two safer fixes that need the same numbers

**R** is the room the game leaves at the pool's bottom. **U** is the most
of channel 1 any race uses. The run measures both; see below.

### Option 5: channel 1 asks for less

- **The cut.** With the lease at the pool's bottom, a race is short by
  290,880 − R bytes.
  - With R near 212,000, that is about 79,000.
  - A cut of 96 KiB leaves about 19 KB of margin.
- **The edit.** One word in each program: the size channel 1 asks for, read
  at `8C01E0C0` [program]. The exact place is for the next spec.
  - The CD music reader's stage would apply it after K-UI's checks.
  - The edit applies only to the three programs, matched exactly, like the
    [TV 60 Hz catalog](pal-60hz-tv-catalog.md) [code: precedent].
  - The lease and K-UI stay as delivered. Only the reader's stage gains the
    edit [inference].
- **If a race ever needs more,** the game fails: past channel 1's end, or
  at low addresses as it does today. The lease sits below channel 1, out of
  the way [inference].
- **What it needs:** R, and U at most 9,437,184 less the cut.
- **What it would cost after the run** [inference]:
  - one spec, on the strongest model at max effort;
  - one or two commits at high effort;
  - one console round.

### Option 3: a smaller lease

- **The lease without its read-ahead buffer:** about 145,000 bytes
  [inference, from the size budget in the
  [small-lease design](cdda-small-lease.md)].
  - Loading loses the read-ahead.
  - The music, ring and card stream stay as they are.
- **What it needs:** R of about 160,000 or more: the lease plus 16 KiB.
- **What it would cost:** a reader file of its own and a K-UI route for the
  three programs, as in the Sakatsuku design. That is about six to eight
  commits, over two to four rounds.

## What the RAM map measures here

[code: [the RAM-map test](native-ram-map-test.md),
`src/loader/native_ram_map_stage.inc`, `ram_map_report` in
`src/loader/retail_resident.c`]

**Today's test, in brief.**
- **Before the game starts,** the reader's stage writes `address ^
  0x4b55494e` into every word from the program's end to the end of RAM. It
  skips its own stage and the last page.
- **At its report,** the reader shows a row, `RAM`, with one bit per 128 KiB
  page. A bit is set if no word in that page changed.

**Row RAM, as today: 128 KiB pages.**
- **Coverage.** 84 pages from `8C380000` to the stage at `8CE00000`, and the
  pages between the stage's end and the last page.
- **What it bounds.** A page in channel 1 that no session wrote bounds U.
  The race never reached that page. So U is at most that page's start
  minus channel 1's start [inference].
- **The limit.** Before a race, the menu's blocks sat on channel 1's top:
  - channel 0, channels 3 to 8, and the menu's work area if it has one;
  - if the allocator stacked them from the top [inference], they reach down
    to `8CC5F720` with no work area, or `8CB9C200` with an 800,000-byte one;
  - so channel 1's top 300 KB to 1.1 MB counts only if the menu also left
    it alone.

**Row LOW, new: 8 KiB pages over the pool's bottom.**
- **Coverage.** 128 pages from `8C370000` to `8C470000`.
- **What changes.** The fill already marks every word. Only the report and
  the fill's first page change: the fill starts at the program's end
  rounded up to 8 KiB, not 128 KiB. That is `8C378000` in all three regions.
- **What it reads** [code: `DIRECT32`, program]:
  - every block the allocator hands out has its header at its start;
  - the allocator takes each block from the top of a free block;
  - so the lowest written page above `8C378000` holds the session's
    deepest allocation, whatever that was.
- **R** is the start of that page less the pool's begin.
- **Predicted for a race with nothing else held (US):** the page at
  `8C3AA000`, which holds channel 1's header at `8C3AA3A0`. That gives R =
  212,000.
- **Not seen:** the 7,200 bytes between the pool's begin and `8C378000`
  (US). They share a page with the program's end.

| Region | Program bytes | Program end | Pool begin [record] | First LOW page marked |
|---|---:|---|---|---|
| US T17702N | 3,564,486 | `8C3763C6` | `8C3763E0` | `8C378000` |
| E T17702D 50 | 3,565,030 | `8C3765E6` | `8C376600` | `8C378000` |
| J T17702M | 3,564,678 | `8C376486` | `8C3764A0` | `8C378000` |

**Reading the two rows together.**
- **R** comes from row LOW.
- **U.** Take the lowest RAM page that no session wrote, above the lowest
  written LOW page. U is at most that page's start less the LOW page's
  start.
  - This errs on the safe side: channel 1 starts at or above that LOW page.

## Showing the rows: the card comes out

- **When the reader shows its report** [code]:
  - at a return to the console menu (the game calls through `8C0000E0`):
    the RET page;
  - when it stops, for example after an image read fails (`IMAGE READ
    FAILED`): the GD STOP page.
- **Speed Devils returns to the console menu only after disc errors**
  [program]:
  - `8C0E0D30` jumps through `8C0000E0`. It is the only routine that holds
    that address. The two other copies of those bytes in the program are
    not on word boundaries.
  - It is reached from four routines:
    - `8C01D660` and `8C01F4C0`, which the game registers with its disc
      file library;
    - the drive-status loop at `8C01D790` (codes −23 and −33);
    - `8C01DC00`, called after failed disc-file calls.
  - A fifth site, in `8C01F46A`, has no caller found. Some of these act
    only while the word at `8C0D064C` is zero.
  - No path from A+B+X+Y+Start was found [one reading].
- **The standalone reader never reports a disc error to the game** [code]:
  - Its virtual lid opens only in builds with session controls
    (`KUI_NATIVE_SESSION_CONTROLS`), and the standalone has none.
  - A failed read stops the reader with its own page.
- **So the run ends with the SD card being taken out.**
  - The next image read fails after the card stream's token and retry
    limits. The reader then stops with GD STOP and both rows [code:
    `TOKEN_LIMIT` and `RETRIES` in `retail_async.c`; `retail_resident.c`].
  - The reader's game-time code has no card write [code], so no write is
    cut off.
  - **Not tried on a console.** If no page shows within about 30 seconds,
    the run has no rows.
- **If the owner would rather not take the card out with the power on:**
  - a trigger inside the reader, such as a time limit, would need its own
    spec;
  - it is new code in a resident that had no spare bytes when the RAM map
    was written [record].

## The build

One behaviour change: the LOW row. It goes in one commit, with its host
test and the decoder.

- **The switch.** `KUI_NATIVE_RAM_MAP_LOW`, default 0, in
  `include/kui/native_ram_map.h`. The window: begin `8C370000`, 8 KiB pages
  (shift 13), 128 pages, four words.
- **The fill** (`native_ram_map_stage.inc`).
  - With the switch on, its first page is the program's end rounded up to
    8 KiB.
  - Everything else stays: the pattern, the stage skip, the last page,
    caches off, the screen line.
- **The report** (`retail_resident.c`).
  - With the switch on, one routine reads a window (begin and page shift)
    and shows a row. It runs for `RAM`, then for `LOW`.
  - With the switch off, the code is today's.
- **The recipe.** A new `Makefile.native-standalone-ram-map-low` includes
  `Makefile.native-standalone-ram-map` and adds the switch. It builds the
  same file, `retail-native-standalone.kui`.
- **The decoder.** `tools/decode_native_ram_map.py --low` reads a LOW row.
  Given `--pool-begin`, it prints R and the bound U.
- **The host test.** `ram-map-host-tests` on the new recipe adds:
  - an executable that ends inside a 128 KiB page, at Speed Devils' size:
    the fill marks from the next 8 KiB page;
  - a 32-byte header written at a chosen address in the pool's bottom:
    exactly its LOW page and its RAM page clear;
  - the existing cases, on both rows.
- **The checks:**
  - with the switch off, the RAM-map recipe and every production recipe
    rebuild byte-identical;
  - the resident's image and BSS fit below its guarded stack, and the
    report path's stack stays within its limit;
  - after merging current Main, `make test-game-vga`, and the linked
    catalog and hand-off in the file (AGENTS.md).
- **If the resident has no room for the second row,** the build stops there
  and the owner is asked: keep only LOW, or drop an existing row. Nothing
  is dropped silently.

## The package

- **A module-only ZIP** with two files:
  - `KUI/apps/games/retail-native-standalone.kui`: the map build;
  - `CONTROL/KUI/apps/games/retail-native-standalone.kui`: the standalone
    installed now, to put back after the run.
- **The K-UI check.** `check_gui_lines --installed-has` for the K-UI the
  owner runs. The README asks for the Diagnostics page's first line first.
- **Not in it:** a K-UI or the CD music reader. CD music On is not part of
  this run.

## The run sheet

- **Settings:** Background loading New (X), CD music Off, Virtual VMU Off.
- **Region:** US first. E and J only if the owner wants. Their programs carry
  the same sizes in the same routines [program].

1. From power-off, start Speed Devils US. Before the game, the stage screen
   shows `RAM MAP TEST - FREE PAGES MARKED`. Without that line, it is not a
   map run: stop.
2. Watch the intro to the end, then visit the menus.
3. Race on the tracks with the most data, each race to its end:
   - Canada 1, 2 and 3: 4.7 MB of track data each, the most on the disc;
   - then Nevada and Atkey [record: the disc inventory];
   - normal and reverse mode if offered, and two players if offered.
4. Back at the menu after the last race, take the SD card out. Then start a
   race.
5. The reader should show GD STOP (or RET) with two rows, `RAM` and `LOW`.
   Photograph the whole page.
6. Power off and put the card back. Copy the CONTROL file back before
   playing other games.

**More sessions.**
- One session is enough for a first answer.
- A second session, with other races, makes the rows firmer: a page counts
  only if no session wrote it.

## Decision after the run

The owner decides.

| Rows | Next |
|---|---|
| No page after the card comes out | No rows. A trigger in the reader would need its own spec |
| U at most 9,437,184 less a cut C, where C = 290,880 − R plus 16 KiB | Option 5 is backed for the races played. Its spec comes next |
| R of about 160,000 or more | Option 3 fits |
| Neither | CD music Off stays. What remains is option 4: K-UI refuses CD music On for the three programs and shows the reason |

- **Option 2** would need three RAM pages in a row, inside channel 1, that
  no session wrote.
- **Wherever those exist, option 5 is backed too.** It needs less, and it
  fails inside the game rather than in the reader.

## Not measured

- **The console.** Nothing is built. The run is the measurement.
- **The stop when the card comes out.** It is in the code, but not tried.
- **The fill's effect on the game.** The game finds the pattern, not
  zeros, in memory it has not written.
  - DC_MM clears each piece it hands out [program].
  - So the game should not notice [inference].
- **The menu's layout.** It is inferred from the allocator, not read in a
  run.
- **What a race keeps in channel 1.** Not read.
  - A Canada race's track data is 4.7 MB, and each car's is up to 1.6 MB
    [record: the disc inventory].
  - Channel 1 may be close to full on those tracks [inference].
- **Modes not played.** A page that no session wrote is not proof that no
  mode writes it.
- **The reader in the owner's CD music Off run.** The owner did not say
  [inference: the standalone].
- **Room in the resident** for the second row.
- **No independent review.** Written on the session model, not the
  strongest model.

## Model and effort

| Step | Model and effort |
|---|---|
| Build the LOW row, its host test and the decoder | High effort |
| Package the ZIP and write the record | Medium effort |
| Read the photographed rows and choose option 5, option 3 or neither | The strongest model at max effort: a design decision |
| The next spec, option 5 or option 3 | The strongest model at max effort |

Ultracode stays off: each step asks one narrow question.
