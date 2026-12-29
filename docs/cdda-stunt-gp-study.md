<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: Stunt GP (Europe), study and build spec

Written 24 December 2026 (CST). Cause 5 of [what is left](cdda-what-is-left.md). Paper work: nothing was built
for delivery, no source changed, and nothing ran on a console.

Tags: [program] read in the disc's own program; [code] read in this repository at `d6d839b8`; [host] a host run
([evidence](evidence/cdda-stunt-gp-study/README.md)); [console] the owner's runs; [record] an earlier document;
[inference]; [estimate].

**Second reader, 25 December 2026 (UTC).** The cause, the fix, the recommendation and the odds stand. Nothing was found
that would stop the disc at its first launch.

- **Checked:** every script came out the same again. The six outputs that depend on the source also came out the same
  on the line as it is now (`691b5806`). Read again in the program by other means: the pool's start, the unused block,
  the two buffers, the port picker, the main loop, the loads, the ways out and the second starts. The patch was
  applied to `691b5806`, and the repository's own tests for its parts were run there.
- **Corrected:** the build's base and K1's place have moved (6.1, 6.3). Several standing tests stop this build until
  they learn it; they are named now (6.6). Two evidence scripts did not link on the newer source. A+B+X+Y+Start does
  not always leave the game, an error shows no page, and the game does test for missing memory in one place (3). In
  the launch, the catalogue now comes last (6.8).
- **Added:** the stack (3), the check of the Windows CE readers (6.5), and what K-UI's other refusals and a sudden
  restart mean (6.8).

## In short

- **What is wrong.** K-UI refuses the game before it starts. Three things are in the way. Each one alone would be
  enough:
  1. K-UI does not know a small step the game takes right before it starts the controllers.
  2. **The game's two controller buffers overlap. No earlier page knew this.** The console lives with it. The CD
     music reader does not: it would stop the game at the first look at the controllers.
  3. The game's memory pool starts a little too low, inside the game's own program. The reader must not take its
     memory from there.
- **What fixes it.**
  - The reader changes seven small places in the game's program before it starts. The pool then starts a little
    higher, one controller buffer moves into the room this leaves, and two sound ports stay free for the music.
  - K-UI gets a ready-made, checked launch record for exactly this program.
- **What it costs.** A reader file, which can be shared with other discs, and a K-UI with a small change. One
  launch, no control. The game loses 0.2% of its memory to the change and 2% to the reader.
- **Can it be built now?** Yes. No file and no launch has to come first.
- **Odds at the first launch** [estimate]: about 6 in 10 that it plays with music.
- **The main risk** is the start. This game has never run beside a reader of ours. The host runs cover its start up
  to the first look at the controllers, not the drive, the sound chip or the picture.
- **Next step.** Your word to build it.

## 1. The disc

| | |
|---|---|
| Disc | Stunt GP, Europe, `T22904D 50` V1.001 |
| Program `1ST_READ.BIN` | 2,290,668 bytes, CRC-32 `350C57B6`, SHA-256 `41de18ab...8c855dfc` |
| `IP.BIN` | CRC-32 `AB3BBCE7` |
| Sound driver `AUDIO64.DRV` | 20,824 bytes, CRC-32 `E6E90572`, version 1.90 build b.1. Spec Ops carries the same file |
| Tracks | 25: data in 1, 3 and 25; music in 4 to 24; 2 is the warning track |
| Files | 361. No movie and no second program |

Full hashes are in [`facts.txt`](evidence/cdda-stunt-gp-study/outputs/facts.txt). No other program among the
owner's 426 has this size. No record of a launch was found, with CD music On or Off.

## 2. Why it is refused

K-UI's answer today, with the everyday reader `1897440c59f4`: "SDK not recognized; the stage would stop" in its log
[host: `launch-proof.txt`]. The screen says "The CD music reader can't recognize this game's system library" [code].
Behind it are three separate faults.

### 2.1 The step before the controllers

- Right before it starts the controllers, the game calls its debug text printer (`8C03EA52`). The text goes on the
  stack and is taken off again at `8C03EA56`. Then come the values for the controller start-up and its call at
  `8C03EA5E` [program].
