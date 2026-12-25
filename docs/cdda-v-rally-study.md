<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: Test Drive V-Rally (US) and V-Rally 2 Expert Edition (Europe), study and build spec

Written 24 December 2026 (CST). Cause 3 of [what is left](cdda-what-is-left.md). Paper work: no reader and no K-UI
was built, no source changed, and nothing ran on a console.

Tags: [program] read in the discs' own programs; [code] read in this repository at `8f2bfe5d`, the parts that the
patch touches also at `691b5806`; [host] a host run ([evidence](evidence/cdda-v-rally-study/README.md)); [console] the
owner's runs; [record] an earlier document; [inference]; [estimate].

**Second reader, 25 December 2026 (UTC).** The cause, the fix, the recommendation, the first step and the odds stand.
Nothing was found that would stop a disc at its first launch and that this page does not name.

- **Checked:** every script came out the same again. Read again in both programs, with other tools: the borrowed call,
  both ends of the heap and their users, every word that could name an address in the reader's place, the card library's
  sizes and limits, the sound slots, the movies, the disc calls, the exits and the guard on the start-up. The rows were
  compared with the discs' own headers. The spec was read against the source at `691b5806` with the patch applied, and
  25 more of the existing tests passed on that copy [host: run once, no script kept].
- **Corrected:** one existing test failed with the patch as it was. It holds a hash of the start-up part, and the checks
  of 7.5 would have stopped on it. The patch now has the new hash (7.2). Option B was turned down for a wrong reason:
  the end of the heap can move too, but the game would pay for it (3.3, 5). The result table named a text that only
  K-UI's log shows. It now has the one on the screen (2, 7.7). One sentence about free memory was too wide (3.1).
- **Added:** the game leaves the memory of the reader's start-up part alone until the borrowed call, and its stack stays
  far from the reader's low memory (4).

## In short

- **What is wrong.** K-UI refuses both games. The CD music reader borrows its memory from Sega's memory pool, and these
  games never start that pool. They run their own memory, which takes everything from the end of the program to the
  top. Your memory map of 19 December showed no free place in it that is large enough.
- **What fixes it.** The reader changes six small numbers in the game before it starts:
  - The game keeps work room for eight memory cards of 1 MB each. Sega's cards hold 128 KB. With room for cards up to
    256 KB, it needs 356 KB less.
  - The game's own memory then starts 284 KB higher. The gap goes to the reader as a fixed place, as in the six-game
    ZIP (round B1).
  - Two of the 64 sound channels stay free for the music.
- **The game loses nothing.** It ends up with 72 KB more free memory than on the disc.
- **One answer covers both discs.** They are two builds of one program. The missing photo of V-Rally 2 is not needed.
- **What it costs.** One new reader file, for these two discs only, and one small K-UI change. Two launches, one for
  each game, no control. With CD music On, a memory card that shows itself as larger than 256 KB would not work in
  these two games.
- **Can it be built now?** Yes. The source change exists as a patch and passed its tests on the computer. No file and
  no launch has to come first.
- **Odds at the first launch** [estimate]: about 1 in 2 today, about 2 in 3 once a game of the six-game ZIP has played.
  The two discs will most likely pass or fail together.
- **The main risk** is the fixed place itself. No CD music reader has used one on your console yet.
- **Next step.** Your word to build it. Run it after the first game of the six-game ZIP has played.

## 1. The two discs

| | Test Drive V-Rally | V-Rally 2 Expert Edition |
|---|---|---|
| Region, product, version | US, `T15110N`, V1.001 | Europe, `T15105D 50`, V0.002 |
| Program `1ST_READ.BIN` | 2,401,060 bytes, CRC-32 `4F65A454` | 2,399,460 bytes, CRC-32 `9AD00B70` |
| SHA-256 | `7b65eb90...a1fb2bad` | `493d1e75...7e72a06c` |
| Tracks | 10: data in 1, 3 and 10; music in 4 to 9, 93 to 273 seconds each; 2 is the warning track | The same |
| Files | 170, two movies, no second program | The same |
| Run so far, CD music Off | 19 December: "fairly responsive with very little input lag" [console] | Launched the same day; the photo did not arrive [record] |

