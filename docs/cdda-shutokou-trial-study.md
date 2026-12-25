<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: Shutokou Battle, trial version (Japan), study and build spec

Written 24 December 2026 (CST). Cause 7 of [what is left](cdda-what-is-left.md). It takes up the
[spec of 19 December](cdda-early-sdk-leftovers-spec.md), whose row was built and then switched off at the owner's
word. Paper work: nothing was built for delivery, no source changed, and nothing ran on a console.

Tags: [program] read in the disc's own program; [code] read in this repository at `555a58db`; [host] a host run
([evidence](evidence/cdda-shutokou-trial-study/README.md)); [console] the owner's runs; [record] an earlier document;
[inference]; [estimate].

**Second reader, 25 December 2026 (UTC).** The cause, the fix, the recommendation and the odds stand. Nothing was found
that would stop the disc at its first launch and that this page does not name.

- **Checked:** every script gave the same output again. All but two of its steps also ran on the thread's head,
  `691b5806`, with the same trial reader. Read again in the program with other tools: the two start-up copies, the main
  loop, what ends a race, the menus, the disc calls and the drive's state. Both patches went into one copy of `691b5806`,
  and the repository's own tests around them ran there (7.7).
- **Corrected:** which races the trial lets you start, and when the music comes (3, 5, 7.9). When the loader's second
  caller runs (5). What K-UI's map of 19 December shows (5). Two scripts of the evidence did not run on the newer source,
  and plain `patch` leaves files there that fail a standing test (7). Checks 6 to 8 now name scripts that fit it, and
  check 3 names all ten tests that are skipped (7.7). Roadsters is no good first proof of the replay (8).
- **Added:** what the reader already knows of this sound driver, what the two other discs with the same controller
  library did with CD music, and the drive's state (3, 5).

## In short

- **What is wrong.** The game holds its start-up code twice. One copy runs when the game starts, the other each time
  the game starts its hardware again. K-UI expects one copy. It finds two and refuses the game.
- **The second copy runs in ordinary play:** when you leave a race for the main menu, and when the title's demo ends.
  The row of 19 December alone would have stopped the game within minutes.
- **What fixes it.** K-UI gets that row back, with a guard. The game gets a reader file of its own, which knows the
  second copy and takes its memory again at the same place. Every piece exists already.
- **Memory is no problem.** The trial's pool is 12.4 MB, not the retail game's 448 KiB. Round B1's fixed place is not
  needed.
- **Can it be built now?** Yes. No launch and no file has to come first.
- **What it costs.** One reader file and a K-UI with a small change. One launch, no control.
- **Odds at the first launch** [estimate]: about 0.55. About 0.65 once Tokyo Xtreme Racer (US) of round B1 has played
  with music, because both discs carry the same sound driver file.
- **Is it worth it?** As a passenger in a ZIP with other games, yes. As a round of its own, no: it is a trial, and the
  retail game's reader is built and waits for its run.
- **Without music, today** [inference]: with CD music Off and Background loading Off the disc most likely starts. No
  record shows that pair of settings with this disc.
- **Next step.** Your word to build it into the next shared ZIP.

## 1. The disc

| | |
|---|---|
| Disc | Shutokou Battle (Taikenban), Japan, `6107134` V1.002 |
| Program `1ST_READ.BIN` | 1,089,504 bytes, CRC-32 `8001924A`, SHA-256 `e7d61e11...ada7ea41` |
| Tracks | 17; 13 of them CD music (4 to 16), 36:13 in all |
| System library | Shinobi 1.37 (5 February 1999), controllers pd 1.09a (4 February 1999) |
| Sound driver `MANATEE.DRV` | version 1.01.1d, 32,424 bytes |
| Console | Refused before the launch on 19 December. No record shows that it ever started here |

The retail version (`T30801M` V1.007, CRC-32 `7B126775`) is another program with 17 music tracks, 52:23 in all. Its
reader is round B1's, which is built and sent, not run yet [record]. Hashes and track lengths are in
[`facts.txt`](evidence/cdda-shutokou-trial-study/outputs/facts.txt).

## 2. Why K-UI refuses it

