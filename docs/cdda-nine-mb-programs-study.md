<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: Star Gladiator 2 and Plasma Sword, four discs: study and spec

Written 24 December 2026 (CST). Paper work, and trial builds that were only measured. Nothing was delivered and no
source changed.

Tags: [code] read in this repository at `8f2bfe5d`; [program] read in the owner's four programs, in place; [host] a host
run ([evidence](evidence/cdda-nine-mb-programs-study/README.md)); [console] the owner's runs; [record] an earlier
document; [inference]; [estimate].

**Second reader, 25 December 2026 (UTC).** The recommendation stands.

- **Checked:** all ten outputs came out the same again. Read again in the programs by other means: the first four waits
  and what masks interrupts in them (in the J only), the memory row and the second start of Plasma Sword (Europe), every user of the
  pool's end word, and the stack depth. Counted again: the 263 map slots, the numbers of the trial's report, and the
  file sizes. The places and values of the spec were compared with the source, and the patch was applied to it.
- **Corrected, small things only:** the line numbers and the pin move once Cleopatra Fortune's build is on the main line
  (7.1, 7.2); what check 3 of 7.4 can and cannot say; which numbers have no script in the evidence (section 3); one
  more reading of "no page" (8.3); and one point that is not established (section 10).

## In short

- **One new reader file can serve all four discs.** It fits: this was measured with trial builds.
- **What is wrong, disc by disc:**
  - **Star Gladiator 2, the trial:** nothing any more. It played with music on 19 December.
  - **Star Gladiator 2:** it stops after the Capcom logo. The cause is not known, and more reading cannot find it. The
    small program that draws the logo is not on hand, and neither run left a report.
  - **Plasma Sword, US:** its copy on the card is in too many pieces. K-UI said that it needs 200 map slots. That
    counts the data files only. With the music files it needs at least 263. So the longer map of 224 slots does not
    save this copy.
  - **Plasma Sword, Europe:** it has not run yet. It starts its memory twice, and the old reader file cannot follow
    that.
- **The fix:** today's everyday reader with the small changes these four programs need, the longer map, and four new
  lines in the saved report. The lines say where the game stands when it freezes.
- **One launch then names the wait in which Star Gladiator 2 stops,** whatever the card scan says. If even the report
  cannot be saved, that names the kind: interrupts off, or a bus that hangs.
- **You copy one file again** for Plasma Sword (US): track 3, 33.6 MB, while the old one is still there. K-UI says
  within about four seconds whether it fits. A refusal costs no launch.
- **Cost:** one reader file, one K-UI, four launches, no control.
- **Odds at the first launch** [estimate]: the trial about 9 in 10. Plasma Sword (US) about half, once its file fits.
  Plasma Sword (Europe) about 2 in 5 today, and 3 in 4 once the US disc has played. Star Gladiator 2 about 1 in 4.
- **Next step:** your yes to the build. It changes one choice you made on 19 December: Plasma Sword (Europe)'s part
  goes into this same file, not into one of its own later. Its launch still waits until the US disc has played.
  *Owner, 24 December 2026:* "One shared file". That is the yes to this
  change, and it replaces the choice of 19 December. The new reader file M
  is being built with all four discs in it.

## 1. The four discs

| | Star Gladiator 2, trial (J) | Star Gladiator 2 (J) | Plasma Sword (US) | Plasma Sword (Europe) |
|---|---|---|---|---|
| Product | `6107181` V1.000 | `T1204M` V1.002 | `T1207N` V1.001 | `T7005D  50` V1.001 |
| Program, bytes | 9,513,816 | 9,514,072 | 9,514,104 | 9,518,936 |
| CRC-32 | `780DCABA` | `3235BBF6` | `0B9BD71C` | `F28415D1` |
| On reader M `914a28b493c2` [console] | Played with music | Stopped after the logo, twice, no page | Refused three times, before any start | Not tried |
| Map slots on your card | 132 | 133 | At least 263 | Not known |

SHA-256 values are in [launch-records.txt](evidence/cdda-nine-mb-programs-study/launch-records.txt). Each disc has 66
tracks, 63 of them music. All four carry the same SDK builds and the same sound driver file [program]. Below, "the
trial" is the Star Gladiator 2 demo, and "the J" is the full Star Gladiator 2.

**What they share** [program, code]:

- The program file is 9 MB because it carries its own empty memory. K-UI cannot hold it whole. It reads it in pieces,
  checks its hash, and uses a launch record that was made and reviewed beforehand. The trial started that way [console].
