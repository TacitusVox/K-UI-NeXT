# The CD music readers on SCI3: port spec

- **Built 21-22 December 2026 (CST):** file `0c3dccf39d6a` for stage C1, delivered as a module-only ZIP.
  See [cdda-sci3-c1-delivery.md](cdda-sci3-c1-delivery.md). Not yet run on a console.

21 December 2026 (CST), amended 22 December. A spec only. Nothing in it is built for delivery, committed or
run on a console.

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

## Change note, 22 December 2026 (CST)

The independent read ([`evidence/cdda-sci3-port/independent-read/independent-read.md`](evidence/cdda-sci3-port/independent-read/independent-read.md))
found the spec "ready after named amendments". The owner approved M1 to M7 at max effort. Each finding was
checked against the code and records before it went in, by reading, `grep` and `ls`. The only thing run
was the read's own syntax check of the old engine, again (6.1). Nothing was built, linked or run on a
console for this amendment.

- **M1.** SCI3's lending code has no passing console run; its one run went to a black screen whose cause is
  open. C1 now requires every launch's report to be saved. "In short"; 2.3 (what borrows the port, the
  report save); 3.2 (a row, SCI3's console runs, what is shared); 8.1 (the lent port, the end of each
  launch, pass rule 7, fail, not measured); 8.2; R16; section 12; D8.
- **M2.** The stack walk on the real build, as a stop rule: "In short"; 4.3 (the walk's rule and room, a
  depth table); 5.6 stop rule 6; 5.7; section 9; R13; D7.
- **M3.** Three named builds, and the console file compared with its same-label build: 7.2; 5.6 stop rule
  2; 8.1 (files).
- **M4.** 6.1 (the old engine compiles on the host); 6.2 (scenario 3 rewritten, scenario 6 extended,
  scenarios 20 to 30); 6.3; 6.4 (faults 17 to 21, two compile checks); 6.5; 5.6 stop rules 4 and 7; 5.7.
