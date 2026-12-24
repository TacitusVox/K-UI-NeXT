<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: Viva Rock Vegas's stack at the top of RAM (trial reader V′)

Written 19 December 2026, about 21:40 CST, from the
[stack study](cdda-viva-stack-study.md)'s option (a), which the owner
approved. **Not built. Not run on a console.** For a build at high
effort, in one ZIP with design M and Looney Tunes round A. The evidence
is in
[`evidence/cdda-viva-stack-spec-2026-12-19/`](evidence/cdda-viva-stack-spec-2026-12-19/README.md).

Tags: [code] this repository's source at `cb3441bc`; [count] a host
count from this step's probes; [program] Viva's machine code, read in
place; [record] an earlier document; [inference]; [estimate]; [design] a
choice made here.

## In short

- Two data words move Viva's stack to the top 64 KiB of RAM:
  bootstrap 2's r15 literal (`8C00E0BC`, `8C00F400` → `8D000000`) and
  the pool's RAM-end literal (`8C0B15FC`, `0D000000` → `0CFF0000`). The
  pool loses 64 KiB [record, program].
- The stage can write the IP word before bootstrap 2, and nothing later
  reads it [code, program]. **One check refuses the change:** the
  relay's boot-stack test stops with `UNSUPPORTED BOOT STACK`, because
  the trampoline's frame now sits at `8CFFFFAC` [code, count]. The fix
  is one more admitted address, under the new switch. It extends an
  existing rule, so high effort is enough.
- The pool word goes in a memory-fit row, applied at the handoff, after
  every integrity check and the replay's SHA-256 [code].
- Viva's start row keeps its 56-byte shape. Only its pool size changes,
  to `0x00DE4B20`, in K-UI and in V′. The record's pinned digest changes
  with it [code, design].
- A new switch is needed: `TOY_VIVA_STACK` (reader) and `GUI_VIVA_STACK`
  (K-UI). Reusing `TOY_VIVA_START` would change V's and K-UI's bytes
  [design].
- V keeps nothing in `8CFF0000`–`8CFFFFFF` [count]. Every stack check
  admits r15 = `8D000000` down to `8CFF0100` (65,280 bytes) once the pool
  ends at `0CFF0000` [code, count].
- Every key the change uses selects Viva alone in the 426-program corpus
  [count]. No control.
- One launch: Viva, CD music On, Background New. Yield about 0.5
  [estimate].

## 0. Baseline identities [record]

| Part | Identity |
|---|---|
| Game | Viva Rock Vegas (PAL), T-45003D50, V1.002, area E; `1ST_READ.BIN` 1,581,356 bytes, CRC-32 `148A42B9`, SHA-256 `de2e2d76…884c`; `IP.BIN` SHA-256 `9bece8e4…6c5f` |
| Trial reader V | `eefb4ae97ab7`, 380,320 bytes, CRC `7B390BDC`, `retail-native-cdda-v.kui`. Not accepted: on 19 December Viva died after choosing a race type ([cdda-combined-19dec.md](cdda-combined-19dec.md)) |
| V's recipe | [`build_v.sh`](evidence/cdda-group-e-round-3/build_v.sh): the E1b line, `TOY_EXIT_J=1 TOY_R3_ROWS=1 TOY_VIVA_START=1`, through the stream-ports `build.sh` (which sets `TOY_TOP_STACK=1 TOY_GAME_STACK=1 TOY_HEAP_RESTART=1 TOY_MEMORY_FIT=1`) |
| Installed K-UI | `3b9385f0698b` |
| Design M | branch `m-build`: reader M at `914a28b4`; K-UI N1 on at `e80c47e8`; reader inputs pinned at `45260d0a` |
| The cause | The game's stack ran from `8C00F400` down through the IP area into the reader's low resident ([diagnosis](cdda-viva-stack-diagnosis.md)) |

## 1. The bootstrap 2 word

**Can V's stage write it before bootstrap 2? Yes** [code, program].

