# The CD music readers on SCI3: port spec

21 December 2026 (CST). A spec only. Nothing in it is built for delivery, committed or run on a console.

- **The owner's rule it follows.** AGENTS.md L384-399 (21 December): new reader builds in this thread use
  SCI3, the CD music readers included; accepted readers keep their delivered bytes until the owner tests the
  settled titles on SCI3; the CD music readers need this port spec first; Deep Fighter diag A keeps the old
  driver; Windows CE and K-UI keep their earlier rules.
- **Base.** The SCI3 merge `088fd7bb`, its reader-inputs pin `83de8469`, this thread's head `5f205579`. The
  merge's evidence is `7701ef8c` ([`evidence/sci3-line-merge-2026-12-21/`](evidence/sci3-line-merge-2026-12-21/README.txt)).
- **Evidence:** [`evidence/cdda-sci3-port/`](evidence/cdda-sci3-port/README.md): scratch links, counts,
  `make -n` outputs, preprocessed sources, scripts.

Every claim carries a tag:
- **[code]** read in the source at the cited line (at `088fd7bb` unless another commit is named);
- **[count]** measured on a scratch build, link or `make -n` (a count of what was built, not of anything that ran);
- **[host]** ran on a host model;
- **[records]** a delivery record or result page says so;
- **[console]** a console run showed it;
- **[inference]** reasoned from the above, not measured;
- **[design]** this spec's proposal;
- **[not established]** open. This spec does not guess.

## In short

- **Where the room is short** [count]. In all 15 accepted CD music readers the SD driver sits in the New low
  resident (`resident-sci.elf`, from 0x8c004000 up to its hook stack at 0x8c007e80). It has **0 free
  bytes** in all 15. The Legacy resident beside it also has 0.
- **What SCI3 covers as it is** [code]. The stream, the port claim, release and lending, the overrun rule
  (a lost byte is one overrun and a reread) and the four counters the CD music page shows
  (`SD BLOCKS PIO OVR CRC`), with the same meaning. The CD music low engine already rereads after a lost
  byte everywhere but in its verified resume.
- **What needs an option** [code; count]. Sliced card waits in the CD music low engine's own form. That is
  the call `kui_sci_stream_token_budget`, the fields `token_bounded` and `token_budget` that the auxiliary
  writes, `position` naming the awaited block while a wait stands, and a deselect when a start fails.
  SCI3's `KUI_SCI3_SLICE` is the same mechanism with other names and storage. A size sketch of the CD music
  form links at **14,220 bytes**, 304 over SCI3 with no slices.
- **What is left out, if the owner agrees (D1)** [code; count]. The old engine's verified resume: a block
  resumed after a lost byte and the byte rebuilt from the CRC. It can run only for the US Toy Commander
  from a raw image, in its movies. It costs 764 bytes of the old engine's object. Without it that byte is
  an overrun and a reread, as in every other title.
- **Room with SCI3, all 15 readers linked with the sketch** [count]. New resident 15,868 → 14,220 bytes of
  code, **free 0 → 1,632**. Deepest stack path 212 → 196 bytes. The Legacy resident stays on the old driver
  (D2). The auxiliary (320 free) and the worker (1,696 to 3,456 free) do not change.
- **The switch** [design; count]. A test recipe, `Makefile.vmu-native-toy-suite-sci3-test`, which is not a
  reader input. A dry run (`make -n`) shows it gives the delivered commands with `KUI_SCI3=0`. With 1 it
  changes exactly two commands: the New resident's `sci_stream.o` is compiled from `sci3.c` with the same
  flags plus two defines, and the New link drops `sci_sd_bus.o`.
- **Commits** [design]. Six. Only the first (the option in `sci3.c`) moves the reader-inputs digest.
- **First console stage, C1** [design]. The standard CD music reader with SCI3 and nothing else changed.
  MagForce Racing (US) and Jet Coaster Dream (J), both accepted on it on 19 December, and the US Toy
  Commander. One control: the delivered standard reader `78b9fec622e6` on MagForce Racing. A second
  control, on the Toy Commander, is the owner's choice (D4). No K-UI change: K-UI admits this reader by
  descriptor. One launch per game, no video. `launch-timing.txt` first, then a photo of report page 2/2.
- **Main risks** [code; inference]. The auxiliary reads and writes the low engine's state. It uses the
  budget fields, `position` during a wait, and the card's select line. The test recipe has two traps; its
  checks stop make in both (shown with `make -n`). The Toy Commander loses the resume. SCI3's time per block
  is not measured.
- **Not settled** (section 12). How often the resume runs today. Whether the owner's images are raw (the US
  Toy Commander's decides whether the resume and the scheduler's slices can run; MagForce Racing's and Jet
  Coaster Dream's, whether the movie window runs). SCI3's time per block. The old mode 66 engine on a host
  model (not built yet). The borrower's stack with the lent functions. The adapters' room, and whether they
  rebuild to their pinned bytes.

## 1. Scope and base

### 1.1 What moves [design]

**In.** The SD driver of the New low resident in the 15 CD music readers that `Makefile.vmu-native-toy-suite`
builds (table 2.1). C1 moves the standard reader only.

**Out, unchanged:**
- the Legacy low resident of the same modules (D2; section 3.4);
- the auxiliary, with its own card stream `toy_wire_stream.c`;
- the worker's and the stage's card code (section 2.2). The stage runs once before the game. The worker has
  1,696 to 3,456 free bytes;
- `retail_async.c`, the scheduler that calls the driver;
- the exact Toy Commander and MDK2 adapters (section 2.4; D6);
- the Windows CE CD music modules. AGENTS.md L399 keeps Windows CE on its earlier rules;
- K-UI (section 7.5).

### 1.2 Base [count; records]

