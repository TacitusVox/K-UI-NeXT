<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: 4 Wheel Thunder (Europe and US), study and build spec

Written 25 December 2026. A paper study with a build spec, for cause 2 of
[what is left](cdda-what-is-left.md). Nothing was built for delivery, no
source changed, nothing ran on a console.

Tags: [code] read in this repository at `d6d839b8`; [program] read in the
owner's two programs; [host] a host run
([evidence](evidence/cdda-4-wheel-thunder-study/README.md)); [console] the
owner's runs; [record] an earlier document; [inference]; [estimate].

**Second reader, 25 December 2026 (UTC).** The cause, the fix, the
recommendation and the odds stand. Nothing was found that would stop a disc
at its first launch and that this page does not name.

- **Checked:** every script was run again and gave the same output. Read
  again in both programs, without the page's scripts: the 32 KB and what
  names them, the heap start, everything asked for before the two buffers,
  every second start, and every way out. The two addresses were worked out
  by hand from the memory library's code. Reader checks that the page had
  not run were run on the start-up model's memory, and pass for both discs
  (2.4). The three trial changes and their build lines were put on the
  source as it is now (`691b5806`): they compile for the console without a
  warning, both discs are READY with the same records, and
  `make test-shared-game-launch` passes.
- **Corrected:** what you see when the game leaves by itself. It is a page
  of the reader with `FAULT CODE 00000030`, not the console's menu, and it
  is no memory fault (section 3, and the last table of section 5). The
  game's own code does ask the console one thing before the buffers, the
  video cable; no answer moves them (2.2). In the spec: the base, today's
  line numbers, the scripts of host checks 1 and 3, the test that counts
  rows, and what the rule's number changes (section 5).
- **Added:** three things the page had not named and that matter for other
  discs: the reader's rows for single programs, the timers and the card's
  port, and K-UI's own memory. None of them stops these discs (section 3).
  Also the game's own LOADING ERROR screen, for the last table of section 5.

## In short

- **Why it fails today:** the game's program file has 32 KB at its end
  that the game never uses. It is a copy of a console boot sector. K-UI
  sees it and cannot tell where the real program stops, so it refuses.
- **Earlier pages listed four problems. Two of them are one.** The "three
  extra exits" are inside those unused 32 KB. The game never runs them.
- **The other two are only addresses.** The game takes its two controller
  buffers from its own memory, and starts that memory through a small
  jump. Both come out the same at every start, so K-UI can simply be told.
- **The fix:** three small K-UI changes for these two programs only, each
  tied to the program by its hash. The everyday CD music reader stays as
  it is.
- **Tried on the host:** with trial versions of all three, K-UI's real
  launch check says READY for both discs. The reader's own code accepts
  the result. Fifteen programs near the change answer as before.
- **Cost:** about 190 lines in K-UI, their tests, and no new reader. Two
  launches, one for each disc.
- **Odds:** about 0.65 that the US disc plays with music at its first
  launch. If it does, about 0.9 for the European one [estimate].
- **What could still stop it:** first of all memory in a race. No file on
  hand shows how much a race loads. If that happens the answer is ready:
  section 6 gives back 229,376 of the 290,816 bytes the reader takes. If
  a shared reader with memory rows is built anyway, put it in at once.
- **Next step:** build it. No launch and no file has to come first.

## 1. The discs

| | Europe (corpus 007) | US (corpus 008) |
|---|---|---|
| Product | `T-9706D-50` V1.002, area E | `T-9708N` V1.002, area U |
| Boot sectors, CRC-32 | `409C7928` | `2674E3CF` |
| `4WT.BIN` | 3,662,048 bytes, CRC-32 `E20F1DC8` | 3,661,856 bytes, CRC-32 `F2B0FA3C` |
| Without the unused end | 3,629,280 bytes, CRC-32 `3AD7C449`, SHA-256 `fdde6198…9e90509d` | 3,629,088 bytes, CRC-32 `7375AAB7`, SHA-256 `0f5136a1…a6bfb25f` |
| The unused end | `8C3860E0`-`8C38E0E0` | `8C386020`-`8C38E020` |
| Tracks | 18: data 1, 3 and 18; audio 2 and 4 to 17 | the same |