- **M5.** The stack direction: 2.3 (the gateway runs on the worker's stack); 4.4, split by caller; R10;
  section 12.
- **M6.** 5.2's opening and 7.1's same-object row: the options on.
- **M7.** 3.3: four rows (`stats.polled`, the fetch ahead, the music seek's `PENDING`, the refusals) and two
  paragraphs (the latched fault, SCI3's entry rule); R9.
- **Notes.** N1: 8.1 pass rule 4. N2: 7.6, 8.1. N3: 5.1, 8.2. N4: 3.5. N5: 4.6, stop rule 5. N6: 5.5,
  7.3, 7.4, section 9. N7: 8.1 (bring back, item 4). N8: 3.6, 8.1, R6, section 12, D9. N9: 4.2, 5.2 item
  10, 6.4. N10: D7 to D9. N11: 7.1. N12: 2.3, 8.1, section 12. N8's host count is decision D9, not a run.
  Also 11 (this amendment's effort) and the evidence paragraph (the read's folder).
- **Where the read is wrong or out of date.** M1 says the Virtual VMU Off packages have not run, citing
  their delivery records. Both ran on 20 December evening. SCI4 in the distributed Standard reader passed
  and was accepted (`9209cc9e1e42`). In the other package, SCI3's module froze in Skies of Arcadia's
  movie, as its control did. With the two Dead or Alive 2 run probes (20 and 21 December), SCI3 has more
  console runs than the one M1 names. None of them lends its port, so M1's finding holds as written
  (3.2). Two smaller points. M7 item 2's check ends every visit after a block read by programmed bytes,
  not only a bounded visit (`retail_async.c` L858-863). N4 calls Monaco's write one that comes down from
  above; the record gives its range (`8C0072EC` to `8C007E8C`), not its direction. The 3.3 and 3.5 rows
  say what the code and the record show.
- **Found while checking the read** [code]. With SCI3 a failed hand-back also ends the game's later reads
  until the next launch, not only the music and the report save; a failed claim check is cleared by the
  next claim (3.3; R9). The auxiliary also writes state 2 at `toy_cdda_aux_card.inc` L202, which M4's
  list leaves out (scenario 30). The report save also syncs the card (scenario 20).

## In short

- **Where the room is short** [count]. In all 15 accepted CD music readers the SD driver sits in the New low
  resident (`resident-sci.elf`, from 0x8c004000 up to its hook stack at 0x8c007e80). It has **0 free
  bytes** in all 15. The Legacy resident beside it also has 0.
- **What SCI3 covers as it is** [code]. The stream, the port claim, release and lending, the overrun rule
  (a lost byte is one overrun and a reread) and the four counters the CD music page shows
  (`SD BLOCKS PIO OVR CRC`), with the same meaning. The CD music low engine already rereads after a lost
  byte everywhere but in its verified resume.
- **SCI3's lending code on the console** [records; code]. The lending code this reader would share with the
  Virtual VMU On Standard reader (the byte clock, the claim, the release, and the lent select and byte) has
  no passing console run. Its one run, in that reader with SCI4 on 20 December, went to a black screen
  after Bootstrap on Skies of Arcadia. The cause is open (3.2; R16). This reader lends only to save the
  report, after play (2.3).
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
  code, **free 0 → 1,632**. Deepest stack path 212 → 196 bytes on the sketch; the build walks the real
  resident (stop rule 6, D7). The Legacy resident stays on the old driver (D2). The auxiliary (320 free)
  and the worker (1,696 to 3,456 free) do not change.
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
  Every launch must save its report (pass rule 7): C1 is the first console run of SCI3's lending code in a
  stream reader.
- **Main risks** [code; inference]. The auxiliary reads and writes the low engine's state. It uses the
  budget fields, `position` during a wait, and the card's select line. The test recipe has two traps; its
  checks stop make in both (shown with `make -n`). The Toy Commander loses the resume. SCI3's time per block
  is not measured (D9). SCI3's lending code has no passing console run (R16).
- **Not settled** (section 12). How often the resume runs today. Whether the owner's images are raw (the US
  Toy Commander's decides whether the resume and the scheduler's slices can run; MagForce Racing's and Jet
  Coaster Dream's, whether the movie window runs). SCI3's time per block. The old mode 66 engine on a host
  model (it compiles on the host; it is not linked to the model yet). The cause of the 20 December black
  screen. The adapters' room, and whether they rebuild to their pinned bytes.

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
- **Lending.** The lease gateway `kui_vmu_observe_sd_lease` is the only code in `.vmu_sd_lease` (956 bytes
  today, 952 with the sketch) [count: maps; `links/std-new-toyslice/reader.map` L105-110]. The lent table
  and its select, byte and `loan_ticks` functions are the driver's own code (`sci3.c` L773-819). The gateway
  runs on the worker's 4 KiB stack, never on the 352-byte hook stack (`vmu_native_background_resident.c`
  L166). The report saved at the report gesture borrows the port this way (`vmu_native_passive.c`
  L1233-1236) [code]. **Nothing else borrows it in this reader** [code]. `reader_only()` is constant true
  in a Toy suite build (`vmu_native_passive.c` L420-424), so the save worker's own lease refuses (L1017).
  The pump visit passes no transaction and takes no loan (`vmu_native_reader_capture.inc` L288-289;
  `vmu_native_background_resident.c` L181-185). The compiled worker uses the lease's address at three
  places only: the pump, that refused lease and the report save (`pp/cdda-worker-vmu_native_passive.i`
  L6207, L7625, L8861).
- **The report save** [code]. At the gesture the scheduler quiesces the auxiliary, stops the stream,
  requires state 0 and releases the port. The gateway then claims it again for the worker (`retail_async.c`
  L1280-1322; `vmu_native_background_resident.c` L209-227). Before it writes, the worker reads the card's
  identity and its two placeholder sectors against stored checksums; afterwards it reads both sectors back
  (`pp/cdda-worker-vmu_native_passive.i` L7544-7586). So a broken byte clock stops the save before a write
  [code]. A write to a wrong sector is not likely [inference]. The page says `REPORT SAVED TO SD` or `SAVE
  FAILED / FILM BOTH PAGES` (`vmu_native_passive.c` L1869), and `tools/toy_survey.py read` names each slot's
  state (L11-17). The save runs after play, so a fault in it cannot stop play.
- **Counters.** The worker shows `SD BLOCKS PIO OVR CRC` on report page 2/2 (`vmu_native_passive.c`
  L1402-1405, compiled in the standard reader [count: `pp/cdda-worker-vmu_native_passive.i`]). The report
  file leaves that row out under `TOY_CDDA_RESERVE`, which the standard reader has
  (`toy_suite_report_save.inc` L172-175) [code; count: its compile flags]. So page 2/2 is the only place
  these four counters appear in this reader. No counter of the accepted 19 December runs is on record: the
  report file lacks the row, and no page photo is in `evidence/cdda-combined-19dec/console-2026-12-19/`
  [records].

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
| Port claim, release, lent table (`LOAN`, `sci3.c` L64) | **as is** by the code. No passing console run with `LOAN` on (below) | the base |
| Overrun rule; `blocks`, `polled`, `overruns`, `crc_errors` (the page's row) | **as is**, the same meaning: `blocks` counts DMA blocks and `polled` programmed ones in both engines [code: `sci3.c` L1056, L1159-1163, L1199-1203; old engine `pp/cdda-new-sci_stream.i`] | the base |
| State numbers 0-3 and, for the waits, 5-7 | **as is**: SCI3 keeps the old sliced engine's numbers (`sci3.c` L243) | — |
| A, B, C: sliced waits in the CD music form | **option**: `KUI_SCI3_SLICE` in the CD music form (5.2) | sketch: 14,220, 304 over SCI3 with an empty `token_budget` (13,916) |
| D: verified resume | **not in SCI3**. Leave it out (D1-a) or port it (D1-b) | 764 bytes of the old engine's object; SCI3 form [not established] |
| F: assembly CRC | **not needed**. SCI3's `crc16` is the same formula in C (`sci3.c` L307-311) | speed [not established] |
| G: `.toy_pio_payload` | **not needed** | — |
| The auxiliary's stream, the music, the window, the fixed wait | **outside the driver** | unchanged |
| The worker's and stage's card code | **outside** | unchanged |

**SCI3 on the console, as of 22 December** [records; code: the lending switch
`KUI_VMU_NATIVE_PERSISTENT_PROBE` in each recipe's chain]:

| Run | Reader | Lends its port? | Result |
|---|---|---|---|
| Stage 1, 20 December | stand-alone New, Dead or Alive 2 | no | pass (`docs/sci3-stage1-result.md`) |
| Run probes 1 and 2, 20 and 21 December | the same family with a probe, Dead or Alive 2 | no | the game ran and each returned the probe's page; no stop page (`docs/run-probe-result.md`, `docs/run-probe2-result.md`) |
| Virtual VMU Off test package `ed076f3bb0fb`, 20 December evening | Standard physical, SCI3 block profile | no | froze in Skies of Arcadia's opening movie, as its control did; the package's SCI4 module played it to its end (`evidence/sci4-off-test/console-2026-12-20.md` L31-33) |
| SCI4 in the distributed Standard reader `9209cc9e1e42`, 20 December evening | Standard physical, SCI3's block base with SCI4's step | no | pass on Dead or Alive 2 and Skies of Arcadia; accepted (`evidence/sci4-off-delivered-test/console-2026-12-20.md` L34-35; `accepted-progress.md` L3061-3085) |
| SCI4 test, Virtual VMU On, 20 December | Standard with Virtual VMU On, SCI4 | **yes** | black screen after Bootstrap on Skies of Arcadia. The control of the same build ran into the opening movie, where it stops with a failure the owner knows (`evidence/sci4-off-spec/console-2026-12-20.md` L62-88) |

- The black screen's cause is open (`docs/sci4-off-spec.md` L710). That spec places it "in the new driver, in
  SCI3's block base or in SCI4's step" (L172-178). After the Off test the record reads it as "a fault of SCI4
  in that reader, not of SCI4 itself" (`evidence/sci4-off-test/console-2026-12-20.md` L57-59). The owner
  parked it on 20 December until the Virtual VMU is redone (same record, L129-132) [records]. No file covers
  that launch, so whether a loan ran before the screen went black is not known
  (`evidence/sci4-off-spec/console-2026-12-20.md` L64-67) [records].
- **Shared** by that module and the CD music form [code]: the byte clock `raw()` (`sci3.c` L374-395), the
  claim and the release (L400-456), the release's read-back that only a lender builds (L412-422), and the
  lent select and byte (L777-792, L817-819). **Not shared**: the lent block function, which only the block
  profile lends (L793-816; a stream reader's table holds none, as today), the block capture, SCI4's step
  and the stream.
- **At the lending face SCI3 differs from the old driver** [code]. Its claim ends in the fast setting with a
  check that can fail and latch the fault (`sci3.c` L449-455); the old claim ends in the slow rate and cannot
  fail there (`pp/cdda-new-sci_sd_bus.i` L959-981). Its lent byte uses one combined flag wait and never
  rewrites SCR (`sci3.c` L374-395, L779-784); the old `transfer` calls `prepare` first. Its lent select has
  no wait for the transmitter (L778), and its release none before the port goes off (L400-407); the old ones
  wait for TEND (`pp/cdda-new-sci_sd_bus.i` L982-1006). SCI3 can leave those waits out because its byte
  clock ends every byte with the transmitter seen empty (L383-390). The rest of the release and its
  read-back follow the old steps (`sci3.c` L408-425; `pp/cdda-new-sci_sd_bus.i` L995-998). A latched fault
  makes the loan refuse (`retail_async.c` L1302-1318).
- By reading, the report save sees no difference on the wire. It has not run. C1 is the first console run
  of this code in a stream reader (8.1, pass rule 7), and it lends only at the report gesture, after play
  (2.3).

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
| Scheduler, **`stats.polled`** (contract) | reads it at a visit's entry and ends the visit as soon as it moved: a block read by programmed bytes ends every visit, bounded or not (`retail_async.c` L838, L858-863) | counts programmed blocks | the same meaning (`sci3.c` L1056) | same |
| Scheduler, the fetch ahead | starts the run's next block before this one is checked, with `polled` false, and ignores the result (L930-947). The block's own fetch later retries it. A bounded visit may enter this second fetch with its budget spent | as any fetch | as any fetch | as the old engine |
| Auxiliary, music seek | saves `token_bounded` and `token_budget`; calls `take(block)` first; only when `take` returns no block with **`PENDING`** (contract) sets 1 and 64, calls `fetch(block, 65536, true)` and, on `OK`, `take` again; then restores both (`toy_cdda_aux_card.inc` L213-235) | spends `token_budget`. `take` returns `PENDING` when neither a ready area nor the kept one holds the block (`pp/cdda-new-sci_stream.i`, `kui_sci_stream_take`) | spends `lost` (in this layout, the same word as `token_used`); the auxiliary's writes slice nothing. `take` the same (`sci3.c` L1214) | spends `token_budget`; `take` as SCI3 |
| Auxiliary, window seek | the same in a loop: a `PENDING` fetch is retried in the same visit with a fresh 64, until time or steps run out. It clears bits 8 and 16 of `toy_suite_active` meanwhile and restores them (`toy_wire_ahead.inc` L617-672). A `RESET` ends the window (L650). The window runs only on an image whose data track is raw (2,352-byte sectors with a 16-byte header), in any title, with Virtual VMU Off (`native_readahead_aux.c` L655-658, the branch the standard reader compiles [count: pp]; `toy_movie_iso_stage.inc` L115-127, L147, L173-178) | as above | as above | as above |
| Auxiliary, halt during a seek | `state == 5 && position == block` sets state 3 (`toy_cdda_aux_card.inc` L85-87). The halt runs when a game read or a segment change ends the music (L265, L355). Otherwise the state stays, and L306 holds the music back while `state > 4` and it has no seek of its own | `position` is the awaited block from the start wait's entry | `position` changes only after the token (`sci3.c` L1114). The test misses a fresh wait; the music then waits for the low engine's next fetch [inference] | `position` from the entry |
| Auxiliary, its own stream | takes the card over only from state 1 at the block it wants (`toy_cdda_aux_card.inc` L217, L248; `toy_wire_ahead.inc` L630). Sets state 2 while its own DMA runs and 3 when it stops; clears `ready`, `kept` and `arrived` (`toy_cdda_aux_card.inc` L93-96, L202; `toy_wire_ahead.inc` L274-277, L598). Its start needs the saved `sptr` with bits 1 and 3 clear, SCR 0x30, SMR 0x80, BRR 0, no receive or error flag, **the card's select line high**, MSTP0 clear and channel 1 idle (`toy_wire_stream.c` L1054-1063) | `busy()` is state 2. A block ends deselected and set up again (handoff). A failed start deselects | `busy()` the same. A block ends deselected (`sci3.c` L1054, L1148). A failed start leaves the card selected (`sci3.c` L1020-1023) | deselects |
| Auxiliary, refusals | runs only while `port.acquired`, not on `port.fault` or `toy_suite_active` (`toy_cdda_aux_card.inc` L285-286); sets `port.fault` when its own stop fails (L92; `toy_wire_ahead.inc` L266-271) | same fields | same fields; **SCI3 latches `port.fault` in two more cases** (below) | as SCI3 |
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

**`port.fault` is latched in more cases with SCI3** [code]. Both drivers latch it on a byte that times out
and on a release that does not read back. SCI3 also latches it on a failed hand-back at the end of a block
(`sci3.c` L1149-1152; SCI3 spec §10 item 5) and on a claim whose last check fails (L449-455; §10 item 1).
The old engine returns `RESET` from a failed hand-back and does not latch (`pp/cdda-new-sci_stream.i`
L1167-1181, L1298-1299); its claim cannot fail there (3.2). SCI3's third extra case, a lent byte asked for
the slow rate (§10 item 2; `sci3.c` L782), cannot arise here: the loan and the save both refuse a slow card
(`retail_async.c` L1301; `toy_suite_report_write.inc` L8).
- A failed hand-back leaves the port claimed with the fault latched, and nothing in play claims it again
  (the scheduler keeps the bus, `retail_async.c` L404-405). From then on the auxiliary refuses every visit
  (`toy_cdda_aux_card.inc` L285-286), the loan refuses (`retail_async.c` L1302-1318), and every later
  fetch ends in `RESET`, an I/O error at once (L475). So with SCI3, after one failed hand-back the music,
  the report save and the game's later reads are gone until the next launch, as R9 says of the
  auxiliary's own fault today. With the old engine that read fails at once too, and later reads are tried
  again.
- A failed claim check undoes the claim with the fault latched. A later claim clears it (`sci3.c` L448).
  At the scheduler's open the read fails and the next read claims again. At the report save the save
  fails, and the page says so (8.1, pass rule 7).
- Host scenario 27 produces the first case. 6.3 allows the difference; it shows only after a fault.

**SCI3's entry rule** [code]. Every entry runs with interrupts masked, IMASK 15 (`sci3.c` L32-35). In this
reader every caller does: the GD hook entry masks before it calls C (`retail_resident.S` L192-204,
`.Lirq_mask` 0x100000f0 at L553 in this build); the SDK route's SCI entry does too (L807-811, L873); the
auxiliary's gate masks before it calls the low table (`native_readahead_aux_entry.S` L64-67, L211); the
lease gateway refuses below IMASK 15 (`vmu_native_background_resident.c` L173-175), and the loan's begin
checks it again (`retail_async.c` L1282-1283). In this resident no driver file changes SR: SCI3's only SR
writes are the block capture's (`sci3.c` L196-218), which the stream profile leaves out, and the old files
have none [code: `pp/` files]. The game's entries are the scheduler's and do not change.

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
| The low reader put back at the heap hook, `a33a7ad36e7e` (Monaco fixed, 5 December: `cdda-hook-putback.md` L513-534; not a row of `accepted-progress.md`). Compiled in the standard reader (`KUI_STAGE_HOOK_PUTBACK`, 45 commands of `recipe/make-n/delivered.txt`) [count] | stage (`include/kui/stage_hook_putback.h`; layout in `vmu_native_heap_probe_stage.c` L987-993), with the New resident's variables' start, control block and heap original found at build time (`tools/hook_putback_symbols.py`, `tools/vmu_maple_observe_symbols.py`) | the layout moves down: variables 0x8c007e00 → 0x8c0077a0, control block 0x8c007e20 → 0x8c0077c0, heap original 0x8c007e60 → 0x8c007800 (`gates/symbol-headers-std.diff`). The rule puts code words back always and the variables (their start up to the guard) only when the control block or the heap original's first four words differ (`stage_hook_putback.h` L6-21). That range grows from 128 to 1,760 bytes, and its upper 1,632 (from 0x8c007820) are free. The three keep their order and offsets (0, 0x20, 0x60), so a write that reaches a used variable word from above meets the heap original first, as today; a write only into the free bytes is left, and nothing reads them. Monaco's recorded range, `8C0072EC` to `8C007E8C` (L476-479), covers both checked blocks in either layout. The counts on the put-back line change [code; count; inference] |

### 3.6 What can still differ: time per block [code; not established]

- SCI3 waits for TDRE, RDRF and TEND together, at most 16,384 reads (SCI3 spec §10 item 3). The old bus
  waits for each in turn.
- SCI3's take turns every block from wire order and computes the CRC in C, byte by byte (`sci3.c`
  L1185-1216). The old take turns DMA blocks only and uses Test 53's assembly CRC (3.1 F).
- So SCI3's take is likely slower per block [inference]. By how much is [not established]. By reading, a
  few thousand instructions a block, tens of microseconds, against 0.33 ms a block on the wire at 12.5 MHz
  (`sci3-spec.md` L183) [inference; independent read N8]. A slower take would show as a longer load, or as
  music dropouts while the game loads. C1 judges no load time (8.1). A host instruction count is possible
  before C1: D9.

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
  its waits never slice. It was linked from `sci3.c` at `814d9fb7`. Commit 1's first `#error` refuses that
  form (5.2 item 10), so it cannot be made again on the new source [code]. The Legacy figures can: the
  Legacy compile sets no Toy mode [count: `recipe/make-n/delivered.txt` L180].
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
- **The walk's rule** [code]: the deepest path plus a margin of 64 bytes must fit in the room the reader has
  (`tools/check_retail_stack.py` L50, L366-367). Its default room is 352 − 48 = 304 bytes (L394), which
  allows a deepest path of 240. The stand-alone SCI3 recipe walks its reader against that room
  (`Makefile.native-standalone-sci3-test` L41-46); run probe 2 recorded "worst 212 of 304" there
  (`docs/run-probe2-test.md` L33) [records]. **This spec takes the same room for the CD music New resident:
  304 bytes.** It has the same 352-byte hook stack and the same entry code (`retail_resident.S`) [design].
- **The build walks the real resident** (5.7, stop rule 6; D7). The figures below are the sketch's, and the
  sketch lacks items 4, 5, 6, 8 and 9 of 5.2 (4.2).

| Resident | Deepest today | With SCI3 | Path with SCI3 |
|---|---|---|---|
| New (sketch and floor) | 212 | **196** | interrupt, deliver, deliver_work, cursor feed, locate |
| Legacy | 252 | 212 | the SCI3 spec's figure |

Today's deepest New path goes through `kui_sci_stream_fetch`, `stop_card`, `command` and the bus's
`transfer`. With SCI3 the driver is no longer on the deepest path [count].

The deepest path below each function the build records (5.7), from the same two call graphs by the
independent read's `scripts/depth_named.py`, indirect calls not followed [count:
`independent-read/out/depth-std-new-today.txt`, `independent-read/out/depth-std-new-toyslice.txt`]:

| Below | Today | Sketch |
|---|---|---|
| `deliver_work` | 124 | 124 |
| `kui_retail_cursor_feed` | 84 | 84 |
| `kui_sci_stream_fetch` | 76 | 76 |
| `kui_sci_stream_poll` | 44 | 48 |
| `kui_sci_stream_take` | 56 | 44 |
| `kui_sci_stream_stop` | 60 | 68 |
| `kui_vmu_observe_sd_lease`, the lease gateway | 204 | 204 |

### 4.4 The loan's functions [count: `links/lent-std.txt`; `independent-read/out/callers.txt`]

The borrower is the worker, on its own 4 KiB stack. The lease gateway runs there, never on the 352-byte
hook stack (`vmu_native_background_resident.c` L166) [code]. The gateway claims and releases the port
itself; the borrower's callback calls only the lent table (`sci3.c` L777-819) [code; count: both call
graphs list the gateway as the caller of the claim and the release].

| Called by | Function | Today | With SCI3 |
|---|---|---|---|
| the gateway, before the callback | `kui_sci_sd_acquire` | 0 | 32 (its last step can call the release) |
| the gateway, after the callback | `kui_sci_sd_release` | 12 | 20 |
| the borrower, through the lent table | `select_card` | 8 | 0 |
| the borrower, through the lent table | `transfer` | 24 | 8 |
| the borrower, through the lent table | `loan_ticks` | 0 | 0 |

- **At the gateway** the claim stands at its 72-byte frame plus 32: 104 bytes. That is below the gateway's
  own deepest path, which runs through the pump visit: 204 with the sketch; today 204, or 220 with the
  old bus's indirect byte call counted (4.3) [count].
- **Inside the callback** the lent functions are 16 bytes shallower: 24 → 8 at worst.
- So the loan does not need more of the borrower's stack at any point [count; inference]. The figures
  equal the SCI3 spec's Background figures [records]. The first draft read them as 8 bytes deeper on the
  borrower's stack; that was wrong (change note).
- The resident's dispatch also calls the claim, on the hook stack. That path is in the walk (4.3).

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
- `game_stack_symbols.py` refuses a reader in which any word, or any halfword read as an instruction,
  happens to name its two words (`tools/game_stack_symbols.py` L5-19) [code]. It passed on the sketch
  links. The real code is other bytes, so it can refuse by chance. If it does: do not loosen the tool; stop
  and report (stop rule 5) [design].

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
  - **Commit 3 writes the flags line as `$(SCI3_NEW_OBJ): private RESIDENT_FLAGS += …`**, the form
    `Makefile.retail-physical-sci4-test` L54 uses: the flags then reach no prerequisite [design]. The draft's
    plain form does no harm today: the object's prerequisites are `sci3.c` and headers, which nothing
    compiles with these flags [inference]. The dry run below used the plain form; 7.2's three builds use the
    committed one.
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
- **Fresh build folders only.** The New resident's `sci_stream.o` and `.d` exist in both forms. A reused
  folder fails at the link, loudly [independent read N3]. The build script refuses a folder that is not
  empty [design]. The script it copies has no such check
  (`docs/evidence/cdda-stream-ports-round-1/build.sh`) [code], so that check is new work in the copy.
- **Other readers' switches.** The dry run used the standard reader's switches only (`scripts/recipe_check.sh`).
  C1 moves only that reader, so this is enough now. Repeat it with a reader's own switches before that
  reader moves (8.2) [design].
- **Build script.** `docs/evidence/cdda-stream-ports-round-1/build.sh` names its recipe at L11. The build
  takes a copy into its own evidence folder with the recipe as a variable (default the delivered one) and
  the same switches [design].
- **Turning the switch on in a delivered recipe** stays the owner's decision after C1, as in the SCI3 spec
  (L868-869) [records].

### 5.2 The option: `KUI_SCI3_SLICE` in the CD music form [design]

When `sci3.c` is built with the CD music layout (`KUI_TOY_SUITE_ASYNC_DEMAND`), `KUI_SCI3_SLICE` takes the old
engine's form below. Otherwise SCI3's own forms are unchanged, byte for byte: 7.1 compiles `sci3.c` before
and after commit 1 with each recipe's flags, and with each option on where it builds (`KUI_SCI3_SLICE`,
`KUI_SCI3_REVIVE`, `KUI_SCI3_RETRY`). Those recipes set no option, so without the second set the lines
commit 1 edits would be compiled out in every comparison [code; independent read M6]. SCI3's own form cannot serve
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
10. **Where it builds.** Two `#error`s, next to SCI3's own (`sci3.c` L70-81):
    - `#if KUI_TOY_SUITE_ASYNC_DEMAND && !KUI_SCI3_SLICE`: the auxiliary requires sliced waits
      (`toy_cdda_aux_card.inc` L34-35). `KUI_TOY_SUITE_ASYNC_DEMAND` is 0 or 1 once `sci_stream.h` is
      included (`sci_stream.h` L44).
    - `#if defined(KUI_TOY_SUITE_MODE) && KUI_TOY_SUITE_MODE != 0 && KUI_TOY_SUITE_MODE != 66`: the CD music
      form is copied from mode 66 only.
    - Neither may fire where no Toy mode is set. The stand-alone, lite paced and SCI4 physical recipes set
      none, and nor do the host builds of `run_sci3.sh` [code]. 6.4 checks both texts and those flags.
    - The first ends the floor measurement of 4.2 (13,916): that form cannot be built again from the new
      source.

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

**First, merge current Main** into the branch, before commit 1 (AGENTS.md asks for it before a native reader
is built; 7.4). A merge can move the reader-inputs digest. If it does, AGENTS.md's rule applies before
commit 1: every accepted reader is proved on the merged tree and the digest is pinned in its own commit, as
`088fd7bb`, `83de8469` and `7701ef8c` did [records]. 7.1 then runs at commit 1 on the merged tree (7.3).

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
2. Any program but `resident-sci.elf`, `stage.elf` and `entry.elf` changes between builds (a) and (b) of
   7.2, which carry the same label: stop. Build (c) differs from (b) by anything but the label's twelve
   characters and what follows from them: stop (7.2).
3. The New resident with the option is more than 200 bytes larger than the sketch (14,420): stop and report.
4. A host scenario differs outside the allowed list, a fault goes uncaught, or a compile check of 6.4 does
   not end as it should: stop.
5. A recipe gate fails on the SCI3 build: stop and report. Do not loosen a gate to pass it.
   `game_stack_symbols.py` can refuse by chance (4.6).
6. The stack walk on the built New resident (5.7) finds a deepest path above today's 212 bytes: stop and
   report. The walk's own rule holds in any case: the deepest path plus 64 within 304 (4.3).
7. The old engine needs a source change to build or run on the host model: stop and report.
   `sci_stream.c` and `sci_sd_bus.c` are reader inputs (1.3; 6.1).

### 5.7 The gates the SCI3 build must pass [design]

The recipe's own: the three symbol tools, `tools/record_build.py`, `tools/runtime_package.py build` and
`verify`, `tools/check_native_test_vga.py` [count: `make -n`]. Added: `make test-sci3`, `make test-sci3-faults`
and `make test-game-vga`. Also added, by the independent read:
- **The stack walk** (D7; stop rule 6). The recipe compiles with `-fcallgraph-info=su` (123 commands of
  `recipe/make-n/delivered.txt`) [count]. Run `scripts/stack_gate_cdda.py <repository> <today's .ci>
  <the build's .ci>`: today's is `links/std-today/resident-sci.elf.ltrans0.ltrans.ci`, the build's is its own
  New resident's `resident-sci.elf.ltrans0.ltrans.ci`. It prints the deepest path of each root in both,
  exits 1 if the build's is deeper, and stops if `sci3.c` makes an indirect call. Then the walk's rule
  against 304, by hand from its printed worst (4.3). Then the independent read's
  `scripts/depth_named.py` on the build's graph for `deliver_work`, `kui_retail_cursor_feed`,
  `kui_sci_stream_fetch`, `kui_sci_stream_poll`, `kui_sci_stream_take`, `kui_sci_stream_stop` and
  `kui_vmu_observe_sd_lease`; the evidence records them beside 4.3's table. Seconds.
- **The two compile checks** of 6.4 (5.2 item 10).

## 6. Host tests

All host-checked. None of it is a console result.

### 6.1 The model

SCI3's model (`tests/sci3_model.h`; runner `tests/run_sci3.sh`; faults `tests/run_sci3_faults.sh`) [code].
`run_sci3.sh` builds today's driver with the Background flags only, not mode 66 [code]. Commit 2 adds a pair:
- **the old engine**: `sci_stream.c` and `sci_sd_bus.c` with the New resident's mode 66 flags and the CD music
  layout. On the host the old engine takes its C CRC (`sci_stream.c` L1149). Both files compile on the host
  compiler with the New resident's own defines (less the build label and the three embedded-file paths) and
  the three host-test switches (`KUI_RETAIL_ASYNC_TEST`, `KUI_SCI_STREAM_TEST`, `KUI_SCI_SD_TEST`): exit 0,
  no diagnostics with `-Wall -Wextra`, syntax only [host: the independent read's
  `scripts/host_old66_syntax.sh`, `out/host-old66-result.txt`; run again on 22 December with the same
  result]. Linking them to the model is open until commit 2. If the old engine needs a source change to
  build or run on the model: stop and report (stop rule 7);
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
3. The music seek as it is written (`toy_cdda_aux_card.inc` L213-235): save `token_bounded` and
   `token_budget`; `take(block)` first; only when it returns no block with `PENDING`, write 1 and 64, call
   `fetch(block, 65536, true)` and, on `OK`, `take` again; then restore both. Repeated once a heartbeat
   until the block is taken.
4. The window's loop: a `PENDING` fetch retried in the same visit with a fresh 64.
5. A token wait abandoned for another block: stop, then start.
6. A stop wait longer than 64 bytes, carried by later fetches; a failed CMD12 remembered across visits; the
   port made unhealthy during the wait: `RESET`.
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

Added by the independent read (M4) [design]:

20. **The auxiliary's hand-back, then the low engine** (the reverse of 19). The state and port as the
    auxiliary's halt leaves them with music playing: state 3; `ready`, `kept` and `arrived` cleared; SCR 0x30
    with TDRE and TEND read set (`toy_wire_stream.c` L418-453; `toy_wire_ahead.inc` L253-280). Once more with
    `port.fault` set instead, as the auxiliary leaves it when its own stop fails (`toy_wire_ahead.inc`
    L266-271). Then (a) the scheduler's next fetch, and (b)
    **the report save as C1 makes it**: the driver calls in the loan's order (`stop()`, state 0 required,
    release, the gateway's claim: `retail_async.c` L1280-1322; `vmu_native_background_resident.c`
    L209-227), the save's own card work through the lent table (the card's identity, two sector reads, two
    sector writes, a sync, two reads back: `toy_suite_report_write.inc`, `pp/cdda-worker-vmu_native_passive.i`
    L7544-7586), then the release
    with its read-back and the loan's end (`retail_async.c` L1327-1352). The existing SCI3 loan scenario
    only reads (`tests/test_sci3_stream.c` L560-595).