- The stage loads `IP.BIN` at `8C008000` and checks its CRC against
  K-UI's manifest (`src/loader/retail_stage.c`, line 1729). It then
  edits the RAM copy once already: `ip[0xfcu]&=~0x20u` (line 1863),
  before `install_resident()` and `kui_retail_bootstrap_enter()` (line
  1898). The new write goes beside it: `ip + 0x60BC`, the word
  `8C00F400`, becomes `8D000000`.
- `kui_retail_bootstrap_enter` purges the cache over `8C000000` to the
  RAM end, then jumps to `AC00E000` (uncached). So the write reaches RAM
  before bootstrap 2 runs [code].
- Bootstrap 2 reads the word once (`8C00E09E`) and moves it to r15. 0
  IP words name it. The next 8 instructions, up to the jump to the
  entry, name r15 0 times. So bootstrap 2 uses no stack after the new
  r15 [program, count: `boot2.txt`].
- VBR has its own literal (`8C00E0C8`, `8C00F400`), unchanged. The
  relay's VBR check (frame word 3 = `8C00F400`) still passes [program,
  code].

**Does any later check read those bytes? No** [code, program].

- K-UI's IP CRC is checked before the edit.
- `kui_retail_observe_native_ip` reads IP bytes 37–63 only.
- The memory-fit, VGA and TV catalogs read IP bytes `0x30`–`0x4F`.
- The executable CRC (`BOOTSTRAP ALTERED EXECUTABLE`) covers the
  program, not the IP.
- The program names `8C00E0BC` 0 times [count].

**But the relay refuses the result** [code, count].

- At the program's entry, the trampoline pushes its 21-word (84-byte)
  frame on the game's r15 and jumps to `kui_retail_game_resume`. With
  r15 = `8D000000` the frame is at `8CFFFFAC`.
- `kui_retail_stage_relay` (line 2688) stops with `UNSUPPORTED BOOT
  STACK` unless the frame lies from `8C00E000` to `8C00FFAC`
  (`KUI_RETAIL_EXEC_ADDRESS - 84`). `8CFFFFAC` is refused
  (`windows.txt`).
- The probe stage includes `retail_stage.c` and renames this function
  `kui_native_heap_base_relay`, so V′ runs this test too.
- **Fix:** under `KUI_NATIVE_VIVA_STACK`, also admit exactly
  `KUI_RETAIL_RAM_END - 84` (`8CFFFFAC`), and only when this launch's
  stage made the Viva IP write. The relay's own stack is below
  `8CFF0000`, so it does not meet the frame [code, design].
- This is one condition added to an existing test. **It does not need
  max effort** [design].
- Alternative, not chosen: set r15 with two halfword edits in the
  program's first six no-ops (`8C010000`). That needs no relay change,
  but it is code, not data, and the owner approved the literal [record,
  design].

**One more r15 load in the program** [program, count]. `8C0505C0` sets
r15 to `8C00F3FC`. 14 zero halfwords precede it; 0 words and 0 branches
name it. It looks unreachable. If it ran, the stack would return to the
IP window (section 9).

## 2. The pool word

- **The edit:** one halfword. File offset `0x0A15FE`, `0x0D00` →
  `0x0CFF`, so the literal at `8C0B15FC` reads `0CFF0000`. One load
  reads it (`8C0B14C4`); 0 words name it. It is not one of the three
  words replay checks for Viva (`8C0B1480`, `8C0B14D0`, `8C0B15E0`), and
  it lies outside the hashed initializer (`8C036B4C` + `0x270`)
  [program, count: `boot2.txt`].
- **Where:** a memory-fit row, under `KUI_NATIVE_VIVA_STACK`
  (`include/kui/game_memory_fit_catalog.inc`). The stage identifies it
  before bootstrap 2 on the loaded copy (line 1800) and applies it in
  `kui_native_vga_handoff`. That runs after the relay has passed: the
  boot-stack test, `BOOTSTRAP ALTERED EXECUTABLE`, the resident check,
  the native replay's SHA-256 of the whole program, and the heap hook's
  arming [code].