- **It is one program.** The libraries are the same to the byte, apart from addresses. Of the game's own code 95% was
  found again piece by piece, between 356 bytes higher and 1,600 bytes lower in the European one; the rest sits in
  small gaps [host: `twins.txt`]. Every place named below was checked in both. Where two addresses stand together, the
  first is US.
- Full hashes: [`rows.txt`](evidence/cdda-v-rally-study/outputs/rows.txt).

## 2. Why they are refused

- K-UI's answer for both, in its log: "Native reader: SDK not recognized; the stage would stop" [record: the route list
  of the [lease-home study](cdda-b1-lease-home-study.md)]. The screen says "Only standalone New can take this game, but
  it has no CD music" [code].
- The reader needs 290,816 bytes (284 KB). It takes them when a game starts Sega's memory pool. Both programs hold the
  routine that starts the pool, but nothing calls it [program: `facts.txt`].
- **Nothing else is in the way.** Give K-UI a place, and it makes a complete launch record for both with the rules it
  has today: controllers, buffers, exits, serial route [host: `records.txt`].
- The December map of the US game showed four single free pages of 128 KB [console]. The reader needs three in a row.
  A longer session can only show fewer. The European photo would answer the same question for the same program.

## 3. How the game uses its memory

### 3.1 The heap

| | US | Europe |
|---|---|---|
| The word that holds the end of the program's memory | `8C24CD2C`, holds `8C35FA80` | `8C24C6EC`, holds `8C35F360` |
| First user: the start code, which clears memory up to it | `8C2057E6` | `8C2051A6` |
| Second user: the start-up routine, which starts the heap 32 bytes above it | `8C0B32A8` | `8C0B2C78` |
| The heap ends at | `8CFFE000` | `8CFFE000` |

- Nothing else reads that word [program: `facts.txt`].
- The heap is the game's own code, not Sega's. An ordinary request gets the smallest free piece that fits, from the low
  end. A "high" request gets the top. No request to it is sized by what is free. The places that ask for the largest
  free piece compare it before and after, fit a request into a small heap of fixed size inside this one, or belong to a
  page for the developers [program].

### 3.2 The memory cards

Three large blocks are taken at start-up and kept [program, host: `model.txt`]:

| Block | Bytes |
|---|---:|
| Lists for the graphics library | 2,000,032 |
| One large picture | 1,048,640 |
| Work room for the memory-card library | 499,968 |

- The card library keeps the system blocks of each card in memory. It is told how many: 15, 33, 65 or 122, and nothing
  else. The room is 8 cards x (number x 512 + 32) bytes. The game says 122 [program: `facts.txt`].

| Number | Cards up to | Work room | Saved |
|---|---|---:|---:|
| 122, as on the disc | 1 MB | 499,968 | |
| 65 | 512 KB | 266,496 | 233,472, too little |
| **33** | **256 KB** | **135,424** | **364,544** |
| 15 | 128 KB | 61,696 | 438,272 |

- At 33 the library takes cards with up to 2 table blocks and 30 directory blocks. A VMU has 1 and 13 [program].
- The buffer has one address cell and one user, and the game starts the library once [program].

### 3.3 Why the start of the heap moves, and not its end

- **The end could move too.** It is a full word (`8C0B339C` / `8C0B2D6C`, holds `0D000000`) plus a small negative number
  (`8C0B3378` / `8C0B2D48`), each with one user [program]. But a place at the top has to end at or below `8CFE0000`
  [record: the lease-home study, 2.3]. So the heap would lose 413,696 bytes, not 290,816. That is 49,152 more than the
  smaller card room gives.