- The game's memory pool begins inside its program. The reader takes its own memory from the bottom of that pool, so it
  would cover live code. Reader M changes six halfwords in RAM before the start: the pool then begins above the program,
  and one drawing list gets 4.8% smaller to make room.

| Bytes left beside the drawing lists [host] | Trial | J | US | Europe |
|---|---:|---:|---:|---:|
| No reader | 285,472 | 285,216 | 285,184 | 280,352 |
| With the reader, pool moved, list not cut | -5,408 | -5,664 | -5,696 | -10,528 |
| With the reader and the six halfwords | 289,504 | 289,248 | 289,216 | 284,384 |

So with the changes each game has 4,032 bytes more than with no reader at all.

## 2. Why each disc fails

### 2.1 Star Gladiator 2: the stop after the logo

**What happened** [console]. On 19 December the health screen took about five minutes, and the next screen froze. In a
second run the health screen took its normal minute, and the game stopped at the Capcom logo. No page came either time.

**What it is not:**

- **Not a crash of the processor.** In all four programs a processor error ends in the console's own restart
  [program: `facts.txt`, part 2]. Other games here did just that ([Kanon and Monaco](cdda-kanon-monaco-diagnosis.md),
  [Freestyle Scooter](freestyle-scooter-reboot.md)). A picture that stands still means the program is in a loop, waits,
  is very slow, or hangs on the sound bus.
- **Not its memory or its stack** [host, program]. Section 3 has the numbers.
- **"No report" says nothing.** The test list of that round asked for a report only while music plays [record].

**Where it can stand** [program]. After the logo the game goes straight into a load: a sound bank, then seven picture
files, `SYU_01.DAT` to `SYU_07.DAT`, 5.5 MB together. The logo's last picture stays on the screen meanwhile. At the card
speeds on record that is about 5 to 8 seconds [estimate]. On this way five kinds of wait have no time limit:

| Wait | Place in this disc | While it waits |
|---|---|---|
| For a free, ready drive | `8C806AB0` | Interrupts on |
| For free picture memory | `8C8A15C8` | Interrupts on |
| For the end of a picture transfer | `8C8DA39C`, `8C8DA0EC` | Interrupts on |
| For the sound bus, two loops | `8C8C19B8`, `8C8C1818` | **Interrupts off** |
| The logo's own program, `CAP_LOGO.BIN` | `8C020000`-`8C02161C` | Not known: the file is not on hand |

- The other waits on this way have limits: 20,000 tries or 20 seconds for a file, 0.166 seconds for a frame.
- Plasma Sword (US) and (Europe) take the same way. The trial does not: it shows three warning screens of 270 frames
  each between the logo and the load. So in the three others the load can begin while the logo's tune is still being
  read from the disc. That is the one difference on this way that touches the reader.
- The first four waits are in the trial too, and it plays on reader M. So none of them is broken as such [inference].

**The two causes the [diagnosis](cdda-sg2-capcom-freeze-diagnosis.md) left, and what the new reader does in each:**

- **A damaged copy.** If the card itself returns a bad block, the reader reads it again, up to eight times, and then
  shows a stop page [code]. If the data was stored wrong, there is no page. The reader's read-ahead checks the address
  and the checksum of some sectors. It reads a failing one again. If that fails too, the game gets the sector as it is
  stored. The report's row `CD E` counts both: BAD is every failure, ST is not 0 once a sector has failed twice. The
  game's own long reads check only the card's checksum and the sector's first bytes [code]. So an ST other than 0 points
  at the copy. An ST of 0 does not clear it. Only a scan of the copy does.
  - The game's loaders ignore errors and look at no content [program]. So a damaged picture or sound would look or sound
    wrong, and the game would go on [inference]. One file is different: `CAP_LOGO.BIN`, 5,660 bytes, is run as a
    program. A wrong byte there can make it loop, or restart the console.
- **A wait with no time limit.** The controller is read from the frame interrupt, even while the main program stands
  [program: `facts.txt`, part 3]. The reader's heartbeat hangs on it. So in the three waits with interrupts on, a report
  can be saved, and the four new lines name the wait. In the sound-bus wait nothing answers any more. That silence is
  then the answer.

**Not explained by either:** the five-minute health screen of the first run. If every second frame took the full 0.166
seconds, it would last about 5.5 minutes. The number fits, but it names no cause [inference].