- **Not the RAM-patches position.** That runs inside the base relay,
  before the native replay, which would then hash an edited program. It
  is also not linked in V (0 matches in `stage.map`) [code, count].
- **Precedent:** Speed Devils 5b (accepted on the console) and design M
  use memory-fit rows at the same point [record].

**The lease and K-UI's numbers** [code, count].

- The lease sits at the pool's bottom (`8C20B4E0`, `0x47000` plus 64
  bytes). The cut is at the top. The lease does not move.
- The game's heap hook compares its R5 with the record's pool size. The
  game now computes `0CFF0000 - 0C20B4E0` = `0x00DE4B20`. So the record
  must carry `0x00DE4B20` (section 3).
- The top window needs the pool to end at or below `0CFF0000`
  (`KUI_NATIVE_TOP_STACK_POOL_END`): `8C20B4E0 + 0xDE4B20` = `8CFF0000`
  passes. With today's size it fails for every top r15 (`windows.txt`).
- The quarter rule (`native_cache_pool_small`): 0xDE4B20 / 4 =
  3,642,056 bytes against a lease of 290,880 bytes. It passes, as today.
- `kui_vmu_native_pool_meets_stage` reads only the begin and the lease.
  Unchanged.
- The seed: K-UI's record pins the program's SHA-256 and the start
  row's values. The stage replays it on the unedited program, then the
  edit follows. Design M's records work the same way [code, record].
- The repeat key binds the reader's build, payload size and CRC, so no
  record stored with V replays under V′. The key's rule says a changed
  row value raises the table's number (`"start-up pool row 1"`). That
  would change every start-row program's key. Instead, add a Viva-only
  text under the switch, as the twin start-up row does
  (`"twin start-up row 1"`): `"viva top stack 1"`, only when the image
  hash is Viva's [code, design].
- The game's usable pool: 14,568,224 bytes less the lease, 64 KiB less
  than today (0.4 %) [count].

## 3. Viva's start row and the switch

- **Shape:** 56 bytes in both K-UI and V's stage: size (4), SHA-256
  (32), load, call, begin, pool size (16), whole (4, with zero tail)
  (`src/core/vmu_native_heap.c`, line 1498) [code].
- **Today:** `{1581356, de2e…884c, 8C0B1480, 8C0B14D0, 8C20B4E0,
  0x00DF4B20, whole 0}`. With the switch: the same row, pool size
  `0x00DE4B20` [code, design].
- The pool size is a reviewed constant. Only the MH2 row is cross-checked
  against the program, so no other code computes it [code].
- `viva_bound` (`src/core/vmu_native_resolution_cache.c`, line 98) pins
  the whole record's digest (`696c99f4…567b`) in K-UI's encode and V's
  decode. A changed row changes the digest. Under the switch the pin
  becomes the new digest, computed in the build (section 4.1) [code].
- **Is `TOY_VIVA_START` the right switch? No.** It sets
  `-DKUI_NATIVE_VIVA_START=1` on every reader compile line. Changing
  what it builds changes V `eefb4ae97ab7`'s bytes, and `GUI_VIVA_START`
  (default 1) would change K-UI's. Both must rebuild as before [code,
  design].
- **New switches:**
  - reader `TOY_VIVA_STACK ?= 0`. It needs `TOY_VIVA_START=1`,
    `TOY_TOP_STACK=1` and `TOY_MEMORY_FIT=1`, or the make stops. It adds
    `-DKUI_NATIVE_VIVA_STACK=1` on the same lines as `TOY_VIVA_START`;
  - K-UI `GUI_VIVA_STACK ?= 0`. It needs `GUI_VIVA_START=1`. It adds
    `-DKUI_NATIVE_VIVA_STACK=1` to `GUI_VIVA_OBJECTS`. That list holds
    `games_retail.o`, which builds the repeat key
    (`games_native_cache.inc` includes `games_native_repeat.inc`).
    `src/dreamcast/main.c` includes the same file: the build checks
    with `make -n` whether its object needs the define too. The switch
    is written as `stack=` into `build/dc/island-pair.config` beside
    `viva=`.