| Settings | What happens | Why |
|---|---|---|
| CD music On | Refused before the launch: "The CD music reader can't recognize this game's system library" [host, code] | The two copies of the start-up code |
| CD music Off, Background loading New | Refused before the launch: "Background loading cannot recognize this game's system library. Set Background loading Off" [host, code]. So it went on 19 December [console] | That reader does not know the pd 1.09 controller library, which [30 other programs](cdda-early-sdk-spec.md) have too [code, record]. The two copies come on top |
| CD music Off, Background loading Off | Not refused [code]. Never tried with this disc [record] | The Standard reader does not check the library |

- **So it is one cause with CD music On and another with CD music Off.** The second is not a fault of the game, and it
  is not touched here.
- **K-UI's advice for CD music Off is right for this disc.** On 19 December the Standard reader started both Japanese
  Star Gladiator 2 discs, which have the same library [console: records 54 and 56 of
  [that day's page](cdda-all-tests-19dec.md)]. They stopped later on a disc read that failed, which is another matter
  [record].

**The two copies** [program, host: `facts.txt`]:

- Copy A is at `8C0101A0`, copy B at `8C010340`. Both have 163 instructions, and none differs in what it does.
- One routine, `8C0106A0`, picks the copy. It is called from one place, `8C0104A4`, with 0 at the first start and with
  1 at every later one.
- K-UI wants one of each of these, and finds two:

| | Copy A | Copy B |
|---|---|---|
| Heap start `8C0A9784`: slot, load, call, return | `8C010278`, `8C0101DC`, `8C0101E8`, `8C0101EC` | `8C010418`, `8C01037C`, `8C010388`, `8C01038C` |
| Controller start `8C044880`: call | `8C01020A` | `8C0103AA` |

K-UI's source already holds the answer to both, behind the switch `KUI_NATIVE_TWIN_START`, which is off [code].

## 3. When the game starts its hardware again

The 19 December spec said that copy B never runs. Its correction the same day found the way there and guessed what sets
the flag. This is what sets it [program, host: `facts.txt`]:

| What the player does | How the game gets to copy B |
|---|---|
| Leaves a race: MAIN MENU in the pause menu (offered in every mode), or END RACE in the result menu (race modes 1 to 5) | `8C019D9E` or `8C01A3C8` marks the race as over. Its end, `8C01A072`, sets mask 4 of the game's flags at `8C01A1AE`. At the end of that frame `8C01065C` restarts |
| Leaves the title alone for 30 seconds | A demo race starts (1,800 frames at `8C040CD4`). Any button, or 4 minutes (14,400 frames at `8C01A264`), ends it, and its end is the same one |
| Presses A+B+X+Y+Start in play | `8C01058C` restarts. On the "press start" screen the same buttons leave for the console's menu |

Each of them runs copy B and comes back at the title. So a restart is part of every session, not of the trial's end.

- **The trial starts one kind of race only** [program: `second-read.txt`]: a battle against one rival (race mode 2, set
  at `8C0416FC`). The first line of both menu screens leads there. Every other line only makes a sound. The demo is
  mode 6.
- **After a battle** the result menu offers END RACE, REPLAY and RETRY, and NEXT STAGE if you won. Only END RACE starts
  the hardware again [program].
- **One more way out of the game** [program: `second-read.txt`]: when the disc library reports an opened tray or a
  changed disc, its error call-back `8C012420` sets mask 2, and the game leaves for the console's menu. `facts.txt` does
  not list that write. It does not come up here: this reader answers "paused", "stopped" or "playing" only [code].

## 4. What the second start does to the reader

| What the game does again | What the reader does | Shown by |
|---|---|---|
| Starts its whole pool anew: `8C42CAA0`, 12,399,968 bytes | **The new row.** The reader lets the game's own start run and then takes the same block, `8C42CAC0` to `8C473AC0` | [host: `heap.txt`] Six restarts in a row, with interrupts on and off: the reader's memory and the heap as after the first start |
| Starts the controller driver, maybe while a transfer runs | Fix S, in the everyday reader | [host: `pad.txt`] Five restarts in each of three cases, no error. Without fix S two of the three stop |
| Fills its interrupt table anew, so the reader's two entries are gone | Puts them back at the next music stream, in the everyday reader | [host: `serial.txt`] The same table, and the saved default in both entries, after each of five |
| Sets timer 0, starts timer 2, clears the interrupt priorities | Notices the lost table, gives timer 1 back and does not take it for the game's | [code, program] |
| Writes the cache back and empties it; sets 84 hardware registers | Nothing. None of them is the serial port or the DMA controller | [program] |
| Loads the sound driver again (`8C01378E`) | Identifies the driver anew at every track, and writes nothing while the sound processor is held | [code, program] |
| Ends and starts the disc library | Resets its drive side, which also stops the music | [code, program] |

**Without the row** the game stops at the first of these restarts, on the reader's page with error 100 [host:
`heap.txt`]. That is what the everyday reader would do.

## 5. What else could stop it

- **Memory for the game.** 12,109,088 bytes stay. The retail games of this family used at most 10,218,912 (Shutokou
  Battle) and 11,472,480 (Tokyo Xtreme Racer, US) in the map runs [console]. If the trial used as much, 1,890,176 or
  636,608 bytes would stay free [inference]. Its own use is not measured.
  - A request that fails loops for ever (`8C010D70`, `8C010DC2`, `8C032698`): a freeze with no page [program].
  - The game takes memory from the top of the pool downwards. The reader sits at the bottom, which is wanted last
    [program].
- **The sound driver.** Version 1.01.1d has never played with music here. The same file is on Shutokou Battle (J), Tokyo
  Highway Challenge (E) and Tokyo Xtreme Racer (US), three of round B1's six [host: `facts.txt`]. Of its family,
  1.01.32 and 1.01.36 have played, in nine reports [console: `precedents.txt`].
  - The reader was made with this very file in view. [Test 88](cdda-background-test-88.md) read it and ran it on the
    model of the sound chip, and all was in order [host: `second-read.txt`].
  - It differs from the versions that have played in two things, and the reader has a rule for each: it leaves no mark
    that it runs, and it counts 176 frames where they count 176.4 [code: `src/loader/toy_cdda_output.c`]. Neither rule
    has run on a console.
- **The controller library** (pd 1.09). Star Gladiator 2 and its trial have it too. The trial played with music on
  reader M on 19 December [console: A1 of [that day's page](cdda-all-tests-19dec.md)]. The full game froze after its
  logo, twice, with no page, and the cause is not known ([diagnosis](cdda-sg2-capcom-freeze-diagnosis.md)). One of the
  two causes that fit there is a loop in the game that waits for the drive with no time limit. The Shutokou trial has no
  such loop: it reads the drive's state once a frame and goes on [program: `second-read.txt`].
- **The restart itself.** The piece that takes the memory back (the DIRECT32 replay) has never run on a console, in any
  game. The four reports that count it all say 0 [console: `precedents.txt`].
- **Where the music is** [program: `second-read.txt`]. In a battle, at its finish, and on the result screen.
  - **A battle opens with a tune of the sound chip, not of the CD.** For the first 7 seconds (420 frames) the program
    itself brings the two cars together. The CD track starts after that, as soon as they are close and about equally
    fast. The request for it stops the tune.
  - The title has a tune of the sound chip too, and the demo starts without a CD track. So no CD music there is no fault.
  - The pause menu stops the track. Going on starts it from its beginning.
- **Disc reads beside the music.** The race loader waits until its read queue is empty before the music starts
  [program]. Its second caller, `8C0227AE`, runs only on NEXT STAGE [program: `second-read.txt`]. It loads the next
  rival's car while the result screen's track plays, and the read ends that track, as it does on a real drive [code]. The
  next battle asks for its own.
- **The card map.** The disc needs at least 34 pieces, and the reader has room for 160. K-UI made a map of this disc on
  19 December [record], but on that route it leaves the music files out, with no word on the screen, when they do not fit
  [code]. So whether they fit from your card is not known. If they do not, K-UI says so before the launch (7.9).
- **No trouble seen in:** the exits (two places, a kind the reader knows [host: `replay.txt`]); the stack, which is where
  other games of this library have it; the cache mode, the low memory and the timers; the picture (the start-up has its
  own mode for a VGA cable, and the disc allows VGA) [program].
- **How the odds are made up** [estimate]: the start and the controller 0.93, the sound driver 0.82, the restart 0.80,
  memory and everything else 0.93. Together about 0.57. With the driver proved (0.95) about 0.66.

## 6. Options

| Option | What it takes | Verdict |
|---|---|---|
| **A. The row in the reader, K-UI's row with a guard, a reader file of its own** | One reader build, one K-UI build, one launch | **Recommended** |
| B. K-UI's old row alone, with today's reader | One K-UI build | No. It stops at the first way back to the menu, error 100 [host] |
| C. Change the game so that a restart runs copy A | A change to the game's program | No. The reader stops there too, error 31, without a row of another kind [host] |
| D. Round B1's fixed place, `8CD59000` to `8CDA0000` | Reader B1 and a row | Not needed, and not usable: it lies inside the trial's own pool [host: `facts.txt`] |
| E. Leave it | Nothing | Fine if no ZIP has room. The disc most likely plays without music with both settings Off |

## 7. Build spec

The whole source change apart from the route is in two patches, which were tried in scratch copies only:
[`reader-commit.diff`](evidence/cdda-shutokou-trial-study/reader-commit.diff) and
[`kui-commit.diff`](evidence/cdda-shutokou-trial-study/kui-commit.diff). Both also apply at the thread's head
`691b5806` (Cleopatra Fortune merged), one after the other in one copy, and were run there [host].

**Apply them with `git apply`**, or with `patch --no-backup-if-mismatch`. Some lines have moved since, and plain `patch`
then leaves files such as `Makefile.dc.orig`. `tests/test_games_native_witness.py` reads every `Makefile*` and fails on
them [host].

### 7.1 Base and room

- **Base:** the thread's head, `691b5806` or later.
- **Recipe:** `docs/evidence/cdda-run-fix/recipes/standard` plus `TOY_HEAP_DIRECT=1 TOY_TWIN_START=1`, with a
  `build.sh` in the form of `docs/evidence/cdda-yamazaki-build/`. SCI3 and card runs are in it.
- **File:** `KUI/apps/games/retail-native-cdda-t.kui`. The letter is free.
- **Room:** one trial link of exactly this reader was made, measured and deleted [host: `link.txt`].

| | Everyday reader | Reader `t`, trial link |
|---|---:|---:|
| Free in the worker | 1,856 bytes | 1,728 bytes |
| Worker | 54,496 bytes | 54,624 bytes |
| Low part, helper | 14,304, 30,720 bytes | the same |
| Room left in the stage | 1,081,784 bytes | 1,080,568 bytes |
| Reader file | 375,408 bytes | 376,636 bytes |
| Published word | `FFA407FF` | `FFE407FF` |

The 128 bytes in the worker are the replay's. The row costs nothing outside the stage [host: `stage.txt`].

### 7.2 Commit 1, reader: the row

`reader-commit.diff`, three source places and two tests:

- `include/kui/native_heap_restart.h`: a fifth call row, only with `KUI_NATIVE_HEAP_RESTART_DIRECT` and the new
  `KUI_NATIVE_HEAP_RESTART_TWIN`:

| Field | Value |
|---|---|
| Bytes, SHA-256 | 1,089,504, `e7d61e11a1e917c7652dce944e75338173ff0b829ca0eb04625f0b9bada7ea41` |
| Start-up slot, second slot | `8C010278`, `8C010418` |
| Load, return | `8C01037C`, `8C01038C` |
| Register, delay slot | 2, `7420` |

- `src/loader/native_heap_restart_stage.inc`: `native_call_r2_ok`, the check of a call through R2 with five
  instructions between the load and the call. It is H2-A's form, used for a second slot.
- `Makefile.vmu-native-toy-suite`: `TOY_TWIN_START`, 0 or 1. It needs `TOY_HEAP_DIRECT=1`. The define goes to the stage's
  objects only, and the switch is written to `toy-suite-config`.
- Tests: `tests/test_native_heap_restart.py` learns the switch from the build's record, and
  `tests/test_native_heap_call.py` expects five rows then.
- New test, not in the patch: `tests/test_native_heap_twin.py`, from the evidence's
  [`twin_restart.py`](evidence/cdda-shutokou-trial-study/twin_restart.py).

### 7.3 Commit 2: the recipe

The recipe `t` in a new evidence folder. This commit is the reader's label.

### 7.4 Commit 3, K-UI: the switch and its guard

`kui-commit.diff`. K-UI grows by 2,080 bytes [host: `kui.txt`], at `691b5806` by 2,116.

- `Makefile.dc`: `GUI_TWIN_START ?= 1` gives `-DKUI_NATIVE_TWIN_START=1` to `vmu_native_heap.o`, `vmu_native_layout.o`,
  `vmu_native_resolution_cache.o` and `games_retail.o`. 0 withdraws it: the four objects are then today's.
- `src/apps/games_native_cache.inc`: this program is admitted only for a reader that publishes bits 24 and 22. For any
  other the log says "the game restarts through a second start-up copy; this reader does not follow it", and the text on
  the screen stays today's.
- `src/core/vmu_native_heap.c`: one comment.

### 7.5 Commit 4, K-UI: the route

- `src/apps/games_cdda_trials.inc`, inside `#if defined(KUI_NATIVE_TWIN_START) && KUI_NATIVE_TWIN_START`, in the form of
  Cleopatra Fortune's:
  - the file: `0:/KUI/apps/games/retail-native-cdda-t.kui`, its label, payload bytes and payload CRC-32;
  - the row: `6107134`, `V1.002`, `J`, 1089504, `0x8001924a`, the SHA-256 above, the file.
- A test in the form of `tests/test_games_native_b1_route.py` ties the row to the built file.
- **The route must name the file.** Bit 22 does not say which rows a reader has. A reader with that bit and without this
  row would pass the guard and stop with error 100.

### 7.6 Commit 5: the record of the reader inputs

The reader-inputs hash in `config/distribution.json`, once check 1 has shown that every accepted reader still rebuilds.

**Not changed:** the reader's memory size, the replay, its handler, the worker, every other row and rule, every other
game's route, record and reader file, CD music Off, Virtual VMU On, and the accepted readers.

### 7.7 Host checks

1. **Accepted and delivered readers rebuild to their bytes:** `cdda-run-fix/check-run-fix-readers.sh` (12),
   `cdda-b1-build/readers15.sh` (15), `cdda-yamazaki-build/three_more.sh` (3), readers `y` and `pd202` by their recipes,
   and any delivered since. **Windows CE:** all 24 recipes read `Makefile.dc`, which commit 3 changes. Build them before
   and after, as Cleopatra Fortune's build did.
2. **What the row changes:** reader `t` against the same recipe without `TOY_TWIN_START`, at one label. Only the stage may
   differ, by the row (60 bytes) and its check (92 bytes). The free room is that of 7.1.
3. **On `t`'s own worker, with the owner's programs:** the new test, and the five that
   `docs/evidence/cdda-f1-later-round-2b/heap_tests.sh` runs. All passed on the trial link [host: `heap.txt`,
   `readertests.txt`]. Ten tests are skipped, the same ten as in round 2b: nine need the program of the US Unreal
   Tournament, which is not at hand, and one a second build without `TOY_HEAP_V201`. No other skip counts as a pass.
4. `twin_pad.py` and `twin_serial.py` of the evidence again.
5. `make test-native-twin-start` with the owner's program (62 checks) and `tests/test_games_native_witness.py`. Both
   passed on the patched copy of K-UI's source [host: `tests.txt`].
   - With both patches in one copy of `691b5806` these passed too [host]: `make test-games-native-cdda-route`,
     `make test-native-direct-start`, and in `tests/` `test_native_b1_arena.py`, `test_native_pd202_recipe.py`,
     `test_native_cold_discovery.py`, `test_native_sdk_coherence_reuse.py`, `test_cold_handoff_policy.py`,
     `test_disc_stage_launch_policy.py` and `test_wince_kernel_read_reuse.py`.
   - `tests/run_native_exit_rules.sh` never sets the new switches. In all its 20 states it compiles the same text with
     and without the patches [host], so it says nothing about them.
   - `tests/test_toy_test_switches.py` fails at `691b5806` without the patches as well, on three files that they do not
     touch.
6. **The 426 programs, before and after,** in the form of `routes.sh`, `routes_all.sh` and `routes_compare.py` of
   `docs/evidence/cdda-cleopatra-build/`. Round B1's `routes.sh` no longer links at `691b5806`. With the everyday reader
   only this disc's log line changes. With `t` only this disc changes, to READY with the record `ff52c72de457...`, and a
   second launch uses the stored record. So it was with the trial link [host: `all426.txt`].
7. **The launch path with the packed file,** in the form of that folder's `trial_routes.py`: this disc takes `t`; a
   missing or wrong file is refused with its text.
8. **Picture and stage:** `make test-game-vga`, `tools/check_native_test_vga.py`, and that folder's `stage_stack.py`.
   `tools/check_vmu_native_stage_stack.py` is no use here: it refuses the everyday reader too.
9. **K-UI:** `python3 tools/check_gui_lines.py` first; `tools/stage_distribution.py --verify-gui`;
   `make test-shared-game-launch`; `boot.kui` equals `runtime.kui`; the ledger.

### 7.8 The independent read

One read of commits 1 to 4, before the K-UI is built. In the program itself: only two places load the heap start's
address; every restart goes through copy B; the row's values are right. In the source: the define reaches only the stage;
the guard asks for both bits; the route names the built file. Then one round of fixes, if it finds any.

### 7.9 The console run

- **The ZIP:** `boot.kui`, `runtime.kui`, `retail-native-cdda-t.kui`, by manual copy. It can carry other causes.
- **First:** the first line of the Diagnostics page shows the K-UI build that the README names.
- **Settings:** CD music On, Background loading New (X), RAM patches Off, Virtual VMU Off.
- **One launch, no control.** The change reaches one named disc; checks 1 and 6 cover the rest. That is the owner's rule
  of 13 December.
- **Best after Tokyo Xtreme Racer (US) of round B1.** That costs nothing, and it settles the sound driver first.

In the game:

1. At the title, press Start within 30 seconds. Otherwise the demo runs. That does no harm: its end is a restart too.
2. Take the first line on both menu screens. Nothing else starts a race in the trial. It is a battle against one rival.
3. The tune while the two cars run up to each other comes from the sound chip. **The CD music starts after it,** once the
   cars are side by side, 7 seconds in at the earliest. Listen for about a minute from there.
4. Pause, and choose MAIN MENU. The screen goes dark and the title comes back. **This is the new piece.** If the battle
   is over before that, choose END RACE: it is the same way back. RETRY and NEXT STAGE are not.
5. Start a second battle. Listen for about a minute again.
6. Hold both triggers with A, B, X and Y for three seconds, until both pages say REPORT SAVED TO SD. Take a photo of page
   2/2.

Do not press A+B+X+Y+Start. On the "press start" screen that leaves the game, and the reader then stops with error 100.

**Bring back:** `launch-timing.txt` first, `STREAM.TXT`, the photo, and one line on what you heard. No video.

| What the owner sees | What it means | Next |
|---|---|---|
| CD music in both battles; `CD HR N` 1 or more; `UND` 0 or few | The fix holds, and the DIRECT32 replay with it | Accept. The other games that need the replay can go ahead |
| A page with error 31 to 36 on the way back | The replay found something the model does not have. AT, VALUE and EXPECT say what | One diagnosis. Hold the other games that need it |
| A page with error 100 there | Another reader file ran | `launch-timing.txt` names it |
| A page with error 1 there | The controller driver's restart met a new state | One diagnosis |
| A freeze there, no page | Not the replay's own checks: each of them has a page | One diagnosis |
| A freeze while a race loads, no page | Most likely memory | Read [the lease note](lease-starves-pool.md) first, then a RAM-map run |
| No CD music in the first battle; PLAY (column `P` of row `CD P`) above 0 | The sound driver or the stream | Compare with Tokyo Xtreme Racer. Then a diagnosis from the `CD O` rows |
| No CD music; PLAY 0 | The game did not ask. It asks once the cars are side by side, at the finish and on the result screen | If the battle got that far, a host check |
| CD music in the first battle, none in the second | The interrupt entries or the timer after the restart. `LS` in row `CD T` counts, from bit 21, how often the entries were put back | One diagnosis |
| The start-up stops with 9 and 5C | The row did not match the program in memory | A host check |
| "This game's own CD music reader is missing or unreadable on this card" | The reader file is not on the card | Copy it |
| "This game's own CD music reader does not match this K-UI" | Another file with that name | Copy both from one ZIP |
| "This CD music reader's map cannot hold this game's audio files" | The music files lie in more pieces on your card than the reader has room for | Copy the game's folder to the card anew, with much room free. No build |

## 8. What can be shared

- **One K-UI and one ZIP** with every other cause that is ready. Each disc is found by its full identity.
- **The DIRECT32 replay.** Three other causes need it: Marionette Handler (cause 4,
  [study](cdda-hidden-start-study.md)), Plasma Sword, Europe (cause 1, [study](cdda-nine-mb-programs-study.md)), and
  Roadsters, Europe and US (cause 9), which also needs the read into sound memory. **Run one of them first,** and a good
  run proves the piece for the rest. Marionette Handler meets it before its first screen, this trial within about two
  minutes. Roadsters is no good first proof: it starts its pool again only after a reset in a race
  ([study](cdda-sound-memory-games-study.md), 11).
- **One reader file for several.** The row costs no resident byte, so it fits any file with `TOY_HEAP_DIRECT=1`:
  - with Marionette Handler, once the refusal between `TOY_HEAP_CALLERS` and `TOY_HEAP_DIRECT` is lifted and both
    programs' tests run on the file;
  - not in Plasma Sword's file, which has 288 bytes left;
  - not in the memory-row file of Jet Coaster Dream 2, Stunt GP and Seventh Cross Evolution, whose worker is to stay the
    everyday reader's, byte for byte.
- **The sound driver** with three discs of round B1.
- **Not proposed:** Cool Boarders Burrrn's trial (`6107174`) would need only one more K-UI row for this file. It asked for
  no CD track on 14 December [record].

## 9. When to stop and ask

- An accepted reader's bytes move, or any other program's route or record does.
- The worker's free room falls under 1,500 bytes.
- The restart test fails on `t`'s own worker.
- More than one launch seems needed.
- Error 31 to 36 comes. Then no other game that needs the replay is launched before the cause is known.

## 10. Not established

- Anything on a console with this row.
- The DIRECT32 replay on a console, in any game.
- The restart of the pd 1.09 controller driver on a console.
- Music over sound driver 1.01.1d.
- How much of its pool the trial uses.
- Whether the disc starts with both settings Off.
- What the owner saw on 19 December beyond K-UI's refusal.
- A soft reset while the music plays.
- Whether the music files fit in the reader's map from the owner's card. K-UI says so before the launch.

## 11. What this corrects in earlier pages

- [Leftovers spec](cdda-early-sdk-leftovers-spec.md):
  - Copy B runs in ordinary play. The flag behind it is mask 4 (bit 2), not bit 4. It is set at `8C01A1AE`, when a race
    ends.
  - "A later fix" is specified here.
  - The retail game is among the owner's programs after all (`T30801M`). It does not have this shape: K-UI refuses it for
    its small pool only.
- [What is left](cdda-what-is-left.md), cause 7, and the [map round](cdda-b1-map-round.md): "does not work with CD music
  Off" was K-UI's own refusal with Background loading New, not a fault of the game.
- [Triage](cdda-per-game-triage.md): the row of 19 December alone is not enough.
- [The 9 MB study](cdda-nine-mb-programs-study.md), 2.3: it says that the DIRECT32 replay has run on the owner's console.
  No report shows that. The four that count it say 0.

## 12. Model and effort

| Step | Model and effort |
|---|---|
| Build, commits, host checks | Opus, high |
| The independent read | Opus, high |
| Package, README, records | Opus, medium |
| Reading the result | Opus, medium; high for error 31 to 36 or a silent second race |

Ultracode off. No step needs max effort: every piece exists, and only the replay has no console run behind it.

**Size:** the two patches add 49 and 32 lines. The route, its test and the new restart test are about 350 more, nearly
all of them tests [estimate, from the same tests of other rounds]. One reader build and one K-UI build.