**Why it needs a launch:** what is missing is where this console stands at that moment, and what `CAP_LOGO.BIN` does. No
file on hand holds either.

### 2.2 Plasma Sword (US): too many pieces

In the reader's track map every track takes one slot, and every piece of every file takes one more. **Music files
count too** [code: `map_tracks`, `src/apps/games_retail.c:545`]. K-UI's message counts the pieces of the data files only
[code: line 498]:

| | Slots |
|---|---:|
| Tracks | 66 |
| Track 3, in 132 pieces | 132 |
| The two other data tracks | 2 |
| **What K-UI's message says** | **200** |
| 63 music files, at least one piece each | 63 |
| **What a CD music launch needs** | **263** |

The console's own records show the same count: the trial has 66 tracks and 66 pieces, Star Gladiator 2 has 66 and 67
[console: `STREAM.TXT`, 19 December].

K-UI's own mapper on a card image laid out like yours [host: `map-slots.txt`]:

| Track 3 in | Map of 160 slots | Map of 224 slots |
|---|---|---|
| 132 pieces | Refused | Refused, 263 needed |
| 94 pieces | Refused | Refused, 225 needed |
| 93 pieces | Refused | Starts |
| 30 pieces | Refused, 161 needed | Starts |
| 29 pieces | Starts | Starts |
| 1 piece | Starts, 132 used | Starts |

- **Track 3 is a small file:** 33,645,360 bytes. The largest one, track 66 with 230 MB, is in one piece [record:
  `diagnostics.txt`].
- **Why the second copy did not help:** it also came out at exactly 132 pieces. Most likely it went back into the small
  gaps that deleting the first copy had left [inference].
- With a map of 224 slots, today's K-UI would refuse this copy with a text that gives no number and no file [code: line
  1961]. A K-UI commit in this build repairs that.

### 2.3 Plasma Sword (Europe): a second start

- Its 50/60 Hz screen starts the SDK first. Then the game shuts it down and starts it again, memory pool included
  ([read of 19 December](cdda-plasma-sword-e-read.md)) [program].
- The reader takes its memory at the first start. At the second start it has to take the same memory again. The
  everyday reader does that for four other games, by a row for each. It has no row for this one.
- Two parts are needed: that kind of row, and the replay of this game's memory library (DIRECT32). Each has run on your
  console in other games [record]. The two have never run together there. In the model they do [host:
  `second-start.txt`]: eight starts, and the reader's memory stays untouched.
  *Corrected 25 December 2026:* no report shows the DIRECT32 replay at work
  on a console. The four that count it say 0
  ([study](cdda-shutokou-trial-study.md)).
- K-UI's launch check says READY for it with the new rows [host: `launch-answers.txt`].

### 2.4 What the trial's report says about dry rings and slow calls

From the report of 19 December [console]:

- 73 seconds of music. No ring ran dry, and none was begun again.
- 59.6 heartbeats a second, the longest 2.9 ms.
- 27 read-ahead windows, none given up. One sector failed its check once, and passed when it was read again.
- 6.4% of the music's card blocks were rebuilt after lost bytes. 15 were read again.

So the music had no weakness that a newer base must repair. The new base changes something else: how the game's own disc
reads are served, and how lost bytes are handled ([run readers](cdda-run-readers.md), [the fix](cdda-run-fix.md)).
"Slow calls" cannot be read from this report: it has no row for the longest disc call.

## 3. What could stop them next

| | What was found | So |
|---|---|---|
| Memory | At least 284,384 bytes left. Later the games ask for two blocks of 8 KB and one of 48 bytes. Only the logo's program can load files into the pool: seven, 141,304 bytes together [program] | Enough |
| Europe's extra block | 3,147,776 bytes, only at the first start, before the large lists are there [program] | Fits |
| Stack | The deepest chain of direct calls takes 9,460 bytes, of 29,696 down to the reader's low part [host] | Enough |
| Second start of memory and controller | One place calls the start-up in the trial, J and US; two in Europe [program] | Europe's row |
| Leaving the game | A+B+X+Y+Start goes back inside the program. From one screen, likely the title, it leaves for the console's menu [program]. Never tried beside this reader | Do not press it |
| Sound driver | The same file in all four, and it played in the trial [console] | Works |
| Disc calls | The game's own library, with limits of its own. The trial makes the same calls [program] | Works |
| Picture on VGA | The reader's list has all four. None of the six halfwords lies in a VGA patch [host] | No clash |
| Copies on the card | US: section 2.2. Europe: its number of pieces is not known. J: whether its copy is sound is not known | K-UI's count; the scan |