- The unused end is the same 32,768 bytes in both, CRC-32 `666E41AC`
  [host: `scan.txt`, which also has the full hashes].
- The two programs are the same game. Of 907,320 words, 885,038 are equal
  and 20,683 differ only by a moved address [host: `facts.txt`]. So what
  holds for one holds for the other.
- Tools: Shinobi 1.61, controller library 1.50, memory library syMalloc
  1.50, disc library 1.08, Audio64, Sofdec movies [program]. 47 programs
  of the corpus carry the same Shinobi and disc library [record].
- Neither disc has a console record with any K-UI reader. The library
  pages say refused [record: library-compat-us.md, -world.md].

## 2. The four things K-UI cannot read

What K-UI says today, and what is really there:

| # | Earlier pages | What it is | What the reader needs | Can a row say it? |
|---|---|---|---|---|
| 1 | The program's end is not proved | 32 KB of boot sector after the program | The true size | Yes: file size, program size, the program's SHA-256 |
| 2 | Three more exits in a second library, at `AC0000E0` | Exits of that same boot sector | Nothing | No row needed. They go with the 32 KB |
| 3 | A controller set-up whose buffers come from an earlier call | Two blocks from the game's own memory | Both addresses, before the game asks for them | Yes: they are the same at every start |
| 4 | A heap start through a tail-call wrapper | The form accepted for Marionette Handler 2 | The call, the slot behind it, and the pool | Yes: the same form of row |

### 2.1 The program's end and the three exits (1 and 2)

- **What the 32 KB are** [program, host: `scan.txt`]. They open with a
  boot-sector header. Its product field is `GM-9999999`, its boot file
  `1ST_READ.BIN`. It was most likely linked in by the tools [inference].
- **The three exits are inside it:** `8C3865FE`, `8C38B98C` and `8C38C1E0`
  (US `8C38653E`, `8C38B8CC`, `8C38C120`). They belong to the boot
  sector's own start-up code. The console runs that from the disc's real
  boot sectors, never from here.
- **Nothing uses it.** No word of the program names an address inside it.
  Two words name its first byte: the linker's end marks. The start-up
  model never read or wrote there in 400 million steps [host:
  `scan.txt`, `model.txt`].
- **Why K-UI refuses** [code: `src/core/vmu_native_program.c`]. K-UI
  knows this kind of end, but its rule wants exactly one word that names
  the boundary; these programs have two. Next it wants a plain heap start
  and a pool that runs to the end of memory. This heap start is wrapped,
  and the pool stops at `8CFE7960`. So the rule would fail three times.
- **The reader runs the same rule** on the bytes it is given
  (`vmu_native_heap_probe_stage.c`, line 1267). So telling K-UI alone is
  not enough: the reader has to be given the short program.
- **That is easy, and it is K-UI's job.** K-UI already tells the reader
  the program's sector and size. For Unreal Tournament and Looney Tunes
  it already gives another program than the disc's boot file [code:
  `games_retail.c`, direct start]. Here it gives the same sector and a
  smaller size. The reader then finds no boot sector and accepts the end
  with the code it has [host: `launch.txt`].
- **With the 32 KB gone, the exits pass** with today's code [host:
  `steps.txt`]. The game's real exit is one ordinary pair at `8C0BA630`
  (US `8C0BA570`). Both go through K-UI's later pass, the data-word
  proof; with all the reader's hooks counted, neither passes without it.
  The everyday reader has that pass too.

### 2.2 The controller's two buffers (3)

- **What the game does** [program]. One small routine asks the game's own
  memory for 0xC000 bytes twice, keeps the two addresses in two cells,
  and hands them to the controller library. It runs once.
- **Why K-UI refuses.** Its rules accept a buffer only when its address is
  written in the program.