- Line numbers here are at `088fd7bb`. For every file this spec cites, they equal `2236bae7`'s (this
  thread's files) and `814d9fb7`'s (SCI3's files). The merge only added lines elsewhere [count: git diff].
- The merge evidence `7701ef8c` shows, from clean worktrees of `83de8469` [records]:
  - the 15 CD music readers equal `docs/evidence/cdda-looney-tunes-l1-build/reader-builds-c3.txt`;
  - fix A `194f92e6…` and diag A `765c265d…` from their tools;
  - the six SD readers (`tools/build_vga_sd.py --revision 5032d31d211d`) and SCI4 physical `3110e06f…`
    (`tools/build_sci4_physical.py --revision 9209cc9e1e42`);
  - CD music reader `2169b7ca8619`, dual `f8807cb16561`, Test 84 and the physical root;
  - the 24 Windows CE recipes, none differing;
  - `make test-sci3`: 14 groups, 105 checks, no failure;
  - `tools/check_gui_lines.py`: PASS.
- This spec's scratch tree is `2236bae7` with `814d9fb7`'s SCI3 files and `088fd7bb`'s Makefile laid over it
  (`scripts/overlay.sh`). Against `088fd7bb` it differs only in documents and in the `retail-physical` line
  of `config/distribution.json` [count: git diff]. Neither is a reader input: its reader-inputs digest is
  `fced255e…` over 975 inputs, the pin [count: `readers/reader-digest.txt`]. The 15 CD music readers rebuilt
  there to their delivered bytes [count: `readers/readers.txt`].

### 1.3 What moves the digest [code]

- `tools/stage_distribution.py` L66-70 names `src/experimental/sci3/sci3.c` a reader input, because SCI4
  physical is built from it. Any edit of `sci3.c` moves the digest.
- L60: a recipe whose name holds "test" is not an input. A test recipe does not move it. The SCI3 spec's
  stage 1 used this (`docs/sci3-spec.md` L863-869).
- Host tests are not inputs. The function's description says so (L56). Its rules name files under `src/`,
  `include/`, `tools/`, `third_party/` and `config/` (L62-82), and then follow the `#include`s of those files
  (L86-97). A file under `tests/` becomes an input only if an input includes it.
- A new header that `sci3.c` includes becomes an input through that rule (L86-97).

## 2. Inventory

### 2.1 The 15 accepted readers

All are built by `Makefile.vmu-native-toy-suite` with `TOY_SUITE_MODE=66` and the wire stream, through
`docs/evidence/cdda-stream-ports-round-1/build.sh`. That script names the recipe at L11 [code]. The
per-reader switches are in `docs/evidence/cdda-looney-tunes-round-a-2026-12-19/build-checks/build_readers.sh`
(E1B, 13 switches, at L8; std at L12) and in the scripts for V, M, V′ and S [code]. The SHA-256 of each
delivered file is in `docs/evidence/cdda-looney-tunes-l1-build/reader-builds-c3.txt` [records].

| Reader | Label | File on the card | Switches | K-UI admits it by [code] | SHA-256 |
|---|---|---|---|---|---|
| std | `78b9fec622e6` | `retail-native-cdda.kui` | E1B, `TOY_EXIT_J`, `TOY_R3_ROWS` | descriptor (`games_retail.c` L1482-1490) | `3d55f24f…` |
| CART | `be05b52800ec` | `retail-native-cdda-cart.kui` | `TOY_CDDA_SHARE`, `TOY_PORT_SPLIT`, `TOY_EARLY_SDK`, `TOY_GD_STOP_PAGE`, `TOY_CART_LEASE` | title descriptor; the Expendable build refused (L1463-1478) | `7806f089…` |
| Expendable | `1ad3ccc4bb61` | `retail-native-cdda-exp.kui` | E1B, `TOY_DIRECT_TAIL`, `TOY_CART_LEASE`, `TOY_EXP_LEASE` | build, 378,720 bytes, CRC-32 `87521BD2` (L1467-1470) | `4d968122…` |
| C | `03257f9f6577` | `retail-native-cdda-c.kui` | E1B, `TOY_LAKE13` | build, bytes, CRC-32 | `1eb44b16…` |
| D | `1926a68fb9b8` | `retail-native-cdda-d.kui` | E1B, `TOY_LONG_MAP` | build, bytes, CRC-32 | `41932b1e…` |
| F | `0ccfad3329b7` | `retail-native-cdda-f.kui` | E1B, `TOY_VPOINT` | build, bytes, CRC-32 | `d77d97b3…` |
| G | `b3ece7eaa825` | `retail-native-cdda-g.kui` | E1B, `TOY_BURRRN` | build, bytes, CRC-32 | `9214cc50…` |
| H | `b945d92b2d6a` | `retail-native-cdda-h.kui` | E1B, `TOY_V8J` | build, bytes, CRC-32 | `9984385c…` |
| I | `3a739b73687d` | `retail-native-cdda-i.kui` | E1B, `TOY_F3_TAILS` | build, bytes, CRC-32 | `02421a43…` |
| J | `f9f17ea86b5e` | `retail-native-cdda-j.kui` | E1B, `TOY_AIRFORCE` | build, bytes, CRC-32 | `54f8a8c7…` |
| L | `c40c5bbee67a` | `retail-native-cdda-l.kui` | E1B, `TOY_REDLINE` | build, bytes, CRC-32 | `bb2f39eb…` |
| V | `eefb4ae97ab7` | `retail-native-cdda-v.kui` | E1B, `TOY_EXIT_J`, `TOY_R3_ROWS`, `TOY_VIVA_START` | build, bytes, CRC-32 | `adcbd5d0…` |
| V′ | `639839a7adba` | `retail-native-cdda-v.kui` | as V, and `TOY_VIVA_STACK` | build, bytes, CRC-32 | `ece1b148…` |
| M | `914a28b493c2` | `retail-native-cdda-m.kui` | E1B, `TOY_EXIT_J`, `TOY_R3_ROWS`, `TOY_SG2` | build, bytes, CRC-32 | `f64a4fc7…` |
| S | `08d46058a9ed` | `retail-native-cdda-s.kui` | E1B, `TOY_EXIT_J`, `TOY_R3_ROWS`, `TOY_SPACE_RACE_FIT` | build, bytes, CRC-32 | `f49392c2…` |

- The trial pins C to S are in `src/apps/games_cdda_trials.inc` L20-49; K-UI refuses a file whose build,
  bytes or CRC-32 differ (`games_retail.c` L1409-1411) [code]. V and V′ share one path; a K-UI build option
  picks which pin applies (`games_cdda_trials.inc` L36-45) [code].
- MagForce Racing (T40208N) and Jet Coaster Dream (T40902M) are not trial titles: they take the standard
  reader [code: no row in the trial table; records: `accepted-progress.md` L149-164].

### 2.2 The programs of a CD music module and their card code

From the standard reader's recipe commands (`recipe/make-n/delivered.txt`) [count]:

| Program | Card code it links | Runs |
|---|---|---|
| `resident-sci.elf`, the New low resident | `sci_stream.c` (mode 66), `sci_sd_bus.c`, `retail_async.c`, `retail_cursor.c` | in play |
| `resident-legacy.elf`, the Legacy low resident | the same files, compiled without the New engine's flags | never with CD music (3.4) |
| `native-ra-aux.elf`, the auxiliary | `native_readahead_aux.c` (with the `toy_*` include files), `native_readahead_cache.c`, `toy_wire_stream.c`, `mode1_erasure.c`, `retail_cursor.c`, `minic.c`, `hash.c`, `data.c`, `native_ra_aux_entry.o`. It calls the low engine through a table and reads and writes its state directly (3.3) | in play, beside the game |
| `native-worker.elf`, the worker | `vmu_native_passive.c` and the report pages; `sd_reader.c`, `vmu_backing.c` and `sci_sd_storage.c`, which clock the card through a loan's bus table (`sci_sd_storage.c` L7, L50) | in play |
| `stage.elf` | `sd_reader.c`, `retail_sd.c`, `retail_storage.c`, `sci_sd_bus.c`, `sci_sd_storage.c`, `vmu_backing.c` | once, before the game |
| `worker.elf` (Maple observe), `entry.elf` | none | |

- The New resident is compiled with the Background flags plus `KUI_TOY_TEST_BUILD=1`, `KUI_TOY_SUITE_MODE=66`,
  `KUI_VMU_NATIVE_PERSISTENT_PROBE=1` (it lends the port), `KUI_RETAIL_ASYNC=1` and `KUI_SCI_SD_NO_BLOCK=1`
  [count: its compile command].
- The New resident's objects and link keep Test 66's flags: `$(RESIDENT_OBJ) $(BUILD)/resident-sci.elf: private
  FLAGS := $(FLAGS)`, before the wire stream's switches (`Makefile.vmu-native-toy-suite` L380-381) [code].
- The auxiliary calls the low engine through `kui_native_ra_reader_ops`: fetch, poll, take, stop, busy, the
  scheduler's `deliver_work`, hook, unhook and the cursor feed (`retail_async.c` L1067-1083) [code]. SCI3
  provides the five engine functions with the same signatures [code: `sci_stream.h`; count: the links].
- Only the stage reads the New resident's addresses. Three tools write them into headers: `vmu_maple_observe_symbols.py`,
  `hook_putback_symbols.py` and `game_stack_symbols.py`. The stage also embeds the resident image [count:
  `make -n`; code: only the stage includes those headers]. No other program links against `resident-sci.elf`.
- The 15 New residents have the same size (15,868 bytes of code) and differ in 10 to 21 bytes of constants
  and labels. The auxiliary binary is identical in 12 of the 15 [count: `readers/program-hashes.txt`,
  `readers/resident-sci-diff-bytes.txt`].

### 2.3 What the New resident's driver does in play [code]

- **The game's data.** CMD18 streams into two 544-byte areas, by DMA channel 1 or programmed bytes, with a
  CRC16 per block. The scheduler in `retail_async.c` drives it.
- **The music's seeks.** The auxiliary brings the card to a music segment's next block through the low
  engine: one checked block by programmed bytes per heartbeat, the card's wait cut into slices
  (`toy_cdda_aux_card.inc` L13-19, L213-235). The music itself then comes from the auxiliary's own stream.
- **The movie window's seeks.** The same, for the window (`toy_wire_ahead.inc` L617-672).
- **Lending.** The lease table and the lent functions in `.vmu_sd_lease` (956 bytes today) [count: map].
  The report saved at the report gesture borrows the port this way (`vmu_native_passive.c` L1233-1236)
  [code]. What else borrows it in play with Virtual VMU Off is [not established].
- **Counters.** The worker shows `SD BLOCKS PIO OVR CRC` on report page 2/2 (`vmu_native_passive.c`
  L1402-1405, compiled in the standard reader [count: `pp/cdda-worker-vmu_native_passive.i`]). The report
  file leaves that row out under `TOY_CDDA_RESERVE`, which the standard reader has
  (`toy_suite_report_save.inc` L172-175) [code; count: its compile flags].

### 2.4 The exact adapters, and `toy_pilot_sci.c`

- `cdda-toy-raw.kui` and `cdda-toy-cooked.kui` (Toy Commander) are built by `Makefile.toy_pilot` with
  `DATA_SCHEDULE_MODE=2` (`tools/build_native_cdda_compat.py` L16-18, L33-39) [code].
  - Their resident is a block reader: `sd_reader.c`, `retail_sd.c`, `sci_sd_bus.c` (`Makefile.toy_pilot`
    L241-243) [code].
  - Their worker adds `toy_pilot_sci.c`, `sci_stream.c` and `retail_cursor.c` (L263-267) [code]. The
    `SHARED_SCI` branch at L272-281 is not delivered: the profile check at L61 requires `SHARED_SCI=0`
    [code].
- `toy_pilot_sci.c` (646 lines) says of itself: "Exact-Toy high-worker SCI adapter; ordinary reader targets
  do not link it" (L2) [code]. It schedules `sci_stream.c`; it is not an SD driver [code].
- `sci_stream.c` in that worker takes sliced token waits from `KUI_TOY_PILOT_DATA_SCHEDULE_MODE == 2`, with a
  256-byte slice and extra counters (`sci_stream.h` L45-49, L134-138, L240-245) [code].
- `retail-cdda-mdk2.kui` (MDK2) is built by `Makefile.mdk2_cdda`: `DATA_SCHEDULE_MODE=0` (L23), a block
  resident (L32-34), no stream in its worker (L42-43) [code].
- K-UI gives the US Toy Commander (748,444 bytes, CRC-32 `CDC493B3`, `native_cdda_compat.h` L43-45) the
  CD music reader with Virtual VMU Off (`games_retail.c` L1294-1297). With it On, the Toy Commander keeps its
  adapter, and MDK2 always does (L1302-1304) [code].
- All three stay on the old driver in this move (D6). Their room is [not established].

### 2.5 The stand-alone reader (Deep Fighter)

- Fix A (`2397bf1951ca`, `194f92e6…`) and diag A (`a23c0014c59d`, `765c265d…`, payload CRC `F6E10287`) are
  the stand-alone New reader built from a replay of `bcbd183b` with Main's VGA lines and the fix
  (`tools/build_standalone_disc_header.py`, `tools/build_standalone_stop_step.py`) [code; records]. The
  installed one is `5032d31d211d`.
- They do not link the CD music engine. Fix A had 0 free bytes and took at most 12 bytes of growth; diag A's
  image shrank by 24 bytes and left 32 free [records: `cdda-deep-fighter-diag-a-build/s0.3-room-fixa.txt`,
  `trial-room.txt` T1, `h4/record.json`].
- SCI3 stage 1 ran on this family from current source, not from the replay [records:
  `docs/sci3-stage1-result.md`]. Current source gives another stage (the start-up fixes round's,
  `6df3ccca1988`) [records: `cdda-deep-fighter-fix-a-spec.md` L366-372].

## 3. The gap

### 3.1 What mode 66 compiles into the old low engine [code]

Mode 66 turns on a chain of Toy suite switches (`sci_stream.h` L5-50). The CD music New engine was read in
its preprocessed form (`pp/cdda-new-sci_stream.i`) and compared with the combined Background New engine's
(`pp/dual-new-sci_stream.i`).

| | Feature | Old engine (mode 66) | Live in the delivered readers? |
|---|---|---|---|
| A | Sliced token wait (state 5) | When `token_bounded`, at most `token_budget` bytes per entry (64, `KUI_SCI_STREAM_TOKEN_SLICE`). A spent budget deselects the card, then `PENDING`. `token_used` counts up to the caller's limit | Yes. The auxiliary's music seeks slice in every CD music title. The scheduler bounds only in the US Toy Commander's movies from a raw image (3.3) |
| B | Sliced stop and start waits (states 6, 7) | limits 200,001 and 50,000 bytes. `position` is the block from the start wait's entry. `stop_failed` survives across visits | Yes |
| C | API | `kui_sci_stream_token_budget(bool)`: `token_bounded = b; token_budget = 64`. `kui_sci_stream_token_pending()`: state 5 | The scheduler calls `token_budget` (`retail_async.c` L824). `token_pending` is called only under `KUI_RETAIL_CE` (L876-878) |
| D | Verified resume | On a lost byte with `(status & 0x38) == 0x20`, `toy_suite_active & 8`, `wire[area] == 1`, a request token and the byte before 512: record it, state 4, `PENDING`. **Not counted as an overrun.** The block is resumed later and goes only to the auxiliary's raw staging, where its byte is rebuilt from the CRC and the sector's EDC checks it (`sci_stream.c` L1168-1181; `toy_resume_verify.inc`). Counted in `toy_resumed_blocks` and the auxiliary's private `suite[]`, which the standard reader's worker does not read [count: `pp/cdda-worker-vmu_native_passive.i`] | Only for the program that `toy_poll_owner` names (3.3), in play, when the window declines a request (`native_readahead_aux.c` L641-668). How often on the console: [not established] |
| E | Every other lost byte | one overrun, `OVERRUN` at once; the block is read again | Yes. **This is SCI3's rule** (both `finish()`s) |
| F | CRC on take | `toy_crc16_word`, Test 53's assembly loop of four bytes (`sci_stream.c` L243-250, L1149-1150; `FAST_CRC16` follows from mode 66, `sci_stream.h` L14-15) | Speed only. Production engines use the C form |
| G | Placement | `finish()` in section `.toy_pio_payload` (`sci_stream.c` L852; 940 bytes in std [count: map]) | Placement only. `kui_sci_sd_pio_payload` is compiled only in modes 41-47 (`sci_sd_bus.c` L344-345); a host test is the section's only other user (`Makefile.vmu-native-toy-suite` L2503) |

- Both engines end every DMA block the same way: the receiver stops on the overrun behind the CRC, then
  deselect, module reset (MSTP0) and setup again (`sci_stream.h` L59-64; old `finish` and SCI3's `finish`
  L1147-1150). There is no difference here.
- The production engine's own repair (resume, rebuild, refuse, reread) is not compiled in mode 66 [code].

### 3.2 What SCI3 covers and what it does not

| Feature | With SCI3 | Size [count] |
|---|---|---|
| fetch, poll, wait, take, stop, discard, busy, ready, stats, open | **as is** | the base |
| Port claim, release, lent table (`LOAN`, `sci3.c` L64) | **as is** | the base |
| Overrun rule; `blocks`, `polled`, `overruns`, `crc_errors` (the page's row) | **as is**, the same meaning: `blocks` counts DMA blocks and `polled` programmed ones in both engines [code: `sci3.c` L1056, L1159-1163, L1199-1203; old engine `pp/cdda-new-sci_stream.i`] | the base |
| State numbers 0-3 and, for the waits, 5-7 | **as is**: SCI3 keeps the old sliced engine's numbers (`sci3.c` L243) | — |
| A, B, C: sliced waits in the CD music form | **option**: `KUI_SCI3_SLICE` in the CD music form (5.2) | sketch: 14,220, 304 over SCI3 with an empty `token_budget` (13,916) |
| D: verified resume | **not in SCI3**. Leave it out (D1-a) or port it (D1-b) | 764 bytes of the old engine's object; SCI3 form [not established] |
| F: assembly CRC | **not needed**. SCI3's `crc16` is the same formula in C (`sci3.c` L307-311) | speed [not established] |
| G: `.toy_pio_payload` | **not needed** | — |
| The auxiliary's stream, the music, the window, the fixed wait | **outside the driver** | unchanged |
| The worker's and stage's card code | **outside** | unchanged |

### 3.3 The contract with the auxiliary and the scheduler

SCI3 keeps `struct kui_sci_stream_state` and `struct kui_sci_sd_port` from the headers (`sci3.c` L225-243), so
every offset stays. The worker holds some by static assert: `state` 0x470, `toy_suite_active` 0x4AD,
`stats.blocks` 0x4B0, `overruns`, `crc_errors` and `token_errors` 0x4C0-0x4C8, `port.acquired` 0x4EB,
`port.fault` 0x4EC (`vmu_native_passive.c` L1696-1703) [code]. The meaning must stay too.

What the other programs do with the low engine's state, as the standard reader compiles them [code; count:
`pp/cdda-aux-native_readahead_aux.i`]:

| Who | What it does | Old engine | SCI3 as it is | CD music form (5.2) |
|---|---|---|---|---|
| Scheduler | calls `kui_sci_stream_token_budget(bounded)` each visit. `bounded` needs `toy_suite_active` (`retail_async.c` L819-824). That is set only for reads at least 386 sectors into one of Toy Commander's four movie files, from a raw image (`native_readahead_aux.c` L517-536, L630-637). The files are looked for only for the US executable (748,444 bytes, `toy_movie_iso_stage.inc` L72-108, L173-187). When bounded, a visit takes at most one block or two steps and never spins on `PENDING` (`retail_async.c` L845-847) | provided | absent: the only symbol the New link misses [count] | provided |
| Scheduler | passes `TOKEN_LIMIT`, 65,536, to every fetch (L924, L943, L947, L1020) | `token_used` against the current call's limit | bytes left, set at the wait's entry | as the old engine |
| Auxiliary, music seek | saves `token_bounded` and `token_budget`, takes the block if the low engine holds it, else sets 1 and 64 and calls `fetch(block, 65536, true)`, then restores both (`toy_cdda_aux_card.inc` L213-235) | spends `token_budget` | spends `lost` (in this layout, the same word as `token_used`); the auxiliary's writes slice nothing | spends `token_budget` |
| Auxiliary, window seek | the same in a loop: a `PENDING` fetch is retried in the same visit with a fresh 64, until time or steps run out. It clears bits 8 and 16 of `toy_suite_active` meanwhile and restores them (`toy_wire_ahead.inc` L617-672). A `RESET` ends the window (L650). The window runs only on an image whose data track is raw (2,352-byte sectors with a 16-byte header), in any title, with Virtual VMU Off (`native_readahead_aux.c` L655-658, the branch the standard reader compiles [count: pp]; `toy_movie_iso_stage.inc` L115-127, L147, L173-178) | as above | as above | as above |
| Auxiliary, halt during a seek | `state == 5 && position == block` sets state 3 (`toy_cdda_aux_card.inc` L85-87). The halt runs when a game read or a segment change ends the music (L265, L355). Otherwise the state stays, and L306 holds the music back while `state > 4` and it has no seek of its own | `position` is the awaited block from the start wait's entry | `position` changes only after the token (`sci3.c` L1114). The test misses a fresh wait; the music then waits for the low engine's next fetch [inference] | `position` from the entry |
| Auxiliary, its own stream | takes the card over only from state 1 at the block it wants (`toy_cdda_aux_card.inc` L217, L248; `toy_wire_ahead.inc` L630). Sets state 2 while its own DMA runs and 3 when it stops; clears `ready`, `kept` and `arrived` (`toy_cdda_aux_card.inc` L93-96, L202; `toy_wire_ahead.inc` L274-277, L598). Its start needs the saved `sptr` with bits 1 and 3 clear, SCR 0x30, SMR 0x80, BRR 0, no receive or error flag, **the card's select line high**, MSTP0 clear and channel 1 idle (`toy_wire_stream.c` L1054-1063) | `busy()` is state 2. A block ends deselected and set up again (handoff). A failed start deselects | `busy()` the same. A block ends deselected (`sci3.c` L1054, L1148). A failed start leaves the card selected (`sci3.c` L1020-1023) | deselects |
| Auxiliary, refusals | runs only while `port.acquired`, not on `port.fault` or `toy_suite_active` (`toy_cdda_aux_card.inc` L285-286); sets `port.fault` when its own stop fails (L92; `toy_wire_ahead.inc` L266-271) | same fields | same fields | same |
| Auxiliary, the resume's state | tests state 4 (`toy_movie_ahead.inc` L591, L642; `toy_resume_verify.inc` L165) and `state > 4` (`toy_movie_ahead.inc` L801; `toy_cdda_aux_card.inc` L306) | 4 while a resume waits | never 4 (SCI3 spec §10 item 6) | never 4 (D1-a) |
| Auxiliary, the resume's bits | sets bits 8 and 16 of `toy_suite_active` around a staged delivery (`toy_resume_verify.inc` L159-186) | the resume reads them; `stop` clears them | ignored | ignored; `stop` clears them |
| Auxiliary, other fields | passes `sptr` (the SPTR value saved at open) to its own stream's start (`toy_cdda_aux_card.inc` L169; `toy_wire_ahead.inc` L577). In the Toy Commander's movie path it bounds extra deliveries by `stats.polled` (`native_readahead_aux.c` L710-728; `toy_resume_verify.inc` L110-119) and adds `stats.toy_resumed_blocks` to two counters of its own | set at open; `polled` counts programmed blocks | the same meaning (`sci3.c` L1235, L1056); `toy_resumed_blocks` stays 0, so those two counters stay 0 | same |
| Auxiliary, interrupt route | "The resident passes the SCI's interrupt on, and keeps its level, exactly while its stream is in this state" (state 2, `toy_cdda_aux_card.inc` L200-201) | `retail_async.c`, unchanged | same | same |
| Route re-bind | finds the low resident's SCI descriptor through a fixed entry offset and checks its magic, version, size, callback and storage (`toy_wire_stream.c` L898-931). The descriptor is in `retail_resident.S` (L887), not in the driver | — | addresses move; the lookup does not assume them | same |
| Worker's page 2/2 | `SD BLOCKS PIO OVR CRC` | counts | same meaning | same |

The auxiliary touches no other field of the stream's state [count: every `stream` field named in
`pp/cdda-aux-native_readahead_aux.i`]. Nobody outside the old engine reads `token_used`, `token_polled`,
`stop_failed`, `saved[]`, `wire[]` or `rdr[]` in mode 66 [code: grep; the other users are Windows CE and Toy
modes 26-28]. Those are internal. The CD music form
still uses the old engine's fields for them, so that the host comparison (6) can compare field by field.

