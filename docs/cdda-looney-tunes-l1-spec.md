<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: Looney Tunes Space Race (EU), fix L1 (trial reader S)

Written 20 December 2026 (CST), at high effort, with the owner's
go-ahead for this spec. **Not built. Not run on a console.** The cause is
in [cdda-all-tests-diagnosis.md](cdda-all-tests-diagnosis.md), section 1.
This step's evidence is in
[`evidence/cdda-looney-tunes-l1-spec-2026-12-20/`](evidence/cdda-looney-tunes-l1-spec-2026-12-20/README.md).

"L1" here is the Looney Tunes fix of the diagnosis. It is not kit L's fix
L1 for Redline Racer (`c40c5bbee67a`). To keep the two apart, the new
reader is called **S** (Space Race).

Tags: [code] this repository at `97ac690c` (no change under `src`,
`include`, `config` or the Makefiles since K-UI `cc6766ddcea1`'s source);
[program] the owner's files, read in place; [count] a host run in this
step's evidence; [model] the evidence SH-4 model (kit D's, plus one
option), not a console; [record] an earlier page; [inference];
[estimate]; [design] a choice made here.

## In short

- **The fix.** One memory-fit row: two halfwords in `SPACERACE.BIN`'s
  literal at `8C078954`, `FFFF8800` → `FFFB17C0`. The game's first pool
  request falls from 0xDB9680 to 0xD72640 bytes, by 290,880 bytes (2.0%
  of its own heap) [program, count].
- **The model** [model]:
  - today (the lease, the program as it is), the request returns 0 and
    the start-up never leaves the game's heap code;
  - with L1, the request returns `8C28D9C0`, and the start-up reaches
    the display set-up and main's Maple set-up.
- **The pool after L1** [count, model]: the free block beside the lease
  and the heap is 960 units (30,720 bytes). With no reader it is 959
  units. So every later pool request sees at least what it sees with no
  reader. Only the game's own heap is smaller.
- **Mechanism** [design]: the existing memory-fit apply path (Speed
  Devils 5b, design M, Viva V′), compiled only into a new trial reader S
  behind a new switch `TOY_SPACE_RACE_FIT`. K-UI gets one trial row that
  sends this disc to S. No other reader's bytes change.
- **K-UI change: yes, one trial row and its reader entry** [code]. The
  trial selector is the only route to a reader other than the standard
  one. The row carries the launcher's size, and the game program's
  CRC-32 and SHA-256 (section 3.3).
- **Corrections to the diagnosis** [count, model]: the lease takes 9,089
  allocator units (290,848 bytes with its header), not 9,090. So today's
  request is 8,130 units (260,160 bytes) short, not 8,131 (260,192). With
  L1, 960 units stay free, not 959. With L1′, 2,110 units (67,520
  bytes), not 2,109. The literal, the halfwords and the request are as
  the diagnosis gives them.
- **Console**: one Looney Tunes launch, CD music On. No control. Yield
  about 0.85 that it passes the start-up, about 0.5 that it plays a race
  with music [estimate].

## 1. Baseline [record, code]

| Part | Identity |
|---|---|
| K-UI | `cc6766ddcea1` (installed; `docs/gui-lines.json`). Source `cc6766dd`, on this branch. Every later commit to `97ac690c` is docs or evidence |
| Reader-inputs fingerprint | `84dc63cc69f0d11e1d29e9c4315011ccade9dbefb3a01e41c4d9311b9bda5572` (`config/distribution.json`; `--print-reader-inputs` gives the same today) |
| Standard CD music reader | `78b9fec622e6`, payload CRC `CBA66E0A`, SHA-256 `3d55f24f…4ec4`. Looney Tunes ran on it on 19 December |
| Readers that stay byte-identical | Accepted: standard `78b9fec622e6`, Expendable `1ad3ccc4bb61`, CART `be05b52800ec`, kits C `03257f9f6577`, D `1926a68fb9b8`, F `0ccfad3329b7`, G `b3ece7eaa825`, H `b945d92b2d6a`, I `3a739b73687d`, J `f9f17ea86b5e`, L `c40c5bbee67a`, V′ `639839a7adba`. Delivered, not accepted: M `914a28b493c2`. Superseded, still rebuilt: V `eefb4ae97ab7`. Their SHA-256s are in [`reader-builds-c3.txt`](evidence/cdda-viva-stack-spec-2026-12-19/build-checks/outputs/reader-builds-c3.txt) |
| Readers outside the CD music suite | Background New, Standard, the B1 map build `51494846b661` and the rest. Only `Makefile.vmu-native-toy-suite` compiles the memory-fit catalog (`KUI_GAME_MEMORY_FIT`). So they cannot change [code] |
| The game | `T15108D` V1.001, area E. `SPACERACE.BIN` 2,217,196 bytes, CRC-32 `BDDED551`, SHA-256 `9183b340…5c10`. Launcher `1ST_READ.BIN` 108,344 bytes, SHA-256 `b1948018…fbc7`. `IP.BIN` CRC-32 `E52F29A4` |
| Round A | In K-UI `cc6766ddcea1`: the direct-start row, D13 (`GUI_HOOK_ENTRY_ROOT`), E2 (`GUI_CRT_ZERO_BSS`) ([round A spec](cdda-looney-tunes-round-a-spec.md)). Record `9ab18b18…34a7`, never stored |
| Console, 19 December | Froze after the bootstrap, twice, on the standard reader ([cdda-all-tests-19dec.md](cdda-all-tests-19dec.md), Part A) |