- The game takes "high" blocks from that end.
- The start is one plain word with two users. Raise it, and the program's own start code clears the place for the
  reader before the reader takes it.

### 3.4 The memory after the change

| US | Europe | What |
|---|---|---|
| `8C010000`-`8C25A324` | `8C010000`-`8C259CE4` | The program |
| to `8C35FA80` | to `8C35F360` | Its variables |
| `8C35FA80`-`8C3A6A80` | `8C35F360`-`8C3A6360` | **The reader's place, 290,816 bytes** |
| `8C3A6AA0`-`8CFFE000` | `8C3A6380`-`8CFFE000` | The game's heap |

Free after start-up, US: 9,690,232 bytes, against 9,616,504 on the disc. That is 73,728 more, the same in both games
[host: `model.txt`].

## 4. What could stop it next

"Heard discs" are the 103 programs of discs heard with CD music, or copies of them [host: `libraries.txt`].

| Question | Answer |
|---|---|
| Does the game write into the reader's place? | Not in the start-up model: only its own clearing before the reader takes it, nothing after [host]. No word of the program names an address inside it [program] |
| Can that clearing reach memory late, out of the processor's cache? | No. The reader writes back and drops the cache lines of each of its parts before it writes there [code: `vmu_native_passive_stage.inc`, `vmu_native_readahead_stage.inc`] |
| Memory for the game | More than on the disc. So [the lease note](lease-starves-pool.md)'s fault cannot come up |
| Memory cards | The library starts with the smaller room and answers "good" [host]. A real save has not run |
| Where the reader gets its memory | One call, `8C0B32A4` / `8C0B2C74`, made once, before the heap starts. It is the start of the hardware, the same routine as in five of round B1's six games [program]. The stack there is the console's own |
| Exits | Two, a kind K-UI knows [host]. A+B+X+Y+Start goes to the title. On the title it leaves for the console's menu [program] |
| A second start of the hardware, the heap or the controllers | None. The one start-up routine has a guard [program] |
| Controllers | The same library code as in 87 heard discs. The two buffers are apart and have their full size, so the fault found in [Stunt GP](cdda-stunt-gp-study.md) is not here [program] |
| Sound driver | The same `AUDIO64` file as in 7 heard discs, among them Spec Ops and Magical Racing Tour. The sound library's code is in 11 of them [host] |
| Movies | The game loads the other driver, `MANATEE2`, for its two movies, and then `AUDIO64` again [program]. Spec Ops does the same. There it costs at most one short restart of the music for each movie [record: [fix A](cdda-fix-a-result.md)] |
| Sound channels | The music uses 62 and 63. The game gives each sound the lowest free of 64, and one loop opens, plays and closes them all [program: `facts.txt`]. A car asks for up to 17, so four cars could reach the music's two. The sixth number stops the game at 62, and then it never touches those two. A sound that finds no channel is left out, as on the disc when all 64 are taken. No direct call for a sound looks at the answer, so none waits for a channel [program] |
| Reading sound memory in play | None, only around a movie [program]. That habit is the likely cause of Heisei Mahjong's choppy music [record: [H1](cdda-h1-result.md)] |
| Disc reads straight into sound memory | None found. The one file read goes to main memory [program] |
| Disc calls | The same library code as in 77 to 87 heard discs. The game plays one track with endless repeat, pauses, resumes, and asks for the status at each picture. Its waiting loops end on the reader's answers [program, code] |
| Card places | Both copies passed the 64 places of the December map build [record]. This reader has 160 |
| Picture | VGA with a VGA box. On a TV cable the game asks the console: an American one gets 60 Hz, also from the European disc [program] |
| Timers, serial port | The reader's spare timer is not used. The game's serial port code is a mouse for its developers and is off [program] |
| The low memory that the reader keeps | Not written [record: `docs/evidence/low-area-sweep-2026-12-09`; host: `model.txt`]. The stack is the console's usual one [program] |
| The depth of the stack, the fault of [Monaco](cdda-kanon-monaco-diagnosis.md) | Not here. The deepest chain of direct calls takes 4,064 bytes in both programs, in Monaco 32,800 [program: `stack.txt`]. Calls through a table and interrupts come on top. The reader leaves the stack 13 KB at least [code] |
| The reader's start-up part, `8CE00000`-`8CF00000`, before it takes its place | The game writes nothing there before the borrowed call [host: `model.txt`] |
| Room in the reader | The start-up part has about 1 MB to spare [record]. The resident part does not change |

