<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: Incoming (Europe, US), L.O.L. (Japan) and Expendable (Japan), study and spec

Written 24 December 2026 (CST). Paper work: nothing was built for delivery and nothing ran on a console. This is cause
10 of [what is left](cdda-what-is-left.md), "the program is so large that the reader has no room".

Tags: [code] read in this repository at `d6d839b8`, and again at `691b5806` where the spec names a place; [program] read
in the owner's program; [host] a host run ([evidence](evidence/cdda-large-programs-study/README.md)); [console] the
owner's runs; [record] an earlier document; [inference]; [estimate].

**Second reader, 25 December 2026 (UTC).** The recommendation stands.

- **Checked:** the outputs came out the same again; only `compile.txt` was made in another setting (evidence README).
  The prototype went into the newest line, `691b5806`, without a change and gave the same answers. Read again in the
  programs by other means: the four identities and the regions; who asks for Expendable (Japan)'s big block, the two
  places of its size, and that nothing else depends on it; the room it leaves; Incoming's requests and its room;
  L.O.L.'s start and its few ways to the pool; that nothing names the 6 bytes. Read again in the source: the trap of
  section 4, the reader's fixed places against an 11.4 MB program, K-UI's way for a named disc, and the switches,
  files and names of section 6. Neither a reader nor a K-UI was built.
- **Corrected, small things only:** the map slots are a least number, not a fixed one (section 3), and K-UI's two
  texts for a badly split copy were missing (section 7). Comments that the build makes untrue are now named (6.3).

## In short

- **Size is not what stops these games.** Most of each program file is empty space: 94% of Incoming's 11.4 MB, over 80%
  of the other two. The reader's memory fits beside all of them, in Expendable (Japan) after a small trim. Each is
  stopped by something small.
- **Incoming (Europe and US):** K-UI refuses it, for two reasons that have nothing to do with free memory in the game.
  K-UI cannot check an 11 MB program in one go, and the last 6 bytes of the file lie where the game's memory begins.
  K-UI and the reader already handle both, but only for other games. Three table rows for each disc fix it.
- **Expendable (Japan):** its largest block of memory is 160 bytes too big for the small reader that plays the US and
  European versions. The reader can ask for a smaller block in the game's place, by changing one number in two spots.
  Everything the disc loads into that block still fits, with 1 MB to spare.
- **L.O.L.:** nothing that was found in the game stands in the way. K-UI only has to hold its 5.5 MB program for a
  moment to check it, and on 6 December it could not. Since then K-UI has learned to free memory first, so the check
  may pass already. A row for the check in pieces makes that certain.
- **A trap found on the way:** for Expendable (Japan), today's reader would show that it changed the number and then
  not do it. One line in the reader fixes that. Another cause needs the same line.
- **Cost:** one new reader file (Incoming and Expendable), one K-UI, about eight small commits. L.O.L. keeps the
  everyday reader. No menu, start-up screen or accepted reader changes.
- **Launches:** three first: Incoming (US), Expendable (Japan), L.O.L. Then Incoming (Europe), only if the US disc
  plays. No control.
- **Odds that it plays with music at its first launch** [estimate]: Expendable (Japan) 0.7, Incoming (US) 0.6, L.O.L.
  0.5. Incoming (Europe) 0.9 once the US disc plays.
- **One thing to know:** Incoming takes its language from the console. English, French and Spanish fit beside the
  reader. German and Italian do not.
- **Next step:** build it. No launch and no file has to come first. If you are at the console anyway, L.O.L. can be
  tried with the K-UI that is on the card now: if K-UI still says the program is too large, nothing is lost.

## 1. The four discs

| | Incoming (Europe) | Incoming (US) | L.O.L. (Japan) | Expendable (Japan) |
|---|---|---|---|---|
| Product | `T40701D-50` V1.002 | `T12503N` V1.000 | `T2106M` V1.001 | `T15003M` V1.001 |
| Program | `1ST_READ.BIN`, 11,448,614 bytes | `1ST_READ.BIN`, 11,454,022 bytes | `101.BIN`, 5,502,328 bytes | `1ST_READ.BIN`, 4,932,582 bytes |
| CRC-32 | `03BAB3EF` | `2BDD1F10` | `B71E6D11` | `D1F8F4F2` |
| SHA-256 | `b9493103…abfe` | `fec4d04c…fe93` | `2e8586ea…645d` | `a8a0f373…bde2` |
| Zeros in long runs | 10,745,436 | 10,750,588 | 4,613,529 | 3,984,683 |
| Everything else | 703,178 | 703,434 | 888,799 | 947,899 |
| Loaded at `8C010000`, ends at | `8CAFB126` | `8CAFC646` | `8C54F578` | `8C4C43E6` |
| Its memory pool | `8CAFB120`-`8D000000` | `8CAFC640`-`8D000000` | `8C54F580`-`8C780000` | `8C4C43E0`-`8D000000` |
| Pool, bytes | 5,263,072 | 5,257,664 | 2,296,448 | 11,779,104 |
| Tracks (audio), map slots at least | 14 (11), 28 | 14 (11), 28 | 9 (6), 18 | 28 (25), 56 |

