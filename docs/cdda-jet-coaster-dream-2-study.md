<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: Jet Coaster Dream 2 (Japan), no picture: study and spec

Written 24 December 2026 (CST). Paper work: nothing was built and no
source changed.

Tags: [code] read in this repository at `d6d839b8`; [program] read in the
owner's program; [host] a host run
([evidence](evidence/cdda-jet-coaster-dream-2-study/README.md)); [console]
the owner's runs; [record] an earlier document; [inference]; [estimate].

**Second reader, 25 December 2026 (UTC).** The cause, the fix and the
recommendation stand. Nothing was found that would stop the disc at its
first launch.

- **Checked:** every script was run again and gave the same output. Read
  again in the program, without the page's scripts: the three requests and
  the one load of the number, the missing test for 0, everything that can
  ask the pool for memory, and the code that shows the first picture. The
  library's code that fills the vertex table was run on made-up lists
  (section 5). The console counts were read again from the reports. The
  spec's places, files and tools were checked on this thread's line as it is
  now (`691b5806`).
- **Corrected:** the build starts from this thread's line, not from `main`,
  which lacks reader Y and Cleopatra Fortune's reader (8.1). The row's own
  test needs one more change, or it stops on the owner's program (8.2). Two
  tests refuse a reader file with the rows of two discs, and a third place
  can shorten a program's size (section 8). Two more file names are taken
  (8.4). Section 5's script had two gaps; they are closed. The patch's
  comment gave a wrong size. Section 6 read too much into the short run of
  12 December.
- **Added:** one more reason not to launch the disc with today's readers
  (section 2), and a run of the base reader beside the same sound driver
  (section 6).

## In short

- **What is wrong:** when it starts, the game asks for two very large
  blocks of memory. Beside the CD music reader the second one no longer
  fits. It is 16,736 bytes short, about 0.2% of what it asks for.
- **Why the screen stays black:** that second block holds the game's
  drawing lists. The game does not notice that it got nothing. It puts its
  lists at an address that is not memory, so nothing is drawn.
- **Why the rest worked:** music, sound and the controller do not use that
  block.
- **It is the reader, not the TV cable and not the game.** The game's own
  start-up code, run on the PC, gives exactly this result with the reader's
  memory taken away, and a good result without it.
- **The fix is one number.** The reader changes it in the game's memory
  before the game starts, so that the first block is 320 KiB smaller. The
  game's 3D library cannot use the part that goes. The drawing lists then
  fit, and the game has more memory left over than it has with no K-UI.
- **Cost:** one reader file for this disc and one line in K-UI. Both reuse
  parts that have already run on your console.
- **Next step:** build it. No launch is needed first. Until then it should play
  only with CD music Off. K-UI still offers it with CD music On, but do not
  launch it that way with today's readers. The screen stays black, and the
  game writes its lists to addresses that belong to the console itself.
- **Console:** one launch, no control.
- **Odds:** about 0.85 that it shows its picture and plays its music at that
  launch [estimate].

## 1. The disc, and its older relative

| | Jet Coaster Dream 2 | Jet Coaster Dream |
|---|---|---|
| Product | `T41201M` V1.003, area J | `T40902M` V1.001, area J |
| `1ST_READ.BIN` | 2,162,400 bytes, CRC-32 `9CAE595A`, SHA-256 `461e34e7…22ad` | 1,035,136 bytes, CRC-32 `8075A988`, SHA-256 `704d6277…9f65` |
| Tracks | 46, of them 43 audio | 17, of them 14 audio |
| Map slots on the owner's card: tracks plus pieces | 93 of 160 (46 and 47, 12 December) | 34 of 160 (17 and 17, 24 December) |
| Its memory pool | `8C4C07A0`-`8D000000`, 11,794,528 bytes | `8C3232C0`-`8D000000`, 13,487,424 bytes |
| Console | Music and controller, no picture (12 December) | Picture and music, "no issues whatsoever" (23 December) |
| K-UI today, CD music On | READY, first and repeat launch [host] | The same |

The two share one engine. They make the same requests with the same three
numbers [program: `facts.txt`].

## 2. Why there is no picture

### What the game asks for

At start-up (`8C0100E4`) both games ask their pool for three blocks, in
this order [program]:

| # | For | Bytes | Where the number is |
|---|---|---:|---|
| 1 | The 3D library's vertex table | 3,840,000 (0x3A9800) | `8C01022C` |
| 2 | The vertex buffer: two drawing lists for each of two frames | 7,680,352 (0x753160) | 4 x (2 x 0xEA600) + 0x160, from `8C010238` |
| 3 | A small block | 1,024 | - |

Before that, the reader has taken its lease from the bottom of the same
pool: 290,848 bytes with its header [code].

| | Block 1 | Block 2 | Left after all three |
|---|---|---|---:|
| Jet Coaster Dream 2, no reader | fits | fits | 273,056 |
| **Jet Coaster Dream 2, with the reader** | fits | **refused, 16,736 bytes short** | - |
| Jet Coaster Dream 2, with the reader and the fix | fits | fits | 309,888 |
| Jet Coaster Dream, with the reader | fits | fits | 1,675,104 |

That is the whole difference between the two games: the newer one's program
and data are bigger, so its pool is 1,692,896 bytes smaller.

### Shown by the game's own code

The start-up model runs the game's code and the game's own allocator
[host: `model.txt`]:

| Run | Block 1 | Block 2 | The library's drawing lists: buffer, second frame |
|---|---|---|---|
| No reader | `8CC56800` | `8C503680` | `AC503680`, `AC8ACF00` |
| With the lease | `8CC56800` | **`00000000`** | **`20000000`, `203A9880`** |
| With the lease and the fix | `8CCA6800` | `8C553680` | `AC553680`, `AC8FCF00` |

- The library sets one bit (20000000) in the address the allocator returns
  and keeps it (`8C1A7BF2`-`8C1A7BFC`). It does not test for 0 [program].
- With 0, that gives `20000000`: the console's own addresses, not RAM. Every
  scene is written there (`8C1CB800`), one frame from `00000000` on and the
  other from `003A9880` on. The graphics chip is sent its lists from there
  by DMA (`8C1F9650`-`8C1F96AA`) [program]. What arrives is not the scene
  [inference].
- The library takes `00000000`-`00753160` for its buffer. The boot ROM, the
  console's settings memory (`00200000`) and hardware registers (`005F6800`
  on) lie in it. The 21 seconds of 12 December did no harm that anyone saw.
  How far a busier scene would write is not known. That is one more reason
  not to launch the disc with CD music On before the fix [inference].
- The library keeps the screen blank from its start until the first
  finished frame is shown (`8C1FC450`) [program]. With no finished frame it
  stays blank [inference].
- The main loop, the sound and the controller go on: 1,259 controller reads
  in 21.0 seconds of music, 59.9 a second, and no error [console,
  12 December].

This is the case the [lease note](lease-starves-pool.md) calls "all at
once", in a large pool, as in CART Flag to Flag. K-UI's rule looks at the
pool's size only, so it cannot see it.

The silent run of 28 November (Test 89) had a lease of the same size
[code: `d4d5871818df`]. Its screen must have been black too [inference]; no
one noted it.

## 3. What was looked at and is not the cause

| Suspect | Finding |
|---|---|
| The TV cable, the video mode | Both games choose the same way: a TV cable (value 3) gets mode 0x38, 640 x 480 at 60 Hz; a VGA box (0) gets 0x31. Nothing changes the mode later [program]. Jet Coaster Dream shows its picture on the same cable [console]. Neither game has a mode for an RGB cable (2) |
| The VGA and TV 60 Hz tables | No row names either game, nor do the low-area and memory-fit tables [code] |
| The row that moves two sound channels | It changes one call of the sound set-up, at `8C026860` [code]. Coaster Works (US) has the same row and driver and shows its picture [console] |
| The reader's interrupts and hardware writes | The same as with Jet Coaster Dream, which shows its picture [console]. While a game runs the reader only reads the video registers; it draws only its own start-up and stop pages [code] |
| The game's own dimmer | It dims the picture after 18,000 frames without a button, five minutes [program]. The run was 21 seconds |
| The game itself, or this copy | With no lease its start-up gets all its memory [host] |

## 4. The card overruns belong to the same cause, most likely

An overrun is a byte from the card that arrives before the processor has
taken the one before it. The reader then mends or reads again the block.