## 5. The options

| | Option | Judgement |
|---|---|---|
| **A** | Less card room, a higher heap start, and the gap as a fixed place | **Recommended.** Six numbers by an accepted kind of change (memory rows), and round B1's table, which has not run yet. Nothing visible is lost |
| B | A lower heap end | Possible, but with the smaller card room the game would still have 48 KB less than on the disc (3.3) |
| C | A hole found by a memory map | Four single pages. More play only finds fewer |
| D | A smaller reader memory, 225,280 bytes | Still needs a place, and gives up read-ahead |
| E | Fewer graphics lists, or no large picture | Would show in play |
| F | Leave CD music Off | Works today |

## 6. What ran on the host

All of it passed. The outputs and how to run them again are in the [README](evidence/cdda-v-rally-study/README.md).

- **The rows** (`rows.txt`, `fit.txt`). Each old value is in its program. Each row goes on its own program only, and one
  different value refuses it, with nothing written. Six bytes change in each.
- **The start-up** (`model.txt`). Both programs ran in the shared SH-4 model to the start of the sound driver, as they
  are and with the six numbers: from clear memory, from random memory, and with random hardware answers. The place is
  all zero when the reader takes it, and the game writes nothing there afterwards.
- **The launch record** (`records.txt`). K-UI's own functions make it, store it and read it back equal.
- **The patch** (`prototype.txt`), on a copy of `691b5806`:
  - Without the switch, the changed files are the old ones line for line.
  - Round B1's own tests, the tests of the earlier memory rows and the launcher's witness test still pass. The last one
    needs the new hash of 7.2.
  - With the switch, K-UI's launch check takes both games, also from the stored record, and refuses them without the
    new route. The reader's start-up part reads the record back equal.
  - The changed K-UI file and the changed start-up file compile. Nothing was linked.

## 7. Build spec

[`vrally.patch`](evidence/cdda-v-rally-study/vrally.patch) holds R1, R2, K1 and their tests: 117 lines of source and
246 of tests. It applies at `691b5806`.

### 7.1 Base and names

- **Source:** the K-UI line that holds the installed `805766aa1783`; today its head is `691b5806`, with Cleopatra
  Fortune's reader merged. Merge current Main first, as `AGENTS.md` asks for a native reader.
- **Reader recipe:** round B1's, `docs/evidence/cdda-b1-build/recipes/b1`, plus `TOY_VRALLY=1`, with the `build.sh` of
  that folder. That is the everyday reader's recipe (SCI3, runs, three fixes) with the fixed places.
- **Reader file:** `KUI/apps/games/retail-native-cdda-vr.kui`. The name is free.
- **Reader switch:** `TOY_VRALLY ?= 0`. It stops the build unless `TOY_B1_ARENA` and `TOY_MEMORY_FIT` are 1. It gives
  `-DKUI_NATIVE_VRALLY=1` to `$(STAGE_OBJ)` only, and writes its line into the switch record.
- **K-UI switch:** `GUI_VRALLY ?= $(GUI_B1_ARENA)`, built like `GUI_B1_ARENA`, on `vmu_native_heap.o` and
  `games_retail.o`.

### 7.2 Reader commits, one behavior each

**R1. The place.** Three things under one switch, because each is wrong without the others.

