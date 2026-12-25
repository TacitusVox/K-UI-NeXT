<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: Speed Devils (E, J, US), study and build spec

Written 25 December 2026 (UTC). Cause 12 of [what is left](cdda-what-is-left.md). Paper work: nothing was built for
delivery, no source changed, and nothing ran on a console.

Tags: [program] read in the discs' own programs; [code] read in this repository at `d6d839b8`; [host] a host run
([evidence](evidence/cdda-speed-devils-music-study/README.md)); [console] the owner's runs; [record] an earlier
document; [inference]; [estimate]. Addresses are the US program's. Section 7 has the places for all three.

**Second reader, 25 December 2026 (UTC).** The causes, the fix, the recommendation, the first step and the odds stand.
No error was found, and nothing that would stop a disc at its first launch and that this page does not name.

- **Checked:** `rows.py`, `heap_run.py`, `reach.py`, `music.py` and `prototype.sh` came out the same again, to the byte.
  Read again in the US program, with other tools: both picture loaders, the routine that hands out the game's fixed
  blocks, every user of the pool's request routine, the race recorder and the ghost with their new places, and every
  word that points into the last 1 MB of memory or into the letter pictures. In the European program, the 60 Hz place.
  The spec was read against the source at `691b5806`. With the patch applied there, five more of the existing tests
  that need no built reader passed (two of them skip the parts that need other files) [host: run once, no script kept].
- **Corrected:** nothing.
- **Added:** two facts that the smaller page block rests on. Nothing else uses it, and a page's load never writes past
  the page's own size (section 4).
- **Not run again:** `record_names.py` and K-UI's launch check (`launch-answers.txt`). No reader and no K-UI was built.

## In short

- **What was wrong.** Two separate things. Both come from the CD music reader:
  1. **No music.** On the way to its menus the game sets up its hardware a second time. That wipes the two entries the
     music needs, and nothing put them back.
  2. **Garbled menu pictures.** The menus fill almost all of the game's memory. The reader takes 284 KB of it. Then
     the one 128 KB block that the car and track pictures pass through no longer fits. The game goes on all the same,
     and sends the wrong memory to the screen. The memory change of 8 December did not cause this. It was too small
     to cure it.
- **What fixes it.**
  - The music repair has been built since. It was accepted on two Monaco discs, and it is in the everyday reader you
    have now. This game uses the same routine as those two discs.
  - For the pictures, the reader changes twenty small numbers in the game's program before it starts. The picture
    block gets a fixed place. Two race buffers move into memory that only the menus use.
  - The European disc gets one number more, so that its picture stays at 60 Hz and does not sit a third too low.
- **What it leaves.** About 60 KB to spare in the menus. A race has more to spare than the game has without K-UI.
- **What it costs.** One reader file, which other discs of this list can share, and a K-UI with three new rows. Three
  launches, one for each disc. No control.
- **Can it be built now?** Yes. No launch and no file has to come first. Today's reader would probably play the music,
  but it would garble the menu pictures for certain. So a launch with it would settle nothing.
- **Odds at the first launch** [estimate]: about 8 in 10 for the US disc. About 3 in 4 for each of the other two, and
  9 in 10 once the US disc plays.
- **The main risk.** The new places were tried by running the game's own memory and picture code on the PC, not the
  whole game. A user of that memory which this missed would show as wrong pictures or a crash.
- **Next step.** Your word to build it.

## 1. The discs

| | US | Europe | Japan |
|---|---|---|---|
| Product | `T17702N` V1.004 | `T17702D 50` V1.004 | `T17702M` V1.005 |
| Program `1ST_READ.BIN` | 3,564,486 bytes | 3,565,030 bytes | 3,564,678 bytes |
| CRC-32 | `5CC79176` | `18EB83DA` | `6D8D7037` |
| SHA-256 | `622b44d8…2371bd` | `4604500e…3cbe3a` | `ddd8015f…2aaf7` |
| The game's memory pool | `8C3763E0`, 13,147,168 bytes | `8C376600`, 13,146,624 bytes | `8C3764A0`, 13,146,976 bytes |
| K-UI's answer today, CD music On | READY | READY | READY |
| Run with CD music On [console] | 7 Dec: main menu, then stopped at the race load. 8 Dec: menus and races, no music, garbled pictures | 7 Dec: main menu, picture a third low, then stopped at the race load | Never |

