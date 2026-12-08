<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Speed Devils with CD music On: fix 5b, the game asks for less (spec)

Status: **spec, 8 December 2026. Documentation only: nothing is built and
nothing was run on a console.**

Written on the session model at max effort, at the owner's request: the
strongest model was at its usage limit.

**The owner, 8 December 2026:** "Write the 5b spec on Opus now, along with
any other specs for further games down the line that we will work on next.
I'm giving you a few hours to do this but don't waste it doing thousands of
mutation checks...again"

This spec builds on the [fix study](cdda-speed-devils-fix-study.md). Read
that first for the layout, the rows and the margins.

Tags:
- [program]: the game's machine code, read statically;
- [code]: this repository;
- [record]: an earlier record;
- [console]: the owner's report or photo;
- [inference]: a conclusion not read or measured directly.

## In short

- **What changes.** The CD music reader's start-up stage edits two size
  words in Speed Devils' program in RAM, before the game starts [code:
  proposed]:
  - channel 0 asks for 288,768 bytes instead of 419,840 (128 KiB less);
  - channel 1, the race's block, asks for 9,273,344 instead of 9,437,184
    (160 KiB less).
- **Why it works.** The game carves every block from the top of its pool.
  Asking for 288 KiB less moves the race's lowest block 288 KiB higher, so
  the race fits above the delivered lease, which stays as it is [inference,
  from the study].
- **Where it applies.** Only in the CD music reader, only for the three
  exact programs (US, PAL, JP), and only when every expected value matches.
  With CD music Off, or with any other reader, the game runs unedited.
- **How.** The same way as the TV 60 Hz catalog
  ([pal-60hz-tv-catalog.md](pal-60hz-tv-catalog.md)): a table of exact
  programs, every expected halfword checked before any write, all or
  nothing. K-UI does not change.
- **The test.** One console session: Speed Devils US, CD music On, the four
  races the owner can play.
- **The fallback** is fix 5a, a one-halfword change to the same table
  (channel 1 alone, 256 KiB less), and then option 4.

## What the edit does

The edit runs only when all of these hold:
- the reader is the CD music reader built with the new switch;
- the game matches an entry exactly: IP.BIN product, version and area, the
  executable's size and its CRC-32, which the stage already works out while
  it loads the executable (`boot_crc`, `src/loader/retail_stage.c`) [code];
- every expected halfword matches.

Then the stage writes the entry's three halfwords into the program in RAM,
at the VGA and TV catalogs' place (`kui_native_vga_handoff`,
`src/loader/native_game_vga_stage.inc`). That is after the exact executable
restoration and before the cache publication [code]. Nothing stays running
and no file changes.

In every other case nothing is written:
- any other game;
- a Speed Devils program that differs in any checked byte;
- any other reader, or CD music Off.

Speed Devils has no VGA or TV catalog entry, so no other edit touches these
programs [code: `include/kui/`, no `T17702` entry].

## The three entries [program]

| | US | PAL | JP |
|---|---|---|---|
| IP.BIN product | `T17702N` | `T17702D 50` | `T17702M` |
| Version | V1.004 | V1.004 | V1.005 |
| Area | U | E | J |
| `1ST_READ.BIN` bytes | 3,564,486 | 3,565,030 | 3,564,678 |
| CRC-32 | `5cc79176` | `18eb83da` | `6d8d7037` |
| SHA-256 | `622b44d8…822371bd` | `4604500e…c63cbe3a` | `ddd8015f…d1f2aaf7` |
| Channel 0 word: file offset, address | `0x00E198`, `8C01E198` | `0x00E338`, `8C01E338` | `0x00E178`, `8C01E178` |
| Channel 1 word | `0x00E19C`, `8C01E19C` | `0x00E33C`, `8C01E33C` | `0x00E17C`, `8C01E17C` |

The full SHA-256 digests are in the [study](cdda-speed-devils-fix-study.md)
and are checked by the host test, not by the stage.

The two words sit side by side in each program, as 419,840 (`0x00066800`)
and 9,437,184 (`0x00900000`). Each program has exactly one aligned word of
`0x00900000` [program, checked 8 December 2026].

**Fix 5b's edits** (offsets from the channel 0 word; halfwords
little-endian):