### 3.4 The Legacy resident

- Its text is the production Background Legacy text rearranged without a change of behaviour: a union in
  the counters, `goto` for `return`, two stores reordered (`pp/` diffs) [code].
- K-UI launches every CD music module with Background New (X): `cdda_reader ? KUI_RETAIL_READER_ASYNC`
  (`games_retail.c` L2106) [code]. New is "BACKGROUND X - SDK SCI / PIO CACHE" (`retail_stage.c` L1683)
  [code]. CD music On with Background Legacy (Y) is refused (`games_retail.c` L1169-1173; the owner's
  decision in `cdda-normal-use-plan.md` L558-560) [code; records]. So the Legacy resident of a CD music
  module does not run [inference].
- SCI3 would link into it: 15,124 → 13,768 bytes, free 0 → 1,344, stack 252 → 212 [count, all 15]. These
  equal the SCI3 spec's Background Legacy figures (`sci3-spec.md` 14.1) [records].
- Recommendation (D2): leave it on the old driver. Its bytes then stay (7.2).

### 3.5 The accepted CD music rules, one by one

None of them lives in `sci_stream.c` or `sci_sd_bus.c`: no CD music switch is named in those four files
[code: grep of `KUI_*` in `sci_stream.c/.h`, `sci_sd_bus.c/.h`].