| Game, date, reader | Music | Overruns | A second |
|---|---:|---:|---:|
| **Jet Coaster Dream 2**, 12 December, `87b0cf7e4123` | 21.0 s | 3,126 | **149** |
| Coaster Works (US), the same day and reader, same sound driver | 66.0 s | 153 | 2.3 |
| Jet Coaster Dream, 23 December, `0c3dccf39d6a` | 63.9 s | 102 | 1.6 |
| Jet Coaster Dream, 24 December, `5feb45896865` | 31.9 s | 55 | 1.7 |

These are the owner's reports [console], read with
`tools/toy_cdda_report.py`.

- The boot ROM's area is far slower than RAM. When the game's drawing data
  is written there, or the DMA reads it from there, the processor can be
  held for longer than one byte takes to arrive [inference].
- **No launch is spent on this.** The run with the fix answers it: the same
  count in `STREAM.TXT` should fall to a few a second.

## 5. How much of the first block the game can use

The fix is safe if the library never touches the part that goes. The new
script follows the uses of the table's address through the library's code,
as Yamazaki's did [host: `vertex-table.txt`]. It left two gaps: one jump
(`8C1B0B3C`), and 34 drawing routines outside its range
(`8C20A314`-`8C211988`). The second reader closed both.

| Kind of model | Bytes an entry | Highest place it can reach |
|---|---:|---|
| Basic models | 16 | 960,000 bytes: the library refuses a model with more points than the count, 60,000 (`8C1AACAC`) |
| Chunk models, drawing | 64 at most | 0x200000 bytes: a point's number is a signed halfword, so 32,767 at most |
| Chunk models, filling the table (`8C1B1060`, 19 routines) | 64 | Entry 54,610: the start is a signed halfword, and the longest list the format can hold has 21,844 points |
| The library's two shorter forms, filling (`8C1C93D6`, `8C1B0AA4`) | 32, 16 | 0x1FFFE0 and 0x100000 bytes [host: `walk-lists.txt`] |
| The 34 routines that draw from the 32-byte form | 32 | 0x100000 bytes: the number is a signed halfword here too [program] |

- **The shorter table holds 54,880 entries of 64 bytes.** So even the
  longest list at the last possible start stays inside it. Nothing past
  entry 32,767 can be drawn in any case.
- **This was also run, not only read.** The library's own three fill
  routines ran on the PC with made-up lists: every list type, the last
  start, the longest list. They reach 0x3554C0 bytes into the table at most.
  The shorter table holds 0x359800 [host: `walk-lists.txt`].
- The library keeps the table's address in one word (`8C483498`) and the
  count in the next. No code reaches either in another way, and no code
  works out where the table ends [program].
- The game keeps its own copy (`8C2595D8`). It uses it only to give the
  block back when the player leaves the game (`8C010B8A`) [program].
- The count stays 60,000. It is a separate number (`8C010248`), used for
  the one comparison above.
- The table's first 20 KB double as the buffer for texture files
  (`8C1A8EFC`). That does not change.
- *Not proved:* a model with a negative point number would reach below the
  table. It would already break the game with no reader. The disc's models
  were not read.

## 6. What could stop it next

On 12 December the start-up, the disc reads, the sound driver, the music
and the controller all ran beside the reader. But that was 21 seconds
without a picture. What comes after the first screens is still new for this
disc: building, riding, and the disc reads that go with them. Its older
relative has the same engine and played without a fault [console].

| Risk | What is known |
|---|---|
| Later memory requests | Small ones only, 20,032 bytes together, and a screenshot routine that nothing calls [program: `facts.txt`]. With the fix the game has 36,832 bytes more to spare than with no reader [host] |
| Blocks at new addresses | All three blocks sit 0x50000 higher. The game could read memory it never wrote. Not seen in the code read; the run settles it |
| Two kinds of row in one program | It is the first program with a memory row and a sound-channel row. Both are found on the unchanged program and applied one after the other. Tried on the real file with the reader's own code: both take, nothing else changes [host: `fit_row.txt`]. The same step, with the same size check, put the sound-channel row into this program on 12 December [code, console] |
| Second start of the heap or the sound driver | None [program] |
| Leaving the game | A+B+X+Y+Start goes to the console's menu through the shut-down K-UI checked (`8C010B66`) [program, host]. Not run beside this reader |
| The copy on the card | 93 slots of 160 on 12 December [console]. A new copy could lie in 67 more pieces and still fit [code]; beyond that K-UI refuses with its slot message |
| The new SD driver | The base reader itself, `1897440c59f4`, ran on 24 December with UEFA Dream Soccer (E). That game has the same sound driver (2.00.09), and the music has the same channels there, 62 and 63: 13.9 s of music, no gap. Jet Coaster Dream ran with the two readers before it. None of them has run with this disc [console] |

