<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: Rogue Spear (Europe), study and build spec

Written 24 December 2026 (CST). Cause 6 of [what is left](cdda-what-is-left.md). Paper work: nothing was
built for delivery, no source changed, and nothing ran on a console.

Tags: [program] read in the disc's own programs; [code] read in this repository at `d6d839b8`; [host] a host
run ([evidence](evidence/cdda-rogue-spear-study/README.md)); [console] the owner's runs; [record] an earlier
document; [inference]; [estimate].

**Second reader, 25 December 2026 (UTC).** The cause, the design, the recommendation and the odds stand. Nothing
was found that would stop the disc at its first launch and that this page does not name.

- **Checked:** every script came out the same again. Read again in the programs, with other tools: the relaunch
  and what can call it, the transfer program, the game's start-up, the restart before each mission, every word the
  reader changes against the carry's list, the serial route and the cache at the second start, and the sound ports.
  The spec's places and values were compared with the source, at `d6d839b8` and on the line as it is now
  (`691b5806`).
- **Corrected:** one word of the program does name an address in the reader's place, for a routine that never runs
  (3.2). The relaunch uses an exit in more cases than a missing file (4). The build's base has moved, and K-UI's
  new switch needs B1's (6.1). Host check 4 now names the tests that count rows; without a change they fail, or
  miss the new row. Check 2 lacked the reader that has joined the line, and check 11 was inexact (6.5).
- **Added:** why the serial route and the cache hold at the second start (4), and why two edits are enough to keep
  sound port 62 free (6.2).

## In short

- **What is wrong.** Two things.
  1. The disc starts a small launcher. It copies the real game, `RELEASE.BIN`, over the memory where the CD
     music reader sits. That is the reboot you saw.
  2. **The game does the same thing to itself.** Before every mission, the first one too, it reads its whole
     program from the disc again and starts it from the beginning. No earlier page knew this. A reader that
     only got past the launcher would be lost at the first mission.
- **What fixes it.**
  - K-UI starts `RELEASE.BIN` itself and leaves the launcher out.
  - The reader gets a place of its own, right below the game's memory pool. The pool starts a little higher.
  - A small routine puts the reader's changes into each fresh copy of the game before it starts. It ran on the
    host for two restarts in a row, with the right result.
- **What it costs.** One new reader file and a K-UI with two small changes. One launch, no controls. The game
  gets 2.3% less memory. Whatever the launcher shows is left out.
- **Can it be built now?** Yes. No file and no launch has to come first. But hold its launch until the first
  result of round B1, which is waiting for you now. Both put the reader at a fixed place, and that has never
  run on the console.
- **Odds at the first launch** [estimate]: the menus with music, about 7 in 10 if B1's place has worked, about
  6 in 10 if it has not been tried. A mission that starts and has music, about 4 in 10.
- **The main risk** is memory in the largest missions. It cannot be read from the files on hand.
- **Your picture.** On a TV cable this game always chooses 50 Hz. Expect it about a third low, as in your
  other European discs with that habit. That is not a fault of the reader.
- **Next step.** Your word to build it.

## 1. The disc

| | |
|---|---|
| Disc | Tom Clancy's Rainbow Six: Rogue Spear + Mission Pack: Urban Operations, Europe, `T45002D-05` V1.001 |
| `IP.BIN` | CRC-32 `61798ECF` |
| Start program `1ST_READ.BIN`, the launcher | 169,120 bytes, CRC-32 `6FD4BAEC` |
| Game program `RELEASE.BIN` | 3,215,524 bytes, CRC-32 `CDA7D79C`, SHA-256 `d9211e59...e881121d` |
| Sound driver `AUDIO64.DRV` | 18,608 bytes, version 1.90 build f |
| Transfer program `GINXFER.BIN` | 8,436 bytes. **Not on hand.** Two other discs carry one file of that size, byte for byte the same (CRC-32 `688C64ED`). This page used that one |
| Tracks | 98: data in 1, 3 and 98; the game's music in 4 to 97 |
| Pieces on the owner's card | 114, so 212 map slots of 224 [console, kit D] |

