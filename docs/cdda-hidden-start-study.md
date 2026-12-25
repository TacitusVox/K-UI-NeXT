<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: Marionette Handler (Japan) and Seventh Cross Evolution (US), "SDK not recognized": study and spec

Written 24 December 2026 (CST). Paper work: nothing was built and no
source changed.

Tags: [code] read in this repository at `d6d839b8`, and at `8f2bfe5d` where
the build's base matters; [program] read in the owner's programs; [host] a
host run ([evidence](evidence/cdda-hidden-start-study/README.md));
[console] the owner's runs; [record] an earlier document; [inference];
[estimate].

**Second reader, 25 December 2026 (UTC):** the finding, the fix and the odds
stand. The whole evidence run was repeated and all 12 texts came out the same.
The callers, the pool starts, the lock's number and the reader's checks were
read again in both programs and in the source with other tools. Corrected:
the build's base (7.1), three existing tests that need a change (7.2), host
check 3 (7.6), and two of the evidence scripts. Section 13 has the details.

## In short

- **What was thought:** nothing in these two programs leads to the routine
  that starts the controller library. That is wrong. Sega's library holds
  two versions of that routine side by side. Each game uses one. What the
  earlier pages describe fits only the other, which is dead code. The one in
  use is called openly, near the start of each program.
- **Why K-UI says no all the same:** each game mixes library parts in a way
  no other of the 426 programs does. K-UI's tables do not fit the mixture.
- **Behind that is a second fault in each game**, which the pages on these
  two do not mention:
  - Marionette Handler sets its memory up anew before every screen, from the
    first one on. That would hand the reader's memory back to the game.
    Today's reader would stop with a page before the first screen.
  - Seventh Cross Evolution keeps one library lock at an address the reader
    does not expect. Today's reader would stop at the first controller read.
- **The fix:** K-UI gets one row for each of the two programs. One new
  reader file gets one row for each as well.
- **It can be built now.** No launch and no file is needed first.
- **Cost:** one reader file, one K-UI, one launch for each game, no control.
- **Worth it:** two discs for two launches. Marionette Handler's also tests a
  piece of the reader that the Shutokou Battle trial, Plasma Sword (E) and
  Roadsters need.
- **Odds at the first launch** [estimate]: 0.55 to 0.6 for Marionette
  Handler, about 0.65 for Seventh Cross Evolution. The first is lower
  because its piece of the reader has never been seen at work on a console.
- **What you will hear:** Marionette Handler's music is the CD. Seventh Cross
  Evolution takes most of its music from the sound chip, so the report, not
  the ear, decides there.
- **Next step:** build it from section 7 (Opus, high).

## 1. The discs

| | Marionette Handler | Seventh Cross Evolution |
|---|---|---|
| Product | `T2201M` V1.002, area J | `T41301N` V1.000, area U |
| `1ST_READ.BIN` | 1,194,948 bytes, CRC-32 `2A88BA17`, SHA-256 `68802420…e002` | 1,709,892 bytes, CRC-32 `84379C0C`, SHA-256 `876e0589…fc26` |
| Tracks | 16, of them 12 of CD music (4 to 15), 28.8 minutes | 17, of them 13 of CD music (4 to 16), 12.5 minutes |
| Library | Shinobi 1.42, pads 1.46 (3 March 1999) | Shinobi 1.58, pads 1.50 (17 June 1999), kernel 1.47 |
| K-UI today, CD music On | Refused: "can't recognize this game's system library". The log says "SDK not recognized" | The same |
| The relative that plays | Marionette Handler 2 (J), with music, 0 underruns, 19 December [record] | Seventh Cross (J), 13 December [record] |

All from [program] and [host: `facts.txt`].

## 2. Why K-UI refuses them

### 2.1 Two start routines, one of them unused

The library can start the controllers with one receive buffer, or with a list
of 12. Both routines are in every copy of the library, next to each other.

| | One buffer | A list of 12 |
|---|---|---|
| Marionette Handler | `8C097C54`: nothing names it | **`8C097D2C`: called at `8C015C9C`** |
| Seventh Cross Evolution | **`8C0ED968`: called at `8C0100E2`** | `8C0EDA40`: nothing names it |
| Marionette Handler 2, which plays | a branch inside the library | called at `8C04963A` |