## 7. Options

| Option | What it takes | Verdict |
|---|---|---|
| **A. A smaller vertex table** | One halfword in a reader file for this disc; one K-UI row; one launch | **Recommended.** The library cannot use what goes |
| B. A smaller vertex buffer | One halfword too (`8C010238`) | No. It takes room from every frame's drawing lists, and how full they get is not in the program |
| C. The 0x37000 lease, as for CART | The game stays as it is and all three blocks fit, 47,744 bytes left [host]. But that reader and K-UI accept only the programs on its list, so both change, and it holds less read-ahead: 232 blocks, not 360 [code] | The fallback |
| D. A home for the reader outside the pool, as in round B1 | A free place in this game's memory, from a map run | No. Dearer, and not yet proved on a console |
| E. A launch with CD music Off first | One launch | No. The launch of A answers the same question and can end the matter. E becomes useful only if A stays black |
| F. The row in the everyday reader | It changes an accepted reader for every game | Not now. The row can move there the next time that reader is rebuilt for its own reasons |

## 8. Build spec

One reader change, one K-UI change. The form is Yamazaki's
(`0849b06e`, `091554d0`, `56dcaa41`, `805766aa`), without the long map.

**Shared build:** any disc whose fix is a memory row can share this reader
file. Each row is found by its program's full identity, so rows do not meet
[code]. The recipe then turns on each disc's switch, and K-UI gets one row
for each. Two things below then change: the file's letter, and the two
Python tests of 8.2. Each takes one disc's option at a time today.
`test_stage_memory_fit.py` also refuses two options and compares the whole
table of rows. Both must learn to take several [code]. Stunt GP's study, not
finished when this was written, also leans to a memory row. Do not put this
row in reader Y or the everyday reader: their bytes are delivered.

**One trap for the other discs in it:** when K-UI's launch record covers
only the first part of a program, the reader shows the row's line but does
not apply the row. It then works with the shorter size
(`vmu_native_passive_stage.inc:352`, `:367`), and the row wants the whole
one (`game_vga.h:206`) [code]. The same happens when the reader's own check
finds that the end of a program is not part of it
(`vmu_native_heap_probe_stage.c:1277`) [code]. Neither touches this disc.
Its record covers the whole file [host: `launch-answers.txt`], and so does
the reader's own check [host: run once by the second reader, no script
kept].

### 8.1 Base

- **Both start from this thread's line**, `claude/hopeful-franklin-iw92h9`,
  at `691b5806` or later. Not from `main`: at `5bd21d3b` it has no B1
  reader, no reader Y, no Cleopatra Fortune reader, and none of their routes
  in K-UI [code]. Fetch both first and see what has moved.
- **Reader:** the everyday CD music reader's recipe, `1897440c59f4`
  (`docs/evidence/cdda-run-fix/recipes/standard` with the `build.sh`
  beside it).
- **K-UI:** the last one built from this line is `805766aa1783`. Cleopatra
  Fortune's K-UI changes have been merged since, and no K-UI was built with
  them yet.

### 8.2 Commit 1, reader: the switch and the row

[`fit-row.patch`](evidence/cdda-jet-coaster-dream-2-study/fit-row.patch) is
the prototype for the first two files. It applies at `8f2bfe5d` and, with
moved lines, at `691b5806`. The row does the same at both [host].

- `Makefile.vmu-native-toy-suite`: `TOY_COASTER2_FIT ?= 0`, 0 or 1. With 1
  it needs `TOY_MEMORY_FIT=1`, which the common line sets. It gives
  `-DKUI_NATIVE_COASTER2_FIT=1` to `$(STAGE_OBJ)` only, and it is written
  to the build's record of switches.
- `include/kui/game_memory_fit_catalog.inc`: one row under that macro.

| Product, version, area | Size, CRC-32 | File offset | Before | After |
|---|---|---|---|---|
| `T41201M` V1.003 J | 2,162,400 `9CAE595A` | 0x00022E | `003A` | `0035` |