Full hashes are in [`facts.txt`](evidence/cdda-rogue-spear-study/facts.txt).

## 2. Why it fails

### 2.1 The reboot on kit D

- K-UI checks and starts the launcher. The reader takes its memory from the launcher's pool, at `8C096160` to
  `8C0DD1A0` [record: [kit D](cdda-kit-d-diagnosis.md)].
- The launcher copies `RELEASE.BIN` to `8C010000`-`8C3217FF`. That covers the reader. The next disc call runs
  the game's bytes as if they were the reader. A few seconds of black, then a reboot [console].

### 2.2 A direct start alone is refused

- K-UI knows Sega's memory library. `RELEASE.BIN` does not carry it. It has a heap of its own. So K-UI finds no
  pool to take the reader's memory from, and stops with "SDK not recognized" [record: A1 spec].
- Round B1 made the tool for that: a fixed place outside any pool, named in a table for one exact program
  ([spec](cdda-b1-build-spec.md)). With a trial row for this program, K-UI's own launch proof passes: the
  controller code, the four exits, the record and its replay [host: `host.txt`].

### 2.3 The game starts itself again before every mission

[program]; addresses checked by `facts.py`:

1. The main routine `8C212334` starts the hardware, runs the game loop, shuts down, writes the word "reboot" as
   the next start's argument, and calls the relaunch routine `8C01030A` with `\RELEASE.BIN`. It does that every
   time the game loop ends. Nothing else calls that routine.
2. The last page of the mission briefing (accept, `8C145FE8`) sets a "restart needed" flag (`8C071D48`) and then
   asks the plan loader (`8C1FB850`) to go on. With the flag set, the loader ends the game loop.
3. Leaving a mission sets the same flag. The next briefing screen then ends the game loop too. So it happens
   about twice for each mission.
4. On the way out the game keeps its state at `8CFE3B28`-`8D000000`. The new start finds the word "reboot",
   checks the state with checksums, and goes on to the mission.

The developers did this to start each mission with clean memory [inference].

### 2.4 What that does to a reader with only a direct start

- The fresh copy comes from the disc. It has none of the reader's changes: no hook on the controller code, so
  no regular call into the reader; and the heap starts at its old address, over the reader.
- So the first mission would stop it: a hang, a reboot, or a page that does not name the cause [inference].

## 3. The game's memory

### 3.1 The map

| Address | What |
|---|---|
| `8C004000`-`8C007E80` | K-UI's two small low readers |
| `8C00C000`-`8C00F400` | The game's stack |
| `8C010000`-`8C3210A4` | `RELEASE.BIN` |
| `8C3210A4`-`8C3D94E0` | Its variables, cleared at each start |
| **`8C3D9500`-`8C420500`** | **The reader's place in this design: the first 0x47000 bytes of today's heap** |
| `8C3D9500`-`8D000000` | The heap today: 12,741,376 bytes |
| `8C420500`-`8D000000` | The heap with the fix: 12,450,560 bytes |

### 3.2 Every use of the top of RAM

This cause's first idea was to tell the heap that RAM ends 0x47000 bytes lower. Everything the program names
above its own data [program, `facts.txt` section 3]:

| Place | Who | When |
|---|---|---|
| `8D000000` | The heap's end, one literal (`8C212BBC`), one user | Always |
| `8CCB0000`-`8CFC1800` | The fresh copy of `RELEASE.BIN` | Every relaunch |
| `8CFD0000` | `GINXFER.BIN` | Every relaunch |
| `8CFE0000`, `8CFF0000` | The disc library's work areas | Every relaunch |
| `8CFE3B28`-`8D000000` | The kept state (115,928 bytes) | From the end of the game loop into the next start |
| `8CFF0000`, `8CFFFFFF`, `8D000000` | Range settings of the controller bus, the sound bus and the memory map. No writes there | Start-up |

- **So the top is the wrong end.** A reader there would sit under the relaunch's own disc read. The low reader
  refuses such a read and stops with page 0x100, as in [Sengoku](cdda-h2a-result.md) [code]. That would be at
  the first mission.