[program, host: `programs.txt`]. Full hashes are in the evidence.

**What the 11 MB are.** The program's own working memory, written into the file as zeros. One run of zeros,
`8C0BD7A0`-`8CAFB100` in the European file, is 10,738,016 bytes. Without it the program is smaller than the Japanese
Incoming (740,128 bytes), which plays with music on the console [console: 13 December, [round
3](cdda-early-sdk-pd107-round-3-delivery.md)].

**Relatives that already play.** Expendable (US) and its European version, Millennium Soldier, played with music on the
Expendable reader on 18 December [console: [merge spec](cdda-r3-merge-spec.md)]. With the newer one the owner found the
US disc "a LOT more playable" [console: [runs](cdda-run-readers.md)]. 72% of Expendable (Japan)'s code stands in the US
program. Incoming (Europe, US) shares its libraries: the memory, controller, start-up and disc routines the reader works
with are those of Expendable (US), byte for byte apart from link addresses [host: `same-code.txt`]. The Japanese
Incoming is an older program with other library versions.

## 2. Why each is refused today

### 2.1 Incoming (Europe, US)

Two checks refuse it, and the first hides the second [host: `route-today.txt`].

1. **Too large to hold.** No console has 11.4 MB free for K-UI, so it reads the program in pieces, finds the controller
   code, and stops: the full check needs the whole program (`UNCHECKED`). A week after these discs were put aside, K-UI
   learned to check a program in pieces against a reviewed record, for Star Gladiator 2
   ([study](cdda-sg2-plasma-study.md), N1). That table has three programs, and only reader M may use it.
2. **The pool overlaps the program.** Held whole on the PC, the program is refused all the same: the last 6 bytes of the
   file lie past the start of the game's pool (`POOL_OVERLAP`). Expendable has the same 6 bytes, and a reviewed rule
   covers them there (`include/kui/native_direct_tail.h`). The rule has rows for Expendable (US, Japan) and Millennium
   Soldier, none for Incoming, and the everyday reader does not carry it at all.

**The 6 bytes are harmless.** They are the tail of the file's last library routine. Nothing in the program calls that
routine: no word holds its address and no branch reaches it [host: `tail-routine.txt`]. The game's own heap start writes
over them with or without a reader [program].

**Is the pool the memory the game lives in? No.** Levels live in a fixed area of 3,932,160 bytes inside the program,
`8C6E5740`-`8CAA5740` in the European file. The pool holds 3,840,000 bytes of drawing memory, two short-lived sound
blocks at the start, and small things [program, host]. So nothing has to be moved or trimmed. What is left at the
tightest moment, while the language's sound bank is loaded:

| Reader's memory | English | French | Spanish | German, Italian | Later, in play |
|---|---:|---:|---:|---|---:|
| None | 558,656 | 476,736 | 454,208 | 278,080 | 1,214,304 |
| `0x37000` | 333,376 | 251,456 | 228,928 | 52,800 | 989,024 |
| `0x47000`, the everyday reader's | **267,840** | 185,920 | 163,392 | 12,736 short | **923,488** |

European disc; the US disc has 5,408 bytes less in every cell [host: `incoming-memory.txt`, `model.txt`]. The largest
single request in play is 133,184 bytes. The language is the console's own setting; Japanese gives English [program].

### 2.2 Expendable (Japan)

**What stops it today is a list.** `include/kui/native_exp_lease.h` names the US program and Millennium Soldier, and
says the Japanese one's "larger graphics allocation does not fit". Without the list K-UI's check answers `READY` for it
[host: `route-today.txt`].

**What would stop it then is one block.** Right after its start-up the game asks for 9,000,000 bytes in one piece, for
its level data. The US and European programs ask for the same block at the same point. There it fits. The Japanese
program has taken 79,872 bytes more for its graphics by then, and the block no longer fits [host:
`expendable-world.txt`, `model.txt`]:

| Reader's memory | Japan | US | Europe |
|---|---|---|---|
| None | Fits, 225,152 left | 301,376 left | 301,408 left |
| `0x37000`, the Expendable reader's | **160 bytes short** | 76,064 left | 76,096 left |
| `0x47000`, the everyday reader's | 65,696 bytes short | 10,528 left | 10,560 left |