- That is the high half of the number at `8C01022C`, which one instruction
  loads (`8C010138`). 0x3A9800 becomes 0x359800. One byte of the program
  changes. The closest place the launch record names is the lease's call,
  `8C02E3CC`, 123,294 bytes away.
- Tests:
  - `tests/test_game_memory_fit.c`: one `spec` entry (number at 0x00022C,
    0x3A9800 to 0x359800), **and a case for it in `check_entry`**: 327,680
    bytes less, one byte changed. Today that function knows two cases,
    Yamazaki's (262,144 and one byte) and Space Race's (290,880 and three
    bytes). With the entry alone it stops on the owner's program; with both
    it passes [host: tried both ways in a scratch copy];
  - `tests/test_game_memory_fit.py`: `--coaster2`;
  - `tests/test_stage_memory_fit.py`: `--coaster2`, the row under the
    symbol `_kui_memory_fit_jet_coaster_dream_2_jp`, and its rule that the
    switch and the option go together;
  - the line in `Makefile`'s `test-native-viva-stack`.

### 8.3 Commit 2, the recipe

A new evidence folder with `build.sh` as in `cdda-yamazaki-build`, and a
recipe: the everyday line plus `TOY_COASTER2_FIT=1`. This commit's id is the
reader's build label. Build it twice in new empty folders and compare.

### 8.4 Commit 3, K-UI: the route

In `src/apps/games_cdda_trials.inc`:

- one `cdda_trial_reader` with the file's name, label, size and CRC-32. Its
  letter is the next free one: c, d, f to j, l, m, s, v, y, b1, cart, exp
  and pd202 are taken;
- one row: `T41201M`, `V1.003`, `J`, 2,162,400, `0x9cae595a`, SHA-256
  `461e34e7ce83593ce85c9fb050b23f5ea5572b5aa6c35cf0ff3a499ea9b322ad`.

Then the reader-inputs hash in `config/distribution.json`, in its own
commit, once check 1 has passed.

**Not changed:** the lease, the worker, the port-split row, the count at
`8C010248`, the vertex buffer, every other row and reader, menus, startup,
the updater. Jet Coaster Dream keeps the everyday reader.

### 8.5 Host checks

1. Every accepted and delivered reader rebuilds to its bytes: the 30 of
   Yamazaki's check, reader Y, Cleopatra Fortune's, and any reader made
   since. No Windows CE recipe reads a changed file (`wince_inputs.py`).
2. The new reader against the everyday recipe with the same label: the five
   resident parts are equal. Only the start-up stage differs, and the entry
   file that holds it. Yamazaki's row made it 64 bytes longer.
3. The row: the two tests on the owner's program, and each row refuses the
   other programs. `tests/test_stage_port_split.py` on the build, since this
   program needs both rows. `fit_row.c` built against the tree's own header,
   without the patch.
4. `model.sh`: the same text as `model.txt`.
5. The 426 programs through K-UI's launch check, before and after: only this
   game's line differs, and only by its reader file.
6. K-UI's launch path with the packaged file (`trial_routes.py`): the game
   takes the new file; a wrong or missing file is refused with its text; Jet
   Coaster Dream takes the everyday reader.
7. VGA: `make test-game-vga` and `tools/check_native_test_vga.py`. Stage size
   and stack as for reader Y (`stage_stack.py`).
8. K-UI: `python3 tools/check_gui_lines.py` first;
   `tools/stage_distribution.py --verify-gui`; the launch tests; `boot.kui`
   equals `runtime.kui`.

**One independent read** of the three commits, before the K-UI is built. It
should read the row, the one load of the number and section 5 on the program
itself. Then one round of fixes if it finds any.

### 8.6 The console run

One ZIP by manual copy with `boot.kui`, `runtime.kui` and the reader file. It
can share a ZIP with other discs.

- **First:** the Diagnostics page's first line shows the K-UI build the
  ZIP's README names.
- **One launch:** Jet Coaster Dream 2 (J, `T41201M`, CRC-32 `9CAE595A`). CD
  music On, Background loading New (X), RAM patches Off, Virtual VMU Off.
- **No control.** The change reaches one named disc, and checks 1 and 5 cover
  every other one. That is the owner's rule of 13 December.