- **The bottom is clear.** No code that runs names an address in `8C3D9500`-`8C420500`. The relaunch reads about
  9 MB above it. The variables end below it.
- One word of the program does lie in that range: `8C24A448` holds `8C3DB4E0`. It is the stack of a second start
  routine, `8C24A408`. Nothing calls that routine, and its entry is one of the three exits the reader hooks
  [program, `facts.txt`].
- The start of the heap is one pointer, at `8C212BB0`, with one user. Pointing it at another word moves the
  heap. The program's own code then never hands out the reader's place. So no memory map from the console is
  needed, unlike the B1 games.
- The stack is at the bottom of RAM. The movie player and the sound library take their buffers from the heap.
  None of them has a fixed place near the top [program].

### 3.3 How much the game needs

- It was written to use all free RAM. When memory runs short it first shrinks the read buffers of two archives.
  Then a request gets 0, and the game's fatal stop leaves a still picture with no page [program].
- The heap loses 290,816 bytes of 12.7 million, 2.3%.
- Whether each mission still fits depends on the mission files. Only their sizes are on hand. The most likely to
  be tight are the largest, `RM19` and `RM11` [estimate].

## 4. What else could stop it

| Question | Answer |
|---|---|
| Where does the reader start? | At the game's own hardware start-up call, `8C212A9A`. Its address word is `8C212BAC` and has one user. B1's rules accept it [host]. That call runs first and sets up the interrupt table; the reader needs the table for its serial route and takes over right after [program, code] |
| Exits | Four, all known to K-UI's exit rule. Three are hooked, the disc check is left to the game. The relaunch uses one only when the disc fails it: a file missing, disc errors -23 or -33, eight failed tries, or a wrong transfer program [host, program] |
| `GINRESET` | Named only in the launcher's script. The game never names or starts it. It is not on the disc and does not matter [program] |
| The launcher's notes to the game | One path and one track number at `8C0080F0`. Here both are empty. With a direct start the disc library shifts neither folder nor track numbers [host] |
| The start argument | Empty in the file, so a direct start is a normal first start [host, program] |
| The second start of the hardware, the controllers, the disc library | The game does it at each relaunch. The reader's rules for it have run on the console in other games: controllers (Speed Devils), serial route (Monaco, three times), a whole start (Boku Doraemon) [record]. The game clears the serial port's interrupt level before it builds its table again, and the table lies at the same place in both starts, so the reader binds its route again [program, code] |
| The cache during the relaunch | Nothing the carry writes is lost. It and the transfer program both work through the cache. The fresh copy is started past the cache; every carried word has left it by then, because at least 170,000 bytes more were copied after each. The start then writes the cache back before it clears it [program] |
| The second start of the heap | It starts above the reader again, because the changed pointer travels with the copy [host] |
| Interrupts during the relaunch | They are off while 3.2 MB are read. The same routine in the launcher was served that way on kit D [console, inference] |
| The sound driver | The build that MagForce Racing (E) uses, which plays [console]. It is loaded again at each start, as in Spec Ops (US) [record] |
| The music's volume | The game sets it itself: full at each start, 100 of 127 after each play [program] |
| Sound ports | The reader's music uses ports 62 and 63. The game's looping sounds take the first free port from 43 to 62. Twenty loops at once would reach 62. Commit R4 removes that. A third search over the same ports uses its answer only as a port from 0 to 19 [program] |
| The reader's sound buffer | At `D040`-`FFFF` of sound memory. The program names no address there [program] |
| Disc calls | Play and stop, tracks 4 to 95: the main menu and some screens, and in missions the background music and radio lines [program] |
| A disc read into sound memory (Roadsters' case) | None. The sound library refuses such a buffer [program] |
| Map slots | 212 of 224, 12 spare. A copy of the disc in more than 126 pieces would be refused with the slot message |
| Sega's libraries | Its disc and controller libraries are the builds that UEFA Dream Soccer (E) carries [host]. That game plays on today's everyday reader with no fault [record] |
| Timers | The game runs one, Sega's clock. The other two are free, so the reader has its spare timer [host] |
| Serial port | Used only by Sega's crash report [program] |
| Picture | A VGA box gets 60 Hz. Every TV cable gets 50 Hz [program]. It sits about a third low on the owner's set ([study](pal-50hz-on-tv.md)) |
| Room in the reader | In the worker only R2's one test is new. The stage grows by about the B1 table, the long map and 72 small edits: end near `8CED8920`, limit `8CF00000` [estimate from two built readers] |
| K-UI's own memory | It can hold a program of this size [record] |

## 5. The options

| | Option | Judgement |
|---|---|---|
| **A** | Direct start; the reader's place at the bottom of the heap; the relaunch carries the reader's changes into each fresh copy | **Recommended.** It works with what the game does. Every other part is an accepted or built piece |
| B | As A, but keep the game from restarting itself | Fewer parts. But the developers clear memory before every mission. Without that, and with 2.3% less memory, the risk moves into every mission. A fallback if A's carry fails |
| C | A lower top for the heap | Does not work (3.2) |
| D | The reader changes the fresh copy while it passes through its disc reads | No room: the low readers have 4 bytes free |
| E | The reader's worker copies its own changes | Needs the same hook in the game, and room the worker does not have to spare (1,088 bytes under its stack) |
| F | CD music Off **and** Background loading Off | No build, no music. Never tried. Off with New (X) is refused: its map has 64 slots ([record](cdda-yamazaki-roguespear-off-refusal.md)) |

### How the carry works

- The relaunch routine ends with three calls: two that leave notes, and the jump to `GINXFER.BIN`. The second
  note goes through the address word `8C01069C`. It does nothing here, because its track number is 0 [program].
- Next to it lie 160 bytes of helpers that nothing uses: no word points into `8C0106A0`-`8C010740` and no
  branch enters it [host].
- The fix puts a 44-byte routine there, with a short list, and calls it in place of the second note. It copies
  the listed places from the running game onto the fresh copy. The list also names the routine itself, so the
  next copy can do the same.
- The list holds exactly the words the reader checks at each of its calls, plus the fix's own changes.
- [host: `carry.txt`]: two relaunches in a row, with the transfer program of the other two discs. Each fresh
  program equals `RELEASE.BIN` plus the reader's and the fix's changes, byte for byte. The reader's place stays
  untouched. The highest address written is `8C3217FF`.

## 6. Build spec

### 6.1 Base and names

- **Source:** the K-UI line that holds `805766aa1783` (reader Y for Yamazaki). Its head was `8f2bfe5d` when this
  page was written, and is `691b5806` now: Cleopatra Fortune's reader and route have joined it. Every place named
  below is still there, and page code 0x5E is still free. **The line numbers on this page are those of
  `d6d839b8`**; on `691b5806` they are 3 to 20 higher. Merge current Main first, as `AGENTS.md` asks for a native
  reader.
- **Reader recipe:** the everyday reader's, `docs/evidence/cdda-run-fix/recipes/standard`, plus
  `TOY_B1_ARENA=1 TOY_LONG_MAP=1 TOY_ROGUE_SPEAR=1`. `TOY_MEMORY_FIT=1` and `TOY_GAME_STACK=1` are already in
  B1's `build.sh`.
- **Reader file:** `KUI/apps/games/retail-native-cdda-r.kui`. The name is free.
- **Reader switch:** `TOY_ROGUE_SPEAR ?= 0`. It stops the build unless `TOY_B1_ARENA`, `TOY_LONG_MAP` and
  `TOY_MEMORY_FIT` are 1. It gives `-DKUI_NATIVE_ROGUE_SPEAR=1` to the stage's objects, and from R2 on also to
  the worker through `NATIVE_FLAGS`, as `TOY_HEAP_START` does (`Makefile.vmu-native-toy-suite`, lines
  1328-1329). It writes its line into the switch record.
- **K-UI switch:** `GUI_ROGUE_SPEAR ?= 1`, built like `GUI_B1_ARENA`, on `vmu_native_heap.o`,
  `native_direct_start.o` and `games_retail.o`. It needs `GUI_B1_ARENA=1`, because the seventh row and the route
  are part of B1's code. It must stop the build without it, as `GUI_VIVA_STACK` does for `GUI_VIVA_START`.
- Do these fit in one build? Yes. The long map and the B1 table exclude neither each other nor a memory-fit row
  [code]. The stage applies the fit after it has checked the program's hash and set the borrowed call, and
  the three touch no common word [code].

### 6.2 Reader commits, one behavior each

The four go into one file. R1 alone would stop at the first mission.

**R1. The place.** `src/core/vmu_native_heap.c`, a seventh row in `b1_arena_plans[]`, under the new macro:

| Field | Value |
|---|---|
| Program bytes, SHA-256 | 3,215,524; `d9211e593ed376aa9f655b22069fffdeb884e29223afba2e0180bd07e881121d` |
| Load, call, slot, target | `8C212A98`, `8C212A9A`, `8C212BAC`, `8C2F90A4` |
| Begin, bytes | `8C3D9500`, `00047000` |

**R2. The borrowed call gets its own address back.** Today the address word keeps the reader's hook for ever,
and the worker checks that at every call. The next start of the game must go through that word unhooked.

- Stage, `src/loader/vmu_native_passive_stage.inc`, right after `native_restart_install();` (about line 776).
  It must come after the coherence step, which still wants the hook there. The same three lines already run in
  `native_passive_lease_only` for another mode:

```
#if KUI_NATIVE_ROGUE_SPEAR
    if(native_arena) {
        *(volatile uint32_t *)(uintptr_t)native_heap.initializer_slot=native_fixed_hook.target;
        native_publish(native_heap.initializer_slot);
        if(native_word(native_heap.initializer_slot|0x20000000u)!=native_fixed_hook.target) native_report(9u,0x5eu);
    }
#endif
```

- Worker, `src/loader/vmu_native_passive.c`, `prepare_installed_hooks` (lines 1144-1153): under the macro the
  check of `initializer_slot` against `low_heap_hook` applies only when `allocator` is true, in both branches.
  `config.low_heap_hook` itself stays: the config check at lines 2188-2195 wants it.
- Code 0x5E is unused in the page-9 reports.

**R3. The heap starts above the reader, and the relaunch carries the changes.** A memory-fit row in
`include/kui/game_memory_fit_catalog.inc`, under the macro:

- Profile: product `T45002D-05`, version `V1.001`, area `E`, 3,215,524 bytes, CRC-32 `CDA7D79C`.
- 62 halfwords, written by `carry.py --rows`. Its text has SHA-256
  `68418a4f56cbfecd83bc9a4b329737ce59928b02ad42d0d097b71a9aec57df3b`. They are:

| Where (file offset) | Halfwords | What |
|---|---:|---|
| `00069C` | 2 | The do-nothing call now goes to the carry routine at `8C0106A0` |
| `0006A0`-`000713` | 58 | The routine, its list, and one spare word at `8C010710` that holds `8C4204E0` |
| `202BB0` | 2 | The heap's start is taken from the spare word |

- The list: the controller submit entry `8C2F4278` (3 words), the completion address `8C2F2D6C` (1), the
  driver's start address `8C2F29EC` (1), the three hooked exits `8C2F6F50` (3), `8C2CFE8C` (4) and `8C24A408`
  (3), the heap pointer `8C212BB0` (1), and the routine's own call, code, list and spare word from `8C01069C`.
- The routine's source is [`carry.S`](evidence/cdda-rogue-spear-study/carry.S). It is this project's own code.

**R4. Sound port 62 stays free for the music.** The same row, made again with `carry.py --port62 --rows`: 72
halfwords, text SHA-256 `661cacacabfbb7d30b493057844593384ff8697f09a2bc380715640ab4597696`. New are the two
search limits at offsets `121F02` and `122392` (19 ports instead of 20) and two entries in the list. The spare
word moves to `8C010720`. The routine and its list take 132 of the 160 bytes. This follows Toy Commander, where
the music needed its two ports kept free in the game's own table [record]. It can be left out; I would build it
in, because a taken port shows only as a silent stretch of music that is hard to explain later.

- These two searches are the only ones that can hand out port 62. There is a third, `8C1324A8`. Its one user takes
  the answer modulo 43, which gives ports 0 to 19, so it stays as it is [program].
- The price: with 19 ports the twentieth looping sound at once stays silent. Today that is the twenty-first.

**Recipe commit.** `docs/evidence/cdda-rogue-spear-build/` with `build.sh` and `recipes/r`. Its first 12 digits
name the build, as for reader Y (`091554d0`).

### 6.3 K-UI commits

**K1. The place in K-UI's launch check.** The same row through `GUI_ROGUE_SPEAR`. A descriptor `trial_r` in
`src/apps/games_cdda_trials.inc` with the built file's build, payload bytes and CRC-32. In
`src/apps/games_retail.c` (lines 1338-1343), `native_cache_b1_route` is also set for `trial_r`.

**K2. The direct start and the disc's route.**
- `src/core/native_direct_start.c`, one row with its two static checks: `T45002D-05`, `V1.001`, `E`, `IP.BIN`
  CRC-32 `61798ECF`, launcher 169,120 bytes with its SHA-256 `08547757...7ee322cc`, target `RELEASE.BIN`,
  3,215,524 bytes, SHA-256 as in R1.
- `games_cdda_trials.inc`: the disc's row keeps the size 169,120, takes `RELEASE.BIN`'s CRC-32 and SHA-256, and
  names `trial_r`. Looney Tunes' row has the same form. **K-UI compares the size before the direct start and
  the hash after it, so its choice by the launcher's size works** [code: `games_retail.c`; the size at 1314, the
  direct start from 1789, the two hash checks at 2128 and 2136].