| Rule [records: `accepted-progress.md`] | Where it lives [code] | What SCI3 changes |
|---|---|---|
| Standing-stream rule, `cca6e3320613` (L1261) | auxiliary (`KUI_TOY_WIRE_STAND`) | nothing, if 3.3 holds [inference] |
| AUDIO64, `77d257cadb52` (L1238) | worker | nothing |
| Fixed wait behind a lost byte of the music stream, `25e890cc3fde` (L1119); every stream, `f44a296bc308` (L568-572) | auxiliary (`KUI_TOY_CDDA_WAIT`, `..._WAIT_ALL`) | nothing: the low engine has no such wait |
| Music block with one lost byte rebuilt from its CRC16 | auxiliary's stream (`toy_cdda_aux_card.inc` L20-24; `toy_wire_stream.c`) | nothing |
| Serial route re-bind, `e6a7c70c3103` (L582) | auxiliary and stage (`KUI_TOY_ROUTE_REBIND`) | the descriptor moves; the lookup finds it (3.3) |
| TMU2 set back, `5e4a7842d3c6` (L533) | stage | nothing |
| MagForce's stack window, `4cb9553b3834` (L549) | stage, with two words of the New resident found at build time by `tools/game_stack_symbols.py` | the words move; the tool finds them again (4.6) |
| Stream ports, `87b0cf7e4123` (L498) | worker (`KUI_TOY_CDDA_SHARE`) | nothing |
| EDC rule (Test 105), `0b7ba38f8142` (L598) | auxiliary (`TOY_WIRE_SHUT`) | nothing |
| Timer rule (Test 104), `1693ca28a8cd` (L783) | auxiliary and worker | nothing |
| Room rounds, `f32be88a41f8` (L902) and `99d6c6eb6b93` (L518) | auxiliary and worker | nothing |
| Port split, low keep (E1B) | stage | nothing |
| The card lease from the bottom of the game's pool | descriptor and stage | nothing: SCI3 changes code inside the low resident, not the lease |

### 3.6 What can still differ: time per block [code; not established]

- SCI3 waits for TDRE, RDRF and TEND together, at most 16,384 reads (SCI3 spec §10 item 3). The old bus
  waits for each in turn.
- SCI3's take turns every block from wire order and computes the CRC in C, byte by byte (`sci3.c`
  L1185-1216). The old take turns DMA blocks only and uses Test 53's assembly CRC (3.1 F).
- So SCI3's take is likely slower per block [inference]. By how much is [not established]. A host
  instruction count is possible; it was not asked for (12).

## 4. Room and stack, measured

All figures are counts of scratch links in the scratch tree. Nothing here ran. "Free" is the SCI3 spec's
measure: the hook stack's bottom minus the end of the resident's data (`sci3-spec.md` L123).

### 4.1 Today, all 15 readers [count: `readers/room-today.txt`]

| Readers | New resident: code, free | Legacy resident: code, free | Auxiliary: free code | Worker: free |
|---|---|---|---|---|
| std, V, V′, M, S | 15,868, **0** | 15,124, **0** | 320 | 3,200 |
| Expendable, F, H, I, L | 15,868, 0 | 15,124, 0 | 320 | 3,456 |
| CART | 15,868, 0 | 15,124, 0 | 320 | 2,976 |
| G | 15,868, 0 | 15,124, 0 | 320 | 3,328 |
| D | 15,868, 0 | 15,124, 0 | 320 | 2,688 |
| C | 15,868, 0 | 15,124, 0 | 320 | 2,656 |
| J | 15,868, 0 | 15,124, 0 | 320 | 1,696 |

The New resident has 4 bytes of alignment before its data, the Legacy 12 [count]. The early-SDK CART study's
"4 bytes free" is the first (`cdda-early-sdk-cart-disc-stop-study.md` L44-46, L306) [records].

### 4.2 With SCI3, all 15 readers [count: `links/room15/sizes-15.txt`; `links/sizes-std.txt`]

`scripts/room15.sh` relinked each reader's two residents from its own build log, with the sketch in New and
plain `sci3.c` in Legacy. All 15 give the same figures:

| Low resident | Code | Free | End of data |
|---|---|---|---|
| New, today | 15,868 | 0 | 0x8c007e80 |
| **New, SCI3 with sliced waits in the CD music form (sketch)** | **14,220** | **1,632** | 0x8c007820 |
| Legacy, today | 15,124 | 0 | 0x8c007ba0 |
| Legacy, SCI3 (not proposed; D2) | 13,768 | 1,344 | 0x8c007660 |

Measured for std only [count: `links/sizes-std.txt`]:
- New, SCI3 with an empty `token_budget` (the least that links): 13,916, free 1,952. A floor, not a reader:
  its waits never slice.
- Legacy, SCI3 with SCI3's own slices: 14,092, free 1,024 (the SCI3 spec's figure).

`.bss` is 128 bytes in all of them [count].

**The sketch** (`src/sci3-toy-sketch.c`, written by `scripts/make_toy_sketch.py`; diff `links/sci3-toy-sketch.diff`)
is a measuring device, not the option's code [design]. It has items 1, 3 and 7 of 5.2 and part of item 2: the
budget is `token_budget`, the switch `token_bounded`, the API is the old engine's, and `stop` clears
`token_bounded` and bits 8 and 16. It still keeps the bytes left and the block in `saved[0..1]` and three flags
in `wire[0]`. Items 4, 5, 6, 8 and 9 are not in it. The full form should land within tens of bytes of
14,220 [inference]; stop rule 3 in 5.6 bounds it.

### 4.3 Stack [count: `links/stack-std.txt`]

- The hook stack is 352 bytes in both residents (0x8c007e80-0x8c007fe0 New, 0x8c007ba0-0x8c007d00 Legacy)
  [count: `nm`].