- Each disc has 11 tracks: data in 1, 3 and 11, the soundtrack in 4 to 10. Track 2 is the warning track.
- Each has 1,090 files. The three programs are one engine. The places of section 7 were found and checked in each of
  them [host].
- Full hashes are in [`rows.txt`](evidence/cdda-speed-devils-music-study/rows.txt).

## 2. Why no music came, and why it should now

**On 8 December** the game asked for music twice. The reader refused 12,972 starts of its stream, because its serial
route was gone [console, record: [result](cdda-speed-devils-5b-result.md)].

1. Each change of picture mode runs the game's hardware start again (`8C01D6E0`). It fills the interrupt table with the
   library's default handler, and the reader's two entries for the card's serial port are in it (`8C0F956A`)
   [program].
2. **The repair** is the serial route re-bind ([spec](cdda-sci-route-rebind-spec.md)). It acts when a stream is about to
   begin. If the table is where it was, and both entries hold exactly that default handler, the reader writes its own
   two back [code]. It is in the everyday reader `1897440c59f4`, and the routine that fills the music's buffer calls
   it [host: read once in the linked file, no script kept].
3. **Its condition is met here.** The game writes the same handler at the same place every time [program]. The routine
   that fills the table, 416 bytes, is the same in the three programs and in the two Monaco discs. So is every word
   that names a register of the serial ports or of the DMA channels [host: `music.txt`].
4. **It fires at each race start.** The game asks for a CD track in one place, once a race, after the race's last mode
   change (`8C046418`, called at `8C060BC2`). It plays one track over and over until the race ends [program].

**Seen to work on a console:**

| Disc | Reader | Result |
|---|---|---|
| Monaco Grand Prix (US) | `e6a7c70c3103` | 93.6 s of music, bound again 3 times [record: [round 1](cdda-sci-route-rebind-round-1-delivery.md)] |
| Racing Simulation 2 (PAL, 17701D) | `e6a7c70c3103` | 71.4 s, bound again 2 times [record] |
| UEFA Dream Soccer (E) | `1897440c59f4`, today's | 13.9 s, bound again once, no gap [console: [24 December](evidence/cdda-run-fix/console-2026-12-24/STREAM.TXT)] |

**The rest of the music's way** is one that other games use already:

- The sound driver is MANATEE 1, version 1.01.37. The music gets channels 61 and 62, as in POD SpeedZone [record].
- No spare timer is free. POD SpeedZone has the same, and played 152 s without a gap [record].
- With no save the music level is 117 of 127, and music is on. The routine that sets the level is the same in POD
  SpeedZone and in three Monaco discs [host: `music.txt`]. A save on the memory card can change both.
- A disc read ends the music, as on a real drive. After the game starts the music, nothing opens or reads a file until
  the race ends [host: `reach.txt`]. The code has one way left, a sound played straight from the disc. The disc has no
  such sound files outside its sound banks, and on a real drive it would stop the music too [host, inference].

**There is no CD music in the menus.** That is the game's own way: their sound comes from a sound bank [program].

## 3. Why the menu pictures are garbled

1. The pictures of cars, tracks and menu scenes all pass through one block of 131,072 bytes. The game's two picture
   loaders (`8C015740`, `8C015BB0`) ask the pool for it for each file and give it back [program].
2. At every menu start, the menu engine takes fixed blocks of 8.2 MB together. The largest is 6,000,000 bytes, for its
   pages. The cars and the scene take 3.4 MB more [program].
3. What is left then [host: `heap_run.txt`, `cycles`]:

| Free with the menus up, in bytes | US | Europe | Japan |
|---|---:|---:|---:|
| Without the reader | 291,392 | 290,848 | 291,200 |
| With the reader, the program as it is | 544 | 0 | 352 |
| With the reader and the rows of 8 December | 2,592 | 0 | 2,400 |
| **With the reader and the new rows** | **61,344** | **60,800** | **61,152** |