The game does not notice the refusal and goes on without the block [host: `model.txt`]. It would fail later, without a
message [inference].

160 bytes less reader memory would not be enough either. The Japanese program also loads things through the same free
memory that the others do not: a font of 131,088 bytes where the US file has 18,448, and three picture files for each
level, one at a time, up to 223,233 bytes [program]. The font is already refused at the largest size that would still
serve the block [host].

**The block can be smaller.** It is a plain row of memory: the game puts a pointer back to its start for each level and
loads the level's files one after the other [program]. The disc's own file sizes say how much each level needs
[host: `expendable-world.txt`]:

| | Bytes used | Left in 9,000,000 | Left in 8,672,320 |
|---|---:|---:|---:|
| Largest level (TREE2) | 6,942,720 | 2,057,280 | 1,729,600 |
| Staff roll, loaded behind the last level | 7,667,712 | 1,332,288 | 1,004,608 |
| Largest temporary file behind the largest level, a case that was not seen in the program | 8,283,104 | 716,896 | 389,216 |

The size stands in two places that matter: the request, and a check in the load routine that only prints a message. One
halfword in each, `0089` to `0084`, takes 327,680 bytes off. Then the everyday reader's memory fits, every request of
the start-up is served, and the game has 36,832 bytes more to itself than with no reader at all [host: `model.txt`].

### 2.3 L.O.L.

K-UI's full check says `READY` with the everyday reader [host]. On 6 December the launch was refused with "This game's
program is still too large for the CD music reader" [console, K-UI `f7ed1419c4bc`]: K-UI needs one block of 5,502,976
bytes to hold the program, and had none.

Two things have changed since:

- Since 18 December K-UI lets go of its menu music when it cannot hold a program, and tries again (`05328bcd`) [code].
- On 24 December K-UI `90dc5a7618f5` held a program in one block of 5,462,016 bytes, Skies of Arcadia's [console].
  L.O.L. needs 40,960 bytes more.

So today's K-UI may already start it. That is not proved. A row for the check in pieces ends the question whatever is
free, and it needs no new reader: see 6.3.

## 3. What could stop them next

About half of new discs fail their first launch on a second cause, so each of these was looked for.

| | Incoming (Europe, US) | Expendable (Japan) | L.O.L. (Japan) |
|---|---|---|---|
| **Room at start-up** | Fits in English, French, Spanish | Fits with the smaller block, 128,800 left | Fits: 2,005,600 left of 2,296,448. The program itself asks for a few hundred KB at most |
| **Room in play** | Fits, 918,080 left or more | Level sets ask for up to 223,233, with 261,984 free | **Open.** Each map loads a file of code from the disc, which can ask too |
| **Second start of the heap or the sound driver** | None: one call each, from the start of `main` | None | None |
| **Exits** | Three, to the console's menu. The family Expendable (US) has | Two, the family of Star Gladiator 2 | Two, a family the everyday reader knows |
| **Sound driver** | The same file as the Japanese Incoming's | The same file as Expendable (US)'s | Another stock file, on 20 discs |
| **The reader's two sound channels** | Free: the game opens 8 of 16 ports | Free, the same | Free at start. **A second streamed sound at the same time takes them**, and that CD track then ends |
| **Disc calls** | The usual twelve | The same | The same |
| **Memory the reader stands on while it starts** | Not written before the reader has moved | The same | The same. Later the game uses that memory, when the reader has left it |
| **Controller and timer** | The usual kind | The usual kind | The usual kind |
| **Track map** | 28 of 160 slots or more | 56 of 160 or more | 19 of 160 on 6 December's card [console] |
| **Picture** | Set by the game from cable and console setting | The same. With an RGB cable it sets none; the owner's cable is composite [record] | The same; its VGA row acts on a VGA cable only |

[program, host: `model.txt`, `once-only.txt`, `records.txt`, `stage-proof.txt`, `sound-ports.txt`, `disc-commands.txt`]

- **The track map depends on the copy.** Each track takes one slot, and one more for each piece its file lies in on the
  card. The numbers for Incoming and Expendable are for files in one piece. L.O.L.'s nine files lay in ten pieces
  [record: `cdda-data-word-round-2/console-2026-12-06/diagnostics-lol.txt`]. A copy in very many pieces is refused, as
  Plasma Sword's was ([9 MB programs](cdda-nine-mb-programs-study.md)). Section 7 has the text.
- **A second program on the disc.** Incoming and Expendable (US) carry a routine that starts another program from the
  disc, for magazine demos. Nothing calls it [host: `once-only.txt`].