- The W rows of the two earlier studies say that nothing names "the upper
  wrapper". They give no address. Only `8C097C54` and `8C0EDA40` fit that
  [inference], and those are the ones K-UI's own search reports, because the
  used ones fail its tables lower down [host: `admission.txt`].
- Of the 426 programs, 330 name only the one-buffer routine, 14 only the
  list, 9 both and 73 neither [host: `counts.txt`]. An unused twin is normal.

### 2.2 How each program gets there

| Step | Marionette Handler | Seventh Cross Evolution |
|---|---|---|
| Main function | `8C0154AC` | `8C0101C8` |
| Set-up | `8C01881E` | `8C01024C` |
| Start-up routine | `8C015C34`, called at `8C018842` (TV) or `8C018862` (VGA box); one of the two runs | `8C010080`, called at `8C0102A0` |
| Start of the memory pool | `8C015C7C` | `8C0100C8` |
| **Start of the controllers** | **`8C015C9C`** | **`8C0100E2`** |

The games' own code, run in the start-up model, takes exactly this way: it is
back from the controller start after 61.3 and 43.2 million steps [host:
`model.txt`]. There is no table built at run time, no copied code and no
second library.

### 2.3 Why the proof still fails

K-UI picks its instruction tables by the form of the library's interrupt
routine [code: `src/core/vmu_native_layout.c`]. Both games have the older form,
K-UI's driver family 2.

| | What K-UI asks for | What the program has |
|---|---|---|
| Seventh Cross Evolution | pads 1.46's constructor: 35 of 53 halfwords differ. Refused at line 673 | pads 1.50 all the way down: start, wrapper, initializer and constructor match K-UI's own pads 1.50 tables, 0 halfwords differ |
| Marionette Handler | pads 1.50's list routines: 10 of 23 and 57 of 118 halfwords differ. Refused at line 291 | pads 1.46's list routines. K-UI has no table for them |

- Seventh Cross Evolution is the only program with the older interrupt
  routine under a pads 1.50 library, and the only one with kernel 1.47.
- Marionette Handler is the only one of the 127 programs with that interrupt
  routine that uses the list alone [host: `counts.txt`].

### 2.4 What the route is for, and why a row can stand in

K-UI reads the addresses at the controller start: where the library
puts what the pads answer, and from where it sends. The reader needs those to
find the pads, and K-UI needs the call as proof that this is the start in
use.

A row is safe here for three reasons:

- **It is pinned to the whole program** by size and SHA-256. The reader checks
  the same hash again on the console before the game starts [code].
- **It replaces only the missing table.** The addresses, the pool, the exits and
  the interrupt entries are still read from the program and checked as for any
  game.
- **The reader checks the live library at the first pad transfer.** With the
  records these rows give, that check passes on the memory each game's
  own start-up leaves [host: `model.txt`]. For Seventh Cross Evolution one
  more thing is needed (3.2).

With both rows, K-UI's proof over all 426 programs goes from 302 to 304.
Only these two lines change. K-UI's code as it is today reads both records
back without a difference [host: `admission.txt`, `records.txt`].

## 3. The second fault in each game

### 3.1 Marionette Handler starts its memory anew before every screen

- Its main loop runs one mode after another (title, menu, fight and so on).
  **The first thing it does for every mode, the first one too, is to
  start its memory pool again** (`8C0154D6`) [program]. That is how the
  game frees everything at once.
- The routine that does it, `8C018CB0`, has five callers [program]:

| Caller | Returns to | When |
|---|---|---|
| `8C0154D6` | `8C0154DC` | The main loop, before every mode |
| `8C02409C` | `8C0240A2` | Inside a mode |
| `8C02B2D2` | `8C02B2D8` | Inside a mode, when `8C02D730` answers 0 |
| `8C050716` | `8C050720` | Inside a mode |
| `8C053D88` | `8C053D8E` | Inside a mode, when the byte at `8C4CA7A0` is -1 |

- The reader's memory is a block in that pool. In the model, which has no
  reader to catch the call, the second start gives the block back to the
  game at once [host: `model.txt`].
- The reader does watch for this. It stops the game with a page (error 100)
  unless the program has a restart row [code]. **So today's reader would stop
  before the first screen, with GAME PR `8C0154DC`** [inference]. Heisei
  Majansou stopped in the same way before it got its row [record].