- **Why the addresses never change:**
  - The pool's ends are fixed numbers. The memory library cuts blocks
    from the pool's top. The reader's block is cut from the bottom.
  - Before these two blocks the game asks for exactly two others, with
    fixed sizes (0x186A30 and 0xC830) and no condition [program:
    `8C0166AC`].
  - In the start-up model, with the reader's memory taken: receive
    `8CE486A0`, send `8CE3C680`, in all 20 runs that check it: both
    versions, with plain answers from the console's hardware and with
    three sets of random ones [host: `model.txt`].
  - The game's own code asks the console one thing on the way: which video
    cable is in (`8C0167CA`). By the answer it takes one of three picture
    tables. None of those branches asks for memory, and with each of the
    three answers both addresses stay the same [program, host:
    `cable.txt`, second reader]. All other branches on such answers are in
    the libraries.
- **If it is ever wrong, the reader says so.** Before it uses the buffers
  it compares the row with the game's two cells and with the controller
  library's own records. Tried on the model's memory: the right values
  pass. A shifted, half-shifted or empty pair is refused with the cell,
  the value found and the value expected [host: `bind.txt`]. So a wrong
  row stops on a page that names the right address. It does not make the
  reader write to a wrong place.

| | Europe | US |
|---|---|---|
| Call to the controller library | `8C01B1B4` | `8C01B19C` |
| Cells (receive, send) | `8C186108`, `8C18610C` | `8C186048`, `8C18604C` |
| Receive buffer | `8CE486A0` | `8CE486A0` |
| Send buffer | `8CE3C680` | `8CE3C680` |

### 2.3 The heap start (4)

- The caller's load and call are at `8C015D80` and `8C015D82`. The call
  goes to a two-instruction jump, then to a routine that works out the
  pool and jumps to the memory library [program]. Both jumps keep the
  caller's return address, so the library still returns to the caller.
- **Marionette Handler 2 has this form.** Its row was accepted on
  19 December and played again on 24 December with no dry rings
  [console, record]. The reader needs no change for it: the row names the
  outer call and the inner slot, and the reader hooks the slot.
- The model's registers at the memory library are the row's, in 8 runs
  [host: `model.txt`]. The reader compares the same registers on the
  console before it takes its memory.

| | Europe | US |
|---|---|---|
| Load / call | `8C015D80` / `8C015D82` | the same |
| First jump | `8C015EB8`, loads at `8C015EBE` | the same |
| Second routine, slot load | `8C01A9E0`, `8C01A9EE` | `8C01A9C8`, `8C01A9D6` |
| Slot | `8C01AA58` | `8C01AA40` |
| Pool start + size | `8C3A6100` + `00C41860` | `8C3A6040` + `00C41920` |

### 2.4 All together

With the three changes as trials, on the two real programs:

| | Today | With the trials |
|---|---|---|
| K-UI's launch check | Refused, "executable extent not proved" | READY, both [host: `route.txt`] |
| A second launch | Refused | READY from the stored record, no new proof |
| The reader's own code on the record | - | Accepts it: program end, record, pool, place, stack, budget [host: `launch.txt`] |
| The reader's own code on the model's memory (second reader) | - | Passes: its hook at the heap start, the taking of its 290,816 bytes through the game's memory library, the checks before it hooks the rest, and the ranges it guards [host: run once, no script kept] |
| Fifteen programs with rows beside these | - | Every field as today |

- One change alone is not enough. With only the short program K-UI says
  "SDK not recognized" [host: `route.txt`].
- **The launcher part ran on made-up discs.** Only the files of the two
  real discs are on hand, not their images. In K-UI's real Games launcher
  a made-up disc with a row gets the shorter program from the same sector,
  with its own CRC-32, and the rest of the file is never read. One changed
  byte of the program is refused. A disc without a row, and CD music Off,
  give the same answers, reads and bytes as today [host:
  `short-route.txt`].

## 3. What could stop it next