- **L.O.L.'s memory above its pool.** From the start of `main` it uses fixed addresses from `8C780000` to the end of
  memory. The reader's start-up part stands there, at `8CE00000`. It is finished when the game's heap has started, and
  nothing writes there before that [host].
- **L.O.L.'s map files** (`\data\…\*.bin`) are loaded at `8C800000` and call the program's own routines through a
  table of 148, the memory ones among them [program]. They are not on hand. The launch answers what they ask for; to
  copy them from the disc and read them would cost more than that launch.
- **Where L.O.L. plays its CD tracks.** Five tracks of 35 to 134 seconds, started by the game's event scripts, which are
  on the disc [program]. Most of its music is streamed from files instead. So the scene is not known.
- **What stays unknown for every disc:** how the card keeps up in play, and anything only the real sound and graphics
  chips show.

## 4. The trap in the reader's hand-over

The reader's start-up part finds a memory row early, on the whole file, and shows `MEMORY FIT: T15003M`. It writes the
row at the last moment, in `kui_native_vga_handoff` (`src/loader/native_game_vga_stage.inc`), and passes the program's
size as it is then. By then the 6 bytes have been cut off (`exec_bytes=named` in
`src/loader/vmu_native_passive_stage.inc`). The write routine, `kui_game_vga_apply_profile` in `include/kui/game_vga.h`,
wants the whole size, finds 6 bytes too few, and changes nothing, without a word [code].

Run on the host with the real file: today's code shows the line and changes 0 halfwords. With the row's own size it
changes both [host: `handoff.txt`]. The owner would have seen the right line on the screen and a game that still fails.