- The 7 December study listed this routine and left it out: K-UI
  refused the game, and the reader could not replay this kind of pool start
  then ([study](cdda-d1-stops-study.md)). Since 14 December it can. That piece
  is called the DIRECT32 replay.

**That piece has never been seen at work on a console.** Its counter, the report
row `CD HR N`, is 0 in every report from the two versions of Cool Boarders
Burrrn, and Roadsters stopped before it came to use [record: the
saved reports]. Its older twin, for the other kind of pool start, has worked
([H2-A](cdda-h2a-result.md)). Marionette Handler is the best test there is: it
uses the piece at once, and many times in a session.

The five-caller row passes the reader's own host tests with this program:
15 starts from the 5 callers, with the game's interrupts open and shut, leave
the pool and the reader's memory as after the first start. A changed word of
the routine or of any caller refuses the row [host: `restart_callers.txt`].
The second reader ran the same test on the finished reader `g`, whose recipe is
nearer to the new reader's, with the same answers.

### 3.2 Seventh Cross Evolution keeps a lock where the reader does not expect it

- The library guards the pads with a one-byte lock and keeps its address in a
  word, `8C14D75C`. The older interrupt routine normally comes with the
  plain address there, `8C14D760`. pads 1.50 changes it at start-up to
  the uncached address, `AC14D760` [program].
- The reader expects the plain one with this interrupt routine and compares
  the word at every pad transfer
  (`src/loader/vmu_native_passive.c:2560`) [code].
- On the memory the game's start-up leaves, the word differs [host:
  `model.txt`]. The reader would stop at the first pad transfer, code 31.
- **The fix is one halfword.** The library makes the uncached address with one
  number, `A0000000`, kept at `8C124884`. Two places load it, both in the
  library's start (`8C1247CA`, `8C124828`), and nothing else does. With 0 there,
  the address stays as it is, and the check passes [host].
- The lock works at the plain address too: every game with this interrupt
  routine that plays today has it there, KOF Dream Match 1999 among them,
  since the reader checks it at each transfer [code, console]. All 56 uses in
  this program go through the word, so they stay in step
  [host: `lock_uses.txt`].

## 4. The rest of the launch check

What K-UI's record holds with the two rows [host: `records.txt`].

| | Marionette Handler | Seventh Cross Evolution |
|---|---|---|
| Pool start | `8C015C7C`, K-UI's heap family 3 | `8C0100C8`, family 1 |
| Pool | 9,743 KiB | 8,483 KiB |
| Left beside the reader | 9,459 KiB; the reader takes 1/34 | 8,199 KiB; the reader takes 1/30 |
| Reader's start-up area against the pool | clear | clear |
| Exits | family 7, two hooks | family 4, two hooks |
| Serial interrupt | `8C0D25C8`, known | `8C14B2D4`, known |
| Other programs with the same driver, pool and exit forms | 58. KOF Dream Match 1999, which plays, is one | None with all three. Each alone is common [host: `counts.txt`] |
| Second start of the pool | **five callers** (3.1) | none: one start, one caller |
| Second start of the library | none: the shut-down runs only on a failed start or on the way out | the same |

Through K-UI's real launch code, with the everyday reader's file: today both
are refused; with the rows and the new reader's route both are READY; with any
other reader both are refused with "This CD music reader is too old for this
game's system library." No other program's answer moves [host:
`routes.txt`].

## 5. What could stop them next