- `src/core/vmu_native_heap.c`, two rows in `b1_arena_plans[]`:

| Field | US | Europe |
|---|---|---|
| Program bytes | 2,401,060 | 2,399,460 |
| SHA-256 | `7b65eb9067046e2e6c32011c7564af43` `0de2990b1a00dada0c252597a1fb2bad` | `493d1e7521ab33e5faf00c9e001a1f08` `159103e85088770ff4efb8747e72a06c` |
| Load, call | `8C0B32A2`, `8C0B32A4` | `8C0B2C72`, `8C0B2C74` |
| Address word, target | `8C0B3388`, `8C20C484` | `8C0B2D58`, `8C20BE44` |
| Begin, bytes | `8C35FA80`, `00047000` | `8C35F360`, `00047000` |

- `include/kui/game_memory_fit_catalog.inc`, one row for each game, found by the product, version, area, size and CRC-32
  of section 1. Five values each (file offset, before, after):

| What | US | Europe |
|---|---|---|
| The card number, 122 to 33 | `0ADE54`: `E47A`, `E421` | `0AD880`: `E47A`, `E421` |
| The card room, `7A100` to `21100` | `0ADE74`: `A100`, `1100` | `0AD8A0`: `A100`, `1100` |
| | `0ADE76`: `0007`, `0002` | `0AD8A2`: `0007`, `0002` |
| The word at the program's end, up by `47000` | `23CD2C`: `FA80`, `6A80` | `23C6EC`: `F360`, `6360` |
| | `23CD2E`: `8C35`, `8C3A` | `23C6EE`: `8C35`, `8C3A` |

- `src/loader/vmu_native_heap_probe_stage.c`, right after round B1's check for its record: if the place is one of these
  two and the game's own row is not the one found, whole, the launch stops on a page `HEAP START NOT MOVED`. Without
  this, a reader with a wrong row would sit in the middle of the game's memory.
- One pinned hash moves with these. `tests/test_games_native_witness.py` holds a hash of the start-up part up to its
  check, and the new stop lies inside it. Without the new hash `make test-shared-game-launch` fails. The question that
  the test asks first is answered: the stop can only refuse a launch. The patch has the comment and the hash. Round B1
  did the same in `77302c6c`.

**R2. The sound channels.** One more value in each row, 64 to 62: `0A9CD0`: `E040`, `E03E` (US) and `0A96FC`: `E040`,
`E03E` (Europe). The programs that then run have CRC-32 `05060CBC` and `2E87C2B4`.
Toy Commander needed the same limit before its music held, and MagForce Racing has one in its row [record]. The
patch's `tests/test_native_vrally.py` expects six values in a row: in R1 it has to expect five.

**Recipe commit.** `docs/evidence/cdda-v-rally-build/` with `build.sh` and `recipes/vr`. Its first 12 digits name the
build.

### 7.3 K-UI commit

**K1. The route.**

- `Makefile.dc`: the switch. It also puts the two places into K-UI's own launch check, which shares
  `vmu_native_heap.c`.
- `src/apps/games_cdda_trials.inc`: `trial_vr` with the built file's path, build, payload bytes and CRC-32 (the patch
  has zeros there), and the two discs' rows.
- `src/apps/games_retail.c`, where `native_cache_b1_route` is set for `trial_b1` (line 1342 at `691b5806`): also for
  `trial_vr`.
- One more test: tie K-UI's two rows to the built file, as round B1's test does. Reader Y's record named that gap.

Then the reader-inputs pin in `config/distribution.json`, and evidence and records in their own commits.

**Count:** 2 reader commits, the recipe, 1 K-UI commit, the reader-inputs pin, then evidence and docs.

**The ZIP:** manual copy: `boot.kui`, `runtime.kui` and the reader file, with the last K-UI in a folder for going back.
If the owner has not copied the ZIPs before it, their reader files go in too, as this K-UI sends those games to them.
Record the K-UI in `docs/gui-lines.json`.