The fix is one argument. [The sound-memory games' page](cdda-sound-memory-games-study.md) (8.2) needs the same for
Centipede and names its switch. One commit serves both.

## 5. Options

| Option | Takes | Verdict |
|---|---|---|
| **A. Incoming: rows for the 6 bytes and for the check in pieces, with the everyday reader's memory size** | 2 rows in the reader and K-UI, 2 records and 2 routes in K-UI | **Recommended.** Every part has run on the console with another game |
| **B. Expendable (Japan): the same reader file, with the block cut by two halfwords** | 1 row, 1 route | **Recommended** |
| **C. L.O.L.: a row for the check in pieces, on the everyday reader** | 1 record in K-UI | **Recommended,** since a K-UI is built anyway |
| D. L.O.L.: launch it with today's K-UI | One start; no build | Good, whenever the owner is at the console. If K-UI takes it, it is the same launch as with C |
| E. Expendable (Japan) on the Expendable reader (`0x37000`), as it is | A name on a list | No. 160 bytes short, and the next requests fail too |
| F. The same with the block cut (`0085` is enough there) | The row, and a new Expendable reader file | No. It gives the same room, holds less read-ahead, and touches a settled reader |
| G. A smaller reader, as the list of causes says | A new reader | No. None of the four needs one |
| H. Incoming with `0x37000`, for German and Italian | Another reader file | Not now. It would leave 47,392 bytes at the tightest moment. Only if the owner wants those languages |
| I. A home for the reader outside the pool, as in round B1 | A map run each | No. Nothing here asks for it |

## 6. Build spec

The exact text of every change is in the evidence as a working prototype: `make_trial_tree.py` (source) and
`make_trial_tests.py` (tests). `trial.sh` puts them into a copy of the source and runs everything below that can run
without a build. It gave the same answers on this study's source and on the newest line, `691b5806` [host].

### 6.1 Base and names

- **Line:** `claude/hopeful-franklin-iw92h9` at `691b5806` or later, not `main`: at `5bd21d3b` that lacks the last
  readers and their routes. Fetch both first. Where `main` has moved, merge it in, as `AGENTS.md` asks for a native
  reader. Newest delivered K-UI: `805766aa1783`. Go by the names below, not by line numbers.
- **Reader recipe:** the everyday reader's (`1897440c59f4`), `docs/evidence/cdda-run-fix/recipes/standard` with the
  `build.sh` beside it. That is the SCI3 driver with runs, as the owner asked for new readers. Plus

| Switch | | For |
|---|---|---|
| `TOY_DIRECT_TAIL=1` | exists; runs in the Expendable reader | Incoming, Expendable (Japan) |
| `TOY_MEMORY_FIT_OWN_SIZE=1` | commit R1 | Expendable (Japan) |
| `TOY_LARGE_FIT=1` | commits R2, R3 | the rows |

- **Reader file:** `0:/KUI/apps/games/retail-native-cdda-lp.kui`. The name is free. If one file is built for all plain
  memory rows (section 10), it takes that file's name. **Built on 25 December as that shared file:**
  `retail-native-cdda-rows.kui` ([record](cdda-fixes-delivery.md)). There is no `lp` file.
- **Why not the everyday file:** `TOY_DIRECT_TAIL=1` makes a reader tell K-UI that it handles the 6 bytes. An earlier
  decision keeps that out of the everyday reader ([merge spec](cdda-r3-merge-spec.md), 3), and its bytes are accepted.

### 6.2 Reader commits, one behavior each

**R1. A row is written with its own size.** `src/loader/native_game_vga_stage.inc`: under
`KUI_GAME_MEMORY_FIT_OWN_SIZE` the memory row is applied with `native_memory_fit_profile->bytes` in place of
`exec_bytes`. The CRC argument stays. `Makefile.vmu-native-toy-suite`: `TOY_MEMORY_FIT_OWN_SIZE ?= 0`, 0 or 1, needs
`TOY_MEMORY_FIT=1`, goes to `$(STAGE_OBJ)` only, and is written to the build's list of switches. If the sound-memory
games' reader is built first, this commit is already there: skip it.

**R2. Incoming's 6 bytes.** `include/kui/native_direct_tail.h`, two rows under `KUI_NATIVE_LARGE_FIT`, after the three:

| | Size | Heap start | Its literal | Start-up call | Exits | SHA-256 of the file less 6 bytes |
|---|---:|---|---|---|---:|---|
| Incoming (E) | 11,448,614 | `8C096DA0` | `8C050318` | `8C050220` | 10 | `f7cb9555…9f3c` |
| Incoming (U) | 11,454,022 | `8C096EA0` | `8C050414` | `8C05031C` | 10 | `fdd6ddf8…bdd7` |

`proof` is `false` for both, and `whole` is the file's SHA-256 (evidence, `programs.txt`). The script writes the hashes;
do not type them.

`Makefile.vmu-native-toy-suite`: `TOY_LARGE_FIT ?= 0`, 0 or 1, in the form of `TOY_SPACE_RACE_FIT`. With 1 it needs
`TOY_MEMORY_FIT=1`, `TOY_DIRECT_TAIL=1` and `TOY_MEMORY_FIT_OWN_SIZE=1`. It gives `-DKUI_NATIVE_LARGE_FIT=1` to
`$(STAGE_OBJ)` only, names the two tables as inputs of that object, and is written to the list of switches.

**R3. Expendable (Japan)'s block.** `include/kui/game_memory_fit_catalog.inc`, under the same macro, the last row of the
table:

| Product | Size, CRC-32 | File offset (address) | Before | After |
|---|---|---|---|---|
| `T15003M` V1.001 J | 4,932,582 `D1F8F4F2` | `0x004266` (`8C014266`), the check | `0089` | `0084` |
| | | `0x034006` (`8C044006`), the request | `0089` | `0084` |

**R4. The recipe.** A new folder with `build.sh` as in `docs/evidence/cdda-yamazaki-build` and `recipes/lp`. The first
12 digits of this commit are the reader's build. Build it twice in new empty folders and compare.

**Standing tests that must learn R1 to R3:**

| Test | What it must learn | In the prototype |
|---|---|---|
| `tests/test_game_memory_fit.c` | The row, and a case of its own in `check_entry`: two sizes, one byte changed in each | Yes |
| `tests/test_game_memory_fit.py` | An option that sets the macro, with this program as the eighth file; its line in `Makefile`'s `test-native-viva-stack` | No |
| `tests/test_stage_memory_fit.py` | The option, the row's symbol `_kui_memory_fit_expendable_jp`, and its rule that switch and option go together. For a shared file, several options at once | No |
| A new one for R1 | `handoff.c` of the evidence, unless the sound-memory build has added its own | As evidence |

### 6.3 K-UI commits

**K1. A row says which readers may take it, and may cover the file less 6 bytes.** Today every row of the table for the
check in pieces is for a reader that sets one certain bit (`KUIXRL02` bit 2, reader M).

- `src/apps/games_native_large_rows.inc`: the record gets a `kind`. The three rows of today get `NATIVE_LARGE_M` and
  change in nothing else.
- `src/apps/games_native_cache.inc`, `native_large_row_find`, the kinds:

| Kind | Who may take it |
|---|---|
| `NATIVE_LARGE_M` | As today |
| `NATIVE_LARGE_RULES` | A reader that publishes the exit rules: every CD music reader. Not the ordinary Background New reader: its own check would not reach L.O.L.'s record |
| `NATIVE_LARGE_TAIL` | One that also publishes the 6-byte rule (`KUIXRL01` bit 19) |

- The same file, `native_cache_large_admit`: the record's program must be the whole file, as today, or the file less 6
  bytes. The second is accepted only through `kui_native_direct_tail_record`, whose row binds the whole file's hash to
  the shorter one's.
- `tools/native_large_rows.c` and `.sh`: the field, a second reader file on the command line, and rows without a memory
  edit. For those the record is the one K-UI's own launch check makes when it holds the program whole.

**K2. The three records.** Made by the tool, never by hand. `Makefile.dc`: `GUI_LARGE_FIT ?= 1`, 0 or 1, right after
`GUI_DIRECT_TAIL`: `-DKUI_NATIVE_LARGE_FIT=1` for `vmu_native_program.o` and `games_retail.o`, and one more word in the
line that writes `build/dc/island-pair.config`.

| Program | Kind | Digest of the record |
|---|---|---|
| Incoming (E), 11,448,614 | `NATIVE_LARGE_TAIL` | `31da25b7…c806` |
| Incoming (U), 11,454,022 | `NATIVE_LARGE_TAIL` | `f005be52…0c49` |
| L.O.L., 5,502,328 | `NATIVE_LARGE_RULES` | `8b8612a0…dfc3` |

Tests with K1 and K2: `tests/test_games_native_large_rows.c` and `.py`, in the prototype. As they stand they want
exactly the three programs of reader M. Four mistakes put in on purpose are all found: a row open to the wrong reader
(twice), a wrong heap address, a missing halfword [host: `tests.txt`].

**K3. The routes.** `src/apps/games_cdda_trials.inc`: the new file with its build, payload size and payload CRC-32, and
three rows: `T40701D-50` `V1.002` `E`, `T12503N` `V1.000` `U`, `T15003M` `V1.001` `J`, each with size, CRC-32 and
SHA-256. L.O.L. gets none: it takes the everyday reader. A test ties the rows to the built file, as
`tests/test_games_native_pd202_route.py --module` does for Cleopatra Fortune's.

**Comments that stop being true.** The build changes them with K1 and R2: "only for a reader that publishes bit 2" in
`games_native_cache.inc` (two places), `Makefile.dc` and the head that `native_large_rows.c` writes into the table;
"these three" in `native_direct_tail.h`; "Japan's larger graphics allocation does not fit" in `native_exp_lease.h`.
The prototype leaves some of them as they are. A comment in a reader's header changes no reader's bytes, but it moves
the pin of K4.

**K4.** The reader-inputs pin in `config/distribution.json`, alone, once check 1 has passed.

Expendable (Japan) needs no record: K-UI has held the US program, which is 3,648 bytes longer [console]. One more row
would make that certain too, for about 1 KB in K-UI.

### 6.4 What stays unchanged

- Every accepted and delivered reader, byte for byte. With the switches off, every reader is as today.
- In the new reader, all that stays beside the game. Only the start-up part differs, and the one word that tells K-UI
  about the 6 bytes.
- The size of the reader's memory, the track map, every other row, route and record. Expendable (US, Europe) keep the
  Expendable reader.
- Launches with CD music Off, menus, start-up, branding, the updater.

### 6.5 Host checks

Folders named here without a path are in `docs/evidence/`; `trial.sh` is this study's.

1. Every accepted and delivered reader rebuilds to its bytes: `cdda-run-fix/check-run-fix-readers.sh`,
   `cdda-b1-build/readers15.sh`, `cdda-yamazaki-build/three_more.sh`, readers Y (`091554d03891`) and pd 2.02
   (`2109d2a0ef78`) by their own `build.sh`, and any made since. Windows CE: none of its 24 recipes reads a file that
   R1 to R3 change [host, at `691b5806`: `wince.txt`]. Confirm it on the commits with
   `cdda-yamazaki-build/wince_inputs.py`; then nothing there needs a rebuild.
2. The new reader against the everyday recipe with the same label: all resident parts equal; only the start-up part and
   the entry word differ.
3. The rows on the owner's programs: the changed tests above, and each row refuses the other programs.
   `tests/test_stage_memory_fit.py` and `tests/test_stage_port_split.py` on the build.
4. `trial.sh` again, with the built reader in place of the stand-in: Incoming `READY` in pieces, Expendable (Japan)
   `READY` held whole, L.O.L. `READY` both ways on the everyday reader. The everyday reader still refuses Incoming and
   Expendable. The ordinary Background New reader takes none of the rows.
5. All 426 programs through K-UI's launch check before and after, CD music On and Off. The newest scripts are in
   `cdda-cleopatra-build`; `routes_all.sh` gets a line for the new file with 581, 582 and 1098. They hold every program
   whole, so only these three may differ there. L.O.L. in pieces is check 4's.
6. K-UI's launch path with the packaged file (`trial_routes.py` of the same folder, with the new file's name added): the
   three discs take it; a missing or wrong file is refused with its text.