| Risk | Marionette Handler | Seventh Cross Evolution |
|---|---|---|
| Room at start-up | Before the first screen only a few small blocks and the sound driver's file; the graphics buffers lie outside the pool [program] | The first requests, 2,650,752 and 109,056 bytes, fit in the model [host] |
| Room in play | The largest single request is the movie player's, 3.4 MB: 35% of what is left beside the reader, and each screen starts with an empty pool. The rest are small fixed sizes (12,800 bytes at most) and files, 2.2 MB at most [program, host: `movie_work.txt`] | The movie player asks for the same 3.4 MB, 41% of what is left. The Japanese game plays with the same files in a pool 65 KiB smaller [program, console] |
| **The new restart piece** | **First console use. The largest risk** | not used |
| Leaving the game | Ends on the reader's return page, then a restart [code] | Ends on the reader's stop page, error 100 [code]. Both games leave to the console's menu; do not try it |
| Sound driver | 1.01.3b, the same file as KOF Dream Match 1999, whose CD music plays [record] | 1.01.40, the same file as Tetsuman Menkyokaiden, which played in Test 88 [record] |
| Sound channels the reader borrows | The game sends the driver "stop everything" at each mode. Marionette Handler 2 does the same from seven places and plays [program, console], but its driver is newer. KOF Dream Match 1999 has the same driver, calls the same library routine and plays with music [program, record] | 16 handles over 8 ports and three music players; the two the reader takes are not reached in ordinary play [inference] |
| Disc calls | Tracks 4 to 15 by number, with a loop count from the game's table, from one place [program] | By number too: from the event scripts, one six-second piece in the main part (track 5), and the staff roll's song (track 4) [program] |
| Files read straight into sound memory | No: it lacks the sample library that does that [program] | The same |
| Copy on the card | 16 tracks; the map takes 160 entries, tracks plus pieces | 17 tracks |
| Picture | VGA flag set; no row needed for VGA or 60 Hz | The same |

The model found no write of either game into the reader's memory or its
start-up area, and the lowest stack is where the reader can work [host].

## 6. Options

### Marionette Handler

| Option | What it takes | Verdict |
|---|---|---|
| **A. The row with five callers** | Reader and K-UI; the DIRECT32 replay | **Recommended.** It follows what the game does |
| B. The everyday reader and a K-UI row alone | K-UI only | No. It would stop before the first screen |
| C. Take the second start out of the game | A memory row | No. The game relies on it to free everything |
| D. The reader's memory above a shortened pool | Four halfwords and round B1's fixed place | The fallback if A's piece fails on the console. Not first: B1 has not run yet |

### Seventh Cross Evolution

| Option | What it takes | Verdict |
|---|---|---|
| **A. One halfword, the lock's address** | A memory row and a K-UI row | **Recommended.** Memory rows have run on the console |
| B. Call its driver family 1 or 3 in the record | K-UI only | No. The interrupt routine is another: the reader's other checks would then fail |
| C. Teach the reader a second lock address for family 2 | A new field in the record, reader and K-UI | No. The same result for more work, in every reader |

## 7. Build spec

Three prototypes hold the whole source change:
[`restart-callers.patch`](evidence/cdda-hidden-start-study/restart-callers.patch),
[`fit-row.patch`](evidence/cdda-hidden-start-study/fit-row.patch) and
[`kui-rows.patch`](evidence/cdda-hidden-start-study/kui-rows.patch). They
apply at `8f2bfe5d` and on Cleopatra Fortune's branch at `a2eb65f4`. The commit
form is Yamazaki's (`0849b06e`, `091554d0`, `56dcaa41`, `805766aa`).

### 7.1 Base

- **Reader:** the everyday CD music reader's recipe, `1897440c59f4`
  (`docs/evidence/cdda-run-fix/recipes/standard` with the `build.sh` beside
  it), on the regular-games branch of the day,
  `claude/hopeful-franklin-iw92h9`. Not on `main`: `origin/main` did not hold
  `8f2bfe5d` or reader Y's files when this was checked.
- **K-UI:** the same branch, with Yamazaki's round (`805766aa1783`) and
  whatever has been delivered since. Current `main` is merged in as
  `check_gui_lines.py` asks (check 9).
- **Reader file:** `KUI/apps/games/retail-native-cdda-w.kui`. The letter is
  free today.

### 7.2 Commit 1, reader: Marionette Handler's restart row

- `Makefile.vmu-native-toy-suite`: `TOY_HEAP_CALLERS ?= 0`, 0 or 1. It needs
  `TOY_HEAP_ROUTINE=1` and `TOY_HEAP_CALL=1` and refuses `TOY_HEAP_DIRECT`,
  `TOY_BURRRN` and `TOY_GD_SOUND_READ`. It gives
  `KUI_NATIVE_HEAP_RESTART_DIRECT=1` and `KUI_NATIVE_HEAP_RESTART_CALLERS=1`
  to the stage's and the worker's objects, not to the entry. So the reader
  publishes the same abilities as the everyday one, and K-UI does not take it
  for a reader of all such games.