## 2. What was verified

### 2.1 The numbers [program, count]

- The pool: `8C23F180` + 0xDC0E80, to `8D000000`. 450,676 units of 32
  bytes.
- The literal `FFFF8800` at `8C078954` (file 0x68954). One load reads it
  (`8C0788E6`). No other word equals it.
- The request: pool − 0x7800 = 0xDB9680. It needs 449,717 units
  (syMalloc 2.01 asks for ((n + 31) >> 5) + 1).
- The lease: the stage allocates pool − 0x47000 − 64 bytes, then 0x47000,
  then releases the first. The lease block is 9,089 units:
  `8C23F180`–`8C2861A0` [code: `native_allocate_bottom`; model].
- Today: 441,587 units free after the lease. The request is 8,130 units
  short. The allocator returns 0.
- With L1: the request is 0xD72640 and needs 440,627 units. 960 units
  stay free.
- The smallest cut that fits is 260,160 bytes. L1 cuts 290,880. The
  margin is 30,720 bytes.

### 2.2 The model [model: `outputs/model.txt`]

| Run | Request returns | Display set-up (`8C078DCC`) | Maple set-up (`8C078EF0`) |
|---|---|---|---|
| No reader | `8C246980` | reached | reached |
| Lease, program as it is | 0; the run stays in heap code (`8C0CD184`) | not reached | not reached |
| Lease and L1 | `8C28D9C0`, 0xD72640 bytes, to `8D000000` | reached | reached |
| Lease and L1′ | `8C296980`, 0xD69680 bytes | reached | reached |
| Lease and L1's low halfword only (mutation) | 0 | not reached | not reached |

- Each run goes on 100,000,000 steps past the first break. No pool call
  follows the request in any run.
- The model has no interrupts and no drive. Its area 0 is not the
  console's. It shows the start-up, not play.

### 2.3 Does anything later depend on the size? [program, count]

- **The request runs once per boot.** Its routine is named once, by the
  start-up. The family 19 restart entry is pre-armed by the reader
  [record: round A spec 1.1], so a restart most likely goes back to K-UI
  rather than asking again [inference].
- **Nothing else reads the literal or the size.** The pool size word is
  named twice (the set-up and the request). The heap size word is named
  once (the heap's set-up).
- **The heap's set-up** stores base and size and writes its end marker
  at base + size − 8. It uses the size it is given. It computes nothing
  else from the literal.
- **The self-test** (`8C078898`) compares the free word before and after
  a 1-byte allocation. It reads no size.
- **The largest-free query** (`8C0CD07C`) has one user outside the heap
  module (`8C015C40`). It asks for 0x25800 bytes if more is free, else
  0x12C00, else nothing. So that user adapts to a smaller heap.
- **Running out:** the allocate wrapper (`8C078808`, named 598 times)
  calls `8C078790` on a 0. That routine ends in a loop at `8C0787B8`. So
  if the smaller heap runs out in play, the game freezes with no page.
  The heap's peak use is not known (section 6).
- **The game never frees the heap or asks again.** The SDK allocate stub
  `8C09F1D0` is named once (the request). The second stub `8C09F1DA` is
  named once (`8C0A079C`); with L1, its requests see the free block of
  section 2.1, at least as large as with no reader.
- **Its other memory moves.** Every heap allocation sits 290,880 bytes
  higher than with no reader. A game that reads memory it never wrote
  could act differently. That is an inference from the Speed Devils 5b
  menu textures, not a finding here [record: cdda-speed-devils-5b-result.md;
  inference].

### 2.4 The edit against the stage [code, count]

- **Order.** The stage identifies the row on the loaded copy, before
  bootstrap 2 (`retail_stage.c`, `native_memory_fit_identify`). It
  applies it in `kui_native_vga_handoff`, at the game's entry. That runs
  after the relay's checks, the native replay's SHA-256 of the whole
  program, the CRT pre-arm and the heap hook's arming. The game's request
  comes about 940,000 instructions later [model].
- **The size key at the handoff.** The apply needs `exec_bytes` to equal
  the row's 2,217,196. The stage's extent keeps the whole file
  (`outputs/extent.txt`). K-UI's record names the whole file (round A's
  probe: `image_bytes 2217196`) [count, record]. No zero tail or direct
  tail applies.