| | What was found | Risk |
|---|---|---|
| **Memory in a race** | Section 3.1 | The largest one left |
| **The reader's place** | Up to the memory start the game writes nothing where the reader's loader stands, nor in the reader's low memory. Afterwards it never touches the reader's 290,816 bytes in 400 million steps [host: `model.txt`] | Low |
| **A second heap or controller start** | None. The routine that starts both is used twice in the program, but the second use comes after a loop that never ends [program] | Low |
| **Leaving the game** | The game leaves to the console's menu through the one ordinary exit. On the way it first gives the two controller buffers back, and it does that nowhere else [program]. The reader guards both buffers to the end and refuses it. So the console's menu does not come. A page with `FAULT CODE 00000030` comes instead, and that page saves no report [code; host: run once by the second reader, no script kept] | None for playing, but easy to misread (section 5) |
| **The sound driver** | AUDIO64 1.90d: the library accepts no other version [program]. The reader takes 1.90 b to h, and all 18 versions of the corpus passed its check [record] | Low |
| **Sound channels** | The game takes the lowest free one of 64. The reader uses 62 and 63, so they meet only with 62 sounds at once [program] | Low |
| **Movies** | For a movie the game loads another driver, `MANATEE2.DRV`, and afterwards AUDIO64 again. No CD music is asked for in a movie. The reader looks at the driver only while music is wanted [program, code]. 33 discs of the corpus carry both driver files [host: `facts.txt`]; Dave Mirra, Vigilante 8 and Disney's Racing Tour are among them and play [console] | Low |
| **Disc reads into sound memory** | None: sound banks go through main memory [program]. Roadsters' stop cannot happen here | None |
| **Disc calls for music** | One state machine, once a frame: play track 4 + n, once or in a loop; status, pause, release, stop [program]. All go through the console's usual disc call; no code loads an address of the drive itself [host: `facts.txt`] | Low |
| **The card** | At least 36 of the 160 track-map entries [record] | None |
| **K-UI's own memory** | K-UI holds the whole program in memory for its check, and refuses one that does not fit. Star Wars Demolition (US) with 3,813,220 bytes fits and plays [console] | None |
| **The reader's rows for single programs** | Picture, low memory, memory: they are found by the size and CRC-32 of the program that the reader gets, so by the short one. No row exists for either form of either disc: the short start loses nothing [code; host: run once by the second reader] | None |
| **Timers, low memory, the card's port** | Both earlier counts list both discs as harmless [record: TMU2 count, low-area sweep]. Only the library's debug printer names the card's port [program, second reader] | None |
| **On-chip memory** | The game uses half the data cache as memory (setting 0x125). Star Wars Demolition has the same setting and plays [console] | Low |
| **Picture and region** | On a US console both versions choose the 60 Hz picture [program]. On a console that is neither US nor European the start-up waits for ever; the owner's is US [record: Freestyle Scooter page] | None |

### 3.1 Memory

- The pool holds 12,851,296 bytes. Requests with a size written in the
  program take about 9,567,000 of them, if all are held at once [host:
  `facts.txt`]. That leaves about 3.3 MB for what a race loads, and about
  3.0 MB beside the reader.