## 4. The source commits

Base: design M's K-UI head on `m-build` when M's build ends (`45260d0a`
now). Reason: a round carries one new K-UI, and this round must change
K-UI anyway (the record pin and the trial row). Building on M keeps M's
N1 and trial rows, and Looney Tunes round A's K-UI commits join the same
line. Run `check_gui_lines` before the K-UI build [design].

### 4.1 Commit 1 (source, both switches off)

One header and edits under `KUI_NATIVE_VIVA_STACK` only:

- `include/kui/native_viva_stack.h`: the IP offset `0x60BC`, the old and
  new r15 (`8C00F400`, `8D000000`), the frame address `RAM_END - 84`,
  the new pool size, and an inline `kui_native_viva_stack_frame_ok()`.
- `include/kui/game_memory_fit_catalog.inc`: a row `{"T-45003D50",
  "V1.002", 'E', 1581356, 0x148A42B9}` with one edit `{0x0A15FE,
  0x0D00, 0x0CFF}`.
- `src/loader/retail_stage.c`:
  - after line 1863: if the memory-fit profile is Viva's row and its
    halfword matched, and the IP word at `0x60BC` reads `8C00F400`,
    write `8D000000` and set `viva_stack_ip_edited`. Show one line,
    `VIVA STACK AT RAM TOP`;
  - in the relay's boot-stack test: also admit `8CFFFFAC` when
    `viva_stack_ip_edited` is set.
- `src/loader/vmu_native_heap_probe_stage.c`: after the native replay,
  if `viva_stack_ip_edited` is set and the replayed record is not
  Viva's (`kui_native_viva_start`, SHA-256 `de2e…884c`), stop with
  `VIVA STACK WITHOUT ITS RECORD`. This makes the SHA-256 the final key
  for both edits.
- `src/core/vmu_native_heap.c`: the start row's pool size.
- `src/core/vmu_native_resolution_cache.c`: `viva_bound`'s record pin.
- `src/apps/games_native_repeat.inc`: `"viva top stack 1"` for Viva's
  image hash.
- `Makefile.vmu-native-toy-suite`, `Makefile.dc`: the two switches.
- Host tests:
  - `tests/test_native_viva_stack.py` (new): the frame address, the
    window and pool end, through `native_top_stack.h`; the stage's test
    admits `8CFFFFAC` only with the flag; the memory-fit row's key
    matches one corpus program;
  - `tests/test_game_memory_fit` and `tests/test_stage_memory_fit.py
    --build` with a new `--viva` option: the row is in V′'s linked
    catalog and not in the standard reader's;
  - `tests/test_vmu_native_resolution_cache.c`: the new pin encodes and
    decodes; the old pin still holds with the switch off.
- **The new digest:** a host-only define in the resolution-cache test
  prints the digest instead of checking the pin. K-UI and the readers
  never define it (precedent: `KUI_NATIVE_CACHE_CAPTURE`, design M).
  Paste it into the pin; the test then checks it.

### 4.2 Commit 1b: pin the reader inputs

`config/distribution.json`'s `reader_inputs_sha256` moves. First show
that every accepted reader rebuilds byte for byte (section 5).

### 4.3 Commit 2 (evidence): V′'s recipe

`docs/evidence/cdda-viva-stack-build/build_v2.sh`: V's line plus
`TOY_VIVA_STACK=1`. V′'s build ID is this commit's hash, as design M's
reader M was labelled by its recipe commit.

### 4.4 Commit 3 (K-UI, one behaviour)

- `GUI_VIVA_STACK ?= 1`.
- `trial_v` in `src/apps/games_cdda_trials.inc` (line 32): the same card
  path `0:/KUI/apps/games/retail-native-cdda-v.kui`, V′'s build, payload
  size and CRC. Viva's trial row (line 93) is unchanged.
- Then commit 3b: pin the reader inputs again, as design M did.