- `trial_d` then serves no disc, because Yamazaki already has reader Y: remove the unused descriptor. The old
  file may stay on the card.
- A test that ties the new row to the built file, as B1's test does. Reader Y's record named that gap.

Then the reader-inputs pin in `config/distribution.json`, and evidence and records in their own commits.

**Count:** 4 reader commits and 2 K-UI commits, plus the recipe, the pin, evidence and docs.

**The ZIP:** manual copy, three files: `boot.kui`, `runtime.kui` and `retail-native-cdda-r.kui`, with today's
K-UI in a folder for going back. Record the K-UI in `docs/gui-lines.json`.

### 6.4 What stays unchanged

- With the switches off, every byte of every reader.
- Every other row and route, the lease's size, the worker's layout, both low readers, the map's format.
- Every launch with CD music Off. Menus, start-up, branding and the updater.
- No other game is sent to reader R.

### 6.5 Host checks

1. `python3 tools/check_gui_lines.py` from the clean checkout, before the K-UI build.
2. Switch off: the accepted readers, B1 `9b45e89e94cc`, Y `091554d03891` and Cleopatra Fortune's `2109d2a0ef78`
   rebuild to their delivered bytes (`check-run-fix-readers.sh`, `readers15.sh`, each recipe's `build.sh`).
3. Reader R against the same recipe with the switch off: only the stage and the worker's check differ. Both low
   readers are equal.
4. The three rows take this program and refuse all others: another size, one changed byte, another version.
   The tests to extend, and what stands in the way [code]:
   - `test_games_native_b1_route.py` fails as soon as the table has a seventh row. It wants exactly six rows, all of
     them B1's, and it compares the `if` that K1 changes word for word. Its `.c` file lists the six discs.
   - `test_native_direct_start.c` wants two rows, and its line in the `Makefile` compiles without the new macro.
     Without a change it passes and never sees the new row.
   - `test_vmu_native_heap_b1_arena.c` (its line is in `Makefile.vmu-native-compat`) and `test_native_game_stack.py`
     list the six programs, and miss the new one in the same way.
   - `test_stage_memory_fit.py` and `test_game_memory_fit.py` want the exact table of each reader. Reader R needs an
     option of its own there, like `--yamazaki`.
   - `test_native_b1_arena.py` and `test_native_b1_arena_route.py` build the reader's side with a fixed list of
     switches. Add the two new ones to it.
5. **The linked stage's installer on the real program.** Afterwards the borrowed word holds `8C2F90A4`, and the
   lease is `8C3D9500`-`8C420500`. **The words that differ from the file must be exactly the carried ones.** This
   check finds a forgotten place.
6. `carry.py` again on that image, with the real jumps in place of its markers. After each of two relaunches the
   worker's own check passes on the fresh image.
7. Broken on purpose, each must be caught: the put-back left out; the old check kept; one list entry missing; a
   routine longer than 160 bytes; a second pass through the hooked word.
8. The launch record made and replayed with K-UI's production code (`host.sh` with the real table).
9. Routes over the 426 programs (`routes.sh`, `routes_compare.py`): only this disc changes. A missing or wrong
   file refuses the launch, and no other reader steps in (`b1_trial_route.py`, `one_trial_row.sh`).
10. The map takes 212 slots, and 224; at 225 K-UI shows the slot message.
11. The stage's end is below `8CF00000` (`stage_frames.py`). The worker grows by a few bytes at most, for R2's test.
    With the long map 1,088 bytes are free under its stack.
12. `make test-game-vga`, `tools/check_native_test_vga.py`, `tools/stage_distribution.py --verify-gui` (there is no
    `make verify-gui`, which earlier specs name), `make test-shared-game-launch`. `boot.kui` and `runtime.kui` are
    identical. The ZIP's inventory matches.

### 6.6 The independent read

One, Opus at high. It reads all six source commits and the carry routine. Its main question: does the linked
stage write any word of the program that is not in the list? Its second: can anything reach the old hook after
the put-back?

### 6.7 The console run

One launch, no controls. The change reaches one named disc, and checks 2 and 9 show every other game unchanged.
Run it after the first game of round B1.

- **Settings:** the K-UI build named in the README on the Diagnostics line. Background loading On - New (X), CD
  music On, RAM patches Off, Virtual VMU Off. Cold boot.
- **Do:** go through the menus to the first mission. A black pause of some seconds before the mission is the
  game's own restart. Play a few minutes and listen for music. End or leave the mission; the game may restart
  once more. Back in the menus, save the report (both triggers with A, B, X and Y for about three seconds). Do
  not press A+B+X+Y+Start.
- **Expect:** a 50 Hz picture, about a third low on a TV cable.
- **Bring back:** `launch-timing.txt` first, `STREAM.TXT`, the photo of page 2/2 or of any stop page, and one
  line on how far it got. No video.

| What you see | What it means | Next |
|---|---|---|
| K-UI refuses, text about the reader's file | The new file is missing or another one | Copy it again |
| K-UI refuses, text about slots | The copy has too many pieces | Copy the disc to the card again |
| K-UI refuses with another text | A row does not match this copy | Send the text |
| Page `B1 READER WITHOUT ITS RECORD` | A build fault | Fix, no study |
| Black or a reboot right after K-UI's boot screen | The direct start or the fixed place | Compare with B1's result. If B1 works, read the direct start again |
| Page 0x100 at the start of a mission | A disc read met the reader's place | The error page names the address. One reading |
| Page 9 with 5E | The put-back failed | One reading |
| Another page after the briefing | A carried place is missing, or a check still wants the old hook | The page names it |
| The game's text "RebootMem ... failed" | The kept state was damaged on the way | Read who writes above `8CFE3B28` |
| Black or a reboot after the briefing, no page | The carry did not run, or this disc's `GINXFER.BIN` differs | Ask for that file first |
| A still picture while a mission loads, no page | Memory ran short | Try a small mission. Then option B or a smaller reader; the small lease cannot be built with the 224-slot map today |
| Music in the menus, none in the mission | The sound driver's second start, or a taken port | `STREAM.TXT` shows which |
| It all works | Done | Accept it. Try a large mission when you like |

### 6.8 `GINXFER.BIN` from the disc: useful, not needed

The carry runs before any transfer program, so the build does not depend on this file. If you have the disc's
files at hand, send it: `python3 tools/kui-launcher-files-bundle.py "disc.gdi" GINXFER.BIN`. If it equals the
other two (CRC-32 `688C64ED`), check 6 covers the real thing. If it differs, it is read before the ZIP goes out.
Only a write into `8C004000`-`8C007E80` or `8C3D9500`-`8C420500` would change the design.

## 7. When to stop and ask

- B1's first launch fails at its fixed place. Then this ZIP waits for that diagnosis.
- An accepted reader does not rebuild to its delivered bytes.
- Another program's route or record moves.
- The routine and its list need more than 160 bytes, or the stage passes its limit.
- Check 5 finds a changed word that the list cannot carry.
- The disc's own `GINXFER.BIN` arrives and differs.

## 8. Not established

- Anything on a console: this program has never run beside a reader. The launcher never got that far.
- How much memory the missions need.
- This disc's own `GINXFER.BIN`.
- B1's fixed place, and the 224-slot map with today's card driver, on a console.
- That the game stops its music before each relaunch. Its music object does so when it is deleted; that the
  shutdown always reaches it was not followed to the end. If not, a short piece of music may repeat during the
  black pause. The relaunch's own disc read also ends a play in the reader [code].
- How often twenty looping sounds play at once.
- Whether some kind of mission starts without the relaunch. The design works either way.
- The game's own saves on a memory card.
- How well the menus can be used with the 50 Hz picture. A 60 Hz edit looks small: the mode is chosen at two
  places, and the list has room for them. Its other users were read only in part. It is not in this build.
- What the launcher shows. A direct start leaves it out.

## 9. Corrections to earlier pages

- [What is left](cdda-what-is-left.md), row 6: the unknown allocator, the launcher and the 98 tracks are right.
  Missing is the relaunch before every mission. A lower heap top does not work.
- [B1 lease home study](cdda-b1-lease-home-study.md), section 8: a map of `RELEASE.BIN` and a map route of its
  own are not needed, because the heap's start can be moved. "Up to the end of RAM" is no place for the reader.
  "About 0.1" is out of date.
- [F-2 hand-over spec](cdda-f2-handover-spec.md), section 6 item 9: further hand-overs in play are "a known limit
  to write down, not a blocker". For this disc they are the blocker.
- [A1 spec](cdda-a1-direct-start-spec.md): the size check needs no change (sections 2 and 5). The row keeps the
  launcher's size and takes the game's hash. The missing `GINRESET.BIN` does not matter.
- [Kit D diagnosis](cdda-kit-d-diagnosis.md), "The hand-over": the fresh copy is read to `8CCB0000`-`8CFC1800`,
  not `8CCC0000..8CFD1800`, because `GINXFER.BIN` sits above it. The launcher and the game use the same routine
  [host].
- [H2-A result](cdda-h2a-result.md): "No game run so far plays CD music after a start again" is out of date.
  Since 14 December three discs have ([record](cdda-f1-later-round-2-delivery.md)).

## 10. What it shares

- **Round B1:** the table, the route and the page. If B1's first launch fails, this one waits too.
- **Looney Tunes (E):** the direct start and the form of the disc's row.
- **Yamazaki (J):** the 224-slot map. Its reader Y is sent and waits for its launch. That launch will show whether
  the long map works with today's card driver.
- **Speed Devils Online (cause 13):** it also needs a direct-start row and only a K-UI change. Both can travel in
  one K-UI and one ZIP. Its page had no second reader's note when this one was written.
- Reader R is this disc's own. The carry fits no other game on the list. The put-back (R2) could serve another
  game with a fixed place that starts itself again. Fire Pro Wrestling D (J) is one: its soft reset makes the
  borrowed call a second time and stops on the reader's page ([B1 spec](cdda-b1-build-spec.md), section 3).

## 11. Model and effort

| Step | Model | Effort |
|---|---|---|
| Build R1 to R4, K1, K2 and the host checks | Opus | High: accepted pieces, one small new one |
| The independent read | Opus | High |
| ZIP, README, records | Opus | Medium |
| Reading the result, when the table above answers it | Opus | Medium |
| Reading a page the table does not answer | Opus | High |
| A stop with nothing on the screen after the briefing | Opus | Max |

No step needs Fable. Size [estimate]: about 60 lines of reader source and the 72-halfword row, about 40 lines of
K-UI, and the tests; one reader build and one K-UI build.