21. **`stop()` entered in each state**: 0, 1, 2 (its own block in flight, and the auxiliary's), 3, 5, 6 and
    7, with the card's wait longer than 64 bytes: its card work ends in one visit (5.2 item 7). Its callers
    are the loan, the auxiliary's quiesce (`toy_movie_ahead.inc` L176-187) and `toy_resume_retry`
    (`toy_resume_verify.inc` L99).
22. **A fetch entered with the budget already spent.** A bounded visit sets 64 once (`retail_async.c`
    L824); its block's fetch spends it, then the fetch ahead of the next block enters with nothing left
    (L930-947).
23. **The fetch ahead left pending** (state 5 or 7 for the next block), then the next visit's `take` of that
    block and its resumed wait.
24. **A wrong CRC16**, by DMA and by programmed bytes: `CRC` from `take`, `crc_errors` + 1, and the next
    fetch reads the block again.
25. **An error token** in place of the data token, and **a CMD18 the card refuses**.
26. **The lost byte of scenario 12 at each of the 514 positions** (the 512 data bytes and the CRC's two).
27. **A failed hand-back at the end of a block** (`finish`): SCI3 latches `port.fault` (`sci3.c`
    L1149-1152); the old engine returns `RESET` without it. Then a later fetch on each. The allowed
    difference of 6.3; results only from there.
28. **A token wait resumed with another polled flag**: the first call's flag is kept (5.2 item 6).
    Scenario 8 covers the start wait only.
29. **Each wait at its limit, and one byte before it**: the start's 50,000 bytes, the stop's 200,001 and the
    token's 65,536 (5.2 item 9). Bounded, with at least one wait arranged so that its limit and a 64-byte
    slice end on the same byte (5.2 item 3).
30. **A seeded random run.** Random calls in the orders the callers can make them (the scheduler's visits,
    the music seek, the window's loop, `stop`, the loan, `open`), with the auxiliary's writes as the standard
    reader compiles them [count: `pp/cdda-aux-native_readahead_aux.i`]: state 3 (`toy_cdda_aux_card.inc`
    L86, L93; `toy_wire_ahead.inc` L274), state 2 (`toy_cdda_aux_card.inc` L202; `toy_wire_ahead.inc`
    L598), `ready`, `kept` and `arrived` cleared (`toy_cdda_aux_card.inc` L94-96; `toy_wire_ahead.inc`
    L275-277), `token_bounded` and `token_budget` set and restored (`toy_cdda_aux_card.inc` L221-231;
    `toy_wire_ahead.inc` L641-642, L670-671), and `toy_suite_active` (`toy_resume_verify.inc` L171, L186;
    `toy_wire_ahead.inc` L625, L669; `native_readahead_aux.c` L635). Card delays and lost bytes at random.
    Compared call by call (6.3). The seeds are fixed and printed with the result, so a failure can be run
    again. The other scenarios come from the callers as read, and 5.2 item 5 leaves one path untraced; this
    run covers orders nobody listed.

### 6.3 Comparison and allowed differences

Call by call, every recorded field equal. After a latched port fault, results only (SCI3 spec §10 items 2, 5
and 10 change what follows a fault). Allowed differences, listed before the run; every other line fails:
- SCI3 spec §10 items 1, 3, 4, 7, 8, 9, 10, 11 and 12, which neither the card nor a caller that follows the
  interface can see, and items 2 and 5, which show only after a fault (`sci3-spec.md` L750-752);
- scenario 13: today a resume, with D1-a an overrun (§10 item 6). In the random run (30), a call where the
  old engine starts a resume (state 4) ends that seed's comparison there, for the same reason;
- scenario 27: SCI3 latches `port.fault` where the old engine does not (§10 item 5; 3.3). Results only from
  that call on;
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
17. no health check at a stop wait's byte (5.2 item 3): 6.
18. a wait whose limit and budget end on the same byte ending as `PENDING`, not as a failure (5.2 item 3):
    29.
19. a resumed token wait taking the new call's polled flag (5.2 item 6): 28.
20. `stop` leaving card work for a later visit (5.2 item 7): 21.
21. a limit one byte off (5.2 item 9), run three times, once for each of the start's, the stop's and the
    token's: 29.

**Two compile checks** (5.2 item 10) [design]. `sci3.c` with the New resident's mode 66 flags and no
`KUI_SCI3_SLICE` must fail with the first `#error`'s text. With those flags, `KUI_SCI3_SLICE=1` and another
Toy mode in place of 66, it must fail with the second's. With the stand-alone, lite paced and SCI4 physical
flags (`KUI_SCI4` 0 and 1) it must compile, as 7.1's same-object row does.

### 6.5 Pass

Every scenario matches outside 6.3. 21 of 21 faults caught, fault 21 in all three of its runs. Both compile
checks fail with their texts, and the other flags compile. `make test-sci3` and `make test-sci3-faults`
still pass for SCI3's other forms.

## 7. Proofs for the build

### 7.1 With the option off, every accepted reader keeps its bytes

| Readers | How | Expected |
|---|---|---|
| 15 CD music readers | `docs/evidence/cdda-deep-fighter-diag-a-build/scripts/h1.sh` from a clean worktree, as `7701ef8c` (a) did | all equal `reader-builds-c3.txt` |
| Fix A, diag A | their two tools, as `7701ef8c` (b) did | `194f92e6…`, `765c265d…` |
| Six SD readers, SCI4 physical | `tools/build_vga_sd.py --revision 5032d31d211d`; `tools/build_sci4_physical.py --revision 9209cc9e1e42` | delivered bytes; `3110e06f…` |
| CD music reader `2169b7ca8619`, dual `f8807cb16561`, Test 84, physical root, 24 Windows CE recipes | diag A's `readers.sh`, as `7701ef8c` (d) did | packaged bytes; 0 differ |
| Toy and MDK2 adapters | their recipes as `tools/build_native_cdda_compat.py` runs them, before and after commit 1, with one fixed build ID (`readers.sh`'s method). Their recipes do not name `sci3.c` [code: `Makefile.toy_pilot`, `Makefile.mdk2_cdda`] | before = after. The tool stamps the commit as the build ID (L38), so a rebuild to the SHA-256 pinned in `config/distribution.json` is [not established] |
| SCI3's other uses | `scripts/same_object.py` on `sci3.c` before and after commit 1, with the flags of the stand-alone, lite paced and SCI4 physical test recipes (`KUI_SCI4` 0 and 1) and the host builds. **And with each option on where its `#error`s allow it** (`sci3.c` L70-81), passed after `--`: `-DKUI_SCI3_SLICE=1` with the stand-alone flags and with the Background lending flags (Test 84's dual New resident, `dryrun/dual-t84-make-n.txt` L25: stream, lending, no Toy mode [count]); `-DKUI_SCI3_REVIVE=1` with the stand-alone flags, alone and with `-DKUI_SCI3_SLICE=1`; `-DKUI_SCI3_RETRY=1` with the lite paced and SCI4 physical flags (`KUI_SCI4` 0 and 1). No recipe sets an option, so without these the lines commit 1 edits are compiled out in every comparison [code] | identical code, data and relocations |

The SD readers' and SCI4 physical's tools replay recorded sources (`7701ef8c` README, "Limits"). They check
the tools, not the new `sci3.c`. The same-object row checks the new `sci3.c` for SCI4 physical's profile
[records; design].

**Fixed paths in the rebuild scripts** [code; count]. `h1.sh` reads its expected list from the worktree
`/home/user/K-UI-NeXT/.claude/worktrees/dfdiag` (L7, L15) and links the toolchain `/home/user/K-UI-NeXT/.deps`
(L10). `readers.sh` works in that worktree (L12-13) with the same toolchain (L10, L16). Both paths exist on
22 December [count: `ls`]. Before the build relies on the scripts it checks that both exist and that the
worktree's `reader-builds-c3.txt` equals this tree's. If not: stop and report [design].

### 7.2 The SCI3 build against its own switch-off build: three builds

The label is a compile flag of 121 commands (`-DKUI_BUILD_ID`) and the package's stamp (`--build-id`)
[count: `recipe/make-n/delivered.txt`, L344]. The recipe takes it from `BUILD_ID`, by default the commit's
first 12 hex digits (`Makefile.vmu-toy` L40, L54, L227) [code]. The residents, the worker and the stage print
it (`retail_display.c`, `toy_suite_report_save.inc`, `toy_survey_stage.inc`, `vmu_native_heap_probe_stage.c`)
[code]. So the switch-off build equals the delivered bytes only with label `78b9fec622e6`, and the file for
the console is a third build. Three builds, all at commit 3 (it holds the option and the recipe), each from a
clean worktree into new folders, with the test recipe [design]:

- **(a)** `KUI_SCI3=0`, `BUILD_ID=78b9fec622e6`: equals the delivered standard reader's bytes.
- **(b)** `KUI_SCI3=1`, `BUILD_ID=78b9fec622e6`. Compared with (a) program by program:
  - `resident-legacy.bin`, `native-ra-aux.bin` and `.reloc`, `native-worker.bin` and `.reloc`, `worker.bin`,
    `vmu-sd-profile.bin`: identical [design; inference from 2.2: none reads the New resident].
  - `resident-sci.bin`: the change.
  - `stage.elf` embeds the New resident and takes the words the three symbol headers name; `entry.elf`
    embeds `stage.bin` (`retail_entry.S` L415) [code]. They may differ only there and in the sizes that
    follow. Every other differing word is accounted for, as `7701ef8c`'s `c/sci4-physical-account.txt`
    accounts SCI4 physical [design].
- **(c)** `KUI_SCI3=1`, `BUILD_ID` left to its default: commit 3's first 12 hex digits, a commit that holds
  the recipe. **This is the console file.** Compared with (b) word by word: every difference is the label's
  twelve characters or follows from them (text and moved addresses), as the distributed SCI4 reader was
  accounted against its tested one (`evidence/sci4-off-delivered-build/tested.txt`; README L43: "5 text and
  20 addresses") [records; design].

Stop rule 2 compares (a) with (b), and (c) with (b). Comparing (a) with (c) would differ in every program
that prints the label.

### 7.3 The reader-inputs pin

Commit 1 moves it (1.3). Run 7.1 at commit 1, on the tree with current Main merged (5.5), then pin the
printed digest in commit 5, as the merge did (`83de8469`) [design].

### 7.4 VGA

The SCI3 reader's stage changes only through the New resident's image and addresses [count: 2.2]. Run
`make test-game-vga` and `tools/check_native_test_vga.py` on the SCI3 build (the recipe runs the second
itself). Its VGA catalog must equal the delivered standard reader's, as the Looney Tunes L1 spec's H9
(L284) and diag A's H10 did [design]. Current Main is merged before commit 1 (5.5), as AGENTS.md asks.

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

The owner's card may still hold the 20 December SCI4 test K-UI `90dc5a7618f5`. Its recipe ends "Afterwards
put back the backed-up files (K-UI 8132389774cc)" (`docs/gui-lines.json` L70-75) [records]. So the README
adds one line: if the Diagnostics line names `90dc5a7618f5`, put back the files backed up for that test (the
physical K-UI pair and `KUI/apps/games/retail-boot.kui`) first; the line must then name `8132389774cc`. Pass
rule 1 would catch it only after the round.

## 8. Console stages

### 8.1 C1: the standard CD music reader with SCI3 [design]

- **Question.** Does the standard CD music reader play its settled titles the same with SCI3's driver in its
  New resident?
- **The lent port.** C1 is the first console run of SCI3's lending code in a stream reader (3.2). This
  reader lends its port only at the report gesture, after play, so a fault there cannot stop play (2.3)
  [code]. Pass rule 7 reads it.
- **Files.**
  - `1-SCI3/KUI/apps/games/retail-native-cdda.kui`: build (c) of 7.2, labelled with commit 3's first 12 hex
    digits.
  - `2-CONTROL/KUI/apps/games/retail-native-cdda.kui`: the delivered `78b9fec622e6` (file 380,096 bytes,
    SHA-256 `3d55f24f…`; payload 380,032 bytes, CRC-32 `CBA66E0A` as `launch-timing.txt` records it). Build
    (a) equals it (7.2), so it is the same-commit control the SCI4 spec asks for (`sci4-spec.md` L912-915).
    It also restores the accepted reader at the end.
  - `KUI/SURVEY/STREAM.TXT`: a new blank report file with its own ID (`tools/toy_survey.py blank`), as recent
    CD music rounds had (`cdda-combined-19dec.md` L59-61; `cdda-looney-tunes-l1-delivery.md` L19).
  - No K-UI. The README names `8132389774cc` for the Diagnostics first line, with 7.6's line about
    `90dc5a7618f5`.
  - The ZIP's name carries the CST date and time and the SCI3 build's label (AGENTS.md).
  - An exact changed and retained inventory (AGENTS.md, required delivery path), in the form the 19 December
    ZIP had: `kui.manual-copy-inventory.v1` with its changed files, retained exact copies and control
    (`docs/evidence/cdda-combined-19dec/package-INVENTORY.json`) [records].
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
  (L1865-1880). Both pages carry the save line, which must say `REPORT SAVED TO SD` (L1869; pass rule 7). If
  it says `SAVE FAILED / FILM BOTH PAGES`, photograph both pages, as it asks.
  Photograph page 2/2: its title line (`ID1` or `ID0`) and its `SD BLOCKS PIO OVR CRC` row. Page 2/2 is the
  only place these four counters appear in this reader (2.3), so each photo must show the row legibly. The
  values are hexadecimal. Then Start returns to K-UI, as the page says.
- **Bring back.**
  1. `launch-timing.txt` first. For each launch it records `build:` (K-UI), `image:`, `reader:`,
     `virtual_vmu:`, `source_module_path`, `source_module_build` and `metric.module_crc32`, as the 19 December
     record does (`docs/evidence/cdda-combined-19dec/console-2026-12-19/launch-timing.txt` L1308-1423).
  2. `STREAM.TXT`.
  3. The page 2/2 photos, one per launch.
  4. One line per game: music heard where the accepted run had it, how far it got, any stop page (a photo of
     it), any stutter or dropout in the music or a movie that the control did not have, and a load that felt
     longer than the control's. The last two are impressions, not timings. They have a control only on
     MagForce Racing, and on the Toy Commander with the second control (D4).
- **Pass** [design]:
  1. Each launch names K-UI `8132389774cc` and the build and CRC of the file meant for it.
  2. Each game reaches the point above with music where its accepted run had it, and no stop page or hang.
  3. MagForce Racing, against its control (`sci3-spec.md` L1320-1325): CRC not above the control's; OVR as a
     share of BLOCKS not above twice the control's, or 1 in 100 if the control's share is under 1 in 200.
  4. Jet Coaster Dream, with no control (the stage 1 rule, `sci3-spec.md` L1284-1287): CRC 0 expected, and any
     CRC is read before a decision; OVR not above 5% of BLOCKS. For scale: the low reader's overrun rate was
     2.06–2.11% in ChuChu Rocket and KOF in Tests 89 and 90 (`cdda-normal-use-plan.md` L125-132) [records].
     - For rules 3 and 4: where BLOCKS is under 1,000 (hex `3E8`) in either launch, OVR's share is read,
       not judged. One overrun then moves the share by more than 0.1%. No counter of the accepted 19 December
       runs is on record (2.3) [design].
  5. The Toy Commander: the movie plays through and the mission starts with music. If page 2/2 says `ID1`, the
     resume could run in the old engine, and the old engine does not count a resumed byte as an overrun [code:
     its `finish`]. Then OVR is read, not judged.
  6. PIO as a share of BLOCKS is read against the control's. There is no rule for it.
  7. **Every launch saves its report.** Its page says `REPORT SAVED TO SD`, and `tools/toy_survey.py read` on
     the returned `STREAM.TXT` lists its slot as "report saved" (`tools/toy_survey.py` L11-17). A failed save
     on SCI3 with a saved control is a failure of the lent port: stop, and stack nothing on it. If the
     control's save fails too, both are read before a decision.
- **Fail.** A stop page, a hang, music missing where the accepted run had it, or a save that failed on SCI3
  where the control's saved. Read it against the control before anything else is stacked (AGENTS.md:
  isolate or revert). For a hang with no page, read `docs/lease-starves-pool.md` first.
- **Not measured in C1.** Load time (no video; the line per game is an impression), SCI3's time per block
  (D9), repeat launches, Virtual VMU On, the lent port in play (this reader lends only at the report
  gesture), saves, the other 14 readers.

### 8.2 Later stages [design]

- **C2, CART.** Only when a CART fix needs the room (9.6). CART is admitted by title descriptor, so it needs no
  K-UI change. Its GD stop page already shows the low engine's `STATE PORT CRC TOKEN OVERRUN`
  (`vmu_native_passive.c` L1743, built with `TOY_GD_STOP_PAGE`, which only CART has).
- **C3, Expendable and the trials.** Each needs a K-UI build with its new pin. Only when a fix on that reader
  needs the room.
- Before any other reader moves, repeat 5.1's dry run with that reader's own switches.
- **A reader that lends its port in play** (one whose worker saves while the game runs, as the Virtual VMU
  readers do) needs a stage of its own before it moves to SCI3. C1 lends only at the report gesture, after
  play (2.3), so C1 cannot show the lent port under play. The only console run of a reader that carries
  SCI3's lending code went to a black screen whose cause is open (3.2; R16).
- Until then the accepted readers stay as delivered.

## 9. Order with pending work

1. **Deep Fighter diag A** runs on the old driver, as delivered (AGENTS.md L397-398). Its result answers its own
   question. Nothing here changes it.
2. **This spec**, its independent read and this amendment (22 December), then the owner's decisions
   (section 13).
3. **The build**: current Main merged first (5.5), then commits 1 to 6, the host tests, the proofs and the
   gates (5.7). Then the C1 ZIP with its test list.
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
| R1 | The auxiliary's reads and writes mean something else under SCI3 | the contract (3.3); 5.2 items 1-7; scenarios 3, 4, 9-11, 16, 19-21, 30; faults 1, 5-7, 11, 12, 16, 20 |
| R2 | A missed halt during a seek leaves state 5, and the music waits for the low engine's next fetch | 5.2 item 4; scenario 9; fault 1 |
| R3 | A failed start returns `COMMAND` for `RESET` (the window reads `RESET` as its end) or leaves the card selected in state 0 (who meets it there was not traced) | 5.2 item 5; scenario 8; faults 3 and 4 |
| R4 | The test recipe's traps: an ignored assignment links the bus twice; a missing freeze changes Legacy | the recipe's three checks stop make in both cases (5.1, shown); the dry run; the Legacy bytes (7.2) |
| R5 | The US Toy Commander's movies without the resume, from a raw image | C1 game 3; page 2/2's `ID1`; the second control (D4) |
| R6 | SCI3's take is slower (C CRC, every block turned) and the music or window suffers | not measured (3.6). C1's music and play against the accepted runs and the control; the line per game notes stutter, dropouts and a load that felt longer (8.1), impressions only. The host count of the take is D9 |
| R7 | A pinned reader's file changes by accident and K-UI refuses it | C1 changes std only; 7.1 |
| R8 | The digest moves and a delivered reader changes silently | 7.1 and 7.3 before the pin |
| R9 | A latched port fault stops the music, the report save and the data stream until the next launch | The auxiliary's own fault: as today [code]; not this move's fix (9.6). **With SCI3 a failed hand-back at the end of a block also latches it**, where the old engine failed only that read and tried later ones (3.3) [code]. Scenario 27 shows it on the host; in C1 a stop page or a hang is read against the control first (8.1) |
| R10 | The loan needs more of the borrower's stack | It does not: the claim's 32 bytes sit under the gateway's 72-byte frame (104), within the gateway's deepest path (204), and the lent functions the callback calls are 16 bytes shallower (4.4) [count]. The build records the gateway's depth (5.7). C1's saved report uses this path at the end of each launch (pass rule 7) |
| R11 | The stage's words from the resident are wrong | the three symbol tools fail the build if one is (4.6); MagForce in C1 |
| R12 | The option changes SCI3 for its other uses | same-object on every profile (7.1); `make test-sci3` |
| R13 | The real code's stack is deeper than the sketch's (196), which lacks items 4, 5, 6, 8 and 9 of 5.2 | The build walks its own New resident with the spec's copy of the walk, which needs no tool change (4.3, 5.7); stop rule 6; D7. A table line in the repository's walk would be a tool change in its own commit; C1 does not need it |
| R14 | OVR is compared unfairly where the old engine resumed | judge OVR only where page 2/2 says `ID0` (8.1 pass 5) |
| R15 | A hang with no page | `docs/lease-starves-pool.md` first (AGENTS.md) |
| R16 | SCI3's lending code fails in this reader. Its one console run, in the Virtual VMU On Standard reader with SCI4, went to a black screen with its cause open (3.2) | This reader lends only at the report gesture, after play, so a fault cannot stop play (2.3). Scenario 20 on the host; pass rule 7 on the console; D8 |

## 11. Effort per step

AGENTS.md's table of 14 December, with the owner's request for this move (AGENTS.md L395-396: specs for this
move at max or extra-high effort).

| Step | Effort | Why |
|---|---|---|
| This spec | max | the owner's request for this move |
| Independent read of this spec | high | AGENTS.md: the independent read |
| This amendment (22 December), answering the read | max | the owner's request for this move |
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
- SCI3's time per block against the old engine's (3.6; D9). No console timing exists for these readers on
  SCI3.
- The old mode 66 engine on the host model. It compiles on the host, syntax only [host]; linking it to the
  model is open until commit 2 (6.1).
- The cause of the 20 December black screen in the Virtual VMU On Standard reader with SCI4 (3.2; D8). The
  owner parked it until the Virtual VMU is redone.
- SCI3's lending code on the console. C1's report save is its first run in a stream reader (pass rule 7).
- The room of the Toy Commander and MDK2 adapters.
- SCI3 in the Deep Fighter replay tree.
- The recipe's gates beyond the three symbol tools on an SCI3 link (package, VGA).
- Everything on the console.

Closed on 22 December by reading, no run [code; count]: what borrows the port in play with Virtual VMU Off
(nothing; only the report save borrows it, 2.3), and the borrower's stack with SCI3 (no deeper at any point
of the loan, 4.4).

Left unmeasured because the step did not name them, not because they are hard: a host instruction count of
the take (D9) and the adapters' room. Each costs minutes. Ask the owner first.

## 13. The owner's decisions

| | Question | Recommended |
|---|---|---|
| D1 | The verified resume: leave it out of SCI3 (a lost byte is a reread there too), or port it as an option of its own (high effort, size unknown) | leave it out (D1-a) |
| D2 | The CD music modules' Legacy resident, which no CD music launch uses: leave it on the old driver, or move it too | leave it |
| D3 | The first SCI3 build is a pure driver swap, tested on settled titles before any fix is stacked | yes |
| D4 | A second control: the US Toy Commander on the delivered reader | yes, if the Toy Commander is in C1 |
| D5 | Deep Fighter's next fix on SCI3: in its replay tree (one build check first), or the current-source stand-alone (adds a stage change) | the replay tree, if the check passes |
| D6 | The exact Toy Commander and MDK2 adapters and the Windows CE CD music modules stay on their drivers in this move | yes |
| D7 | The stack walk on the built New resident as a gate (5.7; stop rule 6). The recipe does not run it today. It answers whether the real code keeps within today's 212 bytes and the 304-byte room; the sketch's 196 lacks five items of 5.2 | yes. Cost: seconds inside the build (a script and the call graphs the recipe already writes); no console time |
| D8 | Go to C1 while the cause of the 20 December black screen is open (3.2). This reader shares the claim, the release, the byte clock and the lent select and byte with that module, and lends only at the report gesture, after play | yes, with pass rule 7. Cost: nothing beyond reading the page's save line and `STREAM.TXT`, which C1 brings back anyway. A failed save stops the stage (8.1). The owner parked that cause on 20 December until the Virtual VMU is redone |
| D9 | A host instruction count of the take per block before C1: the old engine against SCI3's CD music form, for a block read by DMA and one read by programmed bytes (3.6; R6). Counted from the disassembly of today's New resident and the build's, as `evidence/sci4-off-spec/capture-paths.txt` counted SCI4's capture (`sci4-off-spec.md` L246-256). It gives a size to read a slower load against; it is a count, not a timing | yes. Cost: minutes, during the build, once the build's New resident exists; no console time. If declined, 8.1's line per game (a load that felt longer than the control's) stands alone |

**Answered 22 December 2026 (CST).** The owner accepted all nine recommendations: D1-a, D2 leave it, D3 yes, D4 yes, D5 the replay tree if the check passes, D6 yes, D7 yes, D8 yes with pass rule 7, D9 yes. The build runs at high effort (section 11).

On D1 the owner asked whether Toy Commander needs its own rule. They kept D1-a for C1. If the US Toy Commander's movie stutters in C1 where the second control's does not, D1-b (the resume as a Toy Commander option of its own) is the next round.

## Evidence

[`evidence/cdda-sci3-port/README.md`](evidence/cdda-sci3-port/README.md) lists every file, how it was made
and what it shows. `SHA256SUMS` covers each file. The independent read, its scripts and their outputs are
in [`evidence/cdda-sci3-port/independent-read/`](evidence/cdda-sci3-port/independent-read/independent-read.md),
with their own `SHA256SUMS`; that README lists them. The amendment of 22 December cites them as
`independent-read/…`.