Documentation and evidence go in their own commits after these.

## 5. Host checks (for the build)

- **Every accepted reader:** the combined round's
  [`build_readers.sh`](evidence/cdda-combined-19dec/build_readers.sh)
  after commit 1, plus reader M. The standard `78b9fec622e6`,
  Expendable `1ad3ccc4bb61`, CART `be05b52800ec`, C, D, F, G, H, I, J,
  L, V `eefb4ae97ab7` and M `914a28b493c2` rebuild byte for byte. Only
  then update the reader-inputs hash.
- **V′ against V:** only the stage and entry objects differ, and the
  package bytes that hold them. `native-worker`, `native-ra-aux`,
  `worker` and both residents are byte-identical.
- **Top symbols:** `rerun.sh` with V′'s build folder: still 0 sections
  and 0 symbols in `8CFF0000`–`8CFFFFFF`.
- **VGA:** `make test-game-vga`; `tools/check_native_test_vga.py` on
  V′. The memory-fit halfword meets no VGA, TV, low-keep or port-split
  halfword.
- **The production route** (`real_route_prod.sh`) over the 426 programs
  at the console's limits: with the new K-UI, every program but Viva
  gives the same route, record and repeat key as with the base K-UI;
  Viva's record differs in the pool size only.
- **The trial routing** (`trial_route.py`) over every trial row: only
  `trial_v`'s pins change.
- **The corpus check:** `others.py` (1 program per key) and the new
  host test.
- **K-UI bytes:** with `GUI_VIVA_STACK=0`, byte-identical to the base.
  With it on, only the objects in `GUI_VIVA_OBJECTS` and the label
  objects differ.
- `tools/stage_distribution.py --verify-gui`;
  `tests/test_games_native_witness.py`.
- **Delivery:** `python3 tools/check_gui_lines.py` from a clean
  checkout; record the K-UI as `installed` in `docs/gui-lines.json`.

## 6. Delivery

One manual-copy ZIP for design M, Looney Tunes round A and this change.
Its `KUI/` tree: identical `boot.kui` and `runtime.kui` (the one new
K-UI), `apps/games/retail-native-cdda-m.kui` and
`apps/games/retail-native-cdda-v.kui` (V′, replacing V at the same path),
with Looney Tunes round A's files if it has any. An exact changed and
retained inventory. No KUP, banks, cards or user data. The file name
carries the CST date and time and the K-UI build. The README names the
Diagnostics line's build.

## 7. Console run

- **K-UI:** the round's new build, confirmed on the Diagnostics page's
  first line as usual.
- **Settings:** CD music On, Background loading New (X), Virtual VMU
  Off, RAM patches Off. Cold boot from CD.
- **One launch:** Viva Rock Vegas (PAL), T-45003D50, V1.002,
  `1ST_READ.BIN` CRC-32 `148A42B9`.
- **Do:** start a new game, pass the VMU screen, choose a race type and
  a vehicle, start a race.
- **Look for:** `MEMORY FIT: T-45003D50` and `VIVA STACK AT RAM TOP` on
  the bootstrap; the menus with music; past race type and vehicle; a race
  with music.
- **No control.** V′ is chosen only by Viva's trial row, which pins its
  SHA-256. Every new key selects Viva alone. Host checks show every
  other program's route, record and reader bytes unchanged.
- **Bring back:** `launch-timing.txt`, `KUI/SURVEY/STREAM.TXT`, and a
  photo of any page.

| Seen | Meaning | Next |
|---|---|---|
| A race with music | the stack held | accept V′ for Viva |
| `UNSUPPORTED BOOT STACK` | the relay's widening did not apply | the flag and the frame address |
| `MEMORY FIT: NOT APPLIED` | the program differs | the disc's CRC |
| `VIVA STACK WITHOUT ITS RECORD` | the IP edit ran for another record | the trial row and the record |
| A page at the start, heap hook | R5 differs from the record | the start row's pool size |
| REJECT 3 with SP below `8C008000` | the IP edit did not happen, or `8C0505C0` ran | the bootstrap lines on the video |
| A page with SP `8CFFxxxx` | a stack check refused the top | that page's check |
| A reset or hang at the race | the pool, not the stack | [lease-starves-pool.md](lease-starves-pool.md) first |