- The repository's walk (`tools/check_retail_stack.py`) cannot walk the CD music New resident as it is: the
  low resident's failure handler jumps into the worker's terminal through a pointer
  (`vmu_native_background_resident.c` L234), which the walk's table does not list. The spec's copy
  (`scripts/stack_gate_cdda.py`) counts that call as the walk counts the menu return, a jump out, in both
  columns. The CD music recipe does not run the walk [count: `make -n`].

| Resident | Deepest today | With SCI3 | Path with SCI3 |
|---|---|---|---|
| New (sketch and floor) | 212 | **196** | interrupt, deliver, deliver_work, cursor feed, locate |
| Legacy | 252 | 212 | the SCI3 spec's figure |

Today's deepest New path goes through `kui_sci_stream_fetch`, `stop_card`, `command` and the bus's
`transfer`. With SCI3 the driver is no longer on the deepest path [count].

### 4.4 The lent functions [count: `links/lent-std.txt`]

Their depth counts on the borrower's stack:

| Function | Today | With SCI3 |
|---|---|---|
| `kui_sci_sd_acquire` | 0 | 32 (its last step can call the release) |
| `kui_sci_sd_release` | 12 | 20 |
| `select_card` | 8 | 0 |
| `transfer` | 24 | 8 |
| `loan_ticks` | 0 | 0 |
| Deepest | 24 | **32** |

These equal the SCI3 spec's Background figures. 8 bytes deeper at worst. No gate of the CD music recipe
measures the borrower's stack [count: `make -n`]; it is unmeasured (12).

### 4.5 What the verified resume costs today [count: `links/resume-cost.txt`]

The New resident's preprocessed `sci_stream.c`, compiled with its own flags without LTO, is 4,238 bytes of
code and constants. With the resume's four tests set false it is 3,474. **764 bytes.** That is an object,
not the linked reader. What a resume would cost in SCI3 is [not established].

### 4.6 The stage's words from the resident [count: `gates/`]

- The three symbol tools of the recipe ran on the sketch links of std, CART and D: exit 0 in all nine runs.
  Their headers differ from today's in addresses only, for example `KUI_VMU_OBSERVE_LOW_HEAP_HOOK`
  0x8c0073e8 → 0x8c007130, `KUI_NATIVE_GAME_STACK_PAIR` 0x8c0074e4 → 0x8c00722c, `KUI_PUTBACK_SDK_VARIABLES`
  0x8c007e00 → 0x8c0077a0, `KUI_VMU_OBSERVE_LOW_SD_LEASE` 0x8c007528 → 0x8c007270
  (`gates/symbol-headers-std.diff`).
- `.vmu_sd_lease` is 956 bytes today and 952 with SCI3 [count: maps].
- No other gate of the recipe (package, VGA) ran on a sketch (12).

### 4.7 SCI3's object is stage 1's object [count: `links/same-object.txt`]