- K-UI follows those values back from the call. It has no rule for a stack step there, so it does not find the
  controllers [code].
- **A rule alone does not help.** With that one step made acceptable in a private copy, K-UI still refuses, because
  of 2.2 [host: `record-proof.txt`].

### 2.2 The two controller buffers overlap

| | Receive | Send |
|---|---|---|
| Room the game gives | 24,608 bytes at `8C19862C` | 24,608 bytes at `8C19E64C` |
| What Sega's library uses | 49,152 bytes, `8C198640`-`8C1A4640` | 24,576 bytes, `8C19E660`-`8C1A4660` |

- The library uses the receive room in two halves, in turn. The game gives it one half. The second half lies over
  the send buffer: 24,544 bytes are used twice [program, host].
- The console lives with that. The part of the second half that covers a list just being sent belongs to
  controller port C [inference].
- The reader checks at the first controller transfer that the two are apart, and stops the game if not. It does so
  with the virtual memory card Off too [code: `vmu_native_passive.c:2942`, `vmu_native_live.c:20`,
  `vmu_native_layout.c:1526`].
- Run on the game's memory as its start-up leaves it, that check answers "buffer conflict" at `AC198640`. With the
  fix below it answers "valid" [host: `record-proof.txt`, part 4].

### 2.3 The pool starts inside the program

- The pool's start-up is at `8C03C736`-`8C03C75A`. It takes the end of the memory the game clears, `8C23EEC0`, as
  the end of the program. It then asks for 14,422,304 bytes from `8C23EEE0` up [program].
- The program file ends later, at `8C23F3EC`. So 1,292 bytes of it lie in the pool.
- **Those bytes are code, not data.** They are a block of hand-written maths routines with two numbers at its end,
  1,324 bytes from `8C23EEC0`. Only its first routine is ever called: once, as the first thing the main program does
  (`8C05AE7C`), before the pool starts. No address, branch or load from outside leads to the rest [program:
  `facts.txt`].
- So the game never needs them again. But K-UI and the reader's start-up both compare the pool with the whole file,
  and both refuse [code, host]. **K-UI alone cannot fix that.**
- It is the fault of the 9 MB programs again ([study](cdda-sg2-plasma-study.md)). There the same kind of fix has
  run: the Star Gladiator 2 trial played with music on 19 December [console].

## 3. What could stop it next