## 8. Yield [estimate]

About 0.5. For: the page's depth and the deepest chain found (about
35,850 bytes with one interrupt) fit the 65,280-byte window with 29 KiB
spare. Against: 761 pointer calls leave the depth open; the race itself
was never reached on V (R2's reader A reset at a race start, cause
unknown); the lease and the cut take from a full pool. A pass adds Viva
(0 or 1 disc to group E).

## 9. Not measured

- The game's peak pool use with 64 KiB and the lease gone.
- An upper bound on the depth: 761 pointer calls, the slot cycle.
- Whether `8C0505C0` is ever reached.
- Whether a DMA ever writes at `0CFF0000`–`0CFFFFFF`.
- The development-monitor calls at `AC004000` and `8C004020`.
- The retail disc; this is the prototype image.
- The new record digest (the build computes it).
- The stage's checks on V′'s real record: host tests only, until the
  console run.
- Launch time: one word and one halfword; no measurable change is
  expected [inference]. `launch-timing.txt` records it.

## 10. Why Background Off and Background New stay broken

- **Background Off** (`f8807cb16561`): its low resident takes the
  stack's path, and its GD check refuses the parameters (REJECT 3). That
  reader is the delivered native candidate under the console
  checkpoint (AGENTS.md); it does not change in this round.
- **Background New** (Main's shared reader, `5032d31d211d` in the
  combined run): it also keeps its resident low and has no Viva edit.
  The same two words would need its own round.
- Viva stays broken on both until then [record, design].

## 11. Model and effort

- The build from this spec: **the session model, high effort,
  ultracode off.** Each part extends an accepted rule (memory-fit row,
  start row, trial row, top window). The relay change is one admitted
  address. No step needs max effort or the strongest model.
- Packaging, the test list and records: medium.

## 12. Amendments from the build

Written 19 December 2026, CST, by the build of sections 4 and 5 (branch
`ltv-build`, commits `0342270b` to `352d266f`), which shares one K-UI
with design M and Looney Tunes round A. Each is the smallest choice
consistent with precedent where the spec did not fit. None changes the
design. Evidence:
[evidence/cdda-viva-stack-spec-2026-12-19/build-checks/](evidence/cdda-viva-stack-spec-2026-12-19/build-checks/README.md).

1. **The base is Looney Tunes round A's last commit, `190f0b61`.** It is
   design M's K-UI source (`7ad39aa8`, N1 on) plus round A's K-UI
   commits, as section 4 intends. The base K-UI for the comparisons is
   `190f0b61` built with this build's ID (`6cb08771e479`).
2. **`trial_v` takes V′'s pins under `#if KUI_NATIVE_VIVA_STACK`**
   (commit 3), with reader V's pins in `#else`. `games_retail.o` is in
   `GUI_VIVA_OBJECTS`, so `GUI_VIVA_STACK=0` keeps reader V's row. Without
   this, "K-UI with the switch at 0 equals the base" and "`trial_v`
   changes in commit 3" could not both hold.