7. Size and stack of the start-up part (`cdda-cleopatra-build/stage_stack.py`). The rows and the rule add 764 bytes to
   it [host: `compile.txt`]. The everyday reader's has about a million free [record: Yamazaki's build].
8. `make test-game-vga` and `tools/check_native_test_vga.py`, as for every new native reader.
9. K-UI: `python3 tools/check_gui_lines.py` first; `make test-shared-game-launch`;
   `tools/stage_distribution.py --verify-gui`; `boot.kui` equals `runtime.kui`.

### 6.6 The independent read

One, of all commits, after check 5 and before the K-UI for delivery is built. It should read the kinds in K1 against the
readers' published words, the size argument of R1, and Expendable's two halfwords on the program itself. Then one round
of fixes if it finds anything.

## 7. The console run

**The ZIP,** by manual copy: `KUI/boot.kui`, `KUI/runtime.kui` (the same bytes) and the new reader file. It can carry
other causes. A K-UI from this line also sends round B1's six games, Yamazaki and Cleopatra Fortune to reader files of
their own. Any of those files that the card does not have yet goes into the ZIP too. L.O.L. uses the everyday reader
that is on the card, `1897440c59f4`.

**Before the first start:** the Diagnostics page's first line shows the K-UI build that the README names.

**Settings:** CD music On, Background loading On - New (X), RAM patches Off, Virtual VMU Off. Start K-UI from the CD
each time. The console's language on English.

