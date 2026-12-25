<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: CD music group E, round 3: Viva Rock Vegas on its own trial reader

Written 19 December 2026, about 17:50 CST, as the next round for group E
("The pool and another check", 14 soundtrack discs:
[cdda-finish-roadmap.md](cdda-finish-roadmap.md), the 18 December table).
**Not built. Not run on a console.** For a build at high effort, in one
ZIP with the kit L fix and the early SDK leftovers round. The evidence is
in [`evidence/cdda-group-e-round-3/`](evidence/cdda-group-e-round-3/README.md).

Tags: [code] K-UI `0bc8f83d42a4`'s source (commit `0bc8f83d`); [count] a
host count from this step's runs; [record] an earlier document;
[console] the owner's runs; [inference]; [estimate]; [design] a choice
made here.

## Owner decisions and new mechanisms (read first)

1. **Viva Rock Vegas is on hold.** R2's trial reader A reached its menus
   with music, then the console reset when a race started (17 December).
   No report was saved, and the cause is not known [record:
   [cdda-group-e-exit-study.md](cdda-group-e-exit-study.md), 457]. This
   round runs Viva's start again on today's base, with nothing aimed at
   the reset. It needs the owner's go-ahead. It is the exit study's
   "one cheap option": one launch, with a report saved before the race.