3. **The host-only define is `KUI_TEST_VIVA_RECORD_UNPINNED`.** With
   `KUI_TEST_VIVA` (the owner's `1ST_READ.BIN`, read in place) the
   resolution-cache test builds Viva's own record. With the switch off it
   replays under `696c99f4…567b`, the pin K-UI already had. With it on it
   replays under
   `87053480eacab54826f61ac781251cc6f87330ce3243d6af79661a8fbe2e0f32`.
   The untrusted-record check refuses every start-row record. So the test
   instead checks that a hand-sealed record with the other pool size is
   refused, by the digest and by the replay.
4. **The relay's frame sweep covers P1 `8C010000`–`8D000000`.** The IP
   window's aliases would count one frame several times. With the switch
   on, one frame is added (`8CFFFFAC`); with it off, none.
5. **V′ against V uses V′ rebuilt with V's label.** The label is in the
   residents' and the display objects. With V's label, of the packaged
   parts only `stage.bin` differs, and the entry, which holds it.
   `native-worker`, `native-ra-aux`, `worker`, both residents and the SD
   profile are byte-identical. The resident objects themselves differ:
   they are link-time-optimisation objects, which record the new `-D`
   option. The linked residents do not differ [host-checked].
6. **Top symbols.** Still 0 sections and 0 symbols in
   `8CFF0000`–`8CFFFFFF`. Two new words, both expected:
   - `8CFFFFAC`, the frame, in the stage's `.text`;
   - `0CFF0D00`, the memory-fit edit's two halfwords, in the stage's
     `.rodata`.
   Each is also in the entry's copy of the stage.
7. **The halfword check is a catalog search, as design M's was.** No
   VGA, TV60, low-keep or port-split row matches Viva's product, size,
   CRC-32 or SHA-256. So no other edit can meet `0x0A15FE`.
8. **The production route.** With the standard reader and with M, at no
   limit and at both limits, every row equals round A's except Viva's
   `asked_digest`. That digest hashes the record names K-UI asks of the
   card, and Viva's repeat key gains "viva top stack 1" (section 2).
   Viva's result stays READER_TOO_OLD. The spec's comparison for Viva's
   own reader holds one reader fixed: V′ under the base K-UI and under the
   new one. At every limit only Viva's row moves: record, stored key, the
   names asked. Its result (READY) and route lines are unchanged. Moving
   from V to V′ changes every program's repeat key, because the key binds
   the reader's build, size and CRC. So that pair moves key-derived
   fields everywhere, and no result or record but Viva's.
9. **The trial routing reads the build's own `trial_v`.** Design M's
   `trial_route.py` keeps the last `trial_v` it finds, which is the
   `#else` branch, and its override patch no longer applies to commit
   3's file. So the evidence has a copy that keeps only the branch the
   make log's `games_retail.o` compiles, and the patch is regenerated
   against commit 3. 17 rows equal design M's. Kit V's row moves: build,
   CRC-32, payload, its trial line, and the staging offsets (+224 bytes,
   V′'s larger stage). The pins hold; run A refuses at the checksum, and
   run C at the reader.
10. **The witness test needed a test-only commit (`352d266f`).** Commit
    1 added a host fixture (`VIVA_STACK_CACHE_FLAGS`) and changed the
    pinned stage relay, so the witness test failed on the final tree.
    The witness was not run at commit 1. The commit:
    - accounts for the fixture;
    - re-pins the relay, answering the file's question first. The added
      check can only stop a launch whose replayed record is not Viva's.
      So the stage still cannot start a program the launcher's witness
      refuses.
    The reader-inputs fingerprint does not move.
11. **`main.c` needs no define.** The make log compiles
    `main-runtime.o` without `KUI_NATIVE_VIVA_STACK`. `main.c` does not
    include `games_native_repeat.inc`; a comment names
    `games_native_cache.inc`, nothing more. The define reaches the four
    `GUI_VIVA_OBJECTS`. Of these, `vmu_native_patch.o` does not change,
    because no code of it is under the switch.
12. **K-UI bytes.** With `GUI_VIVA_STACK=0` the K-UI is byte-identical
    to round A's built with the same ID. With it on, only
    `games_retail.o`, `vmu_native_heap.o` and
    `vmu_native_resolution_cache.o` differ (stripped objects).
    `media_download.o` differs raw in its debug data between any two
    builds, even where the packages are identical.
13. **The readers at commit 3 were rebuilt from empty build folders.**
    `make` had found every reader up to date. V′ rebuilt to the same
    bytes as at commit 2.
14. **Delivery is held.** No ZIP and no `installed` entry in
    `docs/gui-lines.json` yet. The K-UI to deliver is `6cb08771e479`.