- `include/kui/native_heap_restart.h`: a routine row with five callers. In
  this build it stands in place of Heisei's and Spec Ops' rows. The block
  the worker keeps grows by two return addresses, 48 to 56 bytes.

| Field | Value |
|---|---|
| Bytes, SHA-256 | 1,194,948, `68802420f68881ab61c58ee0ed2847aab61cd24518d2dc7a34cddd314ad6e002` |
| First start's word, second start's word | `8C015D5C`, `8C018D18` |
| Routine, end-of-program cell | `8C018CB0`, `8C11AB28` |
| Loads | `8C0154D6`, `8C02409C`, `8C02B2D2`, `8C050716`, `8C053D88` |
| Returns | `8C0154DC`, `8C0240A2`, `8C02B2D8`, `8C050720`, `8C053D8E` |

- `src/loader/native_heap_restart_stage.inc`: check five callers, each through
  R2 or R3 (`8C0154D6` and `8C050716` use R2), and hand the worker the third to
  fifth return.
- `src/loader/native_heap_restart_worker.inc`: step 2 accepts any of the
  five.
- `src/loader/vmu_native_passive_hooks.S`: no change. Its DIRECT32 branch is
  already there.
- Tests, new: one from `restart_callers.py`, beside
  `tests/test_native_heap_routine.py`.
- Tests, changed. The patch holds only the first; the other three must be made
  in this commit [host, second reader]:
  - `tests/native_heap_restart/harness.c`: the number of rows.
  - `tests/test_games_native_witness.py`: **it fails with the patch as it
    is.** It lists every place that sets `KUI_NATIVE_HEAP_RESTART_DIRECT`. Add
    the two new ones (`$(STAGE_OBJ)` and `NATIVE_FLAGS`) after reader
    `g`'s. It then passes, and no pinned code moves.
  - `tests/test_native_heap_restart.py`: it learns a build's switches from
    the build's record and looks for `TOY_HEAP_DIRECT=1`, which the new reader
    does not have. For `TOY_HEAP_CALLERS=1` it must set both macros and
    `DIRECT`, and take a block of 14 words whose last two are the first return
    again.
  - `tests/test_native_heap_routine.py`: skip on a `TOY_HEAP_CALLERS=1` build.
    Its two programs' rows are not in it.

### 7.3 Commit 2, reader: Seventh Cross Evolution's memory row

- `Makefile.vmu-native-toy-suite`: `TOY_SEVENTH_CROSS_FIT ?= 0`, 0 or 1. It
  needs `TOY_MEMORY_FIT=1`, which the common line sets, and reaches
  `$(STAGE_OBJ)` only.
- `include/kui/game_memory_fit_catalog.inc`: one row under that macro.

| Product, version, area | Size, CRC-32 | File offset | Before | After |
|---|---|---|---|---|
| `T41301N` V1.000 U | 1,709,892 `84379C0C` | 0x114886 | `A000` | `0000` |

- That is the high half of the number at `8C124884`. One byte of the program
  changes, 0x2C8 bytes away from the nearest place the reader hooks
  (`8C124B4E`). The record covers the whole file, so the row is applied and
  not only announced [host: `records.txt`, `fit_row.txt`].
- Tests: the row in `tests/test_game_memory_fit.c` and `.py`, in
  `tests/test_stage_memory_fit.py`, and the line in `Makefile`'s
  `test-native-viva-stack`.

### 7.4 Commit 3, the recipe

A new evidence folder with `build.sh` as in `cdda-yamazaki-build` and a recipe
`w`: the everyday line plus `TOY_HEAP_CALLERS=1 TOY_SEVENTH_CROSS_FIT=1`. This
commit's id is the reader's build label. Build it twice in new empty folders
and compare.

### 7.5 Commits 4 to 7, K-UI

All under `KUI_NATIVE_EARLY_ROWS` (`Makefile.dc`: `GUI_EARLY_ROWS ?= 1`; 0
withdraws them).

- **Commit 4, rule D17, Marionette Handler.** In `vmu_native_layout.c`: when no
  other rule has found a layout and the program is this one, the list pass
  takes the initializer `8C0D2ABC` and the wrapper `8C0B1F76` by address, in
  place of the table it lacks. The search for the start call and every later
  check stay. In `games_native_cache.inc`: a program with this rule is
  refused (`READER_TOO_OLD`) unless the route to the new reader is set, its
  record is not stored, and the log names the rule.