| Launch | Game | What to do |
|---|---|---|
| 1 | Incoming (US), `T12503N`, `2BDD1F10` | Getting ready takes about 25 seconds [estimate]. Menu, one mission, a few minutes |
| 2 | Expendable (Japan), `T15003M`, `D1F8F4F2` | The start-up page shows `MEMORY FIT: T15003M`. One level to its end, into the next |
| 3 | L.O.L., `T2106M`, `B71E6D11` | Start a new game and play ten minutes or so. Its CD tracks come at certain scenes |
| 4, if 1 plays | Incoming (Europe), `T40701D-50`, `03BAB3EF` | The same as 1 |

**No control.** The changes reach four named discs, and check 5 covers all others. That is the owner's rule of 13
December. No videos.

**After each game:** hold both triggers with A, B, X and Y for about three seconds, until both pages say
`REPORT SAVED TO SD`. Let go of A, B, X and Y before pressing Start.

**Bring back:** `KUI/apps/games/launch-timing.txt`, `KUI/SURVEY/STREAM.TXT`, a photo of page 2/2 or of any stop page,
and one line for each disc: did it start, was there music, anything odd.

| What the owner sees | What it means | Next |
|---|---|---|
| Plays, with CD music | The fix holds | Accept the disc. After Incoming (US), launch 4 |
| K-UI: "could not check this game's whole program" | The record, or no room to hold Expendable (Japan). Not the game | `launch-timing.txt` names the step |
| K-UI: "still too large for the CD music reader" (L.O.L.) | An older K-UI ran | The Diagnostics line |
| K-UI: its own reader "is missing" or "does not match this K-UI" | The ZIP was not copied whole | Copy again |
| K-UI: "not the size" or "not the one" its reader was made for | Another pressing of the game | Send the text. That copy needs its own rows |
| K-UI: the "map exceeds 160 slots", or "cannot hold this game's audio files" | The disc's files lie in too many pieces on the card. Not the game, not the fix | Copy that disc's folder to the card again, then the same launch |
| Expendable (Japan): no `MEMORY FIT: T15003M` line, or `NOT APPLIED` | The wrong reader ran, or the program is not the one in the row | `launch-timing.txt` names the reader |
| Expendable (Japan): the line was there, but a black or broken picture | The cut was not enough, or something after the start-up needs more | A diagnosis with the level's name. No second build before that |
| Incoming: stops while loading, before the menu | A sound bank that did not fit | The console's language first; then a diagnosis |
| Any of them: starts, stops later | A second cause | The page or the report says where. No page: the [lease note](lease-starves-pool.md) first |
| Any of them: plays without CD music | The stream or the sound driver; in L.O.L. perhaps no scene with a CD track | `STREAM.TXT` counts the game's own requests. 0 means not asked |
| L.O.L.: a CD track ends in the middle, the game goes on | The game's own streamed sound took the reader's channels (section 3) | A note. A fix needs the scene |
| L.O.L.: black screen or freeze at a map, no page | Its map code ran out of memory | A reader with less memory becomes worth a look |
| The reader's own page | It names the check | One diagnosis |