*Corrected 26 December 2026:* the memory row is wrong. The logo holds the seven files about twice, once whole and once as
copies, and that is the whole room: [the logo's memory](cdda-sg2-logo-memory.md).

Three numbers in this table have no script in the evidence folder: the later blocks, the seven files (the `.NJ` files
under `CAPLOGO/`) and the stack. The second reader got the seven files' size again from the discs' file lists, and the
9,460 bytes from a walk of his own, the same in all four programs. The walk follows direct calls only. A call through a
table is not in it.

## 4. The options

| | What | For and against | Verdict |
|---|---|---|---|
| **A** | One new reader M for all four discs on today's base, with the longer map and the report lines, and a K-UI that counts every file | One reader, one K-UI, one ZIP. A freeze names its place | **Recommended** |
| B | A without Plasma Sword (Europe) | Keeps the order of 19 December. Costs a second reader, K-UI and ZIP later<br>*Update, 25 December 2026:* Not chosen: the owner took A on 24 December, "One shared file". | Only if you prefer it |
| C | Wait for the card scan first | Nothing in the build depends on it. It can only save the J's launch | No |
| D | One more launch of the J on the old M, with a report | That report has no line for where the game stands, and the file goes away | No |
| E | Only the longer map, on the old M | It does not hold the US copy, and it stays on the old card driver | No |
| F | Put the rows into the everyday reader | Changes the file every accepted game uses | No |

For the US disc's pieces alone:

| Way | Verdict |
|---|---|
| Copy track 3's file again beside the old one | **Recommended.** No code |
| A map of 224 slots | In the build: it raises the limit from 29 pieces to 93. Not enough alone |
| A map of 255 slots (`TOY_MAP_WIDE`, on a branch) | No: 263 are needed |
| A map of 288 slots | No: it takes 768 more bytes, so there is no room for the report lines, and the map's piece number ends at 256 |
| Several music files in one slot | No: a new format in K-UI, start-up and reader |
| Map only the used part of track 3 | Fallback. 94% of it holds no file, but the empty part would have to share a place on the card with something else, which the map's own check forbids |

## 5. Does it fit?

Yes [host: `trial-builds.txt`]. Each line adds one switch to the line above it.

| Build | Bytes | Map slots | Bytes left in the resident part | Bytes left in the start-up stage |
|---|---:|---:|---:|---:|
| Everyday reader `1897440c59f4`, rebuilt byte for byte | 375,408 | 160 | 1,856 | 164,280 |
| + `TOY_SG2=1` (the three rows M has) | 375,684 | 160 | 1,856 | 163,992 |
| + `TOY_LONG_MAP=1` | 375,684 | 224 | 1,088 | 162,200 |
| + `TOY_PLASMA_E=1` (new) | 376,212 | 224 | 960 | 161,688 |
| + `TOY_FREEZE_ROWS=1` (new) | 376,980 | 224 | 288 | 160,920 |

The resident part's stack stays at 1,984 bytes; writing the report uses about 600 of them [host]. The VGA check passes
for all five.

## 6. How a freeze explains itself

The report exists today. You hold both triggers and A+B+X+Y, without Start, for about three seconds. The reader then
writes `STREAM.TXT` and says `REPORT SAVED TO SD`. If it cannot write, it shows the same text on the screen. The new
switch adds four lines:

| Line | What it holds |
|---|---|
| `A PC PR SR SP N LBA` | Where the main program was when you began to hold the buttons; the disc requests so far; the last sector read |
| `B PC PR SR SP N LBA` | The same, three seconds later |
| `S C C C C C C` | The six nearest calls it was inside |
| `Q F CMD CNT RES ERR HB` | The last disc call and its answer |

**How to read them.** `places.py` in the evidence folder names each word for each disc.

1. **A and B equal:** the game stands. **Different:** it moves, only slowly. N and LBA then say whether it still
   reads, and part 5 of `facts.txt` says which file.
2. **Take PC, then PR, then the S words, in that order.** The first that lies in a place marked W (no limit) or L (a
   limit) is the wait.
3. **A PC in the reader's own memory** means that the game was just in a disc call. Go on with PR and S.

The lines cost the game nothing until the buttons are held [code]. They were run as linked for all four programs, six
cases each. Every one gave the made values back [host: `freeze-rows.txt`]. A report has room for 1,012 bytes. The
trial's used about 650, and the lines take 281 at most.

## 7. Build spec

### 7.1 Base and names

- **Base:** the main line at `8f2bfe5d` or later. Fetch and check it first. The line numbers below are those of
  `8f2bfe5d`. Cleopatra Fortune's build (branch `cleopatra-build`, `60eafdb1`) goes to the main line before this one. It
  moves some of these lines, by 9 in `games_retail.c` and by 14 in `vmu_native_passive.c`, so go by the names. The patch
  applies there too: checked with `git apply --check`, not built.
- **Recipe:** `docs/evidence/cdda-run-fix/recipes/standard` with the `build.sh` beside it, and one more part on the
  line: `TOY_SG2=1 TOY_LONG_MAP=1 TOY_PLASMA_E=1 TOY_FREEZE_ROWS=1`.
- **Reader file:** `KUI/apps/games/retail-native-cdda-m.kui`, the path M has now. The new file replaces the old one.
- **Text to start from:** [trial.patch](evidence/cdda-nine-mb-programs-study/trial.patch). It applies at `8f2bfe5d` with
  `patch -p1`. It lacks the new file's size and CRC-32, the generated record, and most of the tests.

### 7.2 The commits

Seven, one behavior each. Evidence and docs go into commits of their own.

**R1, reader: Plasma Sword (Europe)'s memory row.**

- `Makefile.vmu-native-toy-suite`: `TOY_PLASMA_E ?= 0` after `TOY_SG2 ?= 0` (line 176). After the `TOY_SG2` block
  (line 1752) a block that takes 0 or 1. With 1 it needs `TOY_SG2=1`, `TOY_HEAP_CALL=1`, `TOY_BURRRN=0` and
  `TOY_HEAP_DIRECT=0`, and gives `$(STAGE_OBJ)` alone `-DKUI_NATIVE_PLASMA_E=1`. One line in the list of switches
  (line 1873).
- `include/kui/game_memory_fit_catalog.inc`: `kui_memory_fit_plasma_pal`, with offset, value today, new value:
  `{0x7f6fa0,0x7000,0x5000}`, `{0x7f6fa2,0x0017,0x0016}`, `{0x85368c,0x0900,0x3f40}`, `{0x85368e,0x0900,0x8c92}`,
  `{0x8536ac,0x06b4,0x368c}`, `{0x8536ae,0x8c0a,0x8c86}`. Its profile is
  `{"T7005D  50","V1.001",'E',9518936u,0xf28415d1u,…}`, **with two blanks in the product**.
- Tests: `tests/test_game_memory_fit.c` and `.py`; `tests/test_stage_memory_fit.py` (the row, and a `--plasma-e` beside
  `--sg2`: without it the test stops at the larger table).

**R2, reader: its second start,** under the same switch.

- `include/kui/native_heap_restart.h`: `KUI_NATIVE_HEAP_START_ROWS`, 5 with the switch and 4 without. The fifth start
  row: 9,518,936 bytes, SHA-256 `ece7c353…ddfbde11`, slot `8C8636B8`, load `8C86361C`, return `8C86362C`, register 2.
  The table of call rows keeps its 3 (lines 141 and 164 get `&& !KUI_NATIVE_PLASMA_E`).
- `src/loader/native_heap_restart_stage.inc`: the loop at line 224 uses the new count. The guards at lines 151 and 236
  get `&& !KUI_NATIVE_PLASMA_E`.
- Makefile: stage and worker get both `-DKUI_NATIVE_PLASMA_E=1` and `-DKUI_NATIVE_HEAP_RESTART_DIRECT=1`.
  `entry_asm.o` does not, so bit 22 stays unpublished.
- Tests: `tests/test_native_heap_restart.py` (lines 294 and 1090: with the long map the worker's stack top is
  `8C110D00`), `tests/native_heap_restart/harness.c` (lines 217-222: five rows), `tests/test_native_heap_start.py` (the
  row; a DIRECT32 record has an empty dispatch cell).

**R3, reader: the four report lines.**

- Makefile: `TOY_FREEZE_ROWS ?= 0`. With 1 it needs `TOY_WIRE_SHUT=1` and suite mode 66, and gives the worker alone
  `-DKUI_TOY_FREEZE_ROWS=1`.
- `src/loader/vmu_native_passive.c`, before `toy_suite_finish_gesture` (line 1224): `toy_freeze_take`, and one call at
  the first held completion. The SDK's interrupt entry stores SSR, SPC, PR, GBR and VBR on the stack it interrupts.
  The function looks upward from the worker's own frame for the first word equal to VBR with an address in RAM three
  words above it and an SR with interrupts on four words above it. It stops at VBR's own address, where these
  programs' stack ends, or after 8,192 words. If the completion did not come from an interrupt, the worker's own frame
  gives the place.
- `src/loader/toy_suite_report_save.inc`, after the `CD E` row (line 478): the four lines.
- Test: `freeze_rows.py` from the evidence folder becomes a test of the tree.

**R4, the recipe.** A new evidence folder with `build.sh` as in `cdda-yamazaki-build`, and `recipes/m`. The commit's
first 12 digits are the reader's build.

**K1, K-UI: the four discs take the new file.**

- `src/apps/games_cdda_trials.inc`: `trial_m` (line 51) gets the new build, size and CRC-32. After Plasma Sword (US)
  (line 188) a row `{"T7005D  50","V1.001","E",9518936u,0xf28415d1u,{…},&trial_m}`. M does not go into
  `cdda_trial_runs[]`: it was never accepted.
- `tools/native_large_rows.sh`, line 38: `-DKUI_NATIVE_PLASMA_E=1`. Its output replaces
  `src/apps/games_native_large_rows.inc`: three records as they are, one more with digest `884fcf07…5c02`.
- Test: `tests/test_games_native_large_rows.py` (lines 50-75, three records become four; line 92, the switch).

**K2, K-UI: a refusal for the CD music reader counts every file.**

- `src/apps/games_retail.c`: `background_map_refusal` (line 501) gets a `bool every`. With it, music files count too,
  the word "data" drops out, and where one-piece files would fit the text names the file to copy. The call at line
  1916 passes `cdda_reader`, the one at line 2243 passes `false`. The refusal at line 1961 uses it when two slots for
  each track fit the reader, and today's text when not.
- For the US disc it reads: "CD music reader map exceeds 224 slots: 66 tracks + 197 pieces need 263. Track 3 is in 132
  pieces: copy its file again, then delete the old one." That is 143 characters; the log keeps 256 [code].
- It changes texts only, no route. Tests: `tests/test_native_track_capacity.c`, `tests/test_games_native_cdda_route.py`
  (R5). Both are in the patch, and both passed on the trial tree [host].

**K3, the reader-inputs pin** in `config/distribution.json` (`c0267822…` at `8f2bfe5d`, `0639adaf…` with Cleopatra
Fortune's build), after check 1 has passed.

### 7.3 What must not change

- Every accepted or delivered reader's bytes, with the new switches off.
- Every other program's route and record, on every reader. The three records M has now.
- The everyday reader file, and every other special reader file.
- The updater, startup, menus and branding.

### 7.4 Host checks

1. The accepted and delivered readers rebuild to their bytes: the 30 of the
   [Yamazaki delivery](cdda-yamazaki-delivery.md), its own reader `091554d03891`, and any delivered since. No Windows CE
   recipe reads a changed file (`wince_inputs.py`).
2. The new reader against the table in section 5: same room, 224 slots, extension bits 4.
3. `bash rerun.sh` from the evidence folder says `same` ten times. It builds from `8f2bfe5d` and the patch, not from your
   tree, so it only shows that the tools still work. Then, as the check of the build itself, its four program checks
   run on the final file: `fit_rows.c`, `trial_row.c`, `second_start.py`, `freeze_rows.py`.
4. The repository's tests named in 7.2, and `tests/test_native_extension_word.py`.
5. All 426 programs, before and after (`routes_all.sh`, with 890 added to M's line). Only the four may differ, and
   only by M's file; 890 goes from refused to READY.
6. K-UI's launch path with the packaged files (`trial_routes.py`): the four take the new file. The old M at that path, a
   wrong file and a missing file are refused with their texts.
7. The 224-slot map: `map_slots.c`, `map_wire.sh`.
8. `make test-game-vga`. No halfword of a row lies in a VGA patch.
9. `python3 tools/check_gui_lines.py` from the clean checkout, then the K-UI build. `boot.kui` equals `runtime.kui`.

### 7.5 Independent read

One read at high effort, before the K-UI build. It should look at: the fifth start row's addresses in the program; that
`toy_freeze_take` cannot read outside RAM; that the four lines fit the report; that K2 leaves the other readers' texts
alone; and that K-UI refuses the old M at the same path.

## 8. Console run

### 8.1 Before the launches

- **Yamazaki's launch comes first.** It is already with you. It is the first run of the 224-slot map on this base. If it
  shows a fault in the map, these discs wait.
- **Plasma Sword (US), on the PC.** In the game's folder on the card, find the file that the `.gdi` names for track 3
  (`disc03.bin` in the copy on hand, 33,645,360 bytes).
  1. Copy it into the same folder under another name. Leave the old one there meanwhile.
  2. Delete the old one.
  3. Give the new one the old name.

  If K-UI still refuses, it names the file and the number of pieces. Then copy the whole folder under another name
  while the old one is still there, and delete the old folder.
- **Star Gladiator 2, if you can:** Disc Ripper > Advanced > Advanced CRC scan of its folder. Or compare two CRC-32s
  on the PC: track 3 is `454d148c` (62,908,944 bytes), track 66 is `f01aec3e` (201,178,320 bytes) [record]. If one
  differs, copy the disc again before its launch. No other launch waits for this.

### 8.2 The launches

One launch for each disc. No video. No control: the change reaches four named discs, and the host checks cover the rest.

- **Settings:** CD music On, Background loading New (X), Virtual VMU Off, RAM patches Off. Start from the CD each time.
- **K-UI:** confirm the build on the first line of the Diagnostics page.
- **Controller** as you normally use it. Write down what is plugged into it: three of these discs look for a memory card
  and a vibration pack at the start.
- K-UI prepares for about 22 seconds first. That is normal for these discs [console].

| Order | Disc | Why here |
|---|---|---|
| 1 | Plasma Sword (US) `0B9BD71C` | It takes Star Gladiator 2's way past the logo, with no health screen. If it plays, that way works |
| 2 | Star Gladiator 2 (J) `3235BBF6` | After the scan, if there is one. Start skips the health screen after 10 seconds |
| 3 | Plasma Sword (Europe) `F28415D1` | Only once the US disc has played. Either answer at its 50/60 Hz screen will do |
| 4 | Star Gladiator 2, trial `780DCABA` | It has played before, so it teaches least. If the other three play, you may accept it without this launch |

**If the US disc starts but does not play,** run the trial next. It played on the old M. If it fails now, the new base
is the cause, not the disc.

**What to look for:** music in the menus and in one fight, and whether see-through effects are missing in busy scenes.

**Save a report** each time: hold both triggers and A+B+X+Y until `REPORT SAVED TO SD`. **Do not press Start with
them:** that resets the game. The report ends the game, so do it

- last of all, while music plays, or
- when a screen has stood still, or crawled, for more than a minute. Then hold for up to a minute.

**Bring back:** `launch-timing.txt`, `KUI/SURVEY/STREAM.TXT`, one line for each disc, and a photo only of a stop page
or of a page that says it could not save.

### 8.3 What the result means

| You see | It means | Next |
|---|---|---|
| K-UI refuses and gives a number of pieces | The copy is still split. No launch is spent | Copy again (8.1), or go on with the next disc |
| Plays with music | The disc is done | Accept it |
| Still picture, report saved, A and B equal | The game stands in the wait that the table names | By the wait: the drive, then the reader's answers; picture memory, then the load before it; a transfer, then picture transfers beside the reader; `8C020000`-`8C02161C`, then the file `CAP_LOGO.BIN` is needed from you. High effort |
| Still picture, report saved, A and B differ | It moves, very slowly. If N and LBA move too, the disc reads are slow. If they stand, the frames are slow | Row `CD E`, and the file that part 5 of `facts.txt` names for the LBA. High effort |
| Row `CD E` with an ST other than 0 | A sector is stored wrong | Scan the copy, then copy it again |
| No page after a minute of holding | Interrupts are off, a bus hangs, or the controller is no longer read. The sound-bus wait is the first suspect, the logo's own program the second | A study of the reader's own writes to sound memory beside that copy. No launch |
| The console restarts by itself | A processor error | On the J, the scan first. Else the six halfwords |
| `MEMORY FIT: NOT APPLIED` at the start | The program is not the one in the row | The disc's CRC-32 |
| Another stop page | It names itself | From the page |
| Europe: page with 0x5B | The second start's row does not match the program | The row |
| Europe: page with 0x100, 0x46, 0x47 or 0x7000n at the second start | The memory hook, or the controller across the restart | [The read](cdda-plasma-sword-e-read.md), section 4.4 |
| Europe: silent after its first screen | The route or the sound path. Row `CD HR N` of the report should say 1 | `STREAM.TXT` |
| Hangs later in play | The pool | [lease-starves-pool.md](lease-starves-pool.md) first |
| Effects missing in busy scenes | The smaller drawing list | A smaller cut needs a smaller reader. Ask |

## 9. When to stop and ask

- An accepted or delivered reader's bytes move.
- Another program's route or record moves, or one of the three old records changes.
- The resident part has less room than in section 5. Drop the S line first. Ask before dropping more.
- The second-start model or the report-line model fails on the final build.
- Yamazaki's launch shows a fault in the longer map.
- Track 3 still lands in more than 93 pieces after both ways of copying.
- The US disc stops where Star Gladiator 2 does. Then its report is the evidence; do not spend the J's launch.
- Any launch beyond the four.

## 10. Not established

- Why Star Gladiator 2 stops, and whether its copy is sound.
- Why its health screen took five minutes once.
- What was plugged in, what was pressed, and how long the logo stood in those two runs.
- What `CAP_LOGO.BIN` does.
- How many pieces the US disc's music files are in. 263 is the least.
- Whether a new copy of track 3 lands in fewer pieces.
- How many pieces Plasma Sword (Europe) is in.
- Anything of these four discs on today's base: only the trial has run, and on the older one.
- The 224-slot map, the second start with DIRECT32, and the four report lines on a console.
- The reader's handling of Europe's second controller start. It has a branch for this controller library (pd 1.09), and
  that branch has never run on a console [code, record].
- Saving games, the reset buttons, a second launch in a row, Virtual VMU On.

## 11. What it shares with other causes

- **The K-UI build and the ZIP** can carry any other cause whose page says "build now", for example
  [Jet Coaster Dream 2](cdda-jet-coaster-dream-2-study.md) and [Freestyle](cdda-freestyle-study.md).
- **The reader file** should stay with these four discs. Those two would fit in it, but they are meant to run on the
  everyday reader's resident part. This one has the longer map and only 288 bytes left.
- **The base** (everyday reader and longer map) is that of Yamazaki's reader.
- **The four report lines** can serve any disc that stops with no page. Check first that the game's stack ends at VBR's
  address; if not, the search needs another end.
- **K2** helps every disc that is split on the card.

## 12. What this corrects in earlier pages

- **"66 tracks + 134 data pieces need 200"** ([19 December](cdda-all-tests-19dec.md), lines 85 and 122, from K-UI's own
  message): that is the data files alone. A CD music launch needs at least 263 for this copy, so 224 slots do not hold
  it.
- [What is left](cdda-what-is-left.md), row 1, gives the card scan and a fresh copy of Plasma Sword (US) as the first
  step. The first step is now the build. The scan helps the J alone, and only one file of the US disc has to be copied.
- [19 December](cdda-all-tests-19dec.md), line 88: track 3 is 33.6 MB, not 1 GB. One file has to be copied again, not
  the folder.
- [Freeze diagnosis](cdda-sg2-capcom-freeze-diagnosis.md):
  - Lines 280-282 say that neither reader checks a stored sector's checksum. M's read-ahead does, on some sectors. The
    trial's own report counted one failure (which passed at the second read).
  - Lines 283-284 and 394-395 take a crash for a freeze. A processor error restarts the console here.
  - Line 92: the eight handles belong to the sound library, not to the logo's tune.
  - Line 105: that branch needs A+B+X+Y with Start. It is the reset, not a skip of the logo.
  - Lines 126 and 239: the files are now read. They are `SYU_01.DAT` to `SYU_07.DAT` and one sound bank.
  - Section 2.4 lists one wait without a limit. There are five kinds on this way.
  - Line 34: the card scan is no longer the first step.
- [First study](cdda-sg2-plasma-study.md), 1.3: the program itself never loads files into the pool. Only the logo's
  program can. Its open points on stack depth and on that size are answered in section 3.
- [Plasma Sword (E) read](cdda-plasma-sword-e-read.md): a separate reader P is not needed. Its rows fit in M.

## 13. Model and effort

| Step | Model and effort |
|---|---|
| The reader and K-UI commits, builds and checks | Opus, high |
| The independent read | Opus, high |
| ZIP, test list, records | Opus, medium |
| Reading the results | Opus, medium. High if a wait is named, or if no page came |

Nothing here needs max effort: every part reuses something that has run, except the four report lines, which only read.
Ultracode off.

**Size** [estimate]: about 160 lines of source, 90 lines of tests, one generated record, one reader build, one K-UI
build.