- **Commit 5, rule D18, Seventh Cross Evolution.** The one-buffer pass reads this
  one program with the pads 1.50 tables. The same refusal and the same log.
- **Commit 6, the route.** `games_cdda_trials.inc`: the reader's file with its
  label, size and CRC-32, and a row for each game. `games_retail.c`: set
  the route flag when a trial row names that file, and clear it where the B1
  flag is cleared.
- **Commit 7, the reader-inputs hash** in `config/distribution.json`, once
  check 1 has passed.

The rule values are 13 and 14. Values 10 to 12 are left to
[the seven games' study](cdda-b2-seven-games-study.md).

**Not changed:** the lease, the replay itself, every other row, rule, reader
and route, menus, startup, the updater. The two rows act only where K-UI finds
no layout today. So with CD music Off, or with Virtual VMU On, every route that
refuses these games now still does; at most the text differs [code].

### 7.6 Host checks

1. Every accepted and delivered reader rebuilds to its bytes: Yamazaki's list
   of 30, and every reader delivered since. No Windows CE recipe reads a
   changed file (`wince_inputs.py` in `docs/evidence/cdda-yamazaki-build/`). On paper, with the switches off, all 283
   build commands and nine compiled objects are the same [host:
   `reader_objects.txt`].
2. The new reader against the everyday recipe with the same label. The entry
   and both low parts are equal. Of the worker's objects only
   `vmu_native_passive.o` and `native_passive_hooks.o` differ, by about 100
   bytes and 16 of data, where about 1,850 are free [record]. Report the room
   left.
3. The restart tests on the new reader's own linked worker, each with the
   owner's programs: the new one, `test_native_heap_restart.py` (Unreal
   Tournament) and `test_native_heap_call.py` (three games). Not
   `test_native_heap_routine.py`: Heisei's and Spec Ops' rows are not in this
   reader, and it fails there. A skipped test does not count: without the
   build and the programs they all say OK and test nothing.
4. The memory row: its two tests on the owner's program, and every row refuses
   the other programs.
   `tests/test_games_native_witness.py` passes after commit 1, and again after
   commit 6.
5. The layout tests (`tests/test_vmu_native_layout_rules.c`): both
   programs pass; a changed hash, a changed size and the switch at 0 refuse.
   `tests/test_games_native_cache.c` and `tests/test_games_native_witness.py`
   for the refusal and the record that is not stored.
6. The 426 programs through K-UI's launch check, before and after, as in
   `routes.txt`: only these two differ, with records `09e40bd9bdfdb63a` and
   `1d99ab5846065f86`. Marionette Handler 2 and Seventh Cross (J) stay as they
   are.
7. K-UI's launch path with the packaged file: both games take it; a wrong or
   missing file is refused with its text.