| Question | Answer |
|---|---|
| Room for the reader | It takes 290,848 bytes from the bottom of the pool. The game's memory library hands out the top first, so this is the part the game would use last. 14.1 MB are left [host, program] |
| Room for the game | It holds 3.1 MB all the time. The largest load, the shop's catalogue, needs 7.3 MB more while it loads [program]. That leaves 3.7 MB, less the menu's models. A race leaves 4.4 MB even if its largest files and six cars all stayed in main memory [estimate, from the file sizes]. Archives, models and textures are taken at their own size; nothing is unpacked [program] |
| If memory runs short | The game tests for it in one place, the buffer it loads a whole file into (`8C03CCBA`). Then it leaves by itself. The largest loads are archives. There this request comes second and is as large as the first, so leaving is the likelier sign. The other requests are not tested (`8C04A500`, `8C03CF58`): a crash or wrong pictures [program; host: `second-read.txt`] |
| Where the reader gets its memory | At the pool's start-up, one call, one address word. The stack there is one the reader accepts [host: `stage-proof.txt`] |
| Exits | Two, a kind K-UI knows. The game leaves when the lid opens, after an error such as 64 failed reads in a row, and with A+B+X+Y+Start on its first screen. In a race and in deeper menus those buttons only go back to that screen. An error shows no page [program; host: `second-read.txt`]. Beside this reader, leaving should restart the console at once, with no page [code, record] |
| A second start of the hardware, the pool, the controllers or the sound | None. A level's start calls the controllers' start again, but a flag makes it return at once [program; host: `second-read.txt`] |
| The game's stack | It starts at `8C00F400`. By direct calls it reaches 17,328 bytes down, to `8C00B050`. That is 12,368 bytes above the reader's low memory. 166 calls through a register were not followed [program; host: `second-read.txt`] |
| Sound driver | The file Spec Ops uses, which plays with music [record]. Loaded once |
| Sound ports | The music uses ports 62 and 63. The game's own picker (`8C060518`) goes round all 64 and does not look at what the reader marks. Two of every 64 sounds would land on the music. The seventh change stops that |
| Sound memory transfers | None can start; that library code is never called [program: `sound.txt`] |
| Music volume | The game sets it itself |
| Disc calls | Whole files through one read call, plus table of contents, play tracks, pause, resume and position. The reader answers all of them. The calls it does not answer have no caller [program, code: `disc-calls.txt`] |
| Loops that repeat a disc call until it works | They end at the next picture. The reader refuses only while an earlier call is not collected, and the game collects at every picture [program, code] |
| Timers, serial port | The reader's spare timer is named only in code that never runs. The serial port is ordinary [program] |
| Low memory, where the small readers sit | The game never writes there [program; host: `model.txt`] |
| Card places | 25 plus one for each piece on the card. The everyday reader has 160, so up to 135 pieces fit. In whole files it needs 50 |
| Picture | A VGA box gets VGA. On a TV cable the game asks the console: an American console gets 60 Hz. The options menu can switch 50 and 60 Hz [program]. The disc is in none of the reader's picture tables [code] |
| Sega's libraries for memory, controllers and disc | The same code as in 44 to 94 of the 103 discs heard with CD music. The sound library's is in 11 to 17 of them [host: `twins.txt`] |
| Room in the reader | The two rows take 156 bytes in the start-up part [host: compiled once by the second reader, no script kept]. About a million bytes are free there [record: Yamazaki's build]. The resident part does not change |

## 4. The options

| | Option | Judgement |
|---|---|---|
| **A** | Seven changed half-words in the reader's tables, and a reviewed launch record in K-UI | **Recommended.** Both tables and the record path are in use. The Star Gladiator 2 trial ran that way [console] |
| B | Teach K-UI the step before the controllers | Does not help: the buffers and the pool come next |
| C | Only raise the pool's start (two half-words) | Fixes the pool. The reader would then stop the game at its first controller transfer |
| D | A fixed place for the reader outside the pool, as in round B1 | Needs a memory map from your console first. The buffers must still move |
| E | Teach K-UI and the start-up part to look past unused code at a program's end | New general code for one disc. The buffers stay |
| F | Let the reader accept the overlap | Weakens a check that guards every game, in the part with the least room |

### How A works

| File offset | Address | Word before | Word after | What |
|---|---|---|---|---|
| `02C7E8` | `8C03C7E8` | `8C0D500C` | `8C23F0BC` | Where the pool's start-up reads the program's end |
| `22F0BC` | `8C23F0BC` | `8C23F3E4` | `8C245420` | The new end. This word belongs to the unused routines |
| `02EB04` | `8C03EB04` | `8C19E64C` | `8C23F400` | The send buffer's place |
| `050538` | `8C060538` | 64 | 62 | How many sound ports the game's picker uses |

- Each of the first three words has only the users named here. The program's own start code reads `8C0D500C` through
  a word of its own, so it still clears the same memory [program].
- The receive buffer stays. The old send buffer behind it is now free, so its second half has its full room: it
  ends 44 bytes before the next variable [host].
- The library takes the new address as it is. It clears nothing there and needs nothing clear: with the new place
  full of junk, the first list it sends is the same, word for word [host: `model.txt`]. It opens all of main memory
  to these transfers, so the new place is allowed [program; host: `second-read.txt`].

The memory after the change:

| Address | What |
|---|---|
| `8C010000`-`8C23F3EC` | The program |
| `8C23F400`-`8C245400` | The send buffer, 20 bytes past the program |
| `8C245440`-`8D000000` | The pool: 14,396,352 bytes, 25,952 fewer |
| `8C245460`-`8C28C460` | The reader's memory in it |

**The launch record.** K-UI normally makes it by reading the program. Here it cannot (2.1). So the record is made
once on the host and kept in K-UI's table, as for the 9 MB programs. K-UI uses it only for a program with this size,
CRC-32 and SHA-256, and only with a reader that says it has the rows. The reader's start-up checks the record
against the real program again, as always [code].

## 5. What ran on the host

All of it passed. One script makes every output again ([README](evidence/cdda-stunt-gp-study/README.md)).

- **The record** (`record-proof.txt`). It comes from a private copy with the changes and with the stack step taken
  out. Its controller code, memory library, start-up call and exits are the ones K-UI finds in the original. It
  replays on the original only.
- **The start-up** (`stage-proof.txt`). The reader's own start-up functions, on the game's memory at the pool's
  start: the record replays, the reader's memory is accepted, and none of its 60 guarded ranges lies in the pool.
- **K-UI's launch check** (`launch-proof.txt`). With the change it answers READY. Today's reader or one changed byte
  gives the refusal. Three other games answer as before. The other 425 programs get neither row, and one different
  half-word refuses a row.
- **The game's start** (`model.txt`). The program ran in an SH-4 model for 50 million steps, to its first controller
  transfer, as it is, with the rows, and with the reader's memory taken.
- **The ways out, the stack and second starts** (`second-read.txt`), by the second reader. Two of the game's own
  functions, the button check and the controllers' start, ran in the repository's small SH-4 interpreter.
- **The build switch** (`recipe-check.txt`). Off, make's 349 command lines are the same as today. On, it reaches the
  start-up part and the entry program, nothing else.

## 6. Build spec

[`prototype.patch`](evidence/cdda-stunt-gp-study/prototype.patch) holds R1, R2 and K1 as they ran on the host. It
applies at `d6d839b8`, `0378d052` and `691b5806`. Where lines have moved, `patch` leaves `.orig` files. Delete them, or
`tests/test_games_native_witness.py` fails on one.

### 6.1 Base and names

- **Source:** this thread's line, `claude/hopeful-franklin-iw92h9`, at `691b5806` or later. It holds the installed
  K-UI `805766aa1783`, Cleopatra Fortune's changes, and Main as it was at `5bd21d3b`. Do not start from Main itself: it
  lacks round B1's reader, reader Y, Cleopatra Fortune's and their routes. Fetch both. Where Main has moved, merge it
  first, as `AGENTS.md` asks for a native reader.
- **Reader recipe:** the everyday reader's, `docs/evidence/cdda-run-fix/recipes/standard`, plus `TOY_STUNT_GP=1`.
  `TOY_MEMORY_FIT=1` is in that folder's `build.sh`, `TOY_PORT_SPLIT=1` in the recipe. It is on the SCI3 card driver
  already, as the owner asked on 21 December.
- **Reader file:** `KUI/apps/games/retail-native-cdda-gp.kui`. The name is free. If the file is shared (section 10),
  it takes the shared file's name, and one recipe turns on each disc's switch. **Built on 25 December as the shared
  file:** `retail-native-cdda-rows.kui` ([record](cdda-fixes-delivery.md)). There is no `gp` file.
- **K-UI:** no new switch. The change sits under `GUI_LARGE_ROWS`, which is on.

### 6.2 Reader commits, one behavior each

**R1. The pool and the send buffer.**

- `Makefile.vmu-native-toy-suite`: `TOY_STUNT_GP ?= 0`, 0 or 1. With 1 it needs `TOY_MEMORY_FIT=1`,
  `TOY_PORT_SPLIT=1` and `TOY_AIRFORCE=0`. It gives `-DKUI_NATIVE_STUNT_GP=1` to `$(STAGE_OBJ)` and `entry_asm.o`
  only, and writes its line into the switch record.
- `include/kui/game_memory_fit_catalog.inc`, under that macro: one row for `T22904D 50`, `V1.001`, `E`, 2,290,668
  bytes, CRC-32 `350C57B6`:

```
{0x02c7e8, 0x500c, 0xf0bc}, {0x02c7ea, 0x8c0d, 0x8c23},
{0x22f0bc, 0xf3e4, 0x5420}, {0x22f0be, 0x8c23, 0x8c24},
{0x02eb04, 0xe64c, 0xf400}, {0x02eb06, 0x8c19, 0x8c23},
```

- `src/loader/retail_entry.S`: the extension word at payload +0x0F0 (`KUIXRL02`, version 1, bit 2) also for this
  macro. `include/kui/native_extension_capability.h`: the comment on bit 2.
- The pool and the buffer go together. The pool alone gives a reader that stops the game (option C).

**R2. The sound ports.** `include/kui/game_port_split_catalog.inc`, same macro and identity: `{0x050538, 0xe540,
0xe53e}`.

**Recipe commit.** `docs/evidence/cdda-stunt-gp-build/` with `build.sh` and `recipes/gp`. Its first 12 digits name
the build.

### 6.3 K-UI commits

**K1. The reviewed record for a program that K-UI holds whole.**

- `src/apps/games_native_cache.inc`, right after the `native_cache_exp_route && !direct_tail` line (622 at
  `691b5806`), under `KUI_NATIVE_LARGE_ROWS`: if `source_proof` is set and Virtual VMU is Off, look the program up
  with `native_large_row_find(package,dual,map->boot_bytes)`. If the CRC-32 and the whole program's SHA-256 match,
  answer with `native_cache_large_admit(...)`. About ten lines.
- `src/apps/games_native_large_rows.inc`: one more record, layout version 2, digest
  `2532c9e6a8c348077d76c15c3fb6ca087b8558cdd41128d5c29fce30d462ef35`. The text is in
  [`large-row.inc`](evidence/cdda-stunt-gp-study/outputs/large-row.inc).
- That table is made by `tools/native_large_rows.sh`, which needs a program that K-UI can read. This one it cannot.
  So bring `record_proof.c` in as the maker of this row, and let `--check` compare each row with its own maker. As it
  stands, `--check` compares the whole file with its own three rows, and it fails as soon as this one is in [code].
- K-UI's log says "for a program read in pieces". Here that is not so. Reword it; nothing reads that line.

**K2. The route.** `src/apps/games_cdda_trials.inc`: `trial_gp` with the built file's path, build, payload size and
CRC-32, and the row `T22904D 50`, `V1.001`, `E`, 2,290,668, `350C57B6`, its SHA-256, `&trial_gp`. A test ties the row
to the built file, as round B1's does.

Then the reader-inputs pin in `config/distribution.json`, and evidence and records in their own commits.

**Count:** 2 reader commits and 2 K-UI commits, plus the recipe, the pin, evidence and docs.

**The ZIP:** manual copy: `boot.kui`, `runtime.kui` and the reader file, with the last K-UI in a folder for going
back. Record the K-UI in `docs/gui-lines.json`. A K-UI from this line also sends Cleopatra Fortune to a file of its own,
`retail-native-cdda-pd202.kui` (`2109d2a0ef78`), which has not been sent yet. Without it that disc is refused for a
missing file, so it goes into the same ZIP.

### 6.4 What stays unchanged

- With the switch off, every byte of every reader. With it on, the resident part and both small readers.
- The size of the reader's memory, the map format, and every other row, route and record.
- Launches with CD music Off. Menus, start-up, branding, the updater.
- No other game is sent to this reader file by this change.

### 6.5 Host checks

1. `python3 tools/check_gui_lines.py` from the clean checkout, before the K-UI build.
2. Switch off: every accepted and delivered reader rebuilds to its bytes: the 30 of the
   [Yamazaki delivery](cdda-yamazaki-delivery.md) (`check-run-fix-readers.sh`, `readers15.sh`, `three_more.sh`),
   reader Y `091554d03891`, Cleopatra Fortune's `2109d2a0ef78`, and any later one. `recipe_check.sh` on the new tree.
   **The Windows CE readers too:** R1 changes `src/loader/retail_entry.S`, and all 24 recipes assemble that file. So
   `docs/evidence/cdda-yamazaki-build/wince_inputs.py` will name them, and then
   `docs/evidence/cdda-s1-zero-tail-cache/check7_ce.py` builds them before and after. With the patch the file reads the
   same for all six of their makefiles [host: run once by the second reader, no script kept], so equal bytes are
   expected.
3. The new reader against the same recipe with the switch off and the same label: the resident part and both small
   readers are equal. Only the start-up part and the entry program differ.
4. The two rows on the owner's program, by the tests of 6.6. Seven half-words change. The program that then runs has
   CRC-32 `84F349E3`. No other program takes either row; one different half-word refuses it.
5. The record is made again and has the digest above.
6. `run.sh` of this study's evidence, with the built reader in `launch_proof.sh` in place of the everyday one with a
   word written in. Every line passes.
7. Routes over the 426 programs before and after (`routes_all.sh`; the newest copy is in
   `docs/evidence/cdda-cleopatra-build/`): this disc changes, and in this harness three more lines must. It holds the
   9 MB programs whole, so K1's look-up finds the records they have: 1230, 1231 and 891 go from POOL_OVERLAP to READY
   [host: `launch-proof.txt`]. On the console they are read in pieces and get those records today. Then
   `trial_routes.py` from the same folder, with the new file's name added: a missing or wrong file refuses the launch,
   and no other reader steps in.
8. The size and the stack of the start-up part, as for reader Y (`stage_stack.py`).
   `tools/check_vmu_native_stage_stack.py` refuses the everyday reader with the same message as these, so its answer
   says nothing here [record].
9. `make test-game-vga`, `tools/check_native_test_vga.py`, `tools/stage_distribution.py --verify-gui`,
   `make test-shared-game-launch`. `boot.kui` and `runtime.kui` are identical. The ZIP's inventory matches.

### 6.6 Standing tests that must learn this build

Run on `691b5806` with the patch, the memory-fit and port tests still pass, because the new rows are switched off in
them. `test_games_native_large_rows.py` fails at once: it wants exactly the three 9 MB programs of reader M [host].
The rest is read in the tests [code].

| Test in `tests/` | What it must learn |
|---|---|
| `test_game_memory_fit.c`, `.py` | An option that sets `-DKUI_NATIVE_STUNT_GP=1`; this program in its list; what the three changed words must read afterwards |
| `test_stage_memory_fit.py` | The same option and the row's name. **Its last rule refuses every build that has the extension word and is neither reader M's nor Airforce Delta's** |
| `test_game_port_split.c`, `.py` | A tenth row |
| `test_stage_port_split.py` | A table of ten rows, and this row's name |
| `test_native_extension_word.py` | The new file: version 1, bit 2 alone |
| `test_games_native_large_rows.c`, `.py` | A fourth row; a program that is held whole; that this disc goes to its own file |
| `Makefile`, `test-native-viva-stack` | The new option, so the check runs again later |

### 6.7 The independent read

One, Opus at high, on the four commits. Main questions: does anything else in the program use one of the changed
words or the old send buffer? Can K1's look-up answer for any program but the listed ones?

### 6.8 The console run

One launch, no control. The change reaches one named disc, and checks 2 and 7 show every other game unchanged.

- **Settings:** the K-UI build named in the README on the Diagnostics line. CD music On, Background loading On -
  New (X), RAM patches Off, Virtual VMU Off. Cold boot.
- **Do:** let it start and use the menus with the music on. Drive one race with music and engine sounds for a few
  minutes. Save the report (both triggers with A, B, X and Y for about three seconds). Then, as the last thing, open
  the shop's catalogue: it is the largest load, and the rest is already saved if it fails. Do not press Start while
  you hold A, B, X and Y: a race ends, and on the first screen the game leaves. Leave the 50/60 Hz option alone.
- **Expect** on K-UI's boot screen: `MEMORY FIT: T22904D 50` and `CD MUSIC PORTS: T22904D 50`.
- **Bring back:** `launch-timing.txt` first, `STREAM.TXT`, the photo of page 2/2 or of any stop page, and one line
  on how far it got. No video.

| What you see | What it means | Next |
|---|---|---|
| K-UI refuses, text about the reader's file | The file is missing or another one | Copy it again |
| K-UI refuses, "can't recognize this game's system library" | Not the new K-UI, or another version of the game | Look at the Diagnostics line, send the text |
| K-UI refuses, "This copy's program is not the size" or "not the one" its reader was made for | Another copy of the game | Send the text. A copy with another program needs its own row |
| K-UI refuses, "could not check this game's whole program" | The record or the reader's mark was not accepted | A host check: the build is at fault, not the disc |
| `MEMORY FIT: NOT APPLIED` | The program in memory is not the one in the row | A host check |
| A page right after the boot screen | The start-up refused the record or the pool | The page names the check. One reading |
| A page with code 5 and `1000A` | The two buffers still overlap | The page names the address. One reading |
| It runs, but the controller does nothing | The moved buffer is not used as read here | A diagnosis at high |
| It runs without music | The stream or the sound driver | Read `STREAM.TXT` |
| Music that drops out with the game's sounds | A sound took one of the two ports | `STREAM.TXT`, then the picker again |
| A crash or wrong pictures while the catalogue or a race loads | Memory ran short | [The lease note](lease-starves-pool.md) |
| The console restarts by itself, no page | The game left: no memory for a file, or a file it could not read. A fault inside the reader looks the same | Say what was loading. The lease note first, then a diagnosis at high |
| Black or frozen, no page | Not one of the faults known here | `launch-timing.txt`, then a diagnosis at high |
| It plays with music | The fix holds | Accept it |

## 7. When to stop and ask

- An accepted reader does not rebuild to its bytes, or the resident part of the new one differs.
- Another program's route or record moves, or another program is found by K1's look-up.
- The record made again has another digest.
- The independent read finds another user of a changed word.

## 8. Not established

- Anything on a console. No record of this disc on any reader was found, with CD music Off either.
- What the drive, the sound chip and the picture do. The model has none of them.
- The new reader itself. Its rows and start-up functions ran on the host in C; the file was not built.
- How deep the stack goes through the 166 calls that were not followed.
- What the menus and a race really need. The file sizes are known, their contents are not on hand.
- How the console copes with the overlap today (2.2).
- How many pieces the disc has on the owner's card.
- The level the music starts at. The game reads it from a file that is not on hand.
- The 50/60 Hz switch in the options, and leaving the game, beside this reader.
- The game's saves on a memory card. The virtual memory card stays Off here.

## 9. Corrections to earlier pages

- [C/D study](cdda-groups-c-d-study.md) line 166, [B to D after E1](cdda-groups-b-d-after-e1-study.md) line 199,
  [triage](cdda-per-game-triage.md) line 102, [roadmap](cdda-finish-roadmap.md) line 824 and
  [what is left](cdda-what-is-left.md) row 5: the 1,292 bytes in the pool are code that never runs again, not data.
- None of them names the overlapping controller buffers. That is a second refusal behind the first, and it would
  also stop the running game.
- That a layout rule alone would not help is right.

## 10. What it shares

- **One reader file with other memory rows.** The switch touches only the start-up part and the entry program. The
  resident part stays the everyday reader's. So this disc fits in the shared file that
  [Jet Coaster Dream 2](cdda-jet-coaster-dream-2-study.md) (cause 14) proposes, with
  [Seventh Cross Evolution](cdda-hidden-start-study.md) (cause 4), and with
  [Freestyle](cdda-freestyle-study.md) (cause 15) if its switch stays in the start-up part. The optional row of
  [4 Wheel Thunder](cdda-4-wheel-thunder-study.md) (cause 2) could ride in it too. **That file is the better home if it
  is being built.** The trap that the Jet Coaster Dream 2 page names does not apply: this record covers the whole
  program, and the reader's own check cuts nothing off its end. The tests of 6.6 take one disc's option at a time
  today. For a shared file they must take several.
- **K-UI's table of reviewed records** and bit 2 of the extension word, with the
  [9 MB programs](cdda-nine-mb-programs-study.md) (cause 1). That build adds a record too. Whichever comes second
  keeps both.
- **One K-UI and one ZIP** with every other cause that is ready.
- It does not depend on round B1's result.

## 11. Model and effort

| Step | Model | Effort | Why |
|---|---|---|---|
| The build | Opus | high | A spec with accepted parts and a patch that ran on the host |
| The independent read | Opus | high | One read of four commits |
| Packing, records | Opus | medium | |
| Reading the result | Opus | medium if a page names the check, high if not | |

Ultracode off. Nothing here needs Fable.
