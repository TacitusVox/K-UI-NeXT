<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Speed Devils with CD music On: fix 5b, both channels ask for less (spec)

Status: **spec, 8 December 2026. Built and delivered the same day as the
CD music reader `5aeb3aa09710`
([delivery](cdda-speed-devils-5b-delivery.md)). Run on the console the
same day: races load, but there was no music and the menus' car and track
pictures were garbled ([result](cdda-speed-devils-5b-result.md)).** It
corrects the study's amounts: the
study's 5b would stop the game at boot
([What the reading settles](#what-the-reading-settles-program)).

**Corrections from the result:**
- The reading table below expected music. It should have carried S's lost
  SCI route, which stops the music for good.
- "At most 404 skins" is 407 by this spec's own inputs. At 407 skins the
  cut would leave channel 0 short by 62 bytes. The skin files point to
  195.
- "Only the boot routine takes from it" holds on static paths. Over 150
  indirect calls were not resolved.

Written on the session model at max effort, as the owner asked.

**The owner, 8 December 2026:** "Write the 5b spec [on the session model]
now, along with any other specs for further games down the line that we
will work on next. I'm giving you a few hours to do this but don't waste it
doing thousands of mutation checks...again"

This spec builds on the [fix study](cdda-speed-devils-fix-study.md). Read
that first for the layout, the rows and the names D, Y and H. The other
games are in the [H2 spec](cdda-h2-spec.md).

Tags:
- [program]: the game's machine code, read statically (no game bytes are
  in the repository);
- [code]: this repository;
- [record]: an earlier record;
- [console]: the owner's report or photo;
- [inventory]: file sizes from the disc listings;
- [inference]: a conclusion not read or measured directly.

## In short

- **What changes.** The CD music reader's start-up stage edits Speed
  Devils' program in RAM, before the game starts [code: proposed]:
  - channel 1, the race's block, asks for 9,175,040 bytes instead of
    9,437,184 (256 KiB less), in all three programs;
  - channel 0, the boot block, asks for 417,792 instead of 419,840 (2 KiB
    less), in the US and Japanese programs only.
- **Why not the study's amounts.** Channel 0 holds about 390,000 bytes
  plus 68 for each car skin, all taken at boot. The study counted 157,696
  to 179,168: it missed five pools of 259,280 bytes. At the study's
  288,768, the game's own check refuses the fourth pool at boot [program].
- **Why it works.** The game carves every block from the top of its pool.
  Asking for 258 KiB less moves the race's deepest block 258 KiB higher,
  above the delivered lease, which stays as it is [inference, from the
  study's layout and this reading].
- **The margins are thin** (US):
  - 5,120 to 13,280 bytes between the lease and the race's deepest block
    [console, inference];
  - channel 1: at least 0 bytes left by the map, about 8,400 with the
    blocks as read [console, program, inference];
  - channel 0: at least 142 bytes, with the most car skins the car file
    can hold; about 14,350 with one skin per skin file [program,
    inventory, inference].

  So a race that needs a few KB more than the four the owner played stops
  at its load, as it does today.
- **Where it applies.** Only in the CD music reader, only for the three
  exact programs, and only when every expected value matches. With CD
  music Off, or with any other reader, the game runs unedited.
- **How.** As the TV 60 Hz catalog does
  ([pal-60hz-tv-catalog.md](pal-60hz-tv-catalog.md)): a table of exact
  programs, every expected halfword checked before any write, all or
  nothing. K-UI does not change.
- **The test.** One console session: Speed Devils US, CD music On, the four
  races the owner can play, with each race's car, time of day and
  direction written down.
- **If it fails:** a stop at boot points to the channel 0 edit, and fix 5a
  drops it. A stop at a race load means a margin was short: CD music Off
  stays, and the owner chooses between a measurement and option 4.

## What the reading settles [program]

Read statically on 8 December 2026 in the three programs, with the disc
listings for file sizes. US addresses unless a region is named.

### Channel 0 needs about 390,000 bytes plus the skins, at boot

- **Only the boot routine takes from it.** `8C01DD60` takes channel 0's
  block (`8C01DD8A`) and makes it the current channel (`8C01DD92`), once
  per power-on. No later code makes channel 0 current again, and nothing
  resets or frees it.
- **Its fixed pieces come to 334,720 bytes:**

| Piece | Bytes |
|---|---:|
| `8C0173A0`: two buffers of 32 KiB | 65,536 |
| `8C05B140` | 4,104 |
| `8C05C200`, five pools from `8C0567C0`: 200, 500, 700, 700 and 300 entries of 108 bytes, plus 16 bytes each | 259,280 |
| `8C056B00` | 5,280 |
| `8C042182` | 520 |
| **Fixed pieces** | **334,720** |

- **Then pieces sized by files:**
  - the dictionaries: about 54,933 bytes in English;
  - the camera file: at most 480;
  - 68 bytes for each car skin in the car file `MERGEDCARSINFO.BIN`.
- **The skins** [program, inventory]:
  - 12 cars (`8C020E54`). The car file is 22,408 bytes in all three
    regions: the 12 cars' files, joined.
  - Each car takes 1,460 fixed bytes, and each skin at least 12 more. So
    there are at most 404 skins, 27,472 bytes of channel 0.
  - With one skin for each of the 195 skin files (`.SKN`), they take about
    13,260 [inference].
- **The study's 5b stops at boot.** Its 288,768 is 45,952 bytes short of
  the fixed pieces alone. The game's own fit check refuses the fourth pool
  (75,600 bytes, at `8C05C22A`). That pool's pointer becomes 0, and a
  crash is likely [inference]. The study's 157,696 to 179,168 left the
  five pools out.
- **What channel 0 can spare** [program, inventory]:

| | US | JP | PAL, French console |
|---|---:|---:|---:|
| With the most skins the car file allows | 2,190 | 2,110 | none |
| With 195 skins [inference] | about 16,400 | about 16,300 | about 12,100 |

### Channel 1's scratch lies inside what the map saw

- **The rule.** The scratch routine `8C01E3C0` serves channel 1 only in
  the race states 7 and 8. It does not move the cursor and does not clear.
  Its fit check (`8C01E404`) is strict: the size must be greater than the
  bytes used plus the request.
- **The requests:**
  - `LOADING.BIN`, 1 MiB, at used 0, at race start (`8C060192`) and race
    end (`8C06024E`);
  - one of `sh2Day`, `sh2Night` or `sh2Dusk` (`8C018224`), read whole;
  - each sound-bank file (`8C0AED0A`), read whole;
  - two sort scratches, `8C047A72` and `8C047D14`: 32 and 40 bytes for
    each of n entries, for the first 14 objects of a table that comes from
    the race's track file. They are skipped above n = 1,800, so they ask
    for at most 57,600 and 72,000. Only some of their bytes are written.
- **The sort scratches come early.** They run in the race load
  (`8C054D44`, at `8C054F4E`). After them, the load takes at least 144,000
  bytes of cleared pieces from channel 1 (`8C060F40`, called at
  `8C060AD4` on every load). So each sort scratch ends below pieces that
  the map saw written.
- **So every channel 1 request of the four races lies inside what the map
  saw written** [program, console]. Pieces are cleared and files are read
  whole. Channel 1 can ask for less by up to its unused top: at least
  262,144 + (41,920 − Y) bytes.

### The texture buffer cannot be smaller

- **It is the race's deepest block.** It is 128 KiB, cleared when taken
  (`8C01E4FA`), and given back after each file. After the last texture,
  the traced game code takes only a 360-byte record from the pool, which
  should land in the buffer's place [program, inference].
- **It holds one texture at a time.** A page texture is read as exactly
  `0x20000` bytes (`8C015AA6`). A shorter read would misalign the file.
- **So it stays at 128 KiB.** It could be smaller only if no race file
  held a page texture, and the textures inside the race files could not be
  checked [program].

### The two words

- **Read only by the allocator.** Each word is loaded twice, both times in
  the allocator `8C01E0C0` (`8C01E11E` and `8C01E124`; `8C01E12A` and
  `8C01E132`). No other load, no store, and no pointer to either word.
  Each value occurs once in the program.
- **The stored size** is read only by the fit checks (`8C01E26C`,
  `8C01E306`, `8C01E404`) and by `8C01E594`, which nothing calls.
- **No checksum** of the program was seen. It was not searched for
  exhaustively.
- **When they are read.** Both words are in the allocator's literal pool,
  in the loaded file. Channel 0's is read once, at boot. Channel 1's is
  read at every race start (`8C0209D2`), because race end gives channel 1
  back.

### PAL and JP

- **The same code.** The memory manager differs only in its address
  literals (PAL +`0x1A0`, JP −`0x20`), with the same values. The fixed
  pieces, the scratch code, and the car and camera files are the same.
- **Dictionaries:** JP 55,013 bytes; PAL 54,933 (English) to 59,258
  (French), by the console's language.
- **PAL's boot routine** (`8C01DE6A`) takes a 16 KiB buffer after channel
  0 and frees it. Channel 0's place and size are unchanged.
- **Neither was mapped on the console.**

## What the edit does

The edit runs only when all of these hold:
- the reader is the CD music reader built with the new switch;
- the game matches an entry exactly: IP.BIN product, version and area, the
  executable's size and its CRC-32, which the stage already works out while
  it loads the executable (`boot_crc`, `src/loader/retail_stage.c`) [code];
- every expected halfword matches.

Then the stage writes the entry's halfwords into the program in RAM, where
the VGA and TV catalogs write theirs (`kui_native_vga_handoff`,
`src/loader/native_game_vga_stage.inc`). That is after the exact
executable restoration and before the cache publication [code]. Nothing
stays running and no file changes.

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

**Fix 5b's edits** (halfwords, little-endian):

| Program | File offset | Address | Expected | New | Gives |
|---|---|---|---|---|---|
| US | `0x00E198` | `8C01E198` | `6800` | `6000` | channel 0: `0x00066000`, 417,792 |
| US | `0x00E19E` | `8C01E19E` | `0090` | `008C` | channel 1: `0x008C0000`, 9,175,040 |
| PAL | `0x00E33E` | `8C01E33E` | `0090` | `008C` | channel 1, as US |
| JP | `0x00E178` | `8C01E178` | `6800` | `6000` | channel 0, as US |
| JP | `0x00E17E` | `8C01E17E` | `0090` | `008C` | channel 1, as US |

PAL keeps its channel 0: on a French console, the reading proves no spare.

**Fix 5a**, the fallback if 5b stops at boot: the three channel 1 edits
alone. It is the study's 5a.

## Room it leaves [console, inference]

From the study's layout, the owner's rows and the reading above.

**US addresses:**

| | No lease, unedited | Lease, fix 5b | Lease, fix 5a |
|---|---|---|---|
| Channel 0 block starts | `8CF997E0` | `8CF99FE0` | `8CF997E0` |
| Channel 1 block starts | `8C3AA3A0` − Y | `8C3EABA0` − Y | `8C3EA3A0` − Y |
| The race's deepest block starts | in `8C37E000`–`8C37FFE0` | in `8C3BE800`–`8C3C07E0` | in `8C3BE000`–`8C3BFFE0` |

**Margins:**

| | US | PAL | JP |
|---|---|---|---|
| Least cut the rows need at the bottom | 259,072 | 259,616 | 259,264 |
| Fix 5b's cut | 264,192 | 262,144 | 264,192 |
| Room above the lease, fix 5b | 5,120 to 13,280 | 2,528 to 10,688 | 4,928 to 13,088 |
| Room above the lease, fix 5a | 3,072 to 11,232 | 2,528 to 10,688 | 2,880 to 11,040 |
| Channel 1 left unused | 41,920 − Y | as US | as US |
| Channel 0 left, with the most skins | 142 | not cut | 62 |
| Channel 0 left, with 195 skins [inference] | about 14,350 | not cut | about 14,250 |

- **Room above the lease.** The low figure takes D at the bottom of its
  page, the high one at the top.
- **Channel 1.** The rows bound Y at 41,920, so at least 0 is left. With Y
  as read, about 33,500, about 8,400 is left [program, inference].
- **PAL and JP** assume the US layout, shifted by their pool's start
  ([study](cdda-speed-devils-fix-study.md#pal-and-jp)).

## Other splits

| Split | Edits | Room above the lease (US) | Channel 1 left | Channel 0 left (US) | Why not chosen |
|---|---|---|---|---|---|
| The study's 5b | Channel 0 −128 KiB, channel 1 −160 KiB | – | – | Refused at boot | It stops at boot |
| A 16 KiB split | Channel 1 −260 KiB (`0x008BF000`), channel 0 −9 KiB (`0x00064400`) | 16,384 to 24,544 | 37,824 − Y: about 4,300, nothing if Y is above 37,824 | About 7,100 with 195 skins; PAL French about 2,860 | It rests on the skin count and Y, and neither is proven. It needs the measurement below first |
| 16 KiB, the extra all from channel 0 | Channel 1 −256 KiB, channel 0 −13 KiB | 16,384 to 24,544 | 41,920 − Y | About 3,100 with 195 skins | PAL French would be short by about 1,235 with 195 skins |
| A smaller texture buffer | The buffer's literals | – | – | – | A page texture needs all 128 KiB |

**A measurement would settle the 16 KiB split** [inference]. This is the
study's channel watch, run with CD music Off. For each region it would
record:
1. channel 0's used word after boot (US `8C14EF28`, PAL `8C14F148` on a
   French console, JP `8C14EFA8`);
2. channel 1's highest written byte over the hardest races. The used word
   (US `8C14EF38`) is not enough: a scratch can end above the cursor;
3. optionally, the deepest block's address, which narrows the 250,912 to
   259,072 shortfall.

It is not requested here. It would cost a spec, a build, a package and a
console session of about 30 minutes; the resident has no spare room, so
other rows would go [record].

## The build (when the owner says so)

**Source**, in one source commit:
- **The table,** `include/kui/game_memory_fit_catalog.inc`, with the three
  entries and their edits above. It uses the VGA catalog's profile and
  edit structures and their rules: exact match, every expected halfword
  checked before any write, all or nothing (`include/kui/game_vga.h`).
- **Identification,** `include/kui/game_memory_fit.h`:
  - the TV catalog's candidate test (product, version, area, bytes,
    CRC-32), without its cable and region conditions
    (`kui_game_tv60_candidate`, `include/kui/game_tv60.h`);
  - every expected halfword, read in the loaded copy;
  - called beside `native_tv60_identify` (`src/loader/retail_stage.c`).
- **Application,** in `kui_native_vga_handoff`, beside the TV catalog's,
  by `kui_game_vga_apply_profile` with no SHA-256 and no spans, as
  `kui_game_tv60_apply` does. It writes nothing unless every check passes.
- **The switch:** `TOY_MEMORY_FIT ?= 0` in
  `Makefile.vmu-native-toy-suite`, as `TOY_TV60` is done, entered in the
  configuration record. This build sets it for the CD music reader only.
- **A host test,** `tests/test_game_memory_fit.py`. See the checks.

**The line**, shown at identification with the reader's other lines, only
for a matching program:
- every check passes: `MEMORY FIT: <product>`, for example
  `MEMORY FIT: T17702N`;
- matched, but an expected halfword differs:
  `MEMORY FIT: NOT APPLIED - <product>`. That is 36 characters at most;
  the screen takes 50.

The handoff checks everything again. A failure there writes nothing and
shows nothing, since the game has the screen by then.

**Base.** The CD music reader the owner keeps, with its recipe plus
`TOY_MEMORY_FIT=1`. Today that is `8e900dc4b1a8`, which is fix S
([record](cdda-d1-s-delivery.md)). If H1 is built first, its reader is the
base ([H2 spec, section 1](cdda-h2-spec.md#1-h1-readiness)). Merge current
Main first, by the VGA rule in AGENTS.md. The other readers keep their
delivered bytes. K-UI does not change: the installed `945f4e0a836c`
already sends Speed Devils to the CD music reader.

**Checks**, these and no more. No mutation testing, by the owner's word of
8 December:
1. **The host test,** against the three original programs (the owner's
   uploads, never committed; hashes as above):
   - each program matches only its own entry;
   - after the edits, exactly the listed halfwords differ. The words read
     417,792 and 9,175,040 for US and JP, and 419,840 and 9,175,040 for
     PAL;
   - one wrong expected value leaves the program unchanged;
   - a program with another product, version, area, size or CRC is left
     unchanged.
2. **VGA,** by the standing rule: `make test-game-vga` and
   `tools/check_native_test_vga.py`.
3. **The linked check** of the new reader:
   - the table is in the stage;
   - the edits are applied in the VGA handoff before the cache
     publication;
   - the edited halfwords lie outside every site the reader records or
     checks in the game (its hook witnesses and restart rows);
   - `tests/test_stage_tv60.py --build` and
     `tests/test_stage_hook_putback.py --build` still pass;
   - the stage's memory end stays below its limit.
4. **The base recipe** without the switch, rebuilt, gives the base
   reader's exact bytes.
5. **The reader-inputs record** (`config/distribution.json`), with
   `tests/test_stage_distribution.py`.
6. **K-UI:** `python3 tools/check_gui_lines.py --installed-has 618a538c`,
   as S's round did.
7. **One independent review** of the diff, at medium effort.

**Delivery:** a module-only manual-copy ZIP, stamped in America/Chicago
time with the reader's build:
`KUI-CD-Music-Memory-Fit-<date>-<time>-CST-<build>.zip`. It holds:
- `KUI/apps/games/retail-native-cdda.kui`, the new reader;
- `CONTROL/KUI/apps/games/retail-native-cdda.kui`, the base reader's exact
  bytes, to put back;
- `INVENTORY.json`, `SHA256SUMS.txt` and the README with the run sheet
  below.

Evidence goes in `docs/evidence/cdda-speed-devils-5b/`: the build script,
the check outputs and the package's inventory. No game data.

## The console test

It answers one question: **with the delivered lease, does a Speed Devils
race fit once the race's block asks for 256 KiB less and the boot block 2
KiB less?**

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
| It stops before any race (intro or menus) | Not expected. The channel 0 edit is the only change before a race [inference] | Fix 5a: the table without its channel 0 edits, a new round |
| It stops as a race loads | A margin was short for that race's car, time of day or direction: the room above the lease, or channel 1 [inference] | CD music Off stays. The owner chooses: the measurement, or option 4 |
| It stops during a race | Something in the race asks for more than the margins [inference] | As the row above |

PAL (T17702D 50) and JP (T17702M) run the same reader, by the same sheet,
once the US result is in.

## Not measured

Left unmeasured, by the owner's rule on usage:
- **One session.** Every console margin rests on the owner's one US
  session of four races.
  - Its cars, times of day and directions were not written down.
  - The other tracks are locked on the owner's save.
  - Reverse and two-player were not played.
- **Y** is read (about 33,500), not measured. The rows bound it at 41,920.
- **The skin count** is bounded at 404 by the car file's size. The 195 is
  an inference from the skin files.
- **Allocations not traced:** those inside the game's libraries, those
  made through function pointers, and those of the race itself (state 4).
- **The race files' textures** were not available. They would only matter
  for a smaller texture buffer, which this spec does not propose.
- **PAL and JP** were not mapped. Their margins assume the US layout,
  shifted by their pool's start.
- **No host run of the game.** The edit's effect is worked out from the
  program and the rows, not executed.
- **The checksum search** was not exhaustive.
- **No independent review** of this spec. Two facts the split rests on
  were read again in the disassembly, and match:
  - the five pools: `8C0567C0` calls `8C05C200` with 200, 500, 700, 700
    and 300 entries, and `8C05C200` takes 16 bytes, then 108 for each
    entry;
  - the race load's pieces in `8C060F40`: `0x17700` and `0xBB80`.

## Model and effort for each step

| Step | Model and effort |
|---|---|
| The build: source commit, host test, linked check, comparisons | High effort |
| The ZIP and the record | Medium effort |
| The one review of the diff | Medium effort |
| Reading the console result | The session model at max effort. The strongest model only with the owner's go-ahead for that step, since it uses the owner's strongest-model usage. A wrong reading costs a round |
| Fix 5a, if needed | High effort for the table change; medium for the ZIP |
| The measurement, only if the owner asks | Its spec at max effort, on the strongest model only with the owner's go-ahead; the build at high effort; the package at medium |
| PAL and JP run sheets | Low effort |

Ultracode stays off: each step asks one narrow question.

## Related

- [cdda-speed-devils-fix-study.md](cdda-speed-devils-fix-study.md): the
  study this spec corrects and follows.
- [cdda-speed-devils-ram-map-delivery.md](cdda-speed-devils-ram-map-delivery.md):
  the owner's rows and races.
- [cdda-d1-s-delivery.md](cdda-d1-s-delivery.md): fix S, the base reader.
- [cdda-h2-spec.md](cdda-h2-spec.md): H1's readiness and fix H2, the other
  games in this line.
- [pal-60hz-tv-catalog.md](pal-60hz-tv-catalog.md): the TV catalog, the
  pattern for exact-program edits.
- [lease-starves-pool.md](lease-starves-pool.md): how a reader's lease
  starves a game's pool.