- **The windows.** The nearest address K-UI's record names is D13's call
  at `8C078BE0`, 648 bytes past the literal's end. The SDK allocator
  module the stage hashes is `8C09F100`+0x270, 157,608 bytes on. The
  exits are farther. The BSS clear starts at `8C1C0AC8`, above the edit.
  The Maple submit window was not decoded (check H7).
- **Other catalogs.** The VGA, TV60, low-keep and port-split catalogs
  name this program 0 times. No other edit can meet these halfwords.
- **The apply has no line of its own.** The line `MEMORY FIT: T15108D`
  comes from the identify step. If the apply failed, nothing would show.
  Checks H5 and H6 cover that on the host. No new stage code is added
  [design].

## 3. The change

### 3.1 Why a trial reader [design]

| Option | Reader bytes | K-UI | Control | Chosen |
|---|---|---|---|---|
| **The memory-fit row in a new trial reader S, behind a new switch, and one K-UI trial row** | Only S is new. Every other reader is byte-identical | One row | None | **Yes** |
| L1″: the row in the standard reader | The standard reader changes for every game on it | None | Re-Volt (US) | No: it replaces an accepted reader for one game |
| L1′: one halfword (FFFF → FFFA) | As chosen | As chosen | None | No: it takes 36,800 more heap bytes for no shown need |
| L2: K-UI refuses CD music On for this program | None | One rule | None | No: no music. Kept as the fallback |
| L3: the lease outside the pool | Reader and K-UI | Yes | Yes | No: no precedent (max effort) |

- The precedents: V′ (accepted 19 December) and design M put their rows
  behind their own switches in trial readers. Speed Devils 5b ran its
  rows on the console from the same apply path [record].

### 3.2 The reader switch and the row

- **Switch:** `TOY_SPACE_RACE_FIT ?= 0` in
  `Makefile.vmu-native-toy-suite`, 0 or 1 only.
  - With 1 it needs `TOY_MEMORY_FIT=1`, or the make stops.
  - It adds `-DKUI_NATIVE_SPACE_RACE_FIT=1` to `$(STAGE_OBJ)` only, with
    the catalog and `$(BUILD)/toy-suite-config` as its dependencies (as
    `TOY_SG2`).
  - It writes `TOY_SPACE_RACE_FIT=1` into the toy-suite config, beside
    `TOY_VIVA_STACK=1`.
- **Row**, in `include/kui/game_memory_fit_catalog.inc`, under
  `#if defined(KUI_NATIVE_SPACE_RACE_FIT) && KUI_NATIVE_SPACE_RACE_FIT`,
  after Viva's block, with a comment naming this spec:

      static const struct kui_game_vga_edit kui_memory_fit_space_race_eu[] = {
          {0x068954, 0x8800, 0x17c0},
          {0x068956, 0xffff, 0xfffb},
      };
      ...
      {"T15108D", "V1.001", 'E', 2217196u, 0xbdded551u,
          kui_memory_fit_space_race_eu,
          sizeof(kui_memory_fit_space_race_eu) / sizeof(kui_memory_fit_space_race_eu[0]),
          NULL, 0, NULL, 0},

- **Identity** [program]: the IP's product field `T15108D` (padded),
  version `V1.001`, area slot 2 = `E` (`IP.BIN` 0x32), the file size and
  the unmodified file's CRC-32. The before-halfwords are checked on the
  loaded copy, then again by the apply, all or nothing [code:
  `game_memory_fit.h`].