2. **No mechanism without precedent is used** [record, code]. The trial
   route is accepted (kits C, F, G, H, I, J). K-UI already builds Viva's
   record and admits it once a reader publishes bit 20. The reader switch
   `TOY_VIVA_START` exists and ran once on a console (R2's reader A).
   What has no accepted console result is Viva's start itself, past a
   race start.
3. **The other four refused discs have no round with accepted machinery**
   [count, record]:
   - Cleopatra Fortune (J): a new Maple driver family, pd 2.02. A driver
     study at high effort comes first. It would reach 15 programs, one of
     them a soundtrack disc (section 2).
   - Sega Dreamcast Browser 2.62 and 4 Wheel Thunder (PAL, US): per title
     or new kinds. The owner may leave them off the finish line.
4. **The combined ZIP.** This round's K-UI commit touches only
   `src/apps/games_cdda_trials.inc`. Reader V is built at its own commit
   from the accepted reader source, so a standard reader change in the
   early SDK leftovers round does not reach it (section 4.4).

## In short

- **The recount** [count]: of group E's 14, **9 are READY** on K-UI
  `0bc8f83d42a4` and accepted on the console: Re-Volt ×3 and Marionette
  Handler 2 on the standard reader; Vanishing Point ×2 (kit F), Vigilante
  8 Second Battle (kit H), Cool Boarders Burrrn 170 (kit G) and Lake
  Masters Pro (kit C) on their trial readers. **5 are still refused.**
- **The five, and why** [count]:
  - Viva Rock Vegas (PAL): READER_TOO_OLD. The standard reader lacks bit
    20 (the Viva start). Every other check passes.
  - Cleopatra Fortune (J): "SDK not recognized". No Maple driver family:
    the program uses pd 2.02, which K-UI does not know.
  - Sega Dreamcast Browser 2.62 (US): "SDK not recognized". The layout
    proof fails, and the start-up model never reaches the heap call.
  - 4 Wheel Thunder (PAL, US): "executable extent not proved". The
    layout, call and exits fail too (new kinds).
- **The round:** Viva Rock Vegas (PAL) alone, on its own trial reader V:
  the standard recipe plus `TOY_VIVA_START=1`. One K-UI commit adds V's
  trial row. Two commits in all; one changes behaviour.
- **Step 0, prototyped** [count]: K-UI routes READY 215 → 216, exactly
  Viva. The prototype V on every program changes only Viva
  (READER_TOO_OLD → READY). The standard recipe rebuilds `78b9fec622e6`
  byte for byte at the same commit.
- **Yield** [estimate]: 0 or 1 disc. The race-start reset is the risk.
- **Console:** one launch of Viva with CD music On; one comparison
  launch with CD music Off and Background Off. No control for other
  programs: host checks show their routes, records and reader bytes
  unchanged.

## 0. Baseline identities [record]

| Part | Identity |
|---|---|
| Branch head | `a7d69fad` (docs only since `0bc8f83d`; no change under `src`, `include`, `tests`, `tools`, `config` or the Makefiles) [code] |
| K-UI, installed and accepted | `0bc8f83d42a4`: 4,034,708 bytes, SHA-256 `ccd5deab…8320`, payload CRC32 `3FB25AAE` ([cdda-cl-batch2-port.md](cdda-cl-batch2-port.md)) |
| Standard CD music reader | `78b9fec622e6`: 380,096 bytes, SHA-256 `3d55f24f…4ec4`, payload CRC32 `CBA66E0A`, word `0xFFA407FF`. Recipe: the E1b line plus `TOY_EXIT_J=1 TOY_R3_ROWS=1` |
| Expendable, CART readers | `1ad3ccc4bb61`, `be05b52800ec` |
| Trial readers | C `03257f9f6577`, F `0ccfad3329b7`, G `b3ece7eaa825`, H `b945d92b2d6a`, I `3a739b73687d`, J `f9f17ea86b5e` accepted; D `1926a68fb9b8` and L `273f0f6037af` packaged, not accepted |

## 1. The recount [count]

Harness: K-UI's SDK check with each source compiled by its own
production switches (the K-UI make log), the reader's real payload as
K-UI reads it, first and repeat launch
(`evidence/cdda-cl-batch2-failure/real_route_prod.sh`). For the 14 C-L
trial rows the answer is taken on that row's kit reader, as K-UI's
selector routes them (`routed.py`).

- Standard reader over the 426: READY 203.
- Routed: **READY 215** (203 plus the 12 trial programs the standard
  reader does not admit; Yamazaki and Rogue Spear already pass this
  check on it). Every one of the 14 trial rows is READY on its kit
  reader.
- `step0c.sh` gives READY 198 on the same tree and reader. It builds
  every file with one switch set that lacks R3's and the C-L kits' K-UI
  switches. Five programs it refuses are READY in production (Rush 2049
  EU beta, UEFA Dream Soccer, MagForce Racing US, Marionette Handler 2,
  The Nomad Soul). Eight more differ only in the refusal: UNSUPPORTED in
  place of READER_TOO_OLD (seven trial programs and Viva). The build's
  step 0 uses the production-switch route.

Group E's 14 today (`outputs/recount.txt`):

| Id | Game | Answer | Reader | Since |
|---|---|---|---|---|
| 962, 963, 964 | Re-Volt (PAL, J, US) | READY | standard | Round 1b, accepted 18 December [console] |
| 715 | Marionette Handler 2 (J) | READY | standard | R3, accepted 19 December [console] |
| 1395, 1396 | Vanishing Point (PAL, US) | READY | kit F | Accepted 19 December [console] |
| 1398 | Vigilante 8 Second Battle (J) | READY | kit H | Accepted 19 December [console] |
| 170 | Cool Boarders Burrrn (J, T36901M) | READY | kit G | Accepted 19 December [console] |
| 663 | Lake Masters Pro Dreamcast Plus (J) | READY | kit C | Accepted 19 December [console] |
| 457 | Viva Rock Vegas (PAL, T-45003D50) | READER_TOO_OLD | standard | — |
| 156 | Cleopatra Fortune (J, T16603M) | UNSUPPORTED: SDK not recognized | standard | — |
| 1440 | Sega Dreamcast Browser 2.62 (US, MK-51142) | UNSUPPORTED: SDK not recognized | standard | — |
| 007, 008 | 4 Wheel Thunder (PAL, US) | UNSUPPORTED: executable extent not proved | standard | — |

No kit reader admits any of the five (each was run on all eight)
[count: `outputs/e14-*.jsonl`].

The groups after K-UI's routing [count: `outputs/groups-today.txt`]: A
215 (129 soundtrack discs), E 81 (23). Group E's 23 soundtrack discs are
the four above, the 16 of E2, Roadsters ×2 (shelved) and Idol Janshi wo
Tsukucchaou. Viva sorts as C there: K-UI builds its record, and only the
reader refuses.

## 2. The five, by the rule each needs

Each gate on its own (the group E study's `ge_gates.c` on today's tree,
`outputs/gates426.jsonl`) [count]:

| Id | Extent | Driver | Layout | Call | Exits | Record |
|---|---|---|---|---|---|---|
| 457 | ✓ | family 1 | ✓ | ✓ (Viva's R13 row) | only proof with rules, family 12 (R3's Viva island) | ✓ |
| 156 | ✓ | none | ✗ (no driver) | ✗ | bare ✗ | ✗ |
| 1440 | ✓ | family 1 | ✗ | ✗ (model does not reach it) | ✓ first pass, family 9 | ✗ |
| 007, 008 | ✗ | family 1 | ✗ | ✗ | ✗ in every pass | ✗ |

| Id | What it needs | Accepted machinery? | Effort |
|---|---|---|---|
| 457 | A reader that publishes bit 20 and runs Viva's start (`TOY_VIVA_START`) | Yes, except Viva's start past a race start | This round: build high |
| 156 | A pd 2.02 driver family; then its layout, call row and a pair witness (exit study: a new PVR-pair arrangement, rule 21's precedent) | Precedents only: pd 1.09 and pd 1.07 were new families, accepted | A driver study, high, then a round of K-UI and reader |
| 1440 | A layout continuation (an FPSCR save inside the root's window) and a model that reaches the call | No | Per title, last |
| 007, 008 | The extent, a register-fed layout root, a wrapper on TAIL32, three more exits in a second library | No: new kinds | Max with go-ahead, if ever<br>*Corrected 25 December 2026:* high effort. It is three K-UI rows for each disc, about 0.65 [estimate] ([study](cdda-4-wheel-thunder-study.md)). |

**K-UI needs nothing more for Viva** [count]. Against the standard reader
with bit 20 alone set in its word (a host probe, `probe_word.py`), K-UI
answers READY ("exit rule family 12; reviewed start-up pool; layout rule
D2"). R3's reader A (bit 20) gives the same.

**pd 2.02** [count: `outputs/pdver426.txt`]. 15 programs carry `pd Ver
2.02` and `syMalloc Ver 2.01`, all with MANATEE. All are refused today
as "SDK not recognized". Only Cleopatra Fortune is a soundtrack disc (37
HD audio tracks); the other 14 have one or two. The Maple SDK body's
opening pair (`9028 63E2`) that K-UI's discovery seeks is absent from
Cleopatra [count: `peek.py`]. A driver family for pd 2.02 is the next
shared lever in group E, but for CD music it reaches one disc.

## 3. The choice

The largest set that accepted machinery reaches is one disc: Viva Rock
Vegas [count, design]. Two ways to give it a reader:

| | Standard reader with `TOY_VIVA_START=1` | Trial reader V (this spec) |
|---|---|---|
| What changes | The standard reader's bytes, for every game on it | A new file; the standard reader stays `78b9fec622e6` byte for byte |
| Who takes the new bytes | Every program on the standard reader (the Viva start itself is keyed to Viva's size and SHA-256 [code: `vmu_native_heap.c`, `vmu_native_patch.c`]) | Viva PAL alone, by product, version, region, size, CRC-32 and SHA-256 |
| Console controls | Two, for the standard reader's games | None for other programs |
| Undo | Rebuild and reship the standard reader | Remove the row and the file |
| If the reset repeats | It sits in the reader every game uses | It sits in Viva's file only |

**The trial reader is safer** [design]. The R3 merge left the Viva start
out of the standard reader for this reason [record:
[cdda-r3-merge-spec.md](cdda-r3-merge-spec.md)]. If Viva plays, a later
round may fold bit 20 into the standard reader with its own controls.

## 4. The code changes

### 4.1 Commit 1 (evidence only): reader V's recipe

Add `docs/evidence/cdda-group-e-round-3/build_v.sh`. It runs
`docs/evidence/cdda-stream-ports-round-1/build.sh` with:

    E1b line: TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1
      TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1
      TOY_LATE_ROUTE=1 TOY_DISC_CHECK_PASS=1 TOY_ZERO_TAIL_CACHED=1
      TOY_ROUTE_BIND_CACHED=1 TOY_EARLY_P2_FORM3=1
    plus: TOY_EXIT_J=1 TOY_R3_ROWS=1 TOY_VIVA_START=1
    label: commit 1's first 12 hex digits

- No source, Makefile or `config` file changes. The reader-inputs
  fingerprint (`tools/stage_distribution.py --print-reader-inputs`)
  stays as at `0bc8f83d` [design].
- `TOY_VIVA_START` needs `TOY_EARLY_P2_FORM3=1`, which the E1b line sets
  [code: `Makefile.vmu-native-toy-suite`].
- Prototype at `0bc8f83d` [count: `outputs/proto-reader.txt`]: 380,384
  bytes (payload 380,320), word `0xFFB407FF` (the standard's plus bit
  20). The stage is 288 bytes longer; the native worker's sections are
  the same size. VGA handoff check PASS.
- Build V in a clean worktree at commit 1. Commit 1 sits on `0bc8f83d`,
  before any other round's reader change in the combined branch.

### 4.2 Commit 2 (K-UI, one behaviour): route Viva PAL to reader V

In `src/apps/games_cdda_trials.inc` [code]:

1. A reader binding after `trial_l`:

        static const struct cdda_trial_reader trial_v={
            "0:/KUI/apps/games/retail-native-cdda-v.kui","<V's build>",<V's payload bytes>u,0x<V's payload CRC32>u};

   V's build is commit 1's label. Its payload bytes and CRC32 come from
   the built file (prototype: 380,320 bytes).
2. A row after Redline Racer's:

        /* The Flintstones in Viva Rock Vegas, Europe (group E round 3) */
        {"T-45003D50","V1.002","E",1581356u,0x148a42b9u,
            {0xde,0x2e,0x2d,0x76,0xfb,0x01,0xb5,0x0d,0xf1,0xb8,0x2b,0x51,0x57,0x6f,0xcb,0xad,
             0x88,0xb3,0x26,0x64,0x48,0xa4,0x80,0x11,0x33,0x31,0x7b,0x54,0x17,0x8b,0x88,0x4c},&trial_v},

   Product, version and region as the corpus records them [record:
   `games.json`]. Size and CRC-32 as the exit study read them; the
   SHA-256 is the one K-UI's Viva start row already pins [code:
   `vmu_native_heap.c`].
3. The file's opening comment names group E round 3 beside batches 1
   and 2.

Nothing else changes. `games_retail.c` already refuses a size mismatch,
a missing or mismatched reader file, and a program whose SHA-256 differs,
with no fallback [code]. `KUI_NATIVE_VIVA_START` and its `_ALLOWED` are
already on in K-UI's build [code: `Makefile.dc`, `GUI_VIVA_START ?= 1`].

### 4.3 The package

- `KUI/apps/games/retail-native-cdda-v.kui`: reader V.
- K-UI `boot.kui` = `runtime.kui`, from the combined branch.
- Every other reader file unchanged, including the eight kit files.

### 4.4 In the combined branch

- Commit 1 and 2 go in as they are. If the kit L fix also edits
  `games_cdda_trials.inc`, keep each change in its own commit.
- V is built at commit 1, not at the combined head. Its bytes do not
  depend on the other rounds' reader changes. If the early SDK leftovers
  round changes the standard reader, V does not carry that change
  [design].
- The combined K-UI's step 0 must show only each round's own targets
  moving. This round's target is 457.

## 5. Host checks (for the build)

1. **Reader rebuilds.** At commit 1: the standard recipe gives
   `78b9fec622e6` byte for byte (prototype: yes [count]); the Expendable
   and CART readers give `1ad3ccc4bb61` and `be05b52800ec`. The eight kit
   files are unchanged (each comes from its kit commit). The reader-inputs
   fingerprint is the same at `0bc8f83d`, commit 1 and commit 2.
2. **V's identity.** Build, size, payload CRC32, SHA-256, word
   `0xFFB407FF`. The VGA handoff check
   (`tools/check_native_test_vga.py`) and `make test-game-vga` pass.
3. **V against the standard.** Build the standard recipe with V's label.
   Every packaged part except `stage.bin` must be the same bytes. If any
   other part differs, stop and report.
4. **The stage on Viva's record.** The stage check in the form of
   `evidence/cdda-group-e-round-1/stage.sh`, with V's source and stage
   switches (plus `KUI_NATIVE_VIVA_START`), over K-UI's record for 457:
   replay, release head, coherence, placement and the stack rule hold.
   Not run in this step.
5. **Step 0 over the 426.** `real_route_prod.sh` with commit 2's make
   log:
   - the standard reader: every row equal to `outputs/prod-std-426.jsonl`
     (K-UI's SDK check code does not change);
   - routed (kit readers for their rows, V for 457): READY 215 → 216,
     exactly 457;
   - V on every program: only 457 changes (prototype: yes [count:
     `outputs/prod-protoV-426.jsonl`]).
6. **The real launcher path with the packaged files.**
   `evidence/cdda-cl-batch2-failure/trial_route.py` over all 15 rows,
   with the packaged V and kit files at their card paths: run A stops at
   the SHA-256 pin; run B prepares and stages V for Viva; run C (another
   file at V's path) refuses. The 14 earlier rows answer as before.
7. **K-UI.** Of K-UI's objects, only `games_retail.o` and the build
   label's objects differ from the `0bc8f83d42a4` build. `verify-gui`,
   `make test-shared-game-launch` and `tests/test_games_native_witness.py`
   pass. `python3 tools/check_gui_lines.py` passes. The combined K-UI is
   recorded `installed` in `docs/gui-lines.json` on delivery.

## 6. Console runs

One launch each. Background New (X), RAM patches Off, Virtual VMU Off.

| Run | Game | Settings | Look for |
|---|---|---|---|
| 1 | The Flintstones in Viva Rock Vegas (PAL, T-45003D50, V1.002, CRC-32 `148A42B9`) | CD music On | Menus with music. At the menu, save a report (port A: both triggers and A+B+X+Y for about 3 s). Then start a race and drive at least one lap. Does the race load? Music in the race? Any reset, freeze or page? |
| Comparison | The same disc | CD music Off, Background Off | Does a race start and run? |

- **Why the comparison** [design]: it is the one launch that tells a
  reset caused by the game or disc from one caused by the reader. With
  Background Off no reader takes a lease [record:
  [lease-starves-pool.md](lease-starves-pool.md)]. It counts as one of
  the combined run's two controls.
- **No control for other programs** [design]: this round reaches Viva
  alone. Steps 1, 3 and 5 show every other program's route, record and
  reader bytes unchanged.
- The picture may sit low: the known 50 Hz picture on the owner's TV
  [record: [pal-50hz-on-tv.md](pal-50hz-on-tv.md)].
- Bring back `launch-timing.txt` and `KUI/SURVEY/STREAM.TXT`.

How to read the result:

| Result | Reading |
|---|---|
| Run 1 races with music | Accept V for Viva Rock Vegas (PAL) |
| Run 1 resets at the race; the comparison races | The reader's part. Suspect the lease first (Viva's pool is TAIL32, `8C20B4E0` + `DF4B20` [count]). A diagnosis at max, with the owner's go-ahead |
| Both reset at the race | Not a CD music fault. Viva goes to "out of reach" |
| Run 1 stops on a reader page | Read the page. If it names the check, a diagnosis at high |
| Run 1 never reaches the menus | A fault in V or its route. Compare with R2's reader A, which did |

## 7. Not established

- No console run of anything here.
- Why Viva reset on R2's reader A. This round does not look for it.
- Viva's pool use at a race start: not read. The pool watch
  (`TOY_POOL_WATCH`) needs B1's stage live limit and has no accepted
  precedent on today's reader line, so it is not in this round.
- The stage check on Viva's record (check 4): not run in this step.
- V's parts other than the stage: the prototype differs in the worker
  and residents too, but it carried a different label, so check 3 is
  still owed.
- Saves, Virtual VMU On, repeat launches, Background Standard with CD
  music On: not asked.
- Cleopatra Fortune's pd 2.02 driver, the Browser's layout and model,
  4 Wheel Thunder: not read beyond the gates and version strings.

## 8. Model and effort, per step

| Step | Effort | Ultracode | Why |
|---|---|---|---|
| Round 3 build (commits 1 and 2, V, host checks) | high | off | a build from a written spec |
| Round 3 console result, recording | medium | off | recording |
| Viva's reset, if run 1 resets and the comparison races | max, with the owner's go-ahead | off | a console stop whose cause the page does not show |
| pd 2.02 driver study (Cleopatra Fortune and 14 others) | high | off | pd 1.09 and pd 1.07 are precedents |
| The Browser, 4 Wheel Thunder ×2 | max with go-ahead, if ever | off | new kinds |

No step here is judged to need the strongest model.
