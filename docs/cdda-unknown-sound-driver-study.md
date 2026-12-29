<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: the sound driver AICADRV (Guilty Gear X, its sample, What's Shenmue, Idol Janshi)

**Built 27 December 2026 (UTC): Guilty Gear X, reader `a0cc89187fe1` with K-UI `4608641b5551`** ([record](evidence/cdda-ggx-build/README.md)). Checked on a PC.

**Console, 27 December 2026: the game runs; the fights have no music** [console, owner's word and report]. The cause is the clock, and this page had
it wrong (section 3, corrected). **The game sets the console's timer 0 back to its start in every frame,** and the reader keeps its time by that timer.
What it is: [the console round](evidence/cdda-ggx-build/README.md#the-console-round-27-december-2026). **The fix, two more values, works:**
reader `264290f1b7ce` with K-UI `c720c8237f47` ([record](evidence/cdda-ggx-clock-build/README.md#the-console-round-27-december-2026)). "Guilty Gear X worked" [console, owner's word and report].

**The sample disc:** its first build stopped at the start on the console. Its fix, reader `ed9fb52cc180` with K-UI `486945561b22`, plays with music on the console (27 December), with nine short gaps in 205 s that the full game does not have; their moment is not known, their likely cause is ([study](evidence/cdda-ggs-gap-study/README.md); [record](evidence/cdda-ggs-guard-build/README.md#the-console-round-27-december-2026)). A [fix for the gaps](evidence/cdda-ggs-timer-build/README.md) is built, not run yet. For any later place: **a file may not touch the 32 bytes under the reader either.** Section 6 is the plan from before.

Written 24 December 2026 (CST). Cause 11 of [what is left](cdda-what-is-left.md). Paper work: nothing was built for
delivery, no source changed, and nothing ran on a console.

Tags: [program] read in the disc's own program; [code] read in this repository at `d6d839b8`; [host] a host run
([evidence](evidence/cdda-unknown-sound-driver-study/README.md)); [console] the owner's runs; [record] an earlier
document; [inference]; [estimate].

**Second reader, 25 December 2026 (UTC).** The cause, the fix, the recommendation, the first step and the odds stand.
**One place in the spec was wrong and could have cost the first launch its music:** the music's place in sound memory
could lie inside the echo memory of the game's sound driver. It is moved. Nothing else was found that would stop the
disc at its first launch and that this page does not name.

- **Checked:** every script came out the same again. The launch record, the room, the sound trial and the stand-alone
  check also came out the same on the newer source (`691b5806`; at `563846e0` the files of this spec are the same). Read
  again in the program, with other tools: the start-up and the borrowed call, both replaced functions, every file load,
  which sound packs are loaded together, the exits, the tasks and their stacks. New runs: the game's own sound driver
  with its echo memory in all four sizes, and three of the reader's own checks that the page had not run (section 3). No
  other table of K-UI names this disc.
- **Corrected:** the music's place (3, 5.2, 5.5). The start-up model had never counted reads; it does now, and there are
  none (4.1). What lies inside and behind the moved picture buffer (4.1, 7). The build's base has moved (5.1). One host
  check named a command that does not exist, and the standing tests that must learn the new row are named now (5.4). A
  longer music buffer does not simply fit, and two texts of the report were not its own words (5.5).
- **Added:** why the new place and the reader's start-up part do not meet, and what else is different from B1's places
  (4.1); three rows in section 3; and that this reader must be built without Cleopatra Fortune's switch (5.1, 9).

## In short

**Guilty Gear X can be given its CD music. The other three discs are not worth a build now.**

- **What is wrong with Guilty Gear X.** Four things in a row. Earlier pages knew the first and the third.
  1. K-UI does not know how this game sets up its controllers. That is the refusal you see today.
  2. **The game wipes the memory the reader would take.** It has a memory manager of its own on the same place, and
     fills all of it with zeros right after the reader has moved in.
  3. The reader does not know the game's sound driver, so it would stay silent.
  4. **The fights would be silent even then.** The game asks for the fight music in a form our reader refuses.
- **What fixes it.** The reader learns the controller set-up and the driver, and accepts the fight music's request. It
  also changes 51 small values in the game's program before the start: the picture buffer moves up a little, the menu
  tunes load somewhere else, and two sound channels stay free for the music.
- **What it costs.** One reader file for this disc, one K-UI, one launch, no control.
- **Can it be built now?** Yes, no file is missing. **But wait for one result that you can already give:** the first two
  games of the six-game ZIP. This fix gives the reader its memory in the same new way, which has never run on a
  console.
- **Odds at the first launch** [estimate]: about 4 in 10 now, about 5 or 6 in 10 once that new way has worked.
- **Your next step:** run Tokyo Xtreme Racer (US) and TrickStyle (US). The Yamazaki ZIP holds the reader for them too,
  so its K-UI serves for both rounds. If either game plays with music, say "build Guilty Gear X".

| Disc | Verdict |
|---|---|
| **Guilty Gear X** | Worth it: 34 music tracks. The build spec is in section 5 |
| **Its sample disc** | After Guilty Gear X works. Same cause, needs its own values. Most of its tracks are ten seconds of filler |
| **What's Shenmue** | Not worth a build. A trailer disc on an old Sega kit K-UI cannot read at all; five tracks |
| **Idol Janshi** | Filed under the wrong cause. It uses a sound driver we know. What it lacks is a place for the reader |

## 1. The discs

| Disc | Region, product | Program `1ST_READ.BIN` | Its sound driver | CD music tracks |
|---|---|---|---|---|
| Guilty Gear X | Japan, `T-2402M` V2.000 | 1,480,640 bytes, CRC-32 `8E04D305`, SHA-256 `bfd800e9...a7fc8dc5` | AICADRV 1.78a, 59,336 bytes | 34 (tracks 4 to 37) |
| Guilty Gear X, sample | Japan, `6107937` | 1,419,392 bytes, CRC-32 `3D6E0E02`, SHA-256 `b9126b5f...4b8fbb70` | the same file | 10 real ones; the others are 9.8 s of filler |
| What's Shenmue | Japan, `6107179` | 2,491,396 bytes, CRC-32 `E3A8B1C7`, SHA-256 `b9c5afc8...48b6216e` | AICADRV 1.70b, 57,216 bytes | 5 (4 to 8; two are jingles) |
| Idol Janshi wo Tsukuttyaou | Japan, `T5703M` | 995,184 bytes, CRC-32 `3DE79A17`, SHA-256 `df27c542...dfd5a22d` | **MANATEE 1.01.38**, not AICADRV | 12 (4 to 15) |

All four programs ask the drive for CD tracks [program]. So none of them is a disc whose music nobody asks for.

## 2. Guilty Gear X: why it fails

### 2.1 K-UI refuses the controller set-up

- The game registers **6** controller lists. K-UI and the reader accept 12, or 13 for Lake Masters Pro alone
  [program; code: `vmu_native_layout.c:393`]. The number also sets how far apart the two send buffers lie: `0x1800`
  bytes here, `0x3000` for everyone else.
- So with CD music On, K-UI says "Only standalone New can take this game, but it has no CD music. Set CD music Off"
  [code]. With CD music Off the stand-alone reader takes the game: it does not look at the controllers [code, host:
  `serial_family.txt`].
- Everything else in K-UI's check passes today: the memory pool and the three ways out of the game [host]. An earlier
  page says that the exits fail too. They no longer do.
- With the count allowed for this one program, K-UI makes its launch record, replays it, and the reader's own check
  passes on the memory the game's start-up leaves [host: `record.txt`].

### 2.2 The game's own memory manager lies on the reader's place

- Sega's memory pool is `0C190000`-`0C300000`. The reader takes the bottom `0x47000` bytes of such a pool.
- The game starts **a manager of its own on exactly the same range**. It fills all of it with zeros, once at the
  start and again at every scene (17 calls of `8C025F10`) [program]. The reader would be wiped within the first second.
- The log would look good up to that point: K-UI accepts that pool.

### 2.3 The sound driver

- AICADRV hands out all 64 channels of the sound chip and keeps none back. The reader needs two that no sound of the
  game's ever gets.
- The channels stand in one list inside the driver, with a counter word beside it at sound memory `0xB300`. **One
  32-bit value written there at the start takes channels 62 and 63 out for good** [host]. Section 3 has the numbers.

### 2.4 The fight music's request

- Most games name a track. For the fights (tracks 4 to 22) and the ending (23), Guilty Gear X gives the drive a start
  and an end address straight from the disc's table of contents (`8C074634`, `8C07AA62`) [program]. The table keeps two
  marks in the top byte of each address, and the game leaves them in.
- A real drive looks at the lower 24 bits only [inference: the game plays its music on a console].
- **Our player compares the whole number and refuses all of them**: 0 of 20 requests accepted. With the upper byte left
  out, 20 of 20, each at its own track [host: `play2_toc.txt`].

## 3. What could stop it next

| Question | Answer | Basis |
|---|---|---|
| Is there room in the reader? | Yes. The resident part has 1,856 bytes left; with these changes 832 | [host: `worker_room.txt`] |
| Do the two channels stay ours? | Yes. 60,000 random sounds and 12,800 random commands, by the driver's own code: never handed out, never written | [host: `model_ggx_store.txt`] |
| Does the game miss them? | Little. It has 62 instead of 64. When all are busy the driver cuts a playing sound or drops the new one, as it does today | [host, inference] |
| Can the driver's start undo the write? | No. The game's library waits for the driver's ready word, and the list is made before it. The driver starts once | [program] |
| Is there room for the music in sound memory? | Yes: `0x1DC400`-`0x1DFFFF`. The fullest scene, the character select, ends at `0x1DC3EC`. The driver's echo memory begins at `0x1E0000` at the lowest. Its size is set by the game's first sound pack, which is not on hand, so this place was chosen to hold for all four sizes | [program, host: `music_place.txt`] |
| Does the reader's sound output work beside this driver? | Yes in the model: right place, right channels, silent if the write is missing. The buffer holds 347 ms (*corrected 27 December 2026:* the reader keeps at most 293 ms ahead in it). A quarter-second gap in the card's data does not break the music; 68 ms are left then. A buffer of 276 ms played cleanly in Spec Ops and Toy Commander | [host: `sound_trial.txt`; console: [fix A](cdda-fix-a-result.md)] |
| Which clock? | *Corrected 27 December 2026.* This page said that the game leaves timer 0 as the reader needs it. Its rate and its reload value are right, but the main loop stops it and sets it back to its start in every frame (`8C08AD90`, called at `8C0763E6`). That is why the fights are silent | [program, console] |
| Volume | The game sets the CD level after every play. The reader reads that level | [program, code] |
| Other disc calls | Reads, play, pause, status, table of contents, reset: all known | [program] |
| Waiting loops | Two scenes wait until the drive says "playing" after a play. The player says so | [program, code] |
| Exits and restarts | Three exits, all known. The button reset stays inside the program: no second start of the pool, the pads or the sound driver | [program, host] |
| Second program | One: `HOMEPAGE` in the main menu loads the Dream Passport browser. Not covered, so the test must not pick it | [program] |
| The stack at the borrowed call | `8C00F3CC`, where the reader expects it | [host] |
| The stacks of the game's own tasks, 1 to 32 KB | No risk. The disc library's interrupts use a stack of their own, and the reader takes at most 76 bytes before it changes to its own | [program, code] |
| The reader's low part, `8C004000`-`8C007FFF` | The game leaves it alone in the start and seven scenes. Before the borrowed call it also leaves the memory of the reader's start-up part alone (4.1) | [host: the same model on these ranges, run once by the second reader] |
| Three more checks of the reader: the serial card's interrupts, at the moment it moves in and in the running game; its gate on the controller library's lock; and that none of the 24 places it must protect lies in its own home | All pass | [host: `record.txt`] |
| Card layout slots | 76 at least, of 160. So the image may lie in up to 122 pieces | [record: `cdda-track-map`] |
| Timer 2 (the fault of 14 December) | Not reached: this game never reads it live | [record: `cdda-tmu2-reload-count`] |

What still has no answer is in section 7.

## 4. The fix

### 4.1 A place for the reader

| Option | Judgement |
|---|---|
| Bottom of Sega's pool, as for most games | The game wipes it (2.2). No |
| Make the game's own memory smaller | The winner scene needs 1,314,008 of 1,507,328 bytes, and the fights need an amount that depends on files we do not have. No |
| Make the picture buffer smaller | The library checks for overflow only after the frame. A full scene could write over the reader. No |
| **Top of memory: `8CF72000`-`8CFB9000`** | **Chosen.** Nothing is made smaller. Two things move |

The two things that move:

- **The picture buffer** (256 KiB, the list of what to draw) goes from `0CF9C000` to `0CFB9000`. One address in the
  program.
- **Five menu tunes** (character select, stage select, versus and so on; they play from sound memory) load at
  `0CE39000` today, and the largest ends inside the reader's place. The game always loads them while its own memory is
  empty. So they load there instead, on their way to the sound chip. One small function is replaced in place.

| Memory | Today | With the fix |
|---|---|---|
| `0C190000`-`0C300000` | the game's own memory | the same; menu tunes pass through while it is empty |
| `0C300000`-`0CE39000` | cockpit, effects, both fighters, stage | the same |
| `0CE39000`-`0CF72000` | loading area | the same; the highest other file ends at `0CF71800` |
| `0CF72000`-`0CFB9000` | ends of the largest tunes, start of the picture buffer | **the reader** |
| `0CFB9000`-`0CFF9000` | picture buffer, its unused rest, two check words of the game's at `0CFF6000` | **picture buffer, same size** |
| `0CFF9000`-`0D000000` | unused | unused |

Run in the start-up model with the edits, the start and seven scenes (title, character select, stage select, versus,
profile, winner, opening) neither read nor write the reader's place. Without the edits the start alone writes 64,012
times there and just above [host: `startup_model.txt`]. A fight could not be run: it needs files that are not on hand.

Two things about the moved picture buffer:

- **The two check words now lie inside it.** The game writes them at its start, before it draws, and looks at them once a
  frame. If they differ it calls a function that is empty (`8C025D50`). So nothing happens [program].
- **Less spare memory lies behind it:** 28 KiB, where 144 KiB lie today. The picture library does not look at the size
  while it writes. It looks at the end of the frame, and throws away a list that is larger than the buffer [program]. So
  a frame that needs more than 284 KiB would now run past the end of memory. Such a frame already shows no picture
  today, so none is expected [inference]. The model cannot tell: its files are empty, and its fullest frame takes 4,992
  bytes.

K-UI cannot start such a program with its everyday reader. This is the memory form of [round B1](cdda-b1-build-spec.md),
the six-game ZIP of 24 December: a home outside the pool, from a table with one row for each program.

It is the first such home above the reader's own start-up part; B1's six lie below it. The two do not meet. That part
works from `8CE00000` to about `8CED9100`, and its stack runs from `8CFF0000` down to `8CFE0000`. Its own test of a home
accepts this one [code; host: `record.txt`, "clear of the stage yes"].

Two more facts about this place, both harmless:

- The reader clears K-UI's leftovers only below `8CE00000`. So this home is not cleared before the game starts, as B1's
  six are. The reader writes each part of its home before it reads it [code].
- While the game runs, the reader stops it if a disc read reaches into the home or the 32 bytes below it [code:
  `src/loader/vmu_native_background_resident.c:59`]. No file does: the highest ends at `0CF71800` [program:
  `loadends.txt`].

### 4.2 Two sound channels

| Option | Judgement |
|---|---|
| **The game's program writes the value itself, right after the driver's start** | **Chosen.** 11 of the 51 values. The highest byte, `4B`, is a mark the reader looks for |
| The reader stops the driver for a moment and takes the two | Works in the model too (`model_ggx_lock.txt`), but needs more code and a wait on the sound chip's bus. Kept as the spare |

If the mark is missing, the reader stays silent and says so. It never plays over the game's sounds.

### 4.3 The music's request

The reader looks at the lower 24 bits of both addresses. This gets its own switch: other games might need it later.

## 5. Build spec (Guilty Gear X)

### 5.1 Base

- **Program:** `1ST_READ.BIN`, 1,480,640 bytes, CRC-32 `8E04D305`, SHA-256
  `bfd800e913e3940a2d8278d9e6e4624a4fb58e4a003a7eef665ee9a2a7fc8dc5`.
- **Source:** the head of this thread's branch when the work starts. It must contain round B1 (reader
  `9b45e89e94cc`), Yamazaki's K-UI `805766aa1783` and Cleopatra Fortune's reader `2109d2a0ef78`. On 25 December that is
  `563846e0`, and it holds all three. Since `691b5806` it has taken in documents and the other thread's work on K-UI's
  menus. No file that this spec changes is touched by it, but a K-UI built from here carries those menus too, so the
  ZIP's README must say so.
- **Line numbers** in this page are those of `d6d839b8`. On `691b5806` and `563846e0` these have moved; the others
  named here have not. The trial copies (`six_inputs.py`, `sound_trial.py`) apply to all three [host].

  | File | `d6d839b8` | `691b5806` |
  |---|---|---|
  | `src/core/vmu_native_layout.c` | 389-393, 867-877, 1672 | 395-399, 873-883, 1706 |
  | `src/core/vmu_native_resolution_cache.c` | 359-361 | 369-371 |
  | `src/apps/games_native_cache.inc` | 987 | 999 |
  | `src/apps/games_retail.c` | 1338, 1341, 1347 | 1341, 1344, 1356 |

- **Reader recipe:** `docs/evidence/cdda-run-fix/recipes/standard` with its `build.sh`, plus `TOY_B1_ARENA=1` and the
  switches below. SCI3, as every new reader. Build it in its own folder under its own label. **Leave `TOY_PD202` off**,
  Cleopatra Fortune's switch (off is the default). Its gate on the controller library's lock takes the place of the one
  this game needs, and the reader would refuse the game [code: `src/loader/vmu_native_sdk_coherence.c` and
  `_stage.inc`; host: `record.txt`].
- **File:** `KUI/apps/games/retail-native-cdda-ggx.kui`. Like B1's file, it can start only the programs in its memory
  table: B1's six and this one. K-UI sends it this one alone.
- **Every switch is off by default**, so every other reader keeps its bytes.

### 5.2 Commits, one behaviour each

**Reader and shared code**

1. **Six controller lists, for this program only.** Switch `KUI_NATIVE_GGX6` (`TOY_GGX=1`, in `FLAGS` and
   `NATIVE_FLAGS` like `TOY_LAKE13`; `GUI_GGX=1` for K-UI's objects like `GUI_LAKE13`). The full change, tried on the
   host, is in [`six_inputs.py`](evidence/cdda-unknown-sound-driver-study/six_inputs.py). It goes beside Lake Masters'
   lines, **but not inside their `#if` blocks**: this reader is built without Lake Masters' form. With both, only 64
   bytes stay free in the worker.
   - New `include/kui/native_ggx6.h`: `kui_native_ggx6_image()`: 1,480,640 bytes, load `8C010000`, the uniform driver
     family, the full SHA-256.
   - `include/kui/vmu_native_runtime.h:10`: bank distance `0x1800` for 6 inputs.
   - `src/core/vmu_native_layout.c:389-393`: count 6 passes only for this image, after the start call, with start call
     `8C0101F0`, input table `8C0B1778`, index table `8C09CFDC`, send area `8C114670`.
   - `:867-877`: the record's own check: send base `AC114680`, six inputs, slots 0, 1, 2, 6, 7, 8, input `i` at
     `8C1115B0 + i * 0x820`. `:1672`: the index is read again for 6 inputs, as for 13.
   - `src/core/vmu_native_runtime.c:78-81, 158`: the bank distance, and 12 receive places in use.
   - `src/core/vmu_native_resolution_cache.c:359-361`: 6 inputs if and only if it is this image. The record keeps kind
     6; Lake Masters' kind 8 lines need no counterpart.
   - **The gate, in K-UI alone.** In `src/apps/games_native_cache.inc`, right after the record is made (before
     line 987): 6 inputs without this route's flag (`native_cache_b1_route`, commit 6) count as "not recognized". That
     is today's answer in every other setting. Do not leave this to `kui_native_reader_admits_sdk_proof()` as Lake
     Masters does: its refusal says "install a newer reader" with Virtual VMU On, where today the stand-alone reader
     takes the game. No new bit in the reader's entry is needed, because the route takes only the file whose label,
     size and CRC-32 are in its row.
2. **The memory row.** Switch `KUI_NATIVE_GGX_ARENA`, on the stage's objects and K-UI's. One row at the end of
   `b1_arena_plans[]` (`src/core/vmu_native_heap.c`): size, SHA-256, load `8C01014A`, call `8C01014C`, address word
   `8C0101AC`, its function `8C0C65B0`, begin `8CF72000`, `0x47000` bytes.
3. **The 51 values.** Switch `KUI_NATIVE_GGX_FIT` (needs `TOY_MEMORY_FIT=1`), a row in
   `include/kui/game_memory_fit_catalog.inc`: `T-2402M`, `V2.000`, `J`, 1,480,640 bytes, CRC-32 `8E04D305`. The new
   values come from `ggx_edits.py list`, the expected ones from the owner's program at build time:

   | Place (file offset) | Values | What they do |
   |---|---:|---|
   | `0x318`, `0x31A` | 2 | The picture buffer's address: `0CFB9000` |
   | from `0x63C48` | 38 | The tune loader (`8C073C48`): load into the game's empty memory at `0C190020`, send to the sound chip, start that memory again. With a block in use there it loads nothing and reports that it is done: that tune would be missing, but no scene would hang |
   | from `0x6423E` | 11 | The end of the sound start (`8C07422A`): write `4B003E02` to `A080B300` with the game's own function. This takes the place of a debug message |

   Two of the 51 already have their new value. The stage works out its record on the unchanged program and writes the
   values just before the jump into the game, as for Speed Devils and Space Race [code: `retail_stage.c:1811`,
   `kui_native_vga_handoff()`]. So commits 1 and 2 see the original program.
4. **The driver family.** Switch `KUI_TOY_CDDA_AICADRV` (needs `KUI_TOY_CDDA_AUDIO64`), in
   `src/loader/toy_cdda_output.c`. The full change, tried on the host, is in
   [`sound_trial.py`](evidence/cdda-unknown-sound-driver-study/sound_trial.py):
   - `KUI_TOY_CDDA_FAMILY_AICADRV = 8` in `include/kui/toy_cdda_survey.h` (1 to 7 are taken). In
     `tools/toy_cdda_report.py` its name in `FAMILY` and its place in `SPARE` (`8: 0x1DC400`); without the second the
     tool says that the report does not hold the place.
   - `family_of()`: version word `2F324D41` ("AM2/"), before the line that refuses a fourth byte.
   - `count_at()`: `0xB238`, for the report only.
   - `records()`: read `0xB300`. Highest byte `4B` and lowest byte 2 or more: both channels are ours. Else reason 4,
     "records prove nothing" in the report tool.
   - `place()`: `0x1DC400` to `0x1E0000`: 15,296 samples, 347 ms. **There is no slack on either side** (section 3).
   - The clock (*27 December 2026: not so, section 3*), the drift allowance, the key-off before key-on and the late restart: as for AUDIO64 (lines 516, 867,
     1593, 1640, 1775, 1852). Its take, stop and pitch rules (1461, 1662, 1729) stay AUDIO64's alone.
5. **The request's lower 24 bits.** Switch `KUI_TOY_PLAY2_FAD24`, in `src/loader/toy_cdda_player.c:295-299`: both
   addresses `& 0xFFFFFF` before `play2_range()`.

**K-UI**

6. **The route.** `src/apps/games_cdda_trials.inc`: the reader (path, label, size, CRC-32 of the built file) and one row
   (`T-2402M`, `V2.000`, `J`, 1,480,640, `8E04D305`, SHA-256). `src/apps/games_retail.c:1338`: this reader also sets
   `native_cache_b1_route`. `Makefile.dc`: `GUI_GGX` (default 1, needs `GUI_B1_ARENA=1`, 0 withdraws
   it) for commits 1 and 2 in K-UI. Two lines of the log need their own words on this route: "this program takes the B1
   arena reader" (`games_retail.c:1341`) and "music plays with MANATEE, NAMIHEI or AUDIO64 drivers only" (`:1347`, shown
   at every launch with CD music). The newest model of a route for one program is Cleopatra Fortune's (`a2eb65f4`, with
   `tests/test_games_native_pd202_route.py` and `.c`).
7. **The reader-inputs pin**, after check 1.

Documents and evidence go into commits of their own.

### 5.3 What stays unchanged

Menus, start-up, updater, every other reader file and its route, the resident code of the other readers, and the owner's
settings. With CD music Off, Guilty Gear X keeps the reader it has today, the stand-alone one. The two reader files of
the open ZIPs (six games, Yamazaki) keep their bytes.

### 5.4 Host checks

1. **Every accepted and delivered reader rebuilds to its bytes** (twelve with runs, fifteen before runs,
   `9b45e89e94cc`, `091554d03891`, `2109d2a0ef78`, `8ba142e721b5`, `f6419bb24044`, and any delivered since), and the 24
   Windows CE recipes.
2. **The new reader against B1's recipe under the same label:** only the stage, the controller-layout objects, the sound
   output and the player differ. Room: the worker keeps about 832 bytes; the low reader and the helper do not change.
3. **The scripts of this study on the real source instead of the trial copies:** `ggx_record.sh`, `ggx_edits.py`,
   `startup_model.sh`, `sound_trial.py`, `play2_toc.sh`. Same answers. `music_place.py` needs no source; its place must
   be the one in the built reader.
4. **The tables:** `tests/test_vmu_native_heap_arena.c` and `tests/test_game_memory_fit.c` with the new rows. Each row
   refuses every other program at hand, B1's six and the sample disc among them. **These standing tests must learn it
   too:**
   - `tests/test_games_native_b1_route.py` fails as soon as the table has a seventh row. It wants exactly six, all of
     them `trial_b1`'s, and the line that sets the route's flag word for word.
   - `tests/test_vmu_native_heap_b1_arena.c`, `B1_ARENAS` in `tests/test_native_game_stack.py` and the switches of
     `tests/test_native_b1_arena_route.py` know the six alone. They would pass and miss the new home.
   - `tests/test_game_memory_fit.c` with its `.py`, and `tests/test_stage_memory_fit.py`, have one option for each reader
     with such a row (`--yamazaki` is the last). This row needs one as well.
5. **Controllers:** the layout, runtime, live and record tests with the six-input case, and one changed byte in every
   pinned word.
6. **Sound output and player:** the existing sets (`toy-cdda-output-host-test`, `-driver-check`, `-audio64-check`,
   `-audio64-take-check`, `-audio64-pitch-check`, `-mutation-check`, `toy-cdda-drive-host-test`) give the same results
   with the switches off. A new set holds the cases of `sound_trial.py`, and one for the raw table words.
7. **All 426 programs** through K-UI's launch check, before and after, CD music On and Off, Virtual VMU On and Off: only
   Guilty Gear X with CD music On moves, from refused to ready.
8. **The launch path with the packaged file:** the row takes this file; a missing or different file gives the refusal
   text and no other reader.
9. **VGA:** `make test-game-vga` and the linked check. **Stack bounds and linked checks** as for every reader.
10. **K-UI:** `python3 tools/check_gui_lines.py`, `python3 tools/stage_distribution.py --verify-gui ... --stage ...`
    (there is no `make verify-gui`; the two options go together, as in
    [B1's build](evidence/cdda-b1-build/README.md)), `make test-shared-game-launch`,
    `tests/test_games_native_witness.py`; `boot.kui` equals `runtime.kui`.

**One independent read** of the seven commits, then one round of fixes.

### 5.5 The console run

- **Give the owner:** one ZIP by manual copy with `boot.kui`, `runtime.kui` and the reader file, and the way back.
- **One launch. No control:** only one named program changes, and checks 1 and 7 cover the rest. No video.
- **Settings:** CD music On, Background loading New (X), RAM patches Off, Virtual VMU Off. First confirm K-UI's build on
  the Diagnostics page.
- **In the game:** let the title run. `ARCADE`: choose a fighter and play **two fights**, one of them to the end. Then
  `OPTION`, `SOUND TEST`: three or four tracks. Then the button reset (A+B+X+Y+Start) once, and one more fight.
- **Do not pick `HOMEPAGE`** in the main menu. It leaves the game for a browser the reader does not cover.
- **Save the report** at the end: both triggers fully pressed with A, B, X and Y.
- **Bring back:** `launch-timing.txt`, `STREAM.TXT`, a photo of page 2/2, and one line on what you heard.

| What the owner sees | What it means | Next |
|---|---|---|
| Music in the fights and the sound test, menus sound right | The fix works | Accept the disc. The sample disc can follow |
| K-UI refuses the game | The route; the text says which check | Read `launch-timing.txt` |
| `MEMORY FIT: NOT APPLIED` during the start | The program is not the one in the row | Compare its CRC-32 |
| `B1 READER WITHOUT ITS RECORD` | K-UI sent no record, or another program's | K-UI's side, commit 6 |
| A stop page or black screen before the title | The memory form or the controllers. If the six-game ZIP stopped the same way, the form | The page names the check |
| It plays, but the picture tears, flickers or loses parts | The moved picture buffer | Another place for it |
| Menu tunes missing or noisy, fights right | The tune loader's 38 values | Its own check |
| No CD music at all, report says "records prove nothing" | The value at `0xB300` was not there | The sound start's 11 values |
| No CD music at all, report says "no admitted driver" | The driver's first word differs | Commit 4 |
| Sound test plays, fights silent | The request's form | Commit 5 |
| Music with breaks | The report's count of empty buffers | The disc's layout on the card. A longer buffer fits only if the echo memory is smaller than its largest size (section 7) |
| Music full of noise, or it starts again and again | Something writes into the music's place in sound memory. The report counts the "rings begun again" | Commit 4: another place |
| A hang in a fight, no page | Most likely the game wrote into the reader's place | Note which stage and fighters; then a RAM map |

### 5.6 Stop and ask first

- An accepted reader's bytes move, or any other program's route does.
- The worker's room is far from the 832 bytes measured here.
- One of the 51 expected values differs from the owner's program.
- K-UI's launch record for this game does not replay.
- Tokyo Xtreme Racer and TrickStyle both fail in the six-game ZIP. Then this build waits for that diagnosis.
- Anything outside the places named here has to change.

## 6. The other three discs

### Guilty Gear X, sample disc (`6107937`)

- Same driver, same controller set-up, same memory manager on Sega's pool (`8C024BCC`, 11 calls), same request for the
  fights [program]. K-UI refuses it today for the controllers alone [host].
- Of the 19 fight tracks five are real music; the rest are the same ten seconds [record: the disc's track table].
- **Wait.** Once Guilty Gear X plays, it needs its own values in the same places: a memory row, an edit row, a second
  image in `native_ggx6.h`. The edits have to be worked out for this program; the addresses are other ones. The
  music's place in sound memory has to be worked out as well, from this disc's own sound packs. Effort
  high, size small. Not before, because every fault of the first disc would be in the second.

### What's Shenmue (`6107179`)

- Same driver family. The one-value trick works for its build too [host: `model_wsh_store.txt`]. That is the easy part.
- K-UI recognises neither its controller library, nor its memory pool, nor its card interrupts [host]. It is built with
  an old kit (`pd` 1.46, "Shenmue ver. 0.50"). Each would be a new family for one trailer disc.
- Programs of the Shenmue family also run their start code over `8C004000`-`8C007EFF`, where every reader of ours
  lives [record: [Freestyle's spec](freestyle-low-keep-spec.md), [Viva](cdda-viva-stack-study.md)].
- **Not worth a build.** Five tracks, two of them jingles.

### Idol Janshi wo Tsukuttyaou (`T5703M`)

- The disc carries an AICADRV file, but the program loads `MANATEE.DRV` 1.01.38, which our reader has played in many
  games [program].
- What stops it: K-UI finds no memory pool of Sega's in it, and refuses its controller set-up [host]. That agrees with
  [the sizing of group E](cdda-ef-sizing-study.md).
- **Move it to the group that gets a home outside the pool** (round B1's form). It would need a layout rule, a RAM map
  from the owner, and a table row. Low priority: one Japanese disc with 12 tracks, and a RAM map costs a launch.

## 7. Not established

- Anything on a console. The new memory form (round B1) has not run yet either.
- A fight in the model: its files are not on hand. That no part of a fight writes into `8CF72000`-`8CFB9000` rests on
  reading: every constant that names an address up there, every file load, and the call paths of the scenes. A write
  through a computed address could still go there.
- Whether a real drive ignores the upper byte of command 21's addresses. If it did not, the game would have no fight
  music on a console either.
- How full the picture buffer gets in a fight. Its size does not change, but less spare memory lies behind it (4.1).
- How large the driver's echo memory is. The first sound pack says so (`BGM24.BIN`, byte `0x13` of its header), and it is
  not on hand. The music's place holds for all four sizes (16, 32, 64 and 128 KiB). The packs' lengths are the files'
  lengths in the disc's list; the game copies the length that stands in the pack itself [inference: the same].
- How the music sounds beside the game's effects.
- The sample disc's edits. Idol Janshi's memory.
- Other discs that carry an AICADRV file (Shenmue and Shenmue 2, Alien Front Online, Dreamcast Generator, YS Game Works
  Vol. 1, Dreamcast Magazine GD Vol. 8, which has a Guilty Gear X demo). Not looked at. None is in cause 11.

## 8. Corrections to earlier pages

| Page | It says | Now |
|---|---|---|
| [what is left](cdda-what-is-left.md), cause 11 | Idol Janshi belongs to it; sound or memory code the reader does not know | Idol Janshi does not use this driver. Guilty Gear X has two more causes (2.2, 2.4) |
| [per-game triage](cdda-per-game-triage.md), "No allocator, family or sound driver" | Guilty Gear X: AICADRV | The controllers come first, then the game's own memory manager, the driver, the request |
| [groups C and D](cdda-groups-c-d-study.md), D6, and [the later pass](cdda-groups-b-d-after-e1-study.md) | "Guilty Gear X fails the exit check too" | It passes today |
| [finish roadmap](cdda-finish-roadmap.md), D6 | "A layout rule ... low value" | A layout rule alone gives a game that wipes the reader |
| [CD audio list](cd-audio-corpus.md) | Counts discs that carry an AICADRV file | A disc can carry the file and use another driver |

## 9. Next steps

| Step | Who, effort |
|---|---|
| 1. Run the first two games of the six-game ZIP | The owner. Two launches that are already planned |
| 2. Build Guilty Gear X from section 5 | Opus, high. Every part has a precedent: Lake Masters' lists, B1's memory row, Speed Devils' edits, AUDIO64's sound. Size: about two rounds like Yamazaki's |
| 3. Independent read | Opus, high |
| 4. Package, records, test list | Opus, medium |
| 5. Reading the result | Opus, medium if a page or the report names the check; high for a hang without a page |
| 6. The sample disc | Opus, high, after step 5 |

**What it can share.** The reader takes only programs from its own memory table. So Guilty Gear X can later share one
file with other discs that get their home the same way: round B1's six, [round B2](cdda-b2-seven-games-study.md),
[Virtual-On (J)](cdda-virtual-on-study.md), Idol Janshi. The 24-bit rule can help any game that hands over the table's
words as they are; how many do was not counted. It cannot share a file with Cleopatra Fortune (5.1).