8. VGA: `make test-game-vga` and `tools/check_native_test_vga.py`. Stage size
   and stack as for reader Y (`stage_stack.py`, in the same folder as check 1's).
9. K-UI: `python3 tools/check_gui_lines.py` first;
   `tools/stage_distribution.py --verify-gui`; the launch tests; `boot.kui`
   equals `runtime.kui`. Then the ledger, `docs/gui-lines.json`.

### 7.7 The independent read

One, of commits 1 to 6, before the K-UI is built. It should read on the
programs themselves: that nothing but the five callers reaches Marionette
Handler's routine, and nothing but that routine and the start-up its pool
initializer; that the two routines rule D17 names are the ones the start call
reaches; that only two places load Seventh Cross Evolution's number. Then one
round of fixes if it finds any.

### 7.8 The console run

One ZIP by manual copy with `boot.kui`, `runtime.kui` and the reader file. It
can share a ZIP and a K-UI with other causes (section 8).

- **First:** the Diagnostics page's first line shows the K-UI build that the
  ZIP's README names.
- **Settings:** CD music On, Background loading New (X), RAM patches Off,
  Virtual VMU Off.
- **Two launches, one for each game. No control.** The change reaches two named
  programs; checks 1 and 6 cover every other one. That is the owner's rule of
  13 December.
- **At the end of each:** both triggers held with A, B, X and Y for three
  seconds, both pages say REPORT SAVED TO SD, a photo of page 2/2. Do not press
  A+B+X+Y+Start, and do not leave through the game's own menu: that ends on a
  reader page.
- **Bring back:** `launch-timing.txt` first, `STREAM.TXT`, the two photos, and
  one line for each game. No video.

**1. Marionette Handler (J, `T2201M`, CRC-32 `2A88BA17`).** Go through the title
and the menus into a fight and out again, so that the screen changes at least
five times. Listen for music on each. The number that matters is
`CD HR N` in the report: how often the game started its memory anew.

| What the owner sees | What it means | Next |
|---|---|---|
| It plays with music; `CD HR N` is 1 or more | The replay works on the console | Accept. It clears the way for the other games that need it (section 8) |
| A page before the first screen, error 100, GAME PR `8C0154DC` | The row is not in the reader that ran | `launch-timing.txt` names the build; check the file |
| The reader's start-up stops with 9 and 5A | The row did not match the program in memory | A host check; no launch |
| A page with error 31 to 36 | The replay ran and found something it did not expect; AT, VALUE and EXPECT say what | One diagnosis. If it is in the replay itself, option D |
| A page at one certain place later | A sixth way to the pool start, or a caught exit; GAME PR says which | One diagnosis |
| A freeze with no page after a screen change | Most likely the pool: read the [lease note](lease-starves-pool.md) first | A pool-watch build |
| It plays without music | PLAY in `STREAM.TXT`: 0 means the game did not ask, more means the reader's side | A diagnosis from the report |

**2. Seventh Cross Evolution (US, `T41301N`, CRC-32 `84379C0C`).** On the start-up
page look for `MEMORY FIT: T41301N`. Then play from the start for about ten
minutes: make the creature, feed it, fight. The Japanese game asked for the CD
once in its run, for 5.9 seconds [record]. That fits track 5, which is six
seconds long [inference]. So expect little CD music, or none that stands out.

| What the owner sees | What it means | Next |
|---|---|---|
| It plays; the report shows 1 PLAY or more and some CD seconds | The fix holds, heard or not | Accept |
| It plays; 0 PLAY | The game did not ask in that time | Accept it as playing. Its CD music stays unheard; no further launch for that alone |
| A page at once, AT `8C14D75C`, VALUE `AC14D760` | The memory row did not act | Was the `MEMORY FIT` line there? Then `launch-timing.txt` |
| `MEMORY FIT: NOT APPLIED` | The program in memory is not the one in the row | A host check |
| Another page | Its code names the check | One diagnosis |

**In both:** if K-UI refuses the game, its text names the check. "too old"
means that the route flag was not set. "missing or unreadable" means that the
reader file is not on the card.

## 8. What can be shared

- **One K-UI and one ZIP** with every other cause that is ready. Each game is
  found by its full identity, so rows do not meet.
- **Seventh Cross Evolution's row** can sit in the reader file that
  [Jet Coaster Dream 2](cdda-jet-coaster-dream-2-study.md) (cause 14) proposes
  for memory rows, with Stunt GP's (cause 5) if that study ends in one. The
  worker of that file stays the everyday reader's, byte for byte. This is the
  better home if that file is being built.
- **Marionette Handler's row** needs the DIRECT32 replay. So does the Shutokou
  Battle trial (cause 7); its study was not finished when this was written.
  One reader file can carry both, once the refusal between `TOY_HEAP_CALLERS`
  and `TOY_HEAP_DIRECT` is lifted and both programs' tests run on it. **Run one of
  them first:** a good run proves the replay for the other, and for
  [Plasma Sword (E)](cdda-plasma-sword-e-read.md) and Roadsters after that.
  *Update, 25 December 2026:* Plasma Sword (Europe) is in the shared file
  with Star Gladiator 2, as the owner chose on 24 December
  ([study](cdda-nine-mb-programs-study.md)). Roadsters is no good first
  proof of the replay ([study](cdda-shutokou-trial-study.md)).
- The route flag must follow the file each of the two games gets.

## 9. When to stop and ask

- An accepted reader's bytes move, or any other program's route or record does.
- The worker's free room falls under 1,500 bytes.
- The five-caller test fails on the new reader's own worker.
- A launch beyond the two above seems needed.
- Marionette Handler stops with error 31 to 36. Then no other game that needs
  the replay is launched before the cause is known.

## 10. Not established

- Anything on a console with these rows.
- The DIRECT32 replay on a console, in any game.
- What the graphics set-up of Marionette Handler does beside the reader: the
  model steps over it. It asks the pool for nothing large [program].
- What the driver's "stop everything" command does to the two channels the
  reader borrows, on driver 1.01.3b. If it silences them, the music would be
  missing until the game asks for the next track. KOF Dream Match 1999 speaks
  against it: the same driver, the same library routine, and its music plays.
  That does not prove it, since the moment of the call differs.
- When Seventh Cross Evolution's event scripts play the CD: the scripts are on
  the disc and were not on hand.
- How full either game's pool gets in play.
- Whether Seventh Cross (J)'s 5.9 seconds were heard: the owner was not sure
  [record].
- How many pieces each copy on the card is in.

## 11. What this corrects in earlier pages

- [cdda-groups-b-d-after-e1-study.md](cdda-groups-b-d-after-e1-study.md) and
  [cdda-groups-c-d-study.md](cdda-groups-c-d-study.md), the W rows: "no visible
  route". There is one, in both games. What they traced fits only the unused
  twin.
- [cdda-what-is-left.md](cdda-what-is-left.md), cause 4: K-UI can follow the way.
  It lacks a table for the mixture, and each game has a second fault.
- [cdda-finish-roadmap.md](cdda-finish-roadmap.md) lists both as out of reach,
  and [cdda-per-game-triage.md](cdda-per-game-triage.md) gives the same reason.
- [cdda-d1-stops-study.md](cdda-d1-stops-study.md) and
  [cdda-d1-spec-s-h1.md](cdda-d1-spec-s-h1.md) put Marionette Handler's second
  start out of reach. The DIRECT32 replay of 14 December has changed that. Its
  record of the five callers is right.
- Cool Boarders Burrrn's good runs do not show that the DIRECT32 replay works:
  its counter was 0 each time.

## 12. Model and effort

| Step | Model and effort |
|---|---|
| Build, commits and host checks | Opus, high |
| The independent read | Opus, high |
| Package, README, records | Opus, medium |
| Reading the console result | Opus, medium; high if Marionette Handler stops with error 31 to 36 |

Ultracode off. No step needs max effort: every piece exists, and only the
replay has no console run behind it.

**Size** [estimate]: reader about 120 changed lines, K-UI about 135, tests about
200; one reader build and one K-UI build. The three patches above are the
first two of those.

## 13. What the second reader checked and changed

**Checked, and right:**

- All of `outputs/`: made again from an empty folder, no text differs.
- With a scanner written for this read, not the author's: what names the two
  start-up routines, the pool starts, the restart routine (five loads, no branch)
  and Seventh Cross Evolution's number (two loads). No fixed address of either
  game lies in the reader's memory.
- By reading the disassembly: Marionette Handler's main loop, the restart
  routine and its five callers; Seventh Cross Evolution's lock start-up. The
  changed number is used for the lock's address only, not for a buffer.
- In the reader's source: the lock check and its code (31), that nothing in the
  start-up checks the changed halfword, that the row is applied after the hash
  and the record's check, and the restart steps with their codes.
- `CD HR N` is 0 in every saved report that has the row.
- The three patches also land in the right places on Cleopatra Fortune's branch
  (`60eafdb1`), some with fuzz.
- With CD music Off or Virtual VMU On the new rows are not asked, so no route
  there changes [code].

**Changed:**

- 7.1: the base is the regular-games branch, not `main`.
- 7.2 and 7.6: three existing tests need a change that the page did not name.
  One fails with the patch. Host check 3 asked for a test that cannot pass on
  the new reader.
- `run.sh` stopped at step 2: a host program answers 1 when some program has no
  record, and many of the 426 have none. It now runs through.
- `restart_callers.py` did not run on reader `g`, though the README offered it.
  It does now.
- Sections 5 and 10: KOF Dream Match 1999 calls the same "stop everything"
  routine and plays.

**Not checked by the second reader:** no reader and no K-UI was built. The
room in the new reader's worker is the author's figure from single objects.