### 7.4 What stays unchanged

- With the switch off, every byte of every reader. Round B1's delivered file `9b45e89e94cc` too: its six games keep it.
- With it on: the resident part, both small readers, the size of the reader's memory, the map format.
- Every other row, route and record. Launches with CD music Off. Menus, start-up, branding, the updater.

### 7.5 Host checks

1. `python3 tools/check_gui_lines.py` from the clean checkout, before the K-UI build.
2. Switch off: every accepted and delivered reader rebuilds to its bytes: the 31 of
   [Cleopatra's build](evidence/cdda-cleopatra-build/README.md) (its check 1 names the scripts), her reader
   `2109d2a0ef78`, and any later one. The 24 Windows CE recipes read `Makefile.dc`, which changes: build them before and
   after, as there.
3. The new reader against round B1's recipe with the same label: the resident part and both small readers are equal.
   Only the start-up part differs.
4. The patch's tests on the new tree: `prototype.sh` of this study's evidence shows how to run each. Then
   `tests/test_native_b1_arena.py --build` on the built folder, and the same question for the new switch.
5. `rows.py`, `fit.sh`, `records.sh` and `model.sh` again. The outputs are the same.
6. Routes over the 426 programs before and after (`docs/evidence/cdda-cleopatra-build/routes_all.sh`): only 1314 and 1393
   change, from refused to ready, on the new file. Then `trial_routes.py` with the packaged file: a missing or wrong
   file refuses the launch, and no other reader steps in.
7. The size and the stack of the start-up part (`stage_stack.py`).
8. `make test-game-vga`, `tools/check_native_test_vga.py`, `tools/stage_distribution.py --verify-gui`,
   `make test-shared-game-launch`, `tests/test_games_native_witness.py`. `boot.kui` and `runtime.kui` are identical. The
   ZIP's inventory matches.

### 7.6 The independent read

One, Opus at high, on the reader and K-UI commits. Main questions: does anything else in either program use the end
word, the card number or the sound limit? Can the start-up part ever take one of these places without the game's row?

### 7.7 The console run

Two launches, one for each game, no control. The change reaches two named discs, and checks 2, 3 and 6 show every other
game unchanged. **Wait until one game of round B1 has played.** If all of B1 fails the same way, wait for that
diagnosis.

- **Order:** Test Drive V-Rally first. V-Rally 2 only if V-Rally plays.
- **Settings:** the K-UI build named in the README on the Diagnostics line. CD music On, Background loading On - New
  (X), RAM patches Off, Virtual VMU Off. A real memory card in the controller. Cold boot.
- **Do:** let the first movie play. Use the menus. Drive a race with other cars for a few minutes, then one on another
  track. Save once to the memory card. Save the report (both triggers with A, B, X and Y for about three seconds). Do
  not press A+B+X+Y+Start on the title: it leaves for the console's menu, and that was not tried beside a reader.
- **Expect** on the reader's boot screen: `MEMORY FIT: T15110N`, or `MEMORY FIT: T15105D 50`.
- **Bring back:** `launch-timing.txt` first, `STREAM.TXT`, the photo of page 2/2 or of any stop page, and one line for
  each game. No video.

| What you see | What it means | Next |
|---|---|---|
| Music and play, the card saves | The fix holds | Run V-Rally 2, then accept both |
| K-UI refuses, text about the reader's file | The file is missing or another one | Copy it again |
| K-UI refuses: "Only standalone New can take this game" | Not the new K-UI, or another copy of the game | Look at the Diagnostics line, send the text |
| `HEAP START NOT MOVED`, or `MEMORY FIT: NOT APPLIED` | The program in memory is not the one in the row | A host check |
| `B1 READER WITHOUT ITS RECORD` | K-UI sent no place | A build fault in K1 |
| A page right after the boot screen | The start-up refused the place or the stack. The page names the check | Compare with round B1's pages. One reading |
| It plays, but finds no memory card | The smaller card room | Which card it is, then one reading |
| It plays without music | The game's own music volume may start low, as in Spec Ops. Or the sound driver, or the disc calls | Raise it in the game's options first. Then read `STREAM.TXT` |
| The music drops out with many cars or after a movie | A channel was taken, or the ring did not come back | `STREAM.TXT` tells the two apart |
| Black or frozen, no page | The game wrote into the reader's place, or a cause not known here | `launch-timing.txt`, where it stopped, then a diagnosis at high |

## 8. When to stop and ask

- All of round B1 fails in the same way.
- An accepted or delivered reader does not rebuild to its bytes, or the resident part of the new one differs from B1's.
- Another program's route or record moves.
- The independent read finds another user of a changed number.

## 9. Not established

- Anything on a console with this reader. Round B1's fixed place has not run there either.
- What the game does after its sound driver starts. The model has no interrupts, no drive and no memory card.
- How many sounds play at once in a full race. 17 for one car is the most that the program can ask for.
- The movies beside the reader.
- What the game says about a card larger than 256 KB. The library refuses it; the message was not read.
- The way out to the console's menu beside the reader.
- Whether it plays as smoothly as with CD music Off. In other games the music's card work takes 5 to 6% of the time
  [console: [run readers](cdda-run-readers.md)].
- One linked run from the borrowed call to the finished place. Round B1 has the same gap
  ([its delivery](cdda-b1-delivery.md)).

## 10. Corrections to earlier pages

- [Lease-home study](cdda-b1-lease-home-study.md), section 3 (line 212): the heap ends at `8CFFE000`, not `8CFFDFE0`.
  Sections 9 and 10 (lines 684 and 715): the allocation order "not read" is read now: smallest fit from the low end,
  "high" requests from the top. Section 5.3 kept a cut in a game's own memory for Rogue Spear, "Not for the 13". For
  these two of the 13 it is the answer, and the memory-card room pays for it.
- [Map round](cdda-b1-map-round.md) (lines 131, 193, 195): "No home; CD music Off stays" for V-Rally. There is no hole,
  that is right. But a place can be made. "Not yet read" for V-Rally 2: its photo is no longer needed.
- [Round B1's build spec](cdda-b1-build-spec.md), section 8 (line 283): the same two points.
- [What is left](cdda-what-is-left.md), row 3: no photo is needed. The way to make room is section 3.2 here.
- The library lists ([US](library-compat-us.md) line 220, [world](library-compat-world.md) lines 900 and 952): "fixed
  RAM; needs a RAM map". The game has a memory manager of its own, and no map is needed.

## 11. What it shares

- **Round B1:** the table, the K-UI flag and the stop page. It waits for B1's first result.
- **The reader file, with [Virtual-On](cdda-virtual-on-study.md):** both are rows of round B1's kind. If Virtual-On's map
  is in by then, one file can hold both, with both switches.
- **Not the shared reader file of the plain memory rows** that [Stunt GP](cdda-stunt-gp-study.md) and
  [Jet Coaster Dream 2](cdda-jet-coaster-dream-2-study.md) propose. A reader of round B1's kind stops every game that
  has no fixed place.
- **Not [Rogue Spear](cdda-rogue-spear-study.md)'s file.** The idea is the same, a higher heap start, but its reader also
  changes the resident part. It adds to the same table and to the same line in `games_retail.c`. Whichever is built
  second keeps both.
- **One K-UI and one ZIP** with every other cause that is ready.

## 12. Model and effort

| Step | Model | Effort | Why |
|---|---|---|---|
| The build | Opus | high | A spec with accepted parts and a patch that ran on the host |
| The independent read | Opus | high | One read |
| Packing, records | Opus | medium | |
| Reading the result | Opus | medium if a page names the check, high if not | |

Ultracode off. Nothing here needs Fable.