- **Where and when:** identified in `retail_stage.c` before bootstrap 2;
  written at `kui_native_vga_handoff`, at the game's entry, before any
  game code runs (section 2.4).
- **Nothing else in the stage changes.** No new line, no new check.

### 3.3 The K-UI trial row

In `src/apps/games_cdda_trials.inc`, with no switch (as design M's rows):

- `trial_s`: `"0:/KUI/apps/games/retail-native-cdda-s.kui"`, S's build,
  payload size and CRC, from S's build (commit 2).
- A row after Plasma Sword's:

      /* Looney Tunes Space Race, Europe (docs/cdda-looney-tunes-l1-spec.md).
       * The size is the launcher's (1ST_READ.BIN): the selector runs before
       * the direct start. The CRC-32 and SHA-256 are SPACERACE.BIN's: the
       * whole-program check runs after it. */
      {"T15108D","V1.001","E",108344u,0xbdded551u,
          {<SPACERACE.BIN's SHA-256, 9183b340…5c10>},&trial_s},

- **Why the launcher's size** [code: `games_retail.c`]:
  - `cdda_trial_find` and its size check run at about line 1310, while
    `metadata.boot_bytes` is still the launcher's 108,344.
  - The direct start (about line 1775) then names `SPACERACE.BIN`.
  - The trial's whole-program check (about line 2121) compares the
    record's read of `SPACERACE.BIN` with the row's CRC-32 and SHA-256.
- **Fail-closed cases** [code]:
  - the launcher is not the reviewed one: the direct start does not
    apply, the proof is the launcher's, and the trial refuses ("C-L trial
    game checksum mismatch");
  - the game program differs: the direct start refuses first;
  - RAM patches On: the direct start refuses.
- Update the file's top comment to name this reader.

### 3.4 Commits

One behaviour per source commit. Docs and evidence in their own commits.

1. **Commit 1 (source, the switch at 0).** The row and its switch. Tests:
   - `tests/test_game_memory_fit.c` and `.py`: a `--space-race` option
     (as `--viva`): the row's values written out independently; with the
     owner's `SPACERACE.BIN` and `IP.BIN`, read in place, the key
     matches, the halfwords hold, the apply changes exactly 4 bytes and
     the literal reads `FFFB17C0`; any one key field changed matches no
     row; a wrong before-halfword writes nothing;
   - `tests/test_stage_memory_fit.py`: `--space-race`: S's table holds
     the row after Speed Devils' three, 4 entries and 7 edits; without
     it, the build must not be `TOY_SPACE_RACE_FIT=1`;
   - the Makefile target that runs `--viva` also runs `--space-race`.
2. **Commit 1b (record).** `reader_inputs_sha256` takes the new value,
   only after check H1 passes.
3. **Commit 2 (evidence).** `docs/evidence/cdda-looney-tunes-l1-build/build_s.sh`:
   the standard recipe (the E1b line plus `TOY_EXIT_J=1 TOY_R3_ROWS=1`,
   through the stream-ports `build.sh`) plus `TOY_SPACE_RACE_FIT=1`.
   Nothing else. S's build ID is this commit's hash.
4. **Commit 3 (K-UI, one behaviour).** `trial_s` and the row. Then
   `--print-reader-inputs`: `src/apps` is not a reader input, so it
   should not move. If it moves, commit 3b pins it.
5. **Docs and evidence**, after: the build's checks, an amendments
   section in this page, and at delivery the `installed` entry in
   `docs/gui-lines.json`.

- **Before the build:** check the remote Main head. If Main has code
  commits this branch lacks, stop and report. Merging Main is its own
  step: it can move reader bytes.
- **K-UI build:** `docs/evidence/cdda-group-e-round-1/kui_build.sh` in a
  clean worktree at commit 3, keeping its make log. `boot.kui` and
  `runtime.kui` identical.

## 4. Host checks for the build

| # | Check | How | Pass |
|---|---|---|---|
| H1 | Every reader unchanged | `VPRIME=639839a7adba bash docs/evidence/cdda-looney-tunes-round-a-2026-12-19/build-checks/build_readers.sh WT LOGDIR` at commit 1 and at commit 3, from empty build folders | std, Expendable, CART, C, D, F, G, H, I, J, L, V, M and V′ equal their delivered SHA-256s |
| H2 | Text unchanged with the switch at 0 | `docs/evidence/cdda-looney-tunes-round-a-2026-12-19/pp_compare.sh` between `cc6766dd` and commit 1, with the standard reader's build log | every object "same" |
| H3 | S against the standard reader | S built with the standard's label, `78b9fec622e6` | only `stage.bin` and the entry that holds it differ; `native-worker`, `native-ra-aux`, `worker`, both residents and the SD profile identical |
| H4 | The linked catalog | `python3 tests/test_stage_memory_fit.py --build build/r-S --space-race`; the standard reader and V′ without it; S with `--viva`, which must refuse | S: 4 entries, 7 edits, both line texts, handoff order, stage end below `8CF00000` |
| H5 | The row on the original | `python3 tests/test_game_memory_fit.py --space-race <Speed Devils' six> SPACERACE.BIN IP.BIN`, the owner's files read in place | as commit 1's test; synthetic-only if the files are absent, and say so |
| H6 | The size key at the handoff | this step's `extent.c` on `SPACERACE.BIN`; the record's named size from the production admission (wire bytes 24–27) | both 2,217,196 |
| H7 | No window meets the edit | print the record's fields for `SPACERACE.BIN` from K-UI's production admission: `driver.submit` (12), `heap.initializer` (+0x270, the hashed module), `heap.release` (20), `call.load`–`call.return_pr`, the layout's call and slots, each exit entry (12), the cleanup, the firmware literal | none meets file 0x68954–0x68957 (address `8C078954`–`8C078957`) |
| H8 | The model | `bash docs/evidence/cdda-looney-tunes-l1-spec-2026-12-20/model_l1.sh LT SCRATCH` | `outputs/model.txt` unchanged: L1 returns `8C28D9C0`; the low-halfword mutation returns 0 |
| H9 | VGA | `make test-game-vga`; `tools/check_native_test_vga.py` on S | pass; S's VGA catalog equals the standard reader's |
| H10 | The trial routing | the V′ build's `trial/trial_route.py`, its override patch regenerated against commit 3 (V′ amendment 9) | 18 rows equal the V′ build's. S's row: run A refuses at the checksum, run B stages S at its path, run C refuses at the reader pin |
| H11 | The trial and the direct start together (new, test-only) | an evidence harness from `tests/test_games_native_cdda_route.py`'s direct-start fixture, with a trial row overridden to the authored pair (launcher's size, game's CRC-32 and SHA-256) | reviewed pair: the log names S and "starting GAME.BIN", S is staged; launcher changed: "C-L trial game checksum mismatch"; game changed: the direct start's refusal; RAM patches On: the direct start's refusal |
| H12 | The production route | the V′ build's `routes.sh` (`real_route_prod.sh` over the 426 and the kits, no limit and both limits) with the new make log; `docs/evidence/cdda-a1-direct-start/route_paths.sh` for the three Looney Tunes files with the standard reader and with S | every row equals the V′ build's run (`6cb08771`, whose route objects equal `cc6766dd`'s); `SPACERACE.BIN` READY with "exit rule family 19", "layout rule D13", not stored, under both readers |
| H13 | The keys | this step's `keys.py` | memory-fit row: 0 corpus programs; trial key: 1 disc (677) |
| H14 | K-UI bytes | commit 3's K-UI against `cc6766dd` built with the same ID, debug sections stripped | only `games_retail.o` and the label objects differ |
| H15 | The B1 map round still runs | `docs/evidence/cdda-b1-map-round/admission.py --gui <new>` | the same answers as with `cc6766dd` |
| H16 | The usual set | `make test-native-direct-start`, `make test-shared-game-launch`, `make test-games-native-cache`, `tests/test_games_native_witness.py`, `tools/stage_distribution.py --verify-gui` on the packaged K-UI, `python3 tools/check_gui_lines.py` from a clean checkout | pass |

- If the witness test pins a changed file, re-pin it in a test-only
  commit after answering its question (V′ amendment 10).
- **The independent read** (after the build, before packaging): one
  reader at high effort reads commits 1 to 3 against this page and the
  build's outputs: the row's values, the launcher size in the trial
  row, the switch wiring, and checks H1, H7, H10 and H11 in particular.

## 5. The console round

### 5.1 Free first

The owner's video of 19 December, if there is one: which line was last
on the screen? `REAL MAPLE CALLBACKS ON` last would confirm that the
stage finished and the game stopped.

### 5.2 One launch

- **K-UI:** the new build, confirmed on the Diagnostics page's first
  line, as usual.
- **Settings:** Background loading New (X), CD music On, Virtual VMU Off,
  RAM patches Off. Cold boot from CD.
- **Game:** Looney Tunes Space Race (EU), `T15108D` V1.001, disc 1.
  Game program `SPACERACE.BIN`, CRC-32 `BDDED551` (the launcher
  `1ST_READ.BIN` is `645925A3`).
- **Do:** let the title come up; start a race and play it to the end;
  start a second race, on another track if offered. Then save a report
  (both triggers and A+B+X+Y, as in earlier rounds) and exit to K-UI if
  the game allows.
- **Look for:**
  - on the bootstrap, `MEMORY FIT: T15108D`;
  - the stage's lines give way to the game; no Infogrames movie;
  - music on the title and in the race (likely one track off, round A
    section 1.2);
  - the second race loads (the heap is 2% smaller).
- **Bring back:** `launch-timing.txt`, `KUI/SURVEY/STREAM.TXT`, a photo
  of any page, and where it stopped.

### 5.3 No control

- S is chosen only by this disc's trial row. It pins the game program's
  SHA-256 [code].
- Host checks H1, H10, H12 and H13 show every other program's route,
  record and reader bytes unchanged.
- The B1 map round's files stay; H15 shows the new K-UI admits them as
  before.

### 5.4 Reading the result

| Seen | Meaning | Next |
|---|---|---|
| Races with music | L1 holds | accept S for Looney Tunes; round B only if the music is wrong |
| A race freezes later, no page | the smaller heap ran out, or something else in play | a diagnosis at high; consider L2 |
| `MEMORY FIT: NOT APPLIED - T15108D` | the loaded program's halfwords differ | the card's copy |
| No `MEMORY FIT` line, and the same freeze | S was not used, or the key missed | `launch-timing.txt`'s reader line |
| `MEMORY FIT: T15108D`, then the same freeze | the apply did not reach the game, or a second cause | a diagnosis at max: the page does not show the cause |
| A K-UI page names the C-L trial | the trial's pins or file | the inventory and the card |
| Controls dead, or the exit fails | round A's D13 or E2 | a diagnosis at high |

### 5.5 Yield [estimate]

- About 0.85 that the game passes its start-up. For: the model passes
  it; the apply path ran on the console for Speed Devils and Viva.
  Against: the apply has no line of its own; the model has no
  interrupts.
- About 0.5 that it plays a race with music. Against: round A's D13
  bind and the music have not run past this point; the heap peak is not
  known; this Audio64 version has not been shown with the reader [record:
  round A spec, section 8].
- A pass adds one disc: Looney Tunes Space Race (EU), corpus 677.

## 6. Model and effort, per step

| Step | Model | Effort | Ultracode |
|---|---|---|---|
| The build (commits 1 to 3) and host checks H1 to H16 | Opus (the session model) | high: it extends the memory-fit table and the trial table to a new title | off |
| The independent read | Opus | high | off |
| Packaging, the README and the test list | Opus | medium | off |
| Recording the console result | Opus | medium | off |
| A later diagnosis | Opus | high if a page names the check; max if not | off |

No step needs the strongest model. Fable only with the owner's go-ahead,
after Opus at max.

## 7. Delivery (for the packaging step)

- One manual-copy ZIP, for example
  `KUI-CD-Music-Looney-Tunes-L1-<DD>DEC2026-<HHMM>-CST-<K-UI build>.zip`.
- Changed: `KUI/boot.kui` and `KUI/runtime.kui` (identical, the new
  K-UI). Added: `KUI/apps/games/retail-native-cdda-s.kui`. Retained:
  every other file, the B1 map build at `retail-native-standalone.kui`
  among them. An exact inventory. No KUP, banks, cards or user data.
- The README names the Diagnostics line's build. The chat gets the test
  list (section 5.2).

## 8. Not established

- Anything on a console.
- The game's own heap peak in play: whether 290,880 bytes less is enough
  for every race, track and menu.
- Whether the game reads memory it never wrote, now that its heap sits
  higher.
- That the stage's apply reaches the game's RAM on this program. It has
  no line of its own; the host checks read the code and the sizes.
- The Maple submit window's address (check H7 decodes it).
- Round A's D13 bind, E2's exit and the music past this point.
- What the game did at address 0 on 19 December. The model's answer (a
  spin in heap code) is not the console's.
- The checks in section 4: none has run. This step ran only the reads,
  the model, the extent and the corpus keys.