| At | Expected | New | Gives |
|---|---|---|---|
| +2 | `0006` | `0004` | channel 0: `0x00046800`, 288,768 |
| +4 | `0000` | `8000` | channel 1, low half |
| +6 | `0090` | `008D` | channel 1: `0x008D8000`, 9,273,344 |

The halfword at +0 (`6800`) stays as it is. So in each program the edits
are at the channel 0 word's file offset plus 2, 4 and 6.

**Fix 5a's edit,** for the fallback only:

| At | Expected | New | Gives |
|---|---|---|---|
| +6 | `0090` | `008C` | channel 1: `0x008C0000`, 9,175,040 |

## What the reading settles

**Pending.** The program reading for this section is in progress
(8 December 2026). It covers:
- channel 0's most use before the first race;
- the race's scratch requests checked against channel 1's size;
- every reader of the two words;
- PAL and JP.

Until it is filled in, this spec is a draft.

## Room it leaves (US)

From the study's layout and the owner's rows [console, inference]:

| | No lease, unedited | Lease, 5b | Lease, 5a |
|---|---|---|---|
| Channel 0 block starts | `8CF997E0` | `8CFB97E0` | `8CF997E0` |
| The race's deepest block starts, in page | `8C37E000` | `8C3C6000` | `8C3BE000` |
| Room left above the lease's top (`8C3BD400`) | (no lease) | 35,840 to 44,000 | 3,072 to 11,232 |
| Channel 1's unused top, at least | 262,144 | 98,304 | 0 |

PAL's bottom margins are 544 bytes smaller, JP's 192 bytes smaller: their
pools begin that much higher, and their blocks are the same sizes
[inference, from the study].

## The build (when the owner says so)

**Source**, in one source commit:
- **The table,** `include/kui/game_memory_fit_catalog.inc`, with the three
  entries above. It uses the VGA catalog's profile and edit structures and
  their rules: exact match, every expected halfword checked before any
  write, all or nothing (`include/kui/game_vga.h`).
- **Identification,** `include/kui/game_memory_fit.h`: the TV catalog's
  candidate test (product, version, area, bytes, CRC-32), without its
  cable and region conditions (`include/kui/game_tv60.h`). Called beside
  `native_tv60_identify` (`src/loader/retail_stage.c`).
- **Application,** in `kui_native_vga_handoff` beside the TV catalog's, by
  `kui_game_vga_apply_profile`. It writes nothing unless every check
  passes.
- **The switch:** `TOY_MEMORY_FIT ?= 0` in
  `Makefile.vmu-native-toy-suite`, as `TOY_TV60` is done, entered in the
  configuration record. This build sets it for the CD music reader only.
- **A host test,** `tests/test_game_memory_fit.py`. See the checks.

**The line**, shown at identification with the reader's other lines, only
for a matching program:
- applied: `MEMORY FIT: <product>`, for example `MEMORY FIT: T17702N`;
- matched but not applied: `MEMORY FIT: NOT APPLIED - <product>`
  (36 characters; the screen takes 50).

**Base.** The CD music reader `8e900dc4b1a8`, which is fix S
([record](cdda-d1-s-delivery.md)), with the same recipe plus
`TOY_MEMORY_FIT=1`. Merge current Main first, by the VGA rule in
AGENTS.md. The other readers keep their delivered bytes. K-UI does not
change: the installed `945f4e0a836c` already sends Speed Devils to the CD
music reader.

**Checks**, these and no more. No mutation testing, by the owner's word of
8 December:
1. **The host test,** against the three original programs (the owner's
   uploads, never committed; hashes as above):
   - each program matches only its own entry;
   - after the edits, exactly the three listed halfwords differ, and the
     two words read 288,768 and 9,273,344;
   - one wrong expected value leaves the program unchanged;
   - a program with another product, version, area, size or CRC is left
     unchanged.
2. **VGA,** by the standing rule: `make test-game-vga` and
   `tools/check_native_test_vga.py`.
3. **The linked check** of the new reader:
   - the table is in the stage;
   - the edits are applied in the VGA handoff before the cache
     publication;
   - `tests/test_stage_tv60.py --build` and
     `tests/test_stage_hook_putback.py --build` still pass;
   - the stage's memory end stays below its limit.
4. **The parent recipe** without the switch, rebuilt, gives
   `8e900dc4b1a8`'s exact bytes.
5. **The reader-inputs record** (`config/distribution.json`), with
   `tests/test_stage_distribution.py`.
