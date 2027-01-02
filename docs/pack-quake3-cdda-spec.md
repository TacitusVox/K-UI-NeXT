<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Pack discs, step C: CD music in Quake III (plan and build spec)

Status: **passed on the console, 1 January 2027 (CST): K-UI `a7c675bbcd79`, reader `e87ba30e1b83`,
[section 14](#14-the-first-round-and-the-clock).** The first build played without music; the second has it.
The owner chose the route of [section 4](#4-the-choice-of-route) the same day ("Yes, build it as planned").

Written 1 January 2027 (CST) on Fable 5.2 at max effort, ultracode off, in one session with no
subagents, after the owner chose "Yes, on Fable at max" for this plan. **No independent review was
run.** The build is not Fable's: see [section 12](#12-model-and-effort).

It is step C of [the layer 2 study](pack-layer2-study.md#7-proposed-steps), after
[step B](pack-quake3-background-spec.md), which passed on the console on 1 January 2027. It does not
take the way that study sketched for step C: [section 11](#11-corrections-to-earlier-pages) says why.

Baseline:
- Source: `805988ad`, the head of `claude/project-thread-cm51px`. Line numbers below are at that
  commit. Main is at `01039326`, one docs commit ahead of what this branch holds.
- The owner's K-UI: `14a69ce948c1`, 4,144,232 bytes [record: `gui-lines.json`].
- The disc: Quake III Arena (US), `MK-51061` `V0.800`, area `U`, boot sectors CRC-32 `6FDA226E`. Its
  files are the owner's and are **not in this repository**. They are private: never commit, publish or
  quote them.

| File | Bytes | CRC-32 | SHA-256 |
|---|---:|---|---|
| `1ST_READ.BIN`, the launcher | 98,692 | `1D36993F` | `5c7506857fdea9062ae322dd20bb4691ca5bcee1e066e90029666eb5c994f088` |
| `QUAKE3/Q3_USA.BIN`, the game | 1,316,164 | `21B6B077` | `42b40b4f2e94b56f16d81fbb132987a48f231a5d02962d0498e8e5a917cdd5ae` |

Tags: [program] read in the owner's files, in this session's private scratch copy; [code] this
repository's source; [count] a run on a PC in this session, with its script in
[the evidence folder](evidence/pack-quake3-cdda-study/README.md); [console] an owner's console result;
[record] earlier docs; [design] a choice this document makes; [inference].

## In short

- **Why Quake III has no CD music under K-UI today.** The music reader lives inside the memory of the
  program K-UI starts. On this disc that program is a small launcher. It starts an intro program, the
  intro starts the game, and each of them overwrites the reader [record]. Step B got around that for
  Background loading with a reader that lies below all three programs. The music reader cannot lie
  there: it needs 284 KiB, and only the game's own memory has that much [code].
- **The plan** [design]: with CD music On, K-UI starts the game program itself, as it already does
  for Unreal Tournament, Looney Tunes (US) and both Speed Devils Online discs [console]. The game gets a music reader
  file of its own. Three numbers of the game program are changed in memory: two move the start of its
  level memory up by 284 KiB to make the reader's place, one keeps the game's looping sounds off the
  music's two sound channels.
- **What the owner gives up: the opening films.** They belong to the launcher and the intro program,
  which are skipped when CD music is On. With CD music Off nothing changes: step B's route, films
  included. The other way, which keeps the films, needs far more new machinery
  ([section 4](#4-the-choice-of-route)).
- **The main risk: a level that no longer loads.** The game's level memory shrinks by 2.61%. Whether
  every arena still fits cannot be known on a PC. The console round loads large arenas to find out.
  If one fails, it fails while loading, and the same arena loads with CD music Off.
- **What ran on the PC** [count]: the game's start-up with the three numbers, to the point where it
  asks for its first file. The reader's place is cleared by the game itself and then left alone, the
  level memory starts 284 KiB higher, and K-UI's own code makes the launch record with the place.
  Nothing of play can be run here.
- **The work:** one reader file (2 source commits and its recipe), K-UI (2 source commits), one ZIP,
  two launches on the console: CD music On, then one control with CD music Off.

## 1. What the round answers

1. Does Quake III start from its game program on a music reader, and play its CD music?
2. Does every arena the owner tries still load with 284 KiB less level memory?
3. Do the game's sounds and the music share the sound chip without gaps?
4. Is the disc with CD music Off exactly as step B left it?

## 2. The disc with CD music today

- With CD music On and Background loading New (X), K-UI takes the music reader for `1ST_READ.BIN`
  (`games_retail.c`, 1351) [code]. No row names this disc, so it gets the everyday music reader, in
  the launcher's memory. The launcher loads the intro over it. Quake III's PAL disc restarted the
  console this way in Test 89 [record: [Test 89](cdda-background-test-89.md)]. The US disc was not
  run on a music reader.
- Step B's route cannot carry music. It is taken only with CD music Off (`native_dual` excludes CD
  music, line 1211), and its reader has no music part [code].
- The disc is not in the list of discs that start with CD music On
  (`tests/test_games_cdda_identity_io.c`, 83) [code]. This plan leaves that so.

## 3. Facts the design rests on

All of this section is [program] unless a line says otherwise. Each fact has a line in
[facts.txt](evidence/pack-quake3-cdda-study/outputs/facts.txt) or
[rows.txt](evidence/pack-quake3-cdda-study/outputs/rows.txt), most with a check that stops the script.

### 3.1 The game's start and its memory

The game program loads at `8C010000` and ends in the file at `8C151544`. Its own data and cleared
memory end at `8C54B460`; the word at `8C14DA94` holds that address.

1. The entry jumps to the start code at `8C118340`. Its clearing loop (`8C1183B4`) clears memory up to
   the address in `8C14DA94`. Then it calls the main routine, `8C0559D6`.
2. The main routine moves the stack to `8D000000`, the top of memory, and calls the start-up,
   `8C054FEA`. Nothing else calls the start-up.
3. The start-up starts the hardware: `8C055058` loads the word at `8C055174` (it holds `8C11C208`),
   `8C05505A` calls it, `8C05505C` is an empty delay slot. No other instruction in the file loads that
   word, and no word of the file names its place.
4. Right after, at `8C05505E`, it reads the word at `8C14DA94` again, rounds it up to 32, and starts
   its small memory pool there: 16 KiB (`8C055070`).
5. The level memory, which the game fills as it loads an arena, begins where the pool ends and runs
   to `8CFF0000` (`8C0550F0`). Above it is only the stack.

The word at `8C14DA94` has exactly those two readers, and it is the only word of the file that holds
an address in `8C54B460..8C596460`. So one changed word moves the pool and the level memory together:

| | Pool | Level memory | Bytes of level memory |
|---|---|---|---:|
| On the disc | `8C54B460..8C54F460` | `8C54F460..8CFF0000` | 11,144,096 |
| With the word `8C592460` | `8C592460..8C596460` | `8C596460..8CFF0000` | 10,853,280 |

The place `8C54B460..8C592460`, `47000h` bytes, is then free for the reader. The level memory is
290,816 bytes smaller, **2.61%**. There is no other memory to take: from `8C010000` to `8D000000`
everything is program, data, pool, level memory or stack.

When the level memory is full, the game's own allocator (`8C074566`) calls its error routine with the
fatal level. So too little level memory shows as the game giving up while it loads, not as damage
later.

### 3.2 The launcher's notes

The launcher leaves notes for the next program at `8C0080F0..8C0080FD`: a folder, a flag and the first
audio track. An earlier page held back on a direct start because "the launcher may also set a
directory for the game" [record: [F2 spec](cdda-f2-handover-spec.md), section 6]. Read now:

- The game reads the notes once, when its disc library starts (`8C118D86`). It uses the folder and the
  first audio track **only if the flag is 1**.
- The intro, which starts the game on the disc, names the root folder and first audio track 4. With
  those, the folder changes no path and the track shift is 4 − 4 = 0.
- Under any K-UI launch the flag is not 1: the boot sectors hold a space there, and K-UI's start-up
  clears that bit for every game (`retail_stage.c`, about 1897) [code].

So the game opens the same files and plays the same tracks whether the intro started it or K-UI does.
**Nothing has to be written there.** The flag also chooses how the game leaves: see 3.4.

### 3.3 The sounds and the music

- **The sound driver** is `AUDIO64.DRV`, 19,180 bytes, SHA-256 `5f99adac…91cb51`, version 1.90h. The
  game reads the file itself and starts the driver once, in the start-up (`8C055226`). The same file
  plays beside a music reader in Star Wars Demolition and Viva Rock Vegas [console]. The reader takes
  versions 1.90 b to h [record].
- **The game numbers its sound channels itself.** It has two tables of sounds: 48 records on channels
  0 to 47, and 16 records for looping sounds on channels 48 to 63. So it can take all 64 channels, and
  **channels 62 and 63 are the music's** [code]. Mortal Kombat Gold did the same, and its music
  dropped out until its own channel picker was limited [console: [its study](cdda-mk-gold-study.md)].
- **The looping-sound picker** (`8C050810`, one caller) has one bound: the number 16 at `8C050816`.
  With 14 there, records 14 and 15, channels 62 and 63, are never picked. A record that is never
  picked is never opened: the update loop skips an unused record, and the stop routine calls the
  library only for an opened one.
- **No other code takes a channel.** The sound library has a voice layer of its own, with a second
  call of the channel-open routine. A walk of the code from the game's entry does not reach it, nor
  does a wider walk that starts at every address-like word of the file [count].
- **Sounds go through main memory.** The game copies each sound into sound memory with the library's
  copy routine, from a buffer in main memory. No disc read is aimed at sound memory there, which is
  what stops Roadsters and Hydro Thunder's PAL disc [record].
- **The music** is one routine (`8C053E7C`, seven callers): it plays one track from 4 to 19, first
  equal to last, repeat count 15, through the disc library's play call, and sets the CD volume through
  the sound library. The disc has 20 tracks; 4 to 19 are its 16 audio tracks [program: `disc.gdi`].

### 3.4 The way out

The exit routine (`8C11DFA8`) asks the console to restart the disc if the flag is 1, and for the
console's menu if not. A second exit entry is at `8C11DFDE`. K-UI finds both by its rule pass, family
12 [count: [records.txt](evidence/pack-quake3-cdda-study/outputs/records.txt)], and the reader takes
both over, as for every game. Neither the flag nor the exit is changed.

### 3.5 What ran on the PC [count]

| Check | Result |
|---|---|
| The three numbers ([rows.txt](evidence/pack-quake3-cdda-study/outputs/rows.txt)) | Each holds the expected value. The program with all three has CRC-32 `0FA92117`, 3 bytes changed. The borrowed call has the shape K-UI asks for: one load, one call, one reader of the word |
| The start-up on the shared PC model ([model.txt](evidence/pack-quake3-cdda-study/outputs/model.txt)) | With the numbers, the pool starts at `8C592460` and the level memory at `8C596460` with `A59BA0h` bytes. The place is cleared by the game's own loop (290,816 writes), is all zero at the borrowed call and is not written after it, up to the first file request. The same from random memory, registers and hardware answers, three seeds each. The reader's low memory, its start-up window at `8CE00000` and the area under `8CFF0000` are not written. The stack at the call is `8CFFFFD4`, in the window the top-stack rule allows |
| K-UI's own launch code ([records.txt](evidence/pack-quake3-cdda-study/outputs/records.txt)) | With the place added, K-UI's functions make the launch record: kind 6, the place `8C54B460..8C592460`, exits family 12 with two entries, the lease made, clear of the start-up part, no word of the program inside the place. Without the rule pass there is no record; K-UI has it on |
| The memory row in the reader's own code ([fit.txt](evidence/pack-quake3-cdda-study/outputs/fit.txt)) | Found by product, version, area, size and CRC-32. Refused, with nothing written, for another header, another program or any one number different. Without the switch the catalog compiles to the same object as today |

Not run: K-UI's whole launch with the new rows (the folder lookup does not exist yet), anything past
the game's first file request, and anything on a console.

## 4. The choice of route

Both routes need the same place in the game's memory and the same three numbers. They differ in who
starts the game.

| | **A. Direct start (recommended)** | B. Two readers and a hand-over |
|---|---|---|
| How | With CD music On, K-UI starts `QUAKE3/Q3_USA.BIN` itself, on a music reader with a fixed place | K-UI starts the launcher on step B's reader. At the intro's hand-over to the game, a new piece of code shuts that reader down and starts a music reader from the card |
| The opening films | **Skipped with CD music On.** Kept with CD music Off | Kept |
| New machinery | One folder lookup in K-UI's direct start. All else is rows in tables that exist | A second way into the reader's start-up part, spare disc sectors for it, a shutdown of the first reader in mid-flight, two maps: none of it exists [record: [layer 2 study](pack-layer2-study.md), section 6, points 2 to 5] |
| Proven parts | Direct start: four discs [console]. A fixed place with a memory row: V-Rally, Mortal Kombat Gold and others [console]. The stack at the top of memory: Unreal Tournament, Viva Rock Vegas [console] | Step B's stub only |
| Rounds on the console | One, if the level memory holds | Three or more [inference] |
| Reaches other discs | This disc. Each further launcher disc needs its own review, as today | The general way for menu discs, whose games cannot be started directly |

**Recommended: A.** It answers the question that no PC can, the level memory, in one round, and that
answer is needed for B too. If the owner wants the films with music, B can follow, and A's work is
not lost: the place and the numbers are the same, and the console result carries over.

## 5. The design [design]

### 5.1 K-UI starts the game program

With CD music On and Background loading New (X), K-UI already starts a reviewed launcher disc's game
program in place of its launcher (`games_retail.c`, 1913 to 1962) [code]. Its table
(`src/core/native_direct_start.c`) finds the game file in the root directory only. Quake III's lies in
the folder `QUAKE3`.

- The table's rows get one more field, a folder. It is empty for the six rows of today, and their
  lookup is the code of today.
- With a folder, K-UI looks the folder up in the root, then the file in the folder: the two calls that
  the Smash Pack launch makes already (line 1876) [code]. No path is walked.
- The row: product `MK-51061`, version `V0.800`, area `U`, boot sectors `6FDA226E`, the launcher's
  size and SHA-256, folder `QUAKE3`, file `Q3_USA.BIN`, the game's size and SHA-256
  (the table in the head of this page).
- Everything after that is as for the other direct starts: the launch record, the launch check and
  the map see the game program; RAM patches On refuses the launch with the text of today; another
  copy of the disc is refused with a text.

With CD music Off none of this runs: the direct start is inside `if(cdda_reader …)` (line 1923)
[code]. Step B's route is untouched.

### 5.2 The reader's place

The game gets a row in the table of fixed places (`b1_arena_plans[]`, `src/core/vmu_native_heap.c`),
like V-Rally's [record: [its study](cdda-v-rally-study.md)]:

| Field | Value |
|---|---|
| Program bytes | 1,316,164 |
| SHA-256 | `42b40b4f2e94b56f16d81fbb132987a4` `8f231a5d02962d0498e8e5a917cdd5ae` |
| Load, call | `8C055058`, `8C05505A` |
| Address word, target | `8C055174`, `8C11C208` |
| Begin, bytes | `8C54B460`, `00047000` |

At the borrowed call the reader's start-up part lets the game's hardware start run, then moves the
reader into the place. That call is the right moment: the game has cleared the place, its stack is
already at the top of memory, and its pool and level memory start only afterwards
([3.1](#31-the-games-start-and-its-memory)). The hardware start writes the interrupt table at
`8C00F400` and nothing of the reader's [count].

### 5.3 The three numbers

One row in the memory-fit catalog (`include/kui/game_memory_fit_catalog.inc`), found by product
`MK-51061`, version `V0.800`, area `U`, 1,316,164 bytes and CRC-32 `21B6B077`. The reader applies a
row whole or not at all [code].

| What | File offset | Before | After |
|---|---|---|---|
| The end of the program's own memory, up by `47000h` | `13DA94` | `B460` | `2460` |
| | `13DA96` | `8C54` | `8C59` |
| Looping sounds, 16 to 14 | `040816` | `E010` | `E00E` |

The program that then runs has CRC-32 `0FA92117`.

- **Why the start moves and not the end.** The end, `8CFF0000`, is the floor of the game's stack.
  The start is one word with two readers.
- **Why the place cannot be used without the row.** Without it the game's pool and level memory begin
  inside the place. So the reader's start-up part stops the launch on a page, `HEAP START NOT MOVED`,
  if the place is this one and the game's own row is not the one applied. V-Rally has the same stop
  [code].
- **The cost of the third number:** 14 looping sounds at once in place of 16. Whether the game ever
  plays more than 14 is not known.

### 5.4 The reader file

`KUI/apps/games/retail-native-cdda-q3.kui`, a file of its own, so that every accepted reader keeps its
bytes. It is the recipe of the newest accepted fixed-place reader, Mortal Kombat Gold's
`mk-channels` (reader `dfd2c53fd015`) [record], plus one switch for this game. That recipe already has
what this game needs: the stack at the top of memory, memory rows, and the stop page that names a
refused disc call. Only the reader's start-up part differs from that reader; what stays beside the
game is the same code.

K-UI sends only this disc to the file: a row in `games_cdda_trials.inc` with the launcher's size and
the game's CRC-32 and SHA-256, as for Speed Devils Online [code]. A missing or different reader file
refuses the launch, and no other reader steps in.

### 5.5 What is left alone

- The launcher's notes and the exit ([3.2](#32-the-launchers-notes), [3.4](#34-the-way-out)).
- The music calls, the sound driver, the timers: the reader's own rules cover them.
- The disc's default: it still starts with CD music Off. Whether it should start with CD music On
  after a pass is the owner's choice then, because it decides whether the films play by default.

## 6. What could stop it

| | What was found | Risk |
|---|---|---|
| **Level memory** | 2.61% less ([3.1](#31-the-games-start-and-its-memory)). What the largest arena needs is not known, and cannot be run here: the game's data files are not on hand, and the model has no disc | **The one that decides the round** |
| **The reader's place** | Cleared by the game, all zero at the call, not written after it as far as the model runs [count]. No word of the program names an address inside it [program] | Low |
| **A second start of the hardware or the pool** | None found: one load of each, in a routine that is called once [program] | Low |
| **The stack** | At the top of memory, above the level memory's end. The place ends far below. The rule for this is proven with two games [console] | Low |
| **Sound channels** | The game numbers its own; the third number keeps it off 62 and 63. The library's voice layer is not reached [count] | Low. `TK` in the report shows a taken channel |
| **The sound driver** | The file that plays beside a reader in two other games [console]. Started once [program] | Low |
| **Disc reads into sound memory** | None on the game's one path for sounds [program] | Low |
| **The start without launcher and intro** | The game starts its hardware, its sound and its disc library itself, and the model gives the same start-up from random memory and registers [count]. Four discs play by direct start [console] | Low |
| **The track map** | 20 tracks, so 40 map entries when no track file is split on the card. K-UI counts them before the launch and refuses with a text if they do not fit [code] | Low |
| **Timers** | The program has code for all three. Which it uses in play was not followed. The reader takes a free one, and runs without one if there is none [record: Test 104] | Low: a short gap in the music is possible |
| **Leaving the game** | Two exit entries, both taken over [count]. Which page comes was not run. 4 Wheel Thunder's study found a fault page on leaving that does not concern play [record] | None for playing |
| **The memory card, keyboard, mouse, modem** | Not read | Not known |

## 7. Build spec

For route A. If the owner chooses B, this section does not apply and B needs a spec of its own.

### 7.1 Base and names

- **Source:** the head of `claude/project-thread-cm51px`, with current Main merged first, as
  `AGENTS.md` asks before a native reader is built. Main is one docs commit ahead today.
- **Reader recipe:** `docs/evidence/cdda-mk-gold-build/recipes/mk-channels` plus `TOY_QUAKE3=1`, with
  the `build.sh` of that folder as the pattern (SCI3, `KUI_SCI3=1`, `KUI_CDDA_RUN=1`). If a newer
  accepted fixed-place recipe exists by then, say so before building.
- **Reader file:** `KUI/apps/games/retail-native-cdda-q3.kui`.
- **Reader switch:** `TOY_QUAKE3 ?= 0` in `Makefile.vmu-native-toy-suite`. It stops the build unless
  `TOY_B1_ARENA` and `TOY_MEMORY_FIT` are 1. It gives `-DKUI_NATIVE_QUAKE3=1` to `$(STAGE_OBJ)` only,
  and writes its line into the switch record. `TOY_VRALLY`'s block (line 2223) is the model.
- **K-UI switch:** `GUI_QUAKE3 ?= $(GUI_B1_ARENA)` in `Makefile.dc`, on `vmu_native_heap.o`,
  `native_direct_start.o` and `games_retail.o`, with its own `.config` file. `GUI_ROGUE_SPEAR`'s block
  (line 641) is the model. K-UI withdraws the whole route by 0, with no new reader.
- **Evidence folder:** `docs/evidence/pack-quake3-cdda-build/`, shaped like
  `docs/evidence/cdda-speed-devils-online-us-build/`, the closest earlier build.

### 7.2 Reader commits, one behaviour each

**R1. The place.** Three things under the one switch, because each is wrong without the others. The
model is V-Rally's commit `2e96eba1`, file for file.

- `src/core/vmu_native_heap.c`: the row of [5.2](#52-the-readers-place) in `b1_arena_plans[]`.
- `include/kui/game_memory_fit_catalog.inc`: the row of [5.3](#53-the-three-numbers) with its first
  two values, the end word. Name it `kui_memory_fit_quake3_us`.
- `src/loader/vmu_native_heap_probe_stage.c`, after V-Rally's block (line 1316), a block of its own:
  if the place is `0C54B460` and the matched memory row is not this one, whole, the launch stops on
  `HEAP START NOT MOVED`.
- `tests/test_games_native_witness.py`: the pinned hash of the start-up part moves, because the new
  stop lies inside it. The stop can only refuse a launch. V-Rally's commit shows the comment to write.
- Tests as in that commit: the memory row (`tests/test_game_memory_fit.c`, `.py`,
  `tests/test_stage_memory_fit.py`), the place (`tests/test_vmu_native_heap_b1_arena.c`,
  `tests/test_native_game_stack.py`), and a new `tests/test_native_quake3.py` for the switch and the
  row. In R1 it expects two values in the row.

**R2. The sound channels.** The third value of the row, `040816`: `E010` to `E00E`. The new test then
expects three values and the CRC-32 `0FA92117`.

**Recipe commit.** `docs/evidence/pack-quake3-cdda-build/build.sh` and `recipes/q3`. Its first 12
digits name the reader.

### 7.3 K-UI commits

**K1. A folder in the direct start.** No disc changes with this commit.

- `include/kui/native_direct_start.h`, `src/core/native_direct_start.c`: one more field at the end of
  the row, `folder`. It is empty in every row of today, whose text does not change. A folder is one
  name of the root directory, held to the same length as a file name.
- `src/apps/games_retail.c`, in the direct start (line 1923): with a folder, look the folder up with
  `kui_game_metadata_find_directory`, copy the metadata record with that directory as its root, and
  find the file there, as line 1876 does. The size check, the check that the file lies in the data
  session, the two refusal texts and the names kept are the code of today. The log line names the
  folder.
- Tests: `tests/test_native_direct_start.c` for the field. A launch test in the manner of
  `tests/test_games_pack_route.py` on a small made-up image: a file in a folder is found; a missing
  folder, a file of that name that is a folder, a file of another size and a file only in the root
  are each refused with the text of today. The six rows of today start as before.

**K2. The disc.** One behaviour: this disc, with CD music On, starts its game on the new reader.

- `Makefile.dc`: the switch.
- `src/core/native_direct_start.c`: the row of [5.1](#51-k-ui-starts-the-game-program), behind the
  switch, with the two compile-time checks the other rows have.
- `src/apps/games_cdda_trials.inc`: `trial_q3` with the built file's path, build, payload bytes and
  CRC-32, and the disc's row: 98,692 bytes, CRC-32 `21B6B077`, the game's SHA-256.
- `src/apps/games_retail.c`, where `native_cache_b1_route` is set for the other fixed-place readers
  (lines 1377 to 1445): also for `trial_q3`, with a log line.
- Tests: the route tests of V-Rally's K-UI commit `14e5327b`
  (`tests/test_games_native_b1_route.c`, `.py`, `tests/test_native_b1_arena_route.py`), and one that
  ties K-UI's row to the built file.

Then the reader-inputs pin in `config/distribution.json`, and evidence and records in commits of
their own.

**Count:** 2 reader commits, the recipe, 2 K-UI commits, the reader-inputs pin, then evidence and
docs.

### 7.4 What stays unchanged

- With the reader switch off: every byte of every reader.
- With it on: the part of the reader that stays beside the game, the size of its memory, the map.
- Every other disc's rows, route and record. The six direct starts of today.
- This disc with CD music Off: step B's route, its stub, its reader, its page on leaving.
- The disc's default setting, menus, the updater. Nothing goes into Main.

### 7.5 Host checks (these and no more)

1. `python3 tools/check_gui_lines.py` from the clean checkout, with the whole history fetched, before
   the K-UI build.
2. **Switch off:** every accepted and delivered reader rebuilds to its bytes, because the
   reader-inputs hash moves: the 35 CD music readers, the 24 Windows CE files, the stand-alone New
   reader `8ba142e721b5` and the pack reader `9e2427c951f6`
   [record: [step B's build record](pack-quake3-background-spec.md#183-checks) names the scripts].
   The Windows CE recipes read `Makefile.dc`, which changes: build them before and after.
3. **The new reader against `mk-channels`** built with the same label: the part that stays beside the
   game and both small readers are equal. Only the start-up part differs.
4. The new and changed tests of 7.2 and 7.3. Step B's tests, unchanged and passing:
   `make test-pack-hook`, `tests/test_games_pack_route.py`.
5. **The study's five scripts again** on the owner's files: `rows.py`, `facts.py`, `model.sh`,
   `records.sh`, `fit.sh`. The outputs are the same. Then `fit.sh`'s check against the tree's own
   catalog in place of the scratch copy.
6. **K-UI's whole launch check on the owner's files**, first launch and second, with the built reader:
   ready, and the record names the place. `checks.sh` of Speed Devils Online (US)'s build is the
   model. Then the reader's own start checks on that record, with the stack at `8CFFFFD4`.
7. **Every other disc takes the file it took before** (`trial_routes.py` of that build). A missing or
   different `retail-native-cdda-q3.kui` refuses the launch, and no other reader steps in.
8. **This disc with CD music Off** takes step B's route: the same files, the same log lines as in the
   owner's launch record of 1 January.
9. `make test-game-vga`, `tools/check_native_test_vga.py`, `tools/stage_distribution.py --verify-gui`,
   `make test-shared-game-launch`. `boot.kui` and `runtime.kui` are identical. K-UI's size before and
   after. The ZIP's inventory matches.

Not asked for: `make test` as a whole (step B ran it at `14a69ce9`; run only the targets whose sources
change), and any emulator run.

If a step fails, stop and report. Do not widen the work to make it pass.

### 7.6 The independent read

One, by a fresh reader, Opus at high, on the reader and K-UI commits before packaging. Main
questions:

- Does anything else in the game program use the end word, the borrowed word or the number 16 at
  `8C050816`? Can a looping sound reach record 14 or 15 by another way?
- Can the start-up part ever take this place without the game's row applied?
- Does the folder lookup change the launch of any of the six root rows, or of a disc with no row?
- Is any launch with CD music Off different from `14a69ce948c1`?

### 7.7 Delivery

One manual-copy ZIP, `KUI-Pack-Quake3-CD-Music-<date>-<time>-CST-<K-UI build>.zip`, America/Chicago
time. Step B's packager (`docs/evidence/pack-quake3-delivery/`) is the model.

| Path | What |
|---|---|
| `1-COPY/KUI/runtime.kui`, `boot.kui` | The new K-UI, the same file twice |
| `1-COPY/KUI/apps/games/retail-native-cdda-q3.kui` | The new reader |
| `1-COPY/KUI/apps/games/retail-native-standalone.kui` | The stand-alone New reader, retained bytes, for launch 2 |
| `4-BACK/KUI/runtime.kui`, `boot.kui` | The K-UI it replaces (`installed` at the time of the build) |
| `README.txt`, `INVENTORY.json`, `SHA256SUMS.txt` | As in step B |

The README's first line names the build the Diagnostics page must show, and asks for no photo of it.
No game file, no user data. Record the K-UI in `docs/gui-lines.json`. The same short test list goes
into the chat with the ZIP.

### 7.8 The console round

Two launches of the one disc: CD music On, then one control with CD music Off.

**Launch 1: CD music On.**

- **Settings:** Background loading On - New (X), CD music On for this game, RAM patches Off, Virtual
  VMU Off. A real memory card in the controller: this reader has no virtual one. Cold boot.
- **Expect:** the reader's boot screen with the line `MEMORY FIT: MK-51061`. No opening films. Then
  the game's own screens.
- **Do:**
  1. Go through the menus and start a single-player match in an early arena. Play it to its end.
  2. Play a second match in the **largest arena you know, with as many bots as the menu allows**. If
     a split-screen match is easy to set up, start one as well. These ask the most of the level
     memory.
  3. Listen in both for the music, and for sounds that cut off or go missing.
  4. Save once to the memory card.
  5. In a menu, save the report: hold both triggers with A, B, X and Y for about three seconds. Do
     not add Start: that is the game's own reset.
  6. Leave through the game's menu.
- **If the game gives up while it loads an arena:** note which arena, then go on to launch 2 and load
  the same arena there.

**Launch 2, the control: CD music Off.** The same settings with CD music Off. Expect step B: the
films, the game, K-UI's page on leaving. Load the largest arena of launch 1 once.

**Bring back:** `launch-timing.txt`, `last-launch-a.txt`, `STREAM.TXT`, and one line for each launch.
A photo only of a stop page.

| What you see | What it means | Next |
|---|---|---|
| Music in the matches, both arenas load, the card saves | The plan holds | Accept. Then the owner's choice of the disc's default |
| K-UI refuses, text about the reader's file | The file is missing or another one | Copy it again |
| K-UI refuses: the game program "is not the reviewed one" | Another copy of the disc | Send the text and `last-launch-a.txt` |
| The films play with CD music On | Not the new K-UI, or CD music is Off for this game | Look at the Diagnostics line and the setting |
| `HEAP START NOT MOVED`, or `MEMORY FIT: NOT APPLIED` | The program in memory is not the one in the row | A host check |
| `B1 READER WITHOUT ITS RECORD` | K-UI sent no place | A build fault in K2 |
| A page right after the boot screen | The start-up part refused the place or the stack; the page names the check | One reading |
| A page that names a disc call | The game asked the drive for something the reader does not serve | The page's text, then one reading |
| **An arena does not load with CD music On, and loads with it Off** | **The level memory is too small by the reader's 284 KiB** | Which arena. Then a study of where else the room can come from |
| It plays without music | The game's own music volume, the sound driver or the disc calls | Raise the music volume in the game's options first. Then `STREAM.TXT` |
| The music drops out when much is going on | A channel was taken (`TK` above 0), or the music's buffer ran dry (`UND` above 0) | `STREAM.TXT` tells the two apart |
| Looping sounds missing in a busy scene | The limit of 14 | Say where. The owner's choice: live with it, or a reading of the sound tables |
| Black or frozen, no page | Not known here | `launch-timing.txt`, where it stopped, then a diagnosis at high |
| Launch 2 differs from step B | A fault in K1 or K2 | Stop. Put back `4-BACK` |

## 8. When to stop and ask

- An accepted or delivered reader does not rebuild to its bytes, or the part of the new reader that
  stays beside the game differs from `mk-channels`.
- Another disc's route or record moves, or this disc's launch with CD music Off does.
- One of the study's scripts gives another output on the owner's files.
- The independent read finds another user of a changed number, or a way to the place without the row.
- K-UI's launch check on the real program is not ready.
- The merge with Main conflicts in a file this work changes.

## 9. Choices the owner can overturn

| Choice | Made here | The other way |
|---|---|---|
| The route | A: direct start, films skipped with CD music On | B: two readers and a hand-over, films kept, several rounds ([section 4](#4-the-choice-of-route)) |
| Looping sounds | 14 at once, so that the music keeps its channels | 16, and the music may drop out when all are in use. Not recommended: Mortal Kombat Gold showed that failure |
| The disc's default | CD music Off, as today | On after a pass. The films then play only when the owner turns CD music Off |
| The control launch | One, CD music Off | None. The host checks show that route unchanged; the launch costs two minutes |

## 10. Not established

- Anything on a console with this reader.
- **Whether every arena loads with 2.61% less level memory.** The game's data files are not on hand,
  and the largest need is not known.
- Anything after the game's first file request: play, a change of arena, the sound driver beside the
  reader, the CD volume the game sets, the frame rate with the music's card work. In other games that
  work takes 5 to 6% of the time [console: [run readers](cdda-run-readers.md)].
- Whether the game ever plays more than 14 looping sounds at once.
- Which timers the game uses in play.
- Whether the game program plays films of its own after the start. None was looked for.
- The page on leaving the game with this reader.
- The memory card, keyboard, mouse and modem paths. Online play was not looked at.
- A call through a table of addresses into the sound library's voice layer. The wide walk makes it
  unlikely; it cannot rule it out.
- The European disc. Its game program, `Q3_EUR.BIN`, is not on hand. No row here is for it.

## 11. Corrections to earlier pages

- [The layer 2 study](pack-layer2-study.md), section 7, step C: "The same with the CD music reader",
  on Opus from step B's spec. Step B did not build the hand-over machinery that sentence assumed: its
  reader lies below the games and needs none. The music reader cannot lie there, so "the same" would
  now mean route B here, most of it new. This plan takes the direct start in its place.
- [The F2 spec](cdda-f2-handover-spec.md), section 6, on Quake III: "the launcher may also set a
  directory for the game". Read now: the intro names the root folder and audio track 4, and the game
  uses neither unless the flag is 1 ([3.2](#32-the-launchers-notes)). "Their `GINSU.INI` files are
  not on hand": the owner's files have none, and the facts were read in the programs. Its third
  reason, that the disc failed with CD music Off too, ended with step B.
- [The coverage plan](cdda-coverage-plan.md), line 309: "Not worth trying: … Quake III Arena (its own
  loader overwrites the reader)". That holds for the launcher. It is not true of the game program.
- [The finish roadmap](cdda-finish-roadmap.md), lines 331, 346 and 901: Quake III ×2 "fail with CD
  music Off too". The US disc plays with CD music Off since step B [console].

## 12. Model and effort

| Step | Model | Effort | Why |
|---|---|---|---|
| The build | Opus 5.6 | high | Rows in tables that exist, one small lookup, and checks that ran on the PC. Builds are never Fable's |
| The independent read | Opus 5.6 | high | One read |
| Packing, records | Opus 5.6 | medium | |
| Reading the result | Opus 5.6 | medium if a page or the report names the cause, high if not | |
| If an arena does not load | Fable | max | Where else 284 KiB can come from in a game with no spare memory is the hard question of this disc. Only with the owner's OK |

Ultracode off for all of it.

## 13. The build

Built on Opus 5.6 at high, as sections 5 to 7 say. Record, results and the independent read:
[evidence](evidence/pack-quake3-cdda-build/README.md).

- **K-UI `62f1fa7166a0`**, 4,144,712 bytes, 480 more than `14a69ce948c1`. **Reader `80b31282e52c`**.
- ZIP `KUI-Pack-Quake3-CD-Music-01JAN2027-1724-CST-62f1fa7166a0.zip`. The round is 7.8.
- Every check of 7.5 passes. None of the stops of section 8 came up.
- Beyond the plan: the new reader file in K-UI's problem report list, which the independent read found missing.

## 14. The first round and the clock

Console, 1 January 2027, K-UI `62f1fa7166a0`, reader `80b31282e52c`: the game starts without the films, a match with three
bots loads and plays, the sound effects are normal, **and there is no music**. The saved report names the cause: the game
asked for 13 plays and the reader dropped all 13, clock lost.

The disc library's routine that closes a file sets timer 0 to another rate, with an interrupt, each time it runs. The
music's time is taken from that timer. Section 6 missed it: its row "Timers" looked at which timer the reader can take for
itself, not at the one it reads.

The fix is a fourth halfword in the row of 5.3 (`109CB6`, `9394` to `A0CF`; the program then has CRC-32 `70180E34`): a branch
over that stretch. Reader `e87ba30e1b83`, K-UI `a7c675bbcd79`. Record: [evidence](evidence/pack-quake3-cdda-clock/README.md).
One launch is asked for, without a control: the first round showed that the level memory holds for a match with three bots.

**Result, the same evening: pass.** 5 plays, none lost, 178 seconds of music without a gap, in a big arena with three bots.
Known issue: going from a match back to the main menu took long, cause not established; the owner accepts it. Both are in
the [evidence](evidence/pack-quake3-cdda-clock/README.md#the-console-result-1-january-2027-pass).