4. The picture block needs 131,104 of that. (With the new rows it is not asked for any more.)
5. Both loaders notice it. They hand a message about missing memory to the game's error routine. But that routine is
   empty in the three released programs, and the loader goes on. It copies the file to address 0, where the console has
   its boot ROM, and sends the picture from there [program].
   - No stop page comes up, because the disc is read into the game's own two buffers and only the copy goes wrong
     [program]. By [its study](cdda-speed-devils-online-study.md), Speed Devils Online reads straight into the missing
     block, and there the reader stops with a page.
6. In the host run of the game's own loaders, all six pictures came out wrong with the reader, with the rows of
   8 December and without them. With no reader, and with the new rows, all six were right to the last byte [host:
   `pictures`].

**It fits what you saw** [console]: noise in Select Car, a garbled preview in Select Track. The menus' text was right,
because its letters use the program's own memory. The races were right, because the block still fitted there.

**So the reader's block alone does it,** at every visit to the menus, before a race and after one. The rows of
8 December gave the menus 2,048 bytes more (US, Japan), not less. The checks that the last page asked for to tell the
causes apart are not needed any more.

## 4. Memory in every mode

**In a race** the game takes a work area of 3 MB and one large race block. The picture block comes on top, and then
the race's small blocks: sound tables and lists. What is left for those small blocks [host: `cycles`]:

| Bytes | US | Europe | Japan |
|---|---:|---:|---:|
| Without the reader | 48,256 | 47,712 | 48,064 |
| With the reader, the program as it is | the race block itself is refused | the same | the same |
| With the rows of 8 December (today's reader) | 21,600 | 19,008 | 21,408 |
| **With the new rows** | **85,120** | **84,576** | **84,928** |

- On 7 December the small blocks came to about 8 to 16.5 KB [record: [fix study](cdda-speed-devils-fix-study.md), Q1].
  A race loads six sound banks. The six largest tables take 24,352 bytes together [host].
- **So the rows of 8 December are thin in races too.** A race with large sound tables could lose its cars' pictures
  [inference]. That is one more reason to replace them.

**Inside the race block** the new rows take 327,680 bytes away, but two buffers leave it:

| Bytes for track, cars and sounds | As the game is | New rows | Difference |
|---|---:|---:|---:|
| Every mode but the one with a ghost car | 8,957,184 | 9,109,504 | 152,320 more |
| The one-car mode with a ghost (the program's mode 1) | 9,245,184 | 9,109,504 | 135,680 less |

- Mode 1 races one car, or two with a ghost. An arcade race has five. So on any track, mode 1 still has about
  98,000 bytes and three cars more than the arcade race has in the unchanged game [program; host: `recorder`].
- While a race loads, the fullest moment is the track with the largest sound bank beside it: less than 8.5 MB of the
  9.1 [estimate, from the file sizes].

**In the menus** 60 KB is left for lists, page layouts and sound objects. Their own limits add up to about 45 KB. The
sound option takes 16 KB more for a moment [program, estimate]. On 8 December the US menus had 2,592 bytes for all of
these, and worked apart from the pictures [console]. In a limit test, 24 KB of small objects came and went thousands of
times and none was refused [host: `storm`].

**The menus' pages** still fit in the smaller page block, in every language: 14 of 14 loads in all 18 cases. The
tightest is the European disc in English, or French on the other two. That leaves 8,264 and 1,916 bytes [host:
`pages`]. The sizes are fixed on the disc, so this margin does not change in play.

- Only the page loader (`8C0B2C4C`) and the page release (`8C0B30DC`) name that block, in all three programs. Every other
  request that names its block in the code takes one of the engine's other three [program, second reader; no script
  kept].
- The load writes a page's own size and no more. The last piece of a file, when it is no whole sector, goes through a
  buffer of its own (`8C01D1C8`) [program, second reader]. The run above has a stand-in for that read, so it does not
  show this.

## 5. Europe's low picture

- At its start the game asks the console for its picture standard. An American console says 60 Hz, and all three discs
  start that way [program].
- **Only the European program changes that again.** Its main menu applies a choice from its options, and that choice is
  50 Hz until someone changes it (`8C07DF7E` in that program) [program]. On an American console the picture then sits a
  third too low. That is what you saw on 7 December, "as soon as PAL got to the main menu" [console].
- **The change:** the main menu asks for 60 Hz. The console is in it already, so nothing happens there any more. The
  options page can still switch to 50 Hz, until the next visit to the main menu [host: `sixty`].
- The change belongs in the reader's 60 Hz table, which acts only with a TV cable on an American console [code]. With a
  VGA box the routine does nothing anyway [program].
- The disc would play without this row, only with a low picture.

## 6. What else could stop it, and the options

About half of new discs fail their first launch on a second cause. These were looked for:

| Question | Answer |
|---|---|
| Room for the reader | It takes its block once, at the game's one heap start, at the pool's bottom. US and Europe did that on 7 December [console, host: `boot`] |
| A second start of the heap or the sound driver | None. A flag guards the heap (`8C0D0650`), and the sound starts in the boot routine only [program] |
| A second start of the hardware | At every mode change. The reader handles the controllers' restart since 7 December, without a limit on how often [code, console]. The serial route: section 2 |
| Exits | No A+B+X+Y+Start check was found. The game leaves only when the lid is open or the drive reports an error (`8C01DC00`) [program]. Beside the reader that is a restart or a stop page [record: 4 Wheel Thunder] |
| The new picture block's place | The last 128 KB of memory, `8CFE0000`. It is the end of the first block the game takes, which grows by that much [host: `boot`]. The game hands pieces out from that block's start and moves up, at boot only [program]. They come to about 403,400 bytes, and about 407,700 with the European disc in French, of the old 419,840 [record: fix 5b's [spec](cdda-speed-devils-5b-spec.md) and [result](cdda-speed-devils-5b-result.md)] |
| Fixed addresses there | None in use. The program names the last 128 KB only as the end of its memory, and as `8CFF0000`, the library's resting value for transfers that are switched off [host: `reach.txt`] |
| Old contents there | The game no longer clears the block. It was filled with junk first in the run, and every picture was right. Each loader reads as much as it sends [host: `pictures`] |
| A picture still on its way to the screen while the next is read | No worse than without K-UI. There the pool gives the same place for every picture too [host: `pictures`] |
| The two race buffers' new place | The menus' letter pictures, 562,408 bytes. No state of a race names them, and only the menu engine does [host: `reach.txt`]. Every menu start sets that memory up again. After a race's data was left there, the 11 letter sets still got their places [host: `fonts`] |
| Who else uses the two buffers | They are taken again at each race start and used only in the race [host: `reach.txt`, `recorder`] |
| The reader's own checks | None of the changed places is among those the launch record names. The nearest is 2,434 bytes away [host: `record_names.txt`]. The pool's code is not touched |
| Changed instructions in the caches | The changes are made with the data cache off, and both caches are cleared before the game starts [code: `retail_stage.S`] |
| The game's stack | Its start code marks 13,312 bytes below `8C00F400`. The reader's low part ends 16 KB under that. US ran menus and races so [program, console]. How deep it goes was not measured |
| Low memory, where the small readers sit | No word in the three programs points there [record: [sweep](low-area-sweep.md)] |
| Sound memory | The music's buffer lies in the driver's own spare memory, below the game's banks [record: [Test 86](cdda-background-test-86.md)] |
| Card places | 22 of 160 for US and 24 for Europe on your card on 8 December [console]. Japan needs 22 in whole files |
| Picture tables | None of the three is in the reader's VGA, low-memory or port tables [code] |
| Room in the reader | The tables are in the start-up part, which has about 160,000 bytes free. They add about 500. The part that stays in memory does not change [host, estimate] |

**The options:**

| | Option | Judgement |
|---|---|---|
| **A** | Twenty changed half-words for each program in place of the rows of 8 December, and Europe's 60 Hz row, in a reader file for named discs | **Recommended.** Both tables are in use on accepted discs |
| B | One launch with today's reader, nothing to build | Music is likely, garbled menus are certain. It would cost a launch and accept nothing |
| C | Only make the menus' page block smaller | It frees at most 194,000 bytes (US, Japan) or 200,000 (Europe). The two-player Select Car keeps pieces inside the block's old place while it loads the next picture, and needs about 262,000 [program] |
| D | Make the game's pool hand out from the other end | The reader checks the pool's code and would stop with a page [code] |
| E | A smaller block for the reader, 0x37000 | It gives back 65,536 bytes. The menus miss about 130,000 |
| F | The reader's block in the menus' letter pictures, as in round B1 | The menus need them. Round B1 has no console result yet |
| G | The new rows in the everyday reader | It would change an accepted reader for every game. They can move there when that reader is next rebuilt for its own reasons |

## 7. Build spec

[`prototype.patch`](evidence/cdda-speed-devils-music-study/prototype.patch) holds R1 to R3 in their end state, with the
tests. It applies at `691b5806` with `patch -p1`. Delete any `.orig` files it leaves, or
`tests/test_games_native_witness.py` fails on one.

### 7.1 Base and names

- **Source:** this thread's line, `claude/hopeful-franklin-iw92h9`, at `691b5806` or later. Not `main`: at `5bd21d3b` it
  lacks round B1's reader, reader Y and Cleopatra Fortune's, and their routes. Fetch both. Merge Main first if it moved.
- **Reader recipe:** the everyday reader's, `docs/evidence/cdda-run-fix/recipes/standard`, plus
  `TOY_SPEED_DEVILS_FIT=1`. The `build.sh` beside it sets what the switch needs (`TOY_MEMORY_FIT=1`, `TOY_TV60=1`) and
  the serial route re-bind (`TOY_ROUTE_REBIND=1`). It is on the SCI3 card driver already.
- **Reader file:** `KUI/apps/games/retail-native-cdda-sd.kui`. The name is free. In a shared file (section 11) it takes
  the shared file's name, and one recipe turns on each disc's switch.
- **Do not** put the rows in reader Y or in the everyday reader: their bytes are delivered.

### 7.2 The memory rows: R1 and R2

In `include/kui/game_memory_fit_catalog.inc`, under `KUI_NATIVE_SPEED_DEVILS_FIT`, three lists of twenty in place of the
three lists of 8 December. Without the macro the old lists stay. `Makefile.vmu-native-toy-suite` gets
`TOY_SPEED_DEVILS_FIT ?= 0`, 0 or 1. With 1 it needs `TOY_MEMORY_FIT=1` and `TOY_TV60=1`, gives the macro to
`$(STAGE_OBJ)` only, and writes its line into the switch record.

Offsets are in the file (address less `8C010000`). A cell with one value holds for all three programs.

**R1. The races** (with the switch). In this commit US and Japan keep their old row for block 0.

| US | Europe | Japan | Before | After | What |
|---|---|---|---|---|---|
| `00E19E` | `00E33E` | `00E17E` | `0090` | `008B` | The race block: 9,109,504 bytes, not 9,437,184 |
| `050FEE` | `05114E` | `05098E` | `4C0B` | `D0A8` | The race recorder in mode 1: a fixed place, no request |
| `05117E` | `0512DE` | `050B1E` | `4C0B` | `D044` | The race recorder in every other mode: the same place |
| `051290` | `0513F0` | `050C30` | `0009` | `0000` | That place, `8C270000`, in unused filler |
| `051292` | `0513F2` | `050C32` | `0009` | `8C27` | |
| `053800` | `053960` | `0531A0` | `4C0B` | `D02E` | The ghost: a fixed place, no request |
| `0538BC` | `053A1C` | `05325C` | `0009` | `0000` | That place, `8C290000`, in unused filler |
| `0538BE` | `053A1E` | `05325E` | `0009` | `8C29` | |

**R2. The menus.** The old row for block 0 goes.

| US | Europe | Japan | Before | After | What |
|---|---|---|---|---|---|
| `00E19A` | `00E33A` | `00E17A` | `0006` | `0008` | Block 0 asks for 131,072 bytes more: the picture block |
| `0057E8` | the same | the same | `E4FA`, `E69A`, `E4DA` | `0000` | Loader A: the block's address, `8CFE0000` |
| `0057EA` | the same | the same | `8C01` | `8CFE` | |
| `00575C` | the same | the same | `430B` | `6033` | Loader A: the address in place of the request |
| `0057C4` | the same | the same | `430B` | `0009` | Loader A: no release |
| `005B40` | the same | the same | `420B` | `0009` | Loader A: no release, second place |
| `005C38` | the same | the same | `E4FA`, `E69A`, `E4DA` | `0000` | Loader B: the same address |
| `005C3A` | the same | the same | `8C01` | `8CFE` | |
| `005BD0` | the same | the same | `430B` | `6033` | Loader B: no request |
| `005EB0` | the same | the same | `430B` | `0009` | Loader B: no release |
| `0A4300` | `0A6260` | `0A4220` | `8D80` | `A000` | The menus' page block: 5,808,128 bytes, not 6,000,000 |
| `0A4302` | `0A6262` | `0A4222` | `005B` | `0058` | |

- **The order matters.** R2 without R1 leaves a race about 19,600 bytes for its small blocks.
- Each changed instruction and number has only the user named here. The checks for that are under each list in
  [`rows.txt`](evidence/cdda-speed-devils-music-study/rows.txt) and pass in all three programs.
- The reader checks every old half-word first and writes all twenty or none [code: `game_memory_fit.h`].
- `8C270000` with 480,000 bytes and `8C290000` with 96,000 lie inside the letter pictures of all three programs. Those
  begin at `8C26AAB0`, `8C26ACD0` and `8C26AB74`. Mode 1 is the only one with a ghost, and its recorder is 96,000 bytes,
  so the two never meet.

### 7.3 Europe's 60 Hz row: R3

In `include/kui/game_tv60_catalog.inc`, under the same macro, one more program: `T17702D 50`, `V1.004`, `E`, 3,565,030
bytes, CRC-32 `18EB83DA`, one change:

| File offset | Before | After | What |
|---|---|---|---|
| `06DF7E` | `6430` | `E401` | The main menu asks for 60 Hz, not for the stored choice |

### 7.4 The recipe: R4

`docs/evidence/cdda-speed-devils-build/` with `build.sh` and `recipes/sd`, as in `docs/evidence/cdda-yamazaki-build/`.
The commit's first 12 digits name the build.

### 7.5 K-UI: K1, and the pin: K2

- **K1.** `src/apps/games_cdda_trials.inc`: one `trial_sd` with the built file's path, build, payload size and CRC-32,
  and three rows with the products, versions, areas (`U`, `E`, `J`), sizes, CRC-32s and SHA-256s of section 1. A test
  ties the rows to the built file, as round B1's does.
- **K2.** The reader-inputs pin in `config/distribution.json`, after check 2 below, in its own commit.
- Evidence and records go in their own commits too.

**Count:** three reader commits and the recipe, one K-UI commit and the pin.

**The ZIP:** manual copy, with identical `boot.kui` and `runtime.kui`, the reader file, and the last K-UI in a folder
for going back. Record the K-UI in `docs/gui-lines.json`. A K-UI from this line also needs
`retail-native-cdda-pd202.kui` (`2109d2a0ef78`) on the card, or Cleopatra Fortune is refused for a missing file.

### 7.6 What stays unchanged

- With the switch off, every byte of every reader. With it on, the part that stays in memory and both small readers.
- Every other row, route and launch record, and the size of the reader's block.
- Launches with CD music Off. Menus, start-up, branding and the updater.

### 7.7 Host checks

1. `python3 tools/check_gui_lines.py` from the clean checkout, before the K-UI build.
2. Switch off: every accepted and delivered reader rebuilds to its bytes. The 30 of the
   [Yamazaki delivery](cdda-yamazaki-delivery.md), reader Y `091554d03891`, Cleopatra Fortune's `2109d2a0ef78` and any
   later one. `recipe_check.sh` on the new tree. `docs/evidence/cdda-yamazaki-build/wince_inputs.py`: if a Windows CE
   recipe reads a changed file, `docs/evidence/cdda-s1-zero-tail-cache/check7_ce.py` builds it before and after.
3. The new reader against the everyday recipe with the same label: only the start-up part, and the file that holds it,
   differ. `make -n` already shows that the switch reaches only the start-up part's six commands [host: once, no script
   kept].
4. The tables' tests on the owner's three programs, as `prototype.sh` runs them. What the programs must read afterwards:

| Disc | Console and cable | Half-words changed | CRC-32 afterwards |
|---|---|---:|---|
| US | any | 20 | `0537D641` |
| Europe | American, TV cable | 21 | `82AF08F5` |
| Europe | European, or a VGA box | 20 | `881337C4` |
| Japan | any | 20 | `3E5490C7` |

5. The two tests that read a linked reader (`tests/test_stage_memory_fit.py`, `tests/test_stage_tv60.py`). The patch
   changes them, but they were not run, because no reader was built.
6. Run the evidence scripts again: `rows.py`, `heap_run.py`, `reach.py`, `music.py`.
7. Routes over the 426 programs before and after (`routes_all.sh`, newest copy in `docs/evidence/cdda-cleopatra-build/`):
   only these three move, to the new file. `trial_routes.py` with the new file: a missing or wrong file refuses the
   launch.
8. The start-up part's size and stack, as for reader Y (`stage_stack.py`).
9. `make test-game-vga`, `tools/check_native_test_vga.py`, `tools/stage_distribution.py --verify-gui`,
   `make test-shared-game-launch`. Build twice in empty folders and compare.

### 7.8 Standing tests that must learn this build

The patch holds these: `test_game_memory_fit.c` and `.py`, `test_stage_memory_fit.py`, `test_game_tv60.c` and `.py`,
`test_stage_tv60.py`, each with an option `--speed-devils`, and two lines in `Makefile`. **In a shared file** these tests
must take several discs' options at once. Today they take one.

### 7.9 The independent read

One, Opus at high, on the reader and K-UI commits. Main questions: does anything use the last 128 KB of memory, or the
letter pictures during a race? Does anything else read one of the changed numbers? Is any changed place in code that the
reader checks?

### 7.10 The console run

**One launch for each disc, US first.** The other two only after the US disc plays. **No control:** the change reaches
three named programs, and checks 2 and 7 show every other game unchanged.

- **Settings:** the K-UI build named in the README on the Diagnostics line. CD music On, Background loading On - New (X),
  RAM patches Off, Virtual VMU Off. Cold boot.
- **Expect** on K-UI's boot screen: `MEMORY FIT:` with the disc's product. Europe also shows
  `PAL 60 HZ ON TV: T17702D 50`.
- **Do, in this order:**
  1. Select Car: a few cars and paint jobs. Select Track: a few tracks. Are the pictures right?
  2. One race, about three minutes. Does the music play?
  3. In the race, save the report: both triggers with A, B, X and Y for about three seconds.
  4. Back to the menus. Are the pictures and the text still right? Then a second race on another track.
  5. If you have time: the mode against the clock with one restart, and Select Car for two players.
- **Good to know:** there is no CD music in the menus. If the sound option has the music at zero, set it up again. Do not
  open the lid. On the European disc leave the 50/60 Hz option alone.
- **Bring back:** `launch-timing.txt` first, `STREAM.TXT`, a photo of the report's page 2/2 or of any stop page, and one
  line on the pictures and the music. For Europe also: is the picture centred at the main menu? No video.

| What you see | What it means | Next |
|---|---|---|
| Right pictures, music in the races | The fix holds | Accept the disc. Then the next one |
| K-UI refuses, text about the reader's file | The file is missing or another one | Copy it again |
| `MEMORY FIT: NOT APPLIED` | The program in memory is not the one in the row | Stop there. A host check |
| Every menu picture garbled as before | The rows did not act | Look for the `MEMORY FIT` line |
| One kind of picture garbled, the others right | A picture that takes another way | Say which. A diagnosis at high |
| Wrong or missing letters in the menus after a race | The race buffers' new place | A diagnosis at high |
| No music, the rest right | `tools/toy_cdda_report.py` reads `STREAM.TXT`. A line "the serial route: bound again N times; no refusal": the repair acted, so it is the stream or the level. No such line, or a refusal in it: the repair did not act, and the refusal says why | One reading at medium |
| Music with gaps | The stream, not this change | `STREAM.TXT`, a reading at medium |
| A race hangs or a car shows noise while it loads | Memory in the race. Say the track, the mode and the cars | [The lease note](lease-starves-pool.md), then a diagnosis at high |
| A stop page | It names the check | One reading |
| Europe: the picture sits low | The 60 Hz row did not act, or the options say 50 Hz | Look for the `PAL 60 HZ` line |
| A restart with no page | The game left, or a fault in a place not known here | Say what was loading. A diagnosis at high |

## 8. When to stop and ask

- An accepted reader does not rebuild to its bytes, or the part that stays in memory differs in the new one.
- Another program's route or record moves.
- One of the four CRC-32s of check 4 is different.
- The independent read finds another user of a changed number, of the last 128 KB, or of the letter pictures in a race.
- The US disc fails on its launch. Then the other two do not run until the cause is known.

## 9. Not established

- Anything on a console with the new rows. The reader was not built. Its rows ran on the host, in the game's own code.
- The Japanese disc on any reader. The European disc in a race.
- What exactly the screen shows when a picture is sent from address 0. Noise fits, and a picture that is never sent would
  fit too.
- What every track, car and mode takes in a race. Section 4 rests on the program's own requests and the file sizes. The
  files themselves are not on hand.
- Which sounds are marked for playing straight from the disc. That stands in the sound banks.
- How deep the game's stack goes.
- What leaving the game looks like beside this reader.
- Calls through addresses worked out while the game runs. `reach.py` follows only those it can read in the code.

## 10. Corrections to earlier pages

- **[Fix 5b's result](cdda-speed-devils-5b-result.md).** The cause of the garbled pictures is shown now: the missing
  picture block. The block 0 cut is ruled out. The menus after a race are not the likelier place: the first visit is hit
  as well. Its checks 1 to 5 are not needed any more.
- **[Fix study](cdda-speed-devils-fix-study.md).** The menus hold about 12.9 MB of the 13.1, not "about 4.6 MB". So "the
  menus use under half of the pool" is wrong too. It did not know the menu engine's own blocks.
- **[S result](cdda-d1-s-result.md).** Europe's low picture is the game's own switch to 50 Hz at its main menu. It is not
  a matter of the console alone.
- **[Lease note](lease-starves-pool.md)**, the row of this game: the reader's block starves the menus too, not only the
  race start.
- **[Shelved list](shelved.md)** and **[what is left](cdda-what-is-left.md)** (row 12): the cause is known, and "try the
  repair here" is not enough by itself. The pictures need the new rows.
- **[Yamazaki's study](cdda-yamazaki-study.md)** and the
  [sound buffer study](cdda-early-sdk-cart-sound-buffer-study.md) name this game's garbled pictures as a risk of smaller
  requests. The smaller requests did not cause them.

## 11. What it shares

- **One reader file with other memory rows.** The switch touches the start-up part only, so the part that stays in memory
  is the everyday reader's. The file that [Jet Coaster Dream 2](cdda-jet-coaster-dream-2-study.md) (cause 14) proposes can
  hold it, with [Seventh Cross Evolution](cdda-hidden-start-study.md) (cause 4), [Stunt GP](cdda-stunt-gp-study.md)
  (cause 5), [Freestyle](cdda-freestyle-study.md) (cause 15) and the optional row of
  [4 Wheel Thunder](cdda-4-wheel-thunder-study.md) (cause 2). **That file is the better home if it is being built.** The
  trap its page names does not touch these discs: their launch records cover the whole program, and the reader's own
  check cuts nothing off its end [host: `launch-answers.txt`, `prototype.txt`].
- **Not the files that change the part that stays in memory,** or that put the reader's block in a place of its own.
- **One K-UI and one ZIP** with every other cause that is ready.
- **[Speed Devils Online](cdda-speed-devils-online-study.md)** (cause 13) is the same engine with another picture loader.
  These rows do not fit it.
- It does not depend on round B1's result.

## 12. Model and effort

| Step | Model | Effort | Why |
|---|---|---|---|
| The build | Opus | high | A spec with accepted parts and a patch that ran on the host |
| The independent read | Opus | high | One read of five commits |
| Packing, records | Opus | medium | |
| Reading the result | Opus | medium if a page or the report names the check, high if not | |

Ultracode off. Nothing here needs Fable.