- **Do:** look for the picture from the loading screen on. Then play for a
  few minutes: build something, ride it once, and hear at least two pieces
  of music. Do not press A+B+X+Y+Start: it leaves the game.
- The reader's start-up page shows two lines with `T41201M`: `MEMORY FIT` and
  `CD MUSIC PORTS`. No need to film them.
- **Bring back:** `launch-timing.txt` first, `STREAM.TXT`, a photo of the
  report's page 2/2, and one line on what was seen. No video. The overrun
  count is in `STREAM.TXT`; the photo adds the card counts of the game's own
  reads.

| What the owner sees | What it means | Next |
|---|---|---|
| Picture and music | The fix holds | Accept the disc |
| Picture and music, but still far more than a few overruns a second | The overruns have another cause | Accept the disc. The count goes to the shelved study of slow games |
| Picture, no music or broken music | A second cause, in the music | A diagnosis from `STREAM.TXT` |
| Black again, with the `MEMORY FIT: T41201M` line | The diagnosis is not complete | Stop building. One launch with CD music Off on the same cable: a picture there points at the reader, none points at the game or this copy |
| Black again, without that line, or it says `NOT APPLIED` | The wrong reader or K-UI ran, or the program differs | `launch-timing.txt` names the reader's build; check it and the file on the card |
| Picture, with wrong shapes in one place | Memory the game never wrote, or a use of the table that section 5 missed | Note the scene; compare it with CD music Off. If only the reader's run has them, option C |
| K-UI refuses | Its text names the check | One look at that check |
| A freeze with no page | Read the [lease note](lease-starves-pool.md) first | A pool-watch build |
| The reader's own page | The page names the check | One diagnosis |

## 9. When to stop and ask

- An accepted reader's bytes move, any other program's route or record moves,
  or a resident part of the new reader differs from the everyday build's.
- The row's old halfword is not found, or more than one byte would change.
- A launch beyond the one above seems needed.
- The picture stays black with the `MEMORY FIT` line on the page. Then no
  other build comes before the CD music Off launch.
- The picture shows, with wrong shapes that CD music Off does not have. Then
  option C is the next choice, as it leaves the program alone. It is a new
  build, so it needs a new yes.

## 10. Not established

- Anything on a console with the fix.
- Whether the owner has ever seen this game's picture, with CD music Off or
  on 28 November. It should show with CD music Off, on Standard or New (X):
  those take no lease [inference].
- What the graphics chip did with the lists it was sent, how far the game
  wrote into the console's own addresses, and why exactly the card reads
  lost bytes. Section 4 is an inference.
- The game after its first three requests: the model has no interrupts, no
  drive and no graphics chip.
- The game's exit to the console's menu beside this reader.
- The disc's own models: they are not on hand.

## 11. What this corrects in earlier pages

- [shelved.md](shelved.md), Jet Coaster Dream 2: the reader does cause the
  missing picture. The first step written there, a launch with CD music Off,
  is not needed.
- [cdda-stream-ports-round-1-delivery.md](cdda-stream-ports-round-1-delivery.md),
  console result: "Whether the reader causes the missing picture is not
  established". It is now. The overruns have a likely cause.
- [cdda-what-is-left.md](cdda-what-is-left.md), cause 14: the same launch is
  given as the next step.
- [lease-starves-pool.md](lease-starves-pool.md): this game belongs in its
  table of known cases, "all at once" in an 11.8 MB pool. The lease's headers
  take 32 bytes here, not 64: the first of the stage's two blocks is given
  back.

**One idea, not part of this step:** the same model could run the start-up of
every disc that has not been launched yet, with the lease in place. It takes
seconds a program and no launch. It would find other games that run short at
once, before the owner spends a launch on them. It misses games that run
short later, and programs whose start-up the model cannot follow.

## 12. Model and effort

| Step | Model and effort |
|---|---|
| Build, commits and host checks | Opus, high |
| The independent read | Opus, high |
| Package, README, records | Opus, medium |
| Reading the console result | Opus, medium; high if the screen is still black |

Ultracode off. No step needs max effort. Memory rows have worked on the
console: Speed Devils' races load with one, and Star Gladiator 2's trial
plays with music [console].

**Size:** about 25 lines of reader source and make rules, about 25 lines of
tests, about 8 lines of K-UI, one reader build and one K-UI build [estimate].