`sci3.c` at `2b6b9115` (the console-run stage 1 reader's source) and at `814d9fb7` compile to the same code,
data and relocations with the stand-alone New flags and with both CD music residents' flags: 3,092, 3,284 and
3,312 bytes.

## 5. Design

### 5.1 The switch: a test recipe [design; count]

- **Name.** `Makefile.vmu-native-toy-suite-sci3-test`. It follows `Makefile.native-standalone-sci3-test`.
  It is not a reader input (1.3). `KUI_SCI3` defaults to 1 there; with 0 it is the delivered recipe.
- **Mechanism** (draft: `recipe/Makefile.vmu-native-toy-suite-sci3-test`):

```make
KUI_SCI3 ?= 1
include Makefile.vmu-native-toy-suite
ifeq ($(KUI_SCI3),1)
SCI3_NEW_OBJ := $(BUILD)/resident/src/loader/sci_stream.o
ifneq ($(words $(filter $(SCI3_NEW_OBJ) $(BUILD)/resident/src/loader/sci_sd_bus.o,$(RESIDENT_OBJ))),2)
$(error SCI3 replaces the New resident's sci_stream.o and sci_sd_bus.o, and its list lacks one)
endif
LEGACY_OBJ := $(LEGACY_OBJ)
override RESIDENT_SRC := $(filter-out src/loader/sci_sd_bus.c,$(RESIDENT_SRC))
ifneq ($(filter $(BUILD)/resident/src/loader/sci_sd_bus.o,$(RESIDENT_OBJ)),)
$(error the New resident's list still holds sci_sd_bus.o)
endif
ifeq ($(filter $(BUILD)/legacy/src/loader/sci_sd_bus.o,$(LEGACY_OBJ)),)
$(error the Legacy resident's list lost sci_sd_bus.o)
endif
$(SCI3_NEW_OBJ): RESIDENT_FLAGS += -DKUI_SCI3=1 -DKUI_SCI3_SLICE=1
$(SCI3_NEW_OBJ): src/experimental/sci3/sci3.c
	@mkdir -p $(@D)
	$(CC) $(RESIDENT_FLAGS) -MMD -MP -c src/experimental/sci3/sci3.c -o $@
else ifneq ($(KUI_SCI3),0)
$(error KUI_SCI3 must be 0 or 1)
endif
```

  - `sci3.c` is compiled into the New resident's own `sci_stream.o`. That target carries the frozen Test 66
    flags (`Makefile.vmu-native-toy-suite` L381). A new object path would not: it would take the later wire
    stream switches.
  - `override RESIDENT_SRC` drops `sci_sd_bus.c` from the New link. `RESIDENT_SRC` is set with `override` in
    `Makefile.vmu-native-background` L7-10, and the link reads `$(RESIDENT_OBJ)` when it runs
    (`Makefile.vmu-toy` L63, L177-187).
  - `LEGACY_OBJ := $(LEGACY_OBJ)` freezes the Legacy list first. It is derived from `RESIDENT_SRC` when used
    (`Makefile.vmu-native-dual-readers` L15-16).
  - The first check stops make unless the New list holds both objects. The two after-checks stop make if
    the override did not take or the Legacy list lost its bus. `RESIDENT_OBJ` and `LEGACY_OBJ` are
    recursive (`Makefile.vmu-toy` L63-64; `Makefile.vmu-native-dual-readers` L15-16), so the checks read the
    lists as the links will.
- **What a dry run shows**, std's switches into one folder (`scripts/recipe_check.sh`; `recipe/make-n/`)
  [count]:
  - `KUI_SCI3=0`: every command equals the delivered recipe's (0 changed lines).
  - `KUI_SCI3=1`: exactly two commands change (`recipe/make-n/token-diff.txt`). The compile of
    `resident/src/loader/sci_stream.o` loses `src/loader/sci_stream.c` and gains `-DKUI_SCI3=1
    -DKUI_SCI3_SLICE=1 src/experimental/sci3/sci3.c`; every other flag is the same. The New link loses
    `resident/src/loader/sci_sd_bus.o`. That object is still compiled (its rule was read before the
    override), but not linked.
- **Two traps, both shown** [count]:
  - A plain `RESIDENT_SRC :=` is ignored. Without the after-checks (`recipe/unchecked/Makefile.trap-no-override`)
    make runs: the compile changes, the New link keeps `sci_sd_bus.o`, and the bus would be linked twice.
    With them (`recipe/Makefile.trap-no-override`) make stops: "the New resident's list still holds
    sci_sd_bus.o".
  - Without the freeze and the after-checks (`recipe/unchecked/Makefile.trap-no-legacy-freeze`) the Legacy
    link loses its `sci_sd_bus.o` too. With the checks make stops: "the Legacy resident's list lost
    sci_sd_bus.o".
  - Neither make run printed a warning in the passing cases (every `.err` file of `recipe/make-n/` is empty but
    the two stops).
- **Fresh build folders only.** The New resident's `sci_stream.o` and `.d` exist in both forms. The build
  script refuses a folder that is not empty [design].
- **Build script.** `docs/evidence/cdda-stream-ports-round-1/build.sh` names its recipe at L11. The build
  takes a copy into its own evidence folder with the recipe as a variable (default the delivered one) and
  the same switches [design].
- **Turning the switch on in a delivered recipe** stays the owner's decision after C1, as in the SCI3 spec
  (L868-869) [records].

### 5.2 The option: `KUI_SCI3_SLICE` in the CD music form [design]

When `sci3.c` is built with the CD music layout (`KUI_TOY_SUITE_ASYNC_DEMAND`), `KUI_SCI3_SLICE` takes the old
engine's form below. Otherwise SCI3's own form is unchanged, byte for byte (7.1). SCI3's own form cannot serve
here: in this layout its budget word is `token_used` (`sci_stream.h` L153), and the auxiliary's writes would
slice nothing (3.3).

Each item copies the old engine (`pp/cdda-new-sci_stream.i`). The host comparison (6) holds the build to it.
Items marked **contract** are seen by other programs; the rest keep the field-by-field comparison exact.

1. **API (contract).** `kui_sci_stream_token_budget(bool bounded)`: `token_bounded = bounded;
   token_budget = KUI_SCI_STREAM_TOKEN_SLICE` (64). No `kui_sci3_budget`. No `kui_sci_stream_token_pending`:
   no CD music caller exists (3.1 C).
2. **Storage.** The budget is the byte `token_budget`; "bounded" is `token_bounded` (**contract**: the
   auxiliary writes both). `token_used` (the `lost` union) counts a wait's bytes up from 0, from the wait's
   entry. `token_polled` and `stop_failed` keep the polled flag and the stop's failure. Nothing in
   `saved[]` or `wire[]`.
3. **Spending.** While bounded, each clocked wait byte spends one budget byte; the stop's and start's waits
   check the port's health at every byte and end in `RESET` when it fails. A token wait that spent its
   budget with every byte idle and the limit not reached: deselect, then `PENDING`, or state 3 and `RESET`
   if the port is unhealthy after the deselect. Any other end without the token is a token error: state 3,
   `token_errors` + 1, `TOKEN` or `RESET`. A spent stop or start wait deselects, then `PENDING`. A wait
   whose limit and budget end on the same byte ends as a failure, in both engines.
4. **`position` (contract).** The start wait sets `position = lba` on entry. CMD18 keeps it. A wait is
   resumed only for the same block: `state == 5 && position == lba` resumes the token wait;
   `state == 7 && position == lba` resumes the start wait with no `stop_card` before it. A stop wait is
   resumed by the next fetch whatever its block, as in both engines today.
5. **A failed start (contract).** Deselect. Then state 0 (closed) unless `PENDING`. Return `COMMAND` when the
   limit ran out, `RESET` when the port went unhealthy. Reasons: the window's seek reads `RESET` as the end
   of the window (`toy_wire_ahead.inc` L650) [code]; and the old engine leaves the select line high in
   state 0. Who else meets the select line in state 0 (a loan; the auxiliary's stream start, which refuses
   a selected card, `toy_wire_stream.c` L1056, but takes over only from state 1) was not traced [not
   established]. Copying the old engine makes that trace unnecessary [design].
6. **Polled.** Kept from the first call only when a token wait is resumed. Every other fetch takes the new
   call's flag, a resumed start wait included.
7. **Stop (contract).** Clears `token_bounded` and bits 8 and 16 of `toy_suite_active`. Its card work ends in
   one visit.
8. **Open** clears none of these fields.
9. **Limits.** 50,000 bytes for the start's wait, 200,001 for the stop's, the caller's limit (65,536 today)
   for the token. A resumed token wait is measured against the current call's limit. SCI3 already uses the
   first two limits (`START_IDLE_BYTES`, `STOP_BUSY_BYTES`, `sci3.c` L118) [code].
10. **Where it builds.** `#error` when `KUI_TOY_SUITE_ASYNC_DEMAND` is set without `KUI_SCI3_SLICE` (the
    auxiliary requires sliced waits, `toy_cdda_aux_card.inc` L34-35). `#error` for any Toy suite mode other
    than 66.

### 5.3 The verified resume (D1) [design]

- **D1-a, recommended: leave it out.** A lost byte in the US Toy Commander's movie path through the low
  engine is then one overrun and a reread, as everywhere else. Reasons:
  1. It can run only for one program, from a raw image, when the window declines a request (3.1 D) [code].
  2. The auxiliary's staging and EDC check (`toy_resume_verify.inc`) stay. A failed staged block is read
     again. The loss is time, not data [code].
  3. The code already handles "no resume" as the common case: with a cooked image it never runs today
     [code: 3.1 D; inference].
  4. It is the smallest change, and C1 can test it.
  - The normal-use plan also names leaving the resume out (`cdda-normal-use-plan.md` L360-370). That is about
    the auxiliary's staging room in the arena. D1-a does not free that room [records; code].
- **D1-b: port it** as an option of its own (`KUI_SCI3_TOY_RESUME`), in its own commit, with host scenarios
  and a console check. It is a port of accepted code: high effort. Its size under SCI3 is not known; today
  it is 764 bytes of object.
- Either way the US Toy Commander is in C1 (8.1).

### 5.4 What does not change [design]

`retail_async.c`, the auxiliary, the worker, the stage, the Legacy resident, the linker script, K-UI, every
other recipe and every other reader's bytes. SCI3 spec stop rule 7 applies: if any other file must change
for the New resident to link or pass, stop and report.

### 5.5 Commits [design]

One behaviour change per source commit. Evidence and documents in their own commits.

1. **`sci3.c`: the CD music form of `KUI_SCI3_SLICE`** (5.2), with the two `#error`s. No recipe turns it on,
   so no reader changes. This commit moves the digest.
2. **Tests: the CD music engine pair and its faults** (section 6). Test files and their target in the main
   `Makefile`, which is not a reader input (1.3: L60 names only `Makefile.*`).
3. **`Makefile.vmu-native-toy-suite-sci3-test`** (5.1). Not a reader input.
4. **Evidence**: the proofs (7), sizes, host results, the build script.
5. **The pin** in `config/distribution.json`, after the proofs, in its own commit as `83de8469` was.
6. **The record** (documents).

Dropped from the earlier draft: a page row of extra counters. Page 2/2 already shows the low engine's four
counters (2.3), in both builds.

### 5.6 Stop rules [design]

1. With the switch off, any delivered reader's bytes change: stop.
2. Any program but `resident-sci.elf`, `stage.elf` and `entry.elf` changes between the switch-off and
   switch-on builds: stop (7.2).
3. The New resident with the option is more than 200 bytes larger than the sketch (14,420): stop and report.
4. A host scenario differs outside the allowed list, or a fault goes uncaught: stop.
5. A recipe gate fails on the SCI3 build: stop.

### 5.7 The gates the SCI3 build must pass [design]

The recipe's own: the three symbol tools, `tools/record_build.py`, `tools/runtime_package.py build` and
`verify`, `tools/check_native_test_vga.py` [count: `make -n`]. Added: `make test-sci3`, `make test-sci3-faults`
and `make test-game-vga`.

## 6. Host tests

All host-checked. None of it is a console result.

### 6.1 The model

SCI3's model (`tests/sci3_model.h`; runner `tests/run_sci3.sh`; faults `tests/run_sci3_faults.sh`) [code].
`run_sci3.sh` builds today's driver with the Background flags only, not mode 66 [code]. Commit 2 adds a pair:
- **the old engine**: `sci_stream.c` and `sci_sd_bus.c` with the New resident's mode 66 flags and the CD music
  layout. On the host the old engine takes its C CRC (`sci_stream.c` L1149). Whether it builds on the host as
  it is: [not established] until commit 2;
- **SCI3** with `KUI_SCI3_SLICE` in the CD music form.

### 6.2 Scenarios

Each call records the result, `state`, `position`, `token_used`, `token_budget`, `token_bounded`,
`token_polled`, `stop_failed`, `toy_suite_active`, `ready[]`, `kept`, `arrived`, `fill`, `ready_lba[]`,
`kept_lba`, `sptr`, `saved[]` (channel 1's registers during a block), the port's `acquired` and `fault`,
the card's select line after the call, every counter, the card's command counts, every byte the card saw
and the 512 bytes each take returns. On the SCI3 side every call also checks that `wire[]` stays 0.

1. 64 blocks by DMA, then by programmed bytes.
2. A token wait longer than 64 bytes with `token_budget(true)`: several visits, resumed for the same block;
   the card deselected between visits.
3. The same with the budget set by direct writes and restored, as a music seek does.
4. The window's loop: a `PENDING` fetch retried in the same visit with a fresh 64.
5. A token wait abandoned for another block: stop, then start.
6. A stop wait longer than 64 bytes, carried by later fetches; a failed CMD12 remembered across visits.
7. `stop` with `token_bounded` and bits 8 and 16 set: one visit; all three cleared.
8. A start wait longer than 64 bytes, resumed for the same block with another polled flag. Failure at 50,000
   bytes: card deselected, state 0, `COMMAND`; the same with the port made unhealthy: `RESET`.
9. A music halt during a seek's token wait after a fresh CMD18: the halt's test matches and sets state 3;
   the next fetch stops and starts.
10. A halt during a start wait: the state stays 7, as today.
11. The auxiliary's own DMA: state 2 written from outside, `busy()`, then `poll` with the channel running and
    after it stopped (both engines treat it as a foreign channel).
12. A lost byte: one overrun, the block read again.
13. A lost byte with the resume's conditions set (bit 8, a wire block, a request token).
14. `port.fault` set from outside: every later call.
15. A lent claim and release between two blocks.
16. `open` after a wait with `token_bounded` and `token_budget` set.
17. `token_budget(false)` with `token_budget` still 64: no slicing.
18. A resumed token wait called with another limit (no caller does this today).
19. The take-over's conditions: after every call that returns with state 1, the port meets the
    auxiliary's stream start (`toy_wire_stream.c` L1054-1063): the saved `sptr` with bits 1 and 3 clear,
    SCR 0x30, SMR 0x80, BRR 0, no receive or error flag in SSR, the select line high, MSTP0 clear, channel 1
    idle (CHCR1 bits 0-2 clear, DMAOR bits 0-2 equal to 1). Checked after the DMA and the programmed blocks
    of scenarios 1-4.

### 6.3 Comparison and allowed differences

Call by call, every recorded field equal. After a latched port fault, results only (SCI3 spec §10 items 2, 5
and 10 change what follows a fault). Allowed differences, listed before the run; every other line fails:
- SCI3 spec §10 items 1, 3, 4, 7, 8, 9, 10, 11 and 12, which neither the card nor a caller that follows the
  interface can see, and items 2 and 5, which show only after a fault (`sci3-spec.md` L750-752);
- scenario 13: today a resume, with D1-a an overrun (§10 item 6);
- the areas' bytes, `wire[]` and `rdr[]` are not compared. The old engine stores a programmed block turned
  and marks each area in `wire[]`; SCI3 stores every block in wire order and turns it at take (§10 item 7).
  The bytes each take returns are compared. No other program reads these three (3.3);
- no difference in the per-block module reset: both engines do it (3.1).

### 6.4 Deliberate faults

Each is a mutant of the CD music form; each must fail at least one scenario:
1. `position` set only after the token (SCI3's form): scenario 9.
2. polled kept for a resumed start wait: 8.
3. the card left selected on a failed start: 8.
4. `COMMAND` for `RESET` on an unhealthy port at a failed start: 8.
5. `open` clearing `token_bounded` or `token_budget`: 16.
6. the budget kept in `lost` (SCI3's storage): 3.
7. a flag written to `wire[0]`: 2 (SCI3's check that `wire[]` stays 0).
8. the budget not spent while bounded: 2.
9. `PENDING` with the card still selected: 2.
10. a wait resumed for another block: 5.
11. `stop` not clearing `token_bounded`: 7.
12. `stop` not clearing bits 8 and 16: 7.
13. `token_budget(false)` still bounding: 17.
14. `stop_failed` lost across visits: 6.
15. a spent budget giving `TOKEN` for `PENDING`: 2.
16. a programmed block that ends with the card still selected: 19.

### 6.5 Pass

Every scenario matches outside 6.3. 16 of 16 faults caught. `make test-sci3` and `make test-sci3-faults` still
pass for SCI3's other forms.

## 7. Proofs for the build

### 7.1 With the option off, every accepted reader keeps its bytes

| Readers | How | Expected |
|---|---|---|
| 15 CD music readers | `docs/evidence/cdda-deep-fighter-diag-a-build/scripts/h1.sh` from a clean worktree, as `7701ef8c` (a) did | all equal `reader-builds-c3.txt` |
| Fix A, diag A | their two tools, as `7701ef8c` (b) did | `194f92e6…`, `765c265d…` |
| Six SD readers, SCI4 physical | `tools/build_vga_sd.py --revision 5032d31d211d`; `tools/build_sci4_physical.py --revision 9209cc9e1e42` | delivered bytes; `3110e06f…` |
| CD music reader `2169b7ca8619`, dual `f8807cb16561`, Test 84, physical root, 24 Windows CE recipes | diag A's `readers.sh`, as `7701ef8c` (d) did | packaged bytes; 0 differ |
| Toy and MDK2 adapters | their recipes as `tools/build_native_cdda_compat.py` runs them, before and after commit 1, with one fixed build ID (`readers.sh`'s method). Their recipes do not name `sci3.c` [code: `Makefile.toy_pilot`, `Makefile.mdk2_cdda`] | before = after. The tool stamps the commit as the build ID (L38), so a rebuild to the SHA-256 pinned in `config/distribution.json` is [not established] |
| SCI3's other uses | `scripts/same_object.py` on `sci3.c` before and after commit 1, with the flags of the stand-alone, lite paced and SCI4 physical test recipes (`KUI_SCI4` 0 and 1) and the host builds | identical code, data and relocations |

The SD readers' and SCI4 physical's tools replay recorded sources (`7701ef8c` README, "Limits"). They check
the tools, not the new `sci3.c`. The same-object row checks the new `sci3.c` for SCI4 physical's profile
[records; design].

### 7.2 The SCI3 build against its own switch-off build

Built from the same commit with the test recipe, `KUI_SCI3=1` and `0`, into new folders [design]:
- `resident-legacy.bin`, `native-ra-aux.bin` and `.reloc`, `native-worker.bin` and `.reloc`, `worker.bin`,
  `vmu-sd-profile.bin`: identical [design; inference from 2.2: none reads the New resident].
- `resident-sci.bin`: the change.
- `stage.elf` embeds the New resident and takes the words the three symbol headers name; `entry.elf`
  embeds `stage.bin` (`retail_entry.S` L415) [code]. They may differ only there and in the sizes that
  follow. Every other differing word is accounted for, as `7701ef8c`'s `c/sci4-physical-account.txt`
  accounts SCI4 physical [design].
- The `KUI_SCI3=0` module equals `78b9fec622e6`'s delivered bytes (the standard reader's label as build ID).

### 7.3 The reader-inputs pin

Commit 1 moves it (1.3). Run 7.1 at commit 1, then pin the printed digest in commit 5, as the merge did
(`83de8469`) [design].

### 7.4 VGA

The SCI3 reader's stage changes only through the New resident's image and addresses [count: 2.2]. Run
`make test-game-vga` and `tools/check_native_test_vga.py` on the SCI3 build (the recipe runs the second
itself). Its VGA catalog must equal the delivered standard reader's, as the Looney Tunes L1 spec's H9
(L284) and diag A's H10 did [design]. Merge current Main into the branch first, as AGENTS.md asks.

### 7.5 K-UI

- The standard reader is admitted by descriptor: dual descriptor 1, session descriptor 0, map slots, the
  Background module match for the reader, the card emulation mode with Virtual VMU Off (`games_retail.c`
  L1484-1488). No build, size or CRC is pinned [code]. **No K-UI change** [code].
- **Proof on the packaged bytes** [design]. A wrapper over `docs/evidence/cdda-b1-map-round/admission_harness.py`'s
  functions with `--gui 8132389774cc` (they are K-UI's own admission functions at that commit). Run it on the
  SCI3 file and the delivered standard file. Every answer must be equal, and L1484-1488 must hold for both.
  Diag A's H11 is the precedent (`cdda-deep-fighter-diag-a-build/h11-admission-8132389774cc.txt`).
- CART is admitted by title descriptor; Expendable and C to S are pinned by build, bytes and CRC-32 (2.1).
  Moving one of the pinned readers to SCI3 needs a K-UI build with a new pin, under the gui-lines rules. Not in
  C1.

### 7.6 gui-lines

C1 brings no K-UI. `python3 tools/check_gui_lines.py --installed-has REV` takes one commit (L19, L162), so
it runs three times: for `3b9385f0698b`, `618a538c14e8` and `6a3aecb173cf`, the commits the standard route's
admission named in the B1 map round (`cdda-b1-map-round.md` L83-86). All three are in the installed K-UI
`8132389774cc` [count: `git merge-base --is-ancestor`]. The
README tells the owner to confirm that the Diagnostics page's first line names `8132389774cc` [records:
`docs/gui-lines.json` `installed`]. It never asks for a photo of that line.

## 8. Console stages

### 8.1 C1: the standard CD music reader with SCI3 [design]

- **Question.** Does the standard CD music reader play its settled titles the same with SCI3's driver in its
  New resident?
- **Files.**
  - `1-SCI3/KUI/apps/games/retail-native-cdda.kui`: the test build, labelled with its source commit.
  - `2-CONTROL/KUI/apps/games/retail-native-cdda.kui`: the delivered `78b9fec622e6` (file 380,096 bytes,
    SHA-256 `3d55f24f…`; payload 380,032 bytes, CRC-32 `CBA66E0A` as `launch-timing.txt` records it). The
    `KUI_SCI3=0` build equals it (7.2), so it is the same-commit control the SCI4 spec asks for
    (`sci4-spec.md` L912-915). It also restores the accepted reader at the end.
  - `KUI/SURVEY/STREAM.TXT`: a new blank report file with its own ID (`tools/toy_survey.py blank`), as recent
    CD music rounds had (`cdda-combined-19dec.md` L59-61; `cdda-looney-tunes-l1-delivery.md` L19).
  - No K-UI. The README names `8132389774cc` for the Diagnostics first line.
  - The ZIP's name carries the CST date and time and the SCI3 build's label (AGENTS.md).
- **Settings.** Background loading New (X), CD music On, Virtual VMU Off, RAM patches Off. Cold boot from CD.
- **Games**, one launch each, no video:
  1. MagForce Racing (US, T40208N, `FF1143D5`), on SCI3: one race. It is also the stack-window rule's title.
  2. Jet Coaster Dream (J, T40902M, `8075A988`), on SCI3: one ride.
  3. The US Toy Commander (executable 748,444 bytes, CRC-32 `CDC493B3`), on SCI3: the intro movie to its end,
     not skipped, then one mission with music. From a raw image its movies are the only place the scheduler
     slices the low engine's waits (3.3). From a cooked image (page 2/2 says `ID0`) the run covers what the
     other two cover.
  4. Control: copy `2-CONTROL`'s file over it; MagForce Racing again, one race.
  5. Second control, if the owner chooses it (D4): the US Toy Commander on the delivered file, as in 3. It last
     ran on a CD music reader in round 1 (`f178e0bc09d5`, 5 December, `accepted-progress.md` L59-66). No record
     of it on `78b9fec622e6` was found [records: grep], so without this control a Toy Commander failure on SCI3
     has nothing to be read against.
  - MagForce Racing and Jet Coaster Dream are accepted on `78b9fec622e6` (19 December: "Ran okay", report saved)
    [records: `accepted-progress.md` L149-164; `cdda-combined-19dec.md` L69-75].
- **At the end of each launch.** The report gesture: both triggers fully pressed with A, B, X and Y, held for
  about three seconds (`vmu_native_passive.c` L913-923, L1224-1243). The two report pages alternate
  (L1865-1880). Photograph page 2/2: its title line (`ID1` or `ID0`) and its `SD BLOCKS PIO OVR CRC` row.
  The values are hexadecimal. Then Start returns to K-UI, as the page says.
- **Bring back.**
  1. `launch-timing.txt` first. For each launch it records `build:` (K-UI), `image:`, `reader:`,
     `virtual_vmu:`, `source_module_path`, `source_module_build` and `metric.module_crc32`, as the 19 December
     record does (`docs/evidence/cdda-combined-19dec/console-2026-12-19/launch-timing.txt` L1308-1423).
  2. `STREAM.TXT`.
  3. The page 2/2 photos, one per launch.
  4. One line per game: music heard where the accepted run had it, how far it got, any stop page (a photo of
     it).
- **Pass** [design]:
  1. Each launch names K-UI `8132389774cc` and the build and CRC of the file meant for it.
  2. Each game reaches the point above with music where its accepted run had it, and no stop page or hang.
  3. MagForce Racing, against its control (`sci3-spec.md` L1320-1325): CRC not above the control's; OVR as a
     share of BLOCKS not above twice the control's, or 1 in 100 if the control's share is under 1 in 200.
  4. Jet Coaster Dream, with no control (the stage 1 rule, `sci3-spec.md` L1284-1287): CRC 0 expected, and any
     CRC is read before a decision; OVR not above 5% of BLOCKS. For scale: the low reader's overrun rate was
     2.06–2.11% in ChuChu Rocket and KOF in Tests 89 and 90 (`cdda-normal-use-plan.md` L125-132) [records].
  5. The Toy Commander: the movie plays through and the mission starts with music. If page 2/2 says `ID1`, the
     resume could run in the old engine, and the old engine does not count a resumed byte as an overrun [code:
     its `finish`]. Then OVR is read, not judged.
  6. PIO as a share of BLOCKS is read against the control's. There is no rule for it.
- **Fail.** A stop page, a hang, or music missing where the accepted run had it. Read it against the
  control before anything else is stacked (AGENTS.md: isolate or revert). For a hang with no page, read
  `docs/lease-starves-pool.md` first.
- **Not measured in C1.** Load time (no video), repeat launches, Virtual VMU On, saves, the other 14 readers.

### 8.2 Later stages [design]

- **C2, CART.** Only when a CART fix needs the room (9.6). CART is admitted by title descriptor, so it needs no
  K-UI change. Its GD stop page already shows the low engine's `STATE PORT CRC TOKEN OVERRUN`
  (`vmu_native_passive.c` L1743, built with `TOY_GD_STOP_PAGE`, which only CART has).
- **C3, Expendable and the trials.** Each needs a K-UI build with its new pin. Only when a fix on that reader
  needs the room.
- Until then the accepted readers stay as delivered.

## 9. Order with pending work

1. **Deep Fighter diag A** runs on the old driver, as delivered (AGENTS.md L397-398). Its result answers its own
   question. Nothing here changes it.
2. **This spec**, then an independent read, then the owner's decisions (section 13).
3. **The build**: commits 1 to 6, the host tests, the proofs. Then the C1 ZIP with its test list.
4. **C1 on the console.**
5. **After C1 passes**, the SCI3 standard reader is the base for the next standard-route CD music fix that
   needs room. That is "build the SCI3 from this point forward". C1 is itself the settled-title test for that
   reader ("we can test it on the settled titles later").
6. **Fixes blocked by room on another reader** move that reader to SCI3 first, with its own settled-title run,
   then the fix in its own commit and round.
   - The early-SDK CART disc stop's directions A1 (`retail_cursor.c` or the delivery in `retail_async.c`) and
     B (`request()` in `retail_gd.c`) change the low resident, which has "4 bytes free"
     (`cdda-early-sdk-cart-disc-stop-study.md` L44-46, L306, L310). They need C2 first.
   - Its direction "A2 with `port.fault`" changes the auxiliary's `toy_cdda_halt` and `sci_stream.c` (L307):
     "The CD music halt's failure should not poison the data stream for good." SCI3 does not solve it. SCI3
     keeps a latched fault, and its revival is not built into a reader that lends its port (`sci3.c` L70-71)
     [code]. Moving CART to SCI3 moves that direction's driver half into `sci3.c`.
7. **Deep Fighter after diag A**, if its next fix needs room (D5):
   - SCI3 in its replay tree (`bcbd183b` with VGA, fix A and diag A). Whether `sci3.c` and a test recipe work
     in that older tree is [not established]; one build check settles it.
   - Or the current-source stand-alone with SCI3 (stage 1's family). That adds the start-up fixes round's
     stage, a second change.

Keep C1 a pure driver swap (D3). A fix stacked on it before C1 passes would leave a failure without a cause.

## 10. Risks and their checks

| | Risk | Check |
|---|---|---|
| R1 | The auxiliary's reads and writes mean something else under SCI3 | the contract (3.3); 5.2 items 1-7; scenarios 3, 4, 9-11, 16, 19; faults 1, 5-7, 11, 12, 16 |
| R2 | A missed halt during a seek leaves state 5, and the music waits for the low engine's next fetch | 5.2 item 4; scenario 9; fault 1 |
| R3 | A failed start returns `COMMAND` for `RESET` (the window reads `RESET` as its end) or leaves the card selected in state 0 (who meets it there was not traced) | 5.2 item 5; scenario 8; faults 3 and 4 |
| R4 | The test recipe's traps: an ignored assignment links the bus twice; a missing freeze changes Legacy | the recipe's three checks stop make in both cases (5.1, shown); the dry run; the Legacy bytes (7.2) |
| R5 | The US Toy Commander's movies without the resume, from a raw image | C1 game 3; page 2/2's `ID1`; the second control (D4) |
| R6 | SCI3's take is slower (C CRC, every block turned) and the music or window suffers | not measured (3.6). C1's music and play against the accepted runs and the control. A host count is possible; ask first |
| R7 | A pinned reader's file changes by accident and K-UI refuses it | C1 changes std only; 7.1 |
| R8 | The digest moves and a delivered reader changes silently | 7.1 and 7.3 before the pin |
| R9 | A port fault set by the auxiliary still stops the data stream for good | unchanged from today [code]; not this move's fix (9.6) |
| R10 | The lent functions are 8 bytes deeper on the borrower's stack | unmeasured (4.4). C1's saved report (`STREAM.TXT`) borrows the port at the end of each launch |
| R11 | The stage's words from the resident are wrong | the three symbol tools fail the build if one is (4.6); MagForce in C1 |
| R12 | The option changes SCI3 for its other uses | same-object on every profile (7.1); `make test-sci3` |
| R13 | The repository's stack walk needs a table line for this resident | not run by the recipe (4.3). Adding the line is a tool change in its own commit; C1 does not need it |
| R14 | OVR is compared unfairly where the old engine resumed | judge OVR only where page 2/2 says `ID0` (8.1 pass 5) |
| R15 | A hang with no page | `docs/lease-starves-pool.md` first (AGENTS.md) |

## 11. Effort per step

AGENTS.md's table of 14 December, with the owner's request for this move (AGENTS.md L395-396: specs for this
move at max or extra-high effort).

| Step | Effort | Why |
|---|---|---|
| This spec | max | the owner's request for this move |
| Independent read of this spec | high | AGENTS.md: the independent read |
| The owner's decisions | — | the owner's |
| Build: commits 1-6, host tests, proofs | high | it reuses SCI3 and copies the old engine's behaviour |
| D1-b, if chosen | high | a port of accepted code |
| Packaging C1 and its test list | medium | |
| Reading C1's result | medium if the page names the failing check; max if a stop's cause does not show | |
| The strongest model | only with the owner's go-ahead, after max has tried and the answer is still unsettled | AGENTS.md |
| Ultracode | off | no broad study question |

## 12. What stays unmeasured

- How often the verified resume runs on the console today. No page shows its counter [code].
- Whether the owner's US Toy Commander image is raw. C1's page will say: `ID1` needs a raw image
  (`vmu_native_readahead_stage.inc` L241-253).
- Whether the owner's MagForce Racing and Jet Coaster Dream images are raw, so whether the auxiliary's window
  runs in them. No record or page says [records: the 19 December launch record names `.gdi` files only].
- Whether the Toy Commander and MDK2 adapters rebuild to their pinned bytes. Their tool stamps the commit as
  the build ID, and no record of such a rebuild was found. 7.1 proves only that this move leaves them as they
  are.
- The size of a resume in SCI3 (D1-b).
- SCI3's time per block against the old engine's (3.6). No console timing exists for these readers on SCI3.
- The old mode 66 engine on a host model. It does not exist yet (6.1).
- The borrower's stack with SCI3's lent functions, and what borrows the port in play with Virtual VMU Off.
- The room of the Toy Commander and MDK2 adapters.
- SCI3 in the Deep Fighter replay tree.
- The recipe's gates beyond the three symbol tools on an SCI3 link (package, VGA).
- Everything on the console.

Left unmeasured because the step did not name them, not because they are hard: a host instruction count of
the take, the borrower's stack, and the adapters' room. Each costs minutes. Ask the owner first.

## 13. The owner's decisions

| | Question | Recommended |
|---|---|---|
| D1 | The verified resume: leave it out of SCI3 (a lost byte is a reread there too), or port it as an option of its own (high effort, size unknown) | leave it out (D1-a) |
| D2 | The CD music modules' Legacy resident, which no CD music launch uses: leave it on the old driver, or move it too | leave it |
| D3 | The first SCI3 build is a pure driver swap, tested on settled titles before any fix is stacked | yes |
| D4 | A second control: the US Toy Commander on the delivered reader | yes, if the Toy Commander is in C1 |
| D5 | Deep Fighter's next fix on SCI3: in its replay tree (one build check first), or the current-source stand-alone (adds a stage change) | the replay tree, if the check passes |
| D6 | The exact Toy Commander and MDK2 adapters and the Windows CE CD music modules stay on their drivers in this move | yes |

## Evidence

[`evidence/cdda-sci3-port/README.md`](evidence/cdda-sci3-port/README.md) lists every file, how it was made
and what it shows. `SHA256SUMS` covers each file.