6. **K-UI:** `python3 tools/check_gui_lines.py --installed-has 618a538c`,
   as S's round did.
7. **One independent review** of the diff, at medium effort.

**Delivery:** a module-only manual-copy ZIP, stamped in America/Chicago
time with the reader's build:
`KUI-CD-Music-Memory-Fit-<date>-<time>-CST-<build>.zip`. It holds:
- `KUI/apps/games/retail-native-cdda.kui`, the new reader;
- `CONTROL/KUI/apps/games/retail-native-cdda.kui`, `8e900dc4b1a8`'s exact
  bytes, to put back;
- `INVENTORY.json`, `SHA256SUMS.txt` and the README with the run sheet
  below.

Evidence goes in `docs/evidence/cdda-speed-devils-5b/`: the build script,
the check outputs and the package's inventory. No game data.

## The console test

It answers one question: **with the delivered lease, does a Speed Devils
race fit once the two channels ask for 288 KiB less?**

The run sheet (US first):
1. Cold boot. Diagnostics, top line: K-UI build `945f4e0a836c`.
   Photograph it.
2. VMU tools: "Use virtual VMU" Off. A real VMU in port A if the game
   saves.
3. Speed Devils US (T-17702N). In Games, Options:
   - Background loading: On - New (X);
   - CD music: On.

   Launch it. Before the game, the stage screen must show
   `MEMORY FIT: T17702N`. Photograph it. Without that line the edit did not
   run: stop and tell me.
4. Watch the intro to its end, visit the menus, then race each race to its
   end, back to the menu between races:
   - Nevada, Aspen winter, Canada Autumn and Hollywood;
   - for each, write down the car, the time of day and the direction.
5. Back at the menu, let the attract demo run once.
6. For each part, note:
   - music or none, and any break in it;
   - where anything stopped: before any race, as a race loaded, or during
     a race;
   - any page the reader shows: photograph the whole page.
7. Afterwards send the photos, the notes and `KUI/SURVEY/STREAM.TXT`.
8. Then put `CONTROL/` back, or keep the new reader if every race ran.

**Reading the result:**

| What happens | What it means | Next |
|---|---|---|
| Every race loads and plays, with music | 5b works for the races played | PAL and JP with the same reader, at the owner's choice; then the records |
| It stops before any race (intro or menus) | Most likely channel 0 needed more than 288,768 [inference] | Fix 5a: the one-halfword table change, a new round |
| It stops as a race loads | The layout reading is wrong somewhere | CD music Off stays. Then the channel watch (the study's measurement) or option 4 |
| It stops during a race | Something in the race asks for more than the margin [inference] | As the row above |

PAL (T17702D 50) and JP (T17702M) run the same reader, by the same sheet,
once the US result is in.

## Not measured

- **One session.** Every margin rests on the owner's one US session of four
  races [console]. A locked track, reverse or two-player that needs more
  stops at its load, as today. It does not write into the lease, which sits
  below everything [inference, from the study].
- **PAL and JP** were not mapped. Their margins assume the US layout
  shifted by their pool's start [inference].
- **No host run of the game.** The edit's effect is worked out from the
  program and the rows, not executed [inference].

## Model and effort for each step

| Step | Model and effort |
|---|---|
| The build: source commit, host test, linked check, comparisons | High effort |
| The ZIP and the record | Medium effort |
| The one review of the diff | Medium effort |
| Reading the console result | The strongest model at max effort, if the owner says so; otherwise the session model at max effort. A wrong reading costs a round |
| Fix 5a, if needed | High effort for the build; medium for the ZIP |
| PAL and JP run sheets | Low effort |

Ultracode stays off: each step asks one narrow question.

## Related

- [cdda-speed-devils-fix-study.md](cdda-speed-devils-fix-study.md): the
  study this spec follows.
- [cdda-speed-devils-ram-map-delivery.md](cdda-speed-devils-ram-map-delivery.md):
  the owner's rows and races.
- [cdda-d1-s-delivery.md](cdda-d1-s-delivery.md): fix S, the base reader.
- [pal-60hz-tv-catalog.md](pal-60hz-tv-catalog.md): the TV catalog, the
  pattern for exact-program edits.
- [lease-starves-pool.md](lease-starves-pool.md): how a reader's lease
  starves a game's pool.