## 8. When to stop and ask

- An accepted reader's bytes move, or K-UI's answer changes for any program but these four.
- Today's three records do not come out the same, or a new record's digest differs from 6.3.
- A resident part of the new reader differs from the everyday build's.
- An old halfword of Expendable's row is not found, or more than two bytes would change.
- The build needs a launch beyond the ones above, or a second control.
- Two of the first three discs fail for reasons this page did not name. Then no second round before the owner has seen
  the reasons.

## 9. Not established

- Anything on a console: none of the four has run with CD music On.
- Whether today's K-UI already holds L.O.L.'s program.
- What L.O.L.'s map code asks of the pool, and where its CD tracks play.
- The start-ups past the point where the host model stops: it has no graphics chip, no sound chip and no file contents.
  Later requests are read from the programs and the disc's file sizes.
- Whether a level of Expendable (Japan) loads a large temporary file behind its level data. If it did, the worst case
  still fits (2.2).
- Incoming's picture and speed at 50 Hz, for the European disc.
- The time to ready for an 11.4 MB program. Star Gladiator 2's 9.5 MB took 21.4 seconds [console]; about 25 is an
  estimate from it.
- No repository test suite was run as a whole, and no reader was built for this page.

## 10. What it shares with other causes

- **One commit, R1,** with cause 9, the [sound-memory games](cdda-sound-memory-games-study.md) (its 8.2). Same switch,
  same text.
- **The reader file,** if one is built for all plain memory rows. This page's recipe is the everyday reader's, its
  resident part is the same, and each row is found by the program's full identity.
  [Jet Coaster Dream 2](cdda-jet-coaster-dream-2-study.md) (cause 14) and [Stunt GP](cdda-stunt-gp-study.md) (cause 5)
  fit as one more switch each; both pages say so too. They also name Seventh Cross Evolution (cause 4) and Freestyle
  Scooter (cause 15). Then the 6-byte rule is on for all of them, which changes nothing for a program without a row
  [code]. The sound-memory games' reader stays a file of its own: other parts of it differ.
- **The table of records,** with cause 1 ([9 MB programs](cdda-nine-mb-programs-study.md)) and cause 5. Whoever comes
  second keeps both sets of rows. Those pages' rows then get a kind, `NATIVE_LARGE_M`, and the tool cause 1's flag.
  Cause 5 also looks a record up for a program that K-UI holds whole. That changes check 5 for reader M's three
  programs, as its page says.
- **The K-UI and the ZIP,** with any cause that is ready.

All four pages have had a second reader since. Nothing here rests on them.

## 11. What this corrects

- [cdda-what-is-left.md](cdda-what-is-left.md), cause 10: "The program is so large that the reader has no room", "a
  study of a smaller reader; low odds". The reader has room in all four, and no smaller reader is needed.
- `include/kui/native_exp_lease.h` (comment), [cdda-ab-r3-port.md](cdda-ab-r3-port.md) and
  [cdda-r3-merge-spec.md](cdda-r3-merge-spec.md): Expendable (Japan) "does not fit", for its "larger graphics
  allocation". True as far as it goes, but not the end: what fails is the 9,000,000-byte block asked for after it, by
  160 bytes, and two halfwords make that block, and the game's later requests, fit.
- [cdda-per-game-triage.md](cdda-per-game-triage.md), "Too large (4)", and
  [cdda-finish-roadmap.md](cdda-finish-roadmap.md), "Incoming ×2 too large", "L.O.L.'s program is too large",
  [cdda-data-word-round-2.md](cdda-data-word-round-2.md), "a 5.5 MB program K-UI cannot check": it can, in pieces, and
  perhaps already whole.
- The library lists say "terminal exits not resolved" for L.O.L. K-UI's check has resolved them since the data-word
  proof (6 December).

## 12. Model and effort

| Step | Model and effort |
|---|---|
| Reader and K-UI commits, with their tests | Opus, high |
| Host checks 1 to 9 | Opus, high to set up; medium to rerun |
| The independent read | Opus, high |
| ZIP, README, records | Opus, medium |
| Reading the console result | Opus, medium; high if a disc stops without a page |

Ultracode off. Nothing here needs max effort: every part has a precedent on the console, except the changed argument of
R1 and the kinds of K1, and both are proved on the host with the real programs.

**Size** [estimate]: about 60 lines of reader source and make rules, 60 lines of K-UI, 220 generated, 120 of tests. One
reader build and one K-UI build.