- What a race loads is in `4WTDATAS.A` on the disc, 135 MB [record: the
  corpus' file list]. That file is not on hand, and the program has no
  table of its sizes.
- The game does not check a refused request. It would crash or freeze at
  the load, most likely with no page.
- The game leaves 128 KB free below its pool and 98 KB above it. That
  suggests it was not short of memory [inference].

**Why no file is asked for first:** that archive and its own format would
have to be read to answer this. The first launch answers it for nothing,
and the remedy is ready.

## 4. Options

| | Option | For | Against |
|---|---|---|---|
| **A** | Three rows per disc, K-UI only | Everyday reader untouched. Every part tried on the host | First use of a shortened program |
| B | A, plus a memory row that needs its own reader file | Gives the game back 131,072 or 229,376 bytes | A reader build and a second file. Gains about 0.03 to 0.05 at the first launch [estimate] |
| C | General rules in place of rows | Could cover later discs | Only South Park Rally's two discs could use one of them, and a row does that too. Each loosens a proof for every program. The program end would also need a new reader |
| D | A direct-start row as it is | No new K-UI code for the end | It wants a boot file named `1ST_READ.BIN` and a second file with its own size [code: `native_direct_start.c`] |

**Recommendation: A.** Do not build a reader only for B: keep it for a race
that runs out of memory. But if a shared reader with memory rows is built
in the same round anyway, put B's full form (section 6) in it. It costs no
launch and takes away most of the largest risk left.

## 5. The build spec (option A)

### Base

- Source: `claude/hopeful-franklin-iw92h9` as it stands at the build, today
  `691b5806`. It holds the K-UI changes of round B1, Yamazaki and Cleopatra
  Fortune. The last K-UI delivered is `805766aa1783`. Neither it nor B1's
  `24bbf42dda98` has a console result yet. If one of them changes K-UI
  first, that change is in the base.
- Reader: `1897440c59f4`, unchanged, already on the card.
- The two trial scripts in the evidence folder are the starting point.
  They are written against `d6d839b8`, go onto `691b5806` as they are, and
  hold every value below.

### Commit 1, K-UI: the short start

New `include/kui/native_short_start.h` and `src/core/native_short_start.c`,
beside the direct start's. Switch `KUI_NATIVE_SHORT_START`, set to 1 for
`games_retail.o` in `Makefile.dc`.

| Product, version, area, boot file | Boot sectors | File | Program | Program SHA-256 |
|---|---|---:|---:|---|
| `T-9706D-50`, `V1.002`, `E`, `4WT.BIN` | `409C7928` | 3,662,048 | 3,629,280 | `fdde6198…9e90509d` |
| `T-9708N`, `V1.002`, `U`, `4WT.BIN` | `2674E3CF` | 3,661,856 | 3,629,088 | `0f5136a1…a6bfb25f` |

Three places in `src/apps/games_retail.c` (`trial_short.py` has them):

1. After the direct-start block, before the image check (line 1827): only
   with the CD music reader, no Smash Pack, no RAM patches and no direct
   start. If all six fields fit a row, the boot size in `metadata` and in
   `map` becomes the program's. The start sector stays. One log line.
2. Before the trial-reader check (line 2134): if the program was hashed
   and its SHA-256 is not the row's, refuse.
3. Beside the direct start's own guard (line 2176): if it was not hashed
   in full, refuse.

Text for 2 and 3: "This disc's game program is not the reviewed one, so CD
music cannot start it. Set CD music Off".

Build lines: `RUNTIME_OBJECTS` and the switch in `Makefile.dc` (lines 173
and 376), `GAMES_RETAIL` in `Makefile` (line 1172), and a test target like
`test-native-direct-start`. The line numbers are those of `d6d839b8`. At
`691b5806` the three places are at 1836, 2143 and 2185, and `GAMES_RETAIL`
at 1174; `Makefile.dc` is the same.

Where a disc has a row and CD music is On, the reader now gets 32 KB less.
It clears the memory after the program it was given [code:
`retail_stage.c`], so the unused end reads as zero.

### Commit 2, K-UI: two start-up rows

- New `include/kui/native_pool_buffers.h`: the two programs by size and
  SHA-256, with the values of 2.2 and 2.3.
- `src/core/vmu_native_heap.c`: two rows in `start_rows[]`, before Lake
  Masters', and in `start_row_call()` a check of the form beside
  Marionette Handler 2's. It checks the program, the family, the slot,
  both inner loads and jumps, and that nothing else loads the slot. Then
  the common lines check the outer load and call.

### Commit 3, K-UI: the controller row (layout rule D16)

This is the rule that the [seven games page](cdda-b2-seven-games-study.md)
plans for South Park Rally: buffers from the game's own heap, kept in two
cells. Whoever builds first writes the rule; the other adds rows.

- `include/kui/vmu_native_layout.h`: the rule's number. Free today: 10,
  which the trial uses. Other pages of this round ask for numbers too
  (D14, D15, D17 to D19), and Speed Devils Online's counts D16 as 12, so
  settle them once, at the build. The number is not in the record: with 12
  both discs are READY with the same records [host: run once by the second
  reader].
- `src/core/vmu_native_layout.c`: a last pass, only for a listed program
  and only when no other pass found a layout. It checks the call, R4 = 0
  beside it, the register that carries the library's routine, and that
  the 16 bytes before the call load the address of both cells. In the
  trial, a row with one wrong cell address makes no record [host:
  `launch.txt`].
- `src/apps/games_native_repeat.inc`: a key text of its own, so that no
  older record can be taken for this one.
- `src/apps/games_native_cache.inc`: the lookup beside Marionette Handler
  2's, a guard that these programs are accepted only through this rule,
  and the rule's name in the log.
- Switch for commits 2 and 3: `GUI_POOL_BUFFERS` in `Makefile.dc`, on by
  default. It sets `KUI_NATIVE_POOL_BUFFERS=1` on the four objects that
  `GUI_VPOINT` is on, and goes into `entry-root.config`.

Then one records commit: the reader-inputs hash.

### What stays unchanged

- Every reader file, and every other program's route and record.
- These two discs with CD music Off [host: `short-route.txt`].
- Marionette Handler 2's row and its place in the table.

### Host checks

1. **Accepted readers.** `Makefile.dc`, `vmu_native_heap.c` and
   `vmu_native_layout.c`/`.h` are reader inputs, so the hash moves. All
   accepted readers rebuild to their delivered bytes, as in check 1 of
   [Cleopatra Fortune's build](evidence/cdda-cleopatra-build/README.md):
   its 31 readers, its own new one, and the 24 for Windows CE, whose
   recipes all read `Makefile.dc`. No reader recipe sets the switches.
2. **The two real programs**, with the steps `launch`, `bind` and `route`
   of the evidence's `run.sh`. `BUILT=` puts the built tree in the place of
   the trials (the evidence README says how). READY, then READY again with
   no new proof. The records are the study's (`89db0b04…`, `ad2bbbce…`),
   whatever number the rule gets.
3. **All 426 programs** through `cdda-cleopatra-build/routes_all.sh`,
   before and after: no answer moves. (`cdda-b1-build/routes.sh` does not
   build on today's source: it lacks Cleopatra Fortune's new file.) The
   script hands over whole files, so these two stay "executable extent not
   proved" in it. Check 2 covers them.
4. **The short start in the launcher**, the cases of `short_route.py` as
   standing tests: the row fits; a byte of the program changed; a byte of
   the unused end changed; other boot sectors; no row; CD music Off.
5. **The rows' own tests**, on authored programs: each inner load, each
   jump, the slot, a second user of the slot, R4 not zero, a cell nobody
   names, another program. Each alone refuses. Extend
   `test_vmu_native_heap_start_row.c`, `test_vmu_native_layout_rules.c`
   and `test_games_native_cache.c`. The first one counts the rows of the
   table: give the new switch its own term there. No test script sets the
   new switch yet, so add a state to `tests/run_native_exit_rules.sh`, or
   the new rows are never tested.
6. The packaged everyday reader through the launcher path;
   `make test-shared-game-launch`; `tools/stage_distribution.py
   --verify-gui`; `tools/check_gui_lines.py`; `boot.kui` equal to
   `runtime.kui`.

No reader is built, so there is no VGA check of a reader.

### The independent read

One reader, before the K-UI is built. It reads the row values out of the
two programs with a script of its own, follows the three places in the
launcher, and checks that a disc without a row cannot reach any of the new
code. One round of fixes if it finds something.

### The ZIP and the console run

One manual-copy ZIP with `KUI/boot.kui` and `KUI/runtime.kui`, and the
K-UI then on the card to go back to. No reader in it: the README names the
one that must be there, `retail-native-cdda.kui`, build `1897440c59f4`,
375,408 bytes.

**Two launches, one for each disc. The US disc first.**

- **Control: none.** The change reaches two named programs, and the host
  checks cover the rest.
- Cold boot. The Diagnostics top line names the new K-UI build.
- Background loading: On - New (X). CD music: On. RAM patches: Off.
  Virtual VMU: Off.
- Let the start movies run, listen in the menus, race on two different
  tracks, and go back to the menu. The second track matters: memory is
  what this run has to answer.
- At the end hold both triggers with A, B, X and Y for about three
  seconds. Both pages must say REPORT SAVED TO SD. Without Start these
  buttons never make the game leave [program]. Do not add Start: the game
  can leave on that, and then a page with `FAULT CODE 00000030` comes in
  place of the report.
- **Bring back:** `launch-timing.txt`, `STREAM.TXT`, one line per disc,
  and a photo only if a page appears. No video.

| What the owner sees | What it means | What comes next |
|---|---|---|
| Menus and races with music | All rows hold | Launch the European disc. If it plays too, both are done |
| K-UI: "can't recognize this game's system library" | A row did not take | No other launch. On the Diagnostics page press Y and send `diagnostics.txt`; its text names the check. A reading, medium effort |
| K-UI: "not the reviewed one" | The image holds another program than the corpus | Compare the size and CRC-32 of `4WT.BIN` with section 1 |
| A reader page with `RESULT 00010008` | The controller buffers are somewhere else. `AT` is the cell, `VALUE` the real address | A photo. The page gives the row's right number: one constant, one more launch |
| A reader page before any picture | The live heap start differs from the row | A photo, then a trace at high effort. The European disc waits |
| A reader page with `FAULT CODE 00000030`, `AT` and `VALUE` `8CE486A0` | The game is leaving, and the reader refused the first buffer that it gave back. No memory fault. Expected if Start was held together with A, B, X and Y. By itself: the game's disc library did not start, or a file that it needs did not open. An open lid or a card error is not the reason: the reader reports neither to the game [program, code] | After Start: nothing, if the report was saved before; if not, launch again. By itself: a photo, then a reading of the disc calls at high effort. The European disc waits |
| LOADING ERROR in white on black, and nothing after | The game's own stop: one piece of its data file failed the game's own check ten times. No reader page comes [program] | Check the disc image on the card first. If it is right: a photo, then a reading of the disc reads at high effort. The European disc waits |
| Freeze, crash or restart at a race load, no page | Most likely memory | [The lease note](lease-starves-pool.md), then section 6. The European disc waits |
| It plays, no music | The sound side | The report names the driver it saw. No memory change |
| Music with gaps | Slow reads beside the game | The report's dry-ring count says how many. Accept it if it is not heard |

If the US disc fails, leave the European one out: it is the same program
and would only repeat the result.

## 6. Ready if a race runs out of memory (option B)

The game places its pool with two numbers, each used once. A memory-fit
row can change them in memory before the game starts [program, host:
`facts.txt`, `model.txt`].

| | Europe | US | Now | Small form | Full form |
|---|---|---|---|---|---|
| Gap below the pool | `8C01AA50` | `8C01AA38` | `00020020` | `00000020` | `00000020` |
| Size | `8C01AA54` | `8C01AA3C` | `8CFC7940` | `8CFE7940` | `8CFFF940` |
| Given back | | | | 131,072 | 229,376 |

- **The small form** uses the 128 KB gap below the pool. The controller
  buffers do not move. The pool becomes `8C386100` + `00C61860` (US
  `8C386040` + `00C61920`).
- **The full form** also uses the 98 KB above it, up to `8CFFF960`. The
  buffers move to `8CE606A0` and `8CE54680`. The sizes become `00C79860`
  (US `00C79920`).
- In the model the game reaches the controller with both forms and lands
  on these addresses. It never read or wrote either gap [host].
- With the full form's values the launch record is complete, and the
  everyday reader's own code accepts it [host: `launch.txt`]. The memory
  row itself is not tried.
- Take the full form: a refused request needs all the room it can get.
- The row's size and CRC-32 are the **short** program's: the reader never
  sees the whole file.
- K-UI's start-up row must then state the new pool, and the controller row
  the new buffers. So these discs need a reader file with the row in it,
  chosen in `games_cdda_trials.inc`. That table compares the size before
  the short start and the hashes after the record: its row takes the
  **whole** file's size and the **short** program's CRC-32 and SHA-256.

## 7. When to stop and ask

- An accepted reader does not rebuild to its bytes.
- Any of the other 424 programs changes its answer, route or record.
- One of the two records does not replay with the reader's switches.
- The controller rule was built for South Park Rally first, and these rows
  do not fit it as it stands.
- The US disc stops before the menus: do not send the European one.

## 8. Not established

- Anything on a console. No record of either disc exists.
- The most memory a race needs.
- Anything past the start-up model's reach: it stops where the game waits
  for its first disc answers.
- The short start with a real image of either disc.
- Where this game's own `AUDIO64.DRV` starts its free sound memory. The
  disc has no such file by itself, so it is inside `4WTDATAS.A`
  [inference]. In Hydro Thunder's it is far above the reader's part
  [record: C-L batch 2 review].
- Option B on a console, and its memory row in a built reader.
- The page that comes when the game leaves (section 3). It was read in the
  code and run once on the model's memory; no console has shown it for this
  game.
- The full 426-program run with the change. Seventeen were run here; the
  rows are tied to two hashes, so no other can move [inference]. It is
  check 3 of the build.

## 9. What it shares with other causes

- **South Park Rally ×2** (the seven games): layout rule D16. Written
  once, rows for both.
- **Any K-UI of the next ZIP:** the three commits touch no reader, so they
  can travel with other causes' K-UI changes, such as the layout rule of
  [Speed Devils Online](cdda-speed-devils-online-study.md) if its page
  stands. The proof that all accepted readers rebuild is then done once.
  The two launches stay.
- **A shared reader with memory rows,** if one is built anyway: section 6
  then rides in it.
- The short start helps no other disc today. Of the 426 programs only
  these two end in an unused boot sector [host: `facts.txt`]. One more is
  refused at its end, Memories Off 2nd Making Disc (J): it has no such
  sector and no CD soundtrack [host, record: Cleopatra study].

## 10. Corrections to earlier pages

| Page | It says | What is true |
|---|---|---|
| [Group E exits](cdda-group-e-exit-study.md), 007 and 008 | Three more exits in a second library; a new kind | They are in an unused boot sector, 32 KB at the end of the file. They go with it |
| [Group E](cdda-group-e-study.md), 4.1 | The buffers come from a register, so a new kind | They come from the game's heap, and land on the same addresses at every start |
| [Group E](cdda-group-e-study.md), 4.2; [round 2](cdda-group-e-round-2-spec.md), section 6 | The wrapper is its own shape; not read | It is the form accepted for Marionette Handler 2, with one jump more |
| [Group E](cdda-group-e-study.md), section 5; [round 3](cdda-group-e-round-3-spec.md); [triage](cdda-per-game-triage.md) | Later or never; odds 0; max effort | Three K-UI rows per disc; about 0.65; high effort |
| [What is left](cdda-what-is-left.md), cause 2 | The end is unknown; set-up and exits are new kinds too | As above. The study is done |

## 11. Model and effort

| Step | Model and effort | Ultracode |
|---|---|---|
| The three commits and their host checks | Opus, high | off |
| The independent read | Opus, high | off |
| ZIP, README, records | Opus, medium | off |
| Reading the console result | Opus, medium; high for a page or a freeze | off |
| Section 6, if needed | Opus, high | off |

No step needs max. Each part extends a form that already runs: direct
start, Marionette Handler 2's row, and the pinned layout rules.
