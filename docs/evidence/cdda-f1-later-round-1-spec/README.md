<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: F-1's later kinds, round 1 spec

The host evidence of
[cdda-f1-later-round-1-spec.md](../../cdda-f1-later-round-1-spec.md),
13 December 2026 (CST): the study of the step's 14 programs, and the
prototype of round 1 (the zero tail with the top stack). Nothing here was
built for the console or run on one. No code in the repository was
changed: the prototype (`proto.patch`) was applied to a scratch copy of
the source.

No game bytes are kept here. The owner's programs are read in place. The
outputs hold addresses, sizes, counts, register values, K-UI's log and
refusal lines, record digests, and SHA-256s of whole files and of the four
rows' prefixes. The spec (3.2) and this README quote a few start-up
instructions of two programs, as short quotes. `oneslot.py` wrote three
copies of programs, in a scratch folder outside the repository, for K-UI's
heap scan of the three two-slot programs; they were deleted after use.

## Inputs

- **The programs:** the unpacked CD-audio bundle of 20 November (the
  folder with `library.json` and `games/`), as rounds 2 to 4 read it.
  `B2_CORPUS` names that folder. Its `library.json`:
  `bddfc05aacb709a2926023450556c4e66c386fdbac675d409802260f130e78eb`.
  The table below gives the 16 programs this study names.
- **The corpus tables** (through `../cdda-b2-study-2026-12-05/corpus.py`,
  `0efdb4aa8e66e372a47b77fe7f8be7d28d968121400fd614197add3784e0e16d`):
  `../cd-audio-corpus-2026-11-20/games.json`
  `61b58177ff2ed6c94e4b55c7abf9db795b0399d1b44784d34681c3542dfe3617`,
  `../cd-audio-corpus-2026-11-20/gates.json`
  `c95ab057dc7ae03c42f7bef5e4b5be651a6e960567e405c4c094096e0e0ad45d`,
  `../cdda-coverage-plan-2026-12-04/coverage.py`
  `735d86abbfad3fdd7793d0be472e3a392901c6a42fa35a943e405116dfcec8f4`.
- **The source:** this branch's head
  `805135223e17001bcba4c6d864998185d7b2f016` (tree
  `81b7b1f64749bc05f8950e838717439939e6ce51`). The tree at `fb41effd`
  has the same source; only documents changed since.
  - The scratch base: that tree less the nine images under
    `resources/Share-1280/` (not build inputs). Tree
    `864c6609a08fa46a1f94d36b7c7695d3038d9659`; the outputs name it by its
    scratch commit `7df60148f142`.
  - The prototype: the base with `proto.patch` (12 files, +254 −3;
    SHA-256 `9de5ac7d7866d4c57b7a6702612a9cbc539b75a1d3ec66cac48279b84624ca47`).
    Tree `959f5ea9ef951dadc79badbbc43faa4cc90abc12`; the outputs name it
    by its scratch commit `987c39f23ede`. It is not the build: it leaves
    out the spec's host tests, the witness test's statements and the
    `whole` field's switch (spec 3.4).
- **The reader:** round 3's packaged copy of `36dda6dc085a`,
  `../cdda-early-sdk-pd107-round-3/retail-native-cdda-36dda6dc085a.kui`,
  `9aab6ad6e7f6b7bed3bfc14f0346e230ead640aeb206276d9d7860976b6115d1`
  (word `0xF80003FF`, lease 0x47000). `module_bit26.py` makes a
  host-only copy with bit 26 in its word (`0xFC0003FF`),
  `bd264550d05ff7ef3aa2d8794649225fb052a21408827211008edba8a1d6af34`.
  K-UI's harness reads only its word and lease. It is not kept here and
  was never packaged.
- **The harnesses reused:**
  - round 3's launch-check harness,
    `../cdda-early-sdk-pd107-round-3/route426.c`
    `548c672d15f50ae6a1a5927545a4ee89b86e41ffc3529c43887e920ee3120a1b`
    and `route426.sh`
    `c740b18fa17996bea972be65688de1927804446a25b547a40efb4665f302f074`,
    over `tests/test_games_native_cache.c`
    `9bca4d4ccbc9ddefc656558f58dcc8bf76434425025175686c845b5a43f8618c`;
  - the start-up model: the F-1 study's
    `../cdda-f1-study-2026-12-11/emu.c`
    `fe0915ad831b8547b329de869b80e8ecb57052a40685f32ac7760d544574f59c`,
    through round 3's generator
    `../cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py`
    `a6df20c2f936f19a94ca8ffb14d671c6d69f81e9088cc73cba6b87f6143f1e2c`
    with `../cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py`
    `0c8d5f55685d38eb4aab58aabf79b2de5b65186023f47be8c921cff1f04892db`,
    `../cdda-early-sdk-pd107-penpen-memory-2026-12-13/make_emu_pd107.py`
    `a398f8a922b98b00cc7dd4d3fb0f8eb01e3855cf2c758257d8b7cf4e2116eb9b`
    and `../cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py`
    `f1cf396e236999523ce343afe373cbc1526430217d4d0d677537d9fc53446df2`.
    The generated source:
    `8d18426024ec7d60a2fe383b222a93d3bc4d86a1c5153febd2c7c433e6f3bb63`;
  - K-UI's heap scan for the model's entries,
    `../cdda-f1-study-2026-12-11/heap_entries.c`
    `65f4dedf8a4ef06097eda0590bc0290d6cbc14386e0186ff313d11d04f8bd6c4`.
- **The F-1 study's records** that the spec cites (3.8, 10):
  `../cdda-f1-study-2026-12-11/tables.txt`
  `65eedf22ee4fc8b6e47d61b094c5f685e18d0721b4ac05983125f3f6ba87eb74`,
  `model-base.jsonl`
  `5c75b56cdfecb029b3e12c64d575856e9508e0aa39d5c2209fe47dfdc387e0e4`,
  `model-seeds.jsonl`
  `eb6dfcf832efef3bcee2fe2602210270435e7025bd6d8c7fc3e95752da8d46c0`.
  Step 0 (spec 5) uses its `proto/stage_replay.c`
  `d0ca73bce0738b08281da77a00a507f2f205f9a555eb065f03dfd38018054ce8`,
  `route_at_call.c`
  `926bc170bcd219c3e7a3bfaf38403b98b72bc5b3f63373a593f3547004ebb26e`
  and `lease_at_return.c`
  `d48b1b9d935f2421a2997260cba975683af35beec50b3724a8813135e6a308bf`.
  None of the three was run here.

### The programs

| Id | Disc (corpus title) | Kind | Bytes | CRC-32 | SHA-256 of `1ST_READ.BIN` |
|---|---|---|---|---|---|
| 1399 | VIGILANTE 8 SECOND OFFENSE (E) | zero tail, top stack (round 1) | 3,531,172 | `8B124A00` | `bf1c70dd574beb682a45926b5fee26fd224a1145f39b4c797c01018358b42362` |
| 1400 | VIGILANTE 8 SECOND OFFENSE (U) | zero tail, top stack (round 1) | 3,530,372 | `4553A3B1` | `06f5a6fcdc9f8e0ef486a1ce1df7fcf61f5a756dbef7248139291ae520e3d3e7` |
| 1232 | STAR WARS:DEMOLITION (E) | zero tail, top stack (round 1) | 3,812,260 | `ED2B99ED` | `bea8797033725629a4a65eb92c5d9364130f36cd0d03f5dee97e03195829a6a3` |
| 1233 | STAR WARS DEMOLITION (U) | zero tail, top stack (round 1) | 3,813,220 | `9252350F` | `5a2e46e7b4c0937837923552592319b00f06cf49e433a7da97e24327efbace0f` |
| 1284 | SUZUKI ALSTARE EXTREME RACING (E) | late route bind | 1,033,152 | `5EF8662C` | `35d305714769c50fd22ac3077e7650c3c57c84a40c65166085e2fc6c71bfe48a` |
| 1285 | SUZUKI ALSTARE EXTREME RACING (U) | late route bind | 1,032,768 | `3F0D3574` | `41d5fbc3fcb4ac619a79670e1f0d269e3e4e6736a7a178f1c7f844747c2b9ecd` |
| 206 | DAVE MIRRA FREESTYLE BMX (E) | late route bind | 3,843,492 | `94735121` | `230b694e6445c6d0e91e8f350ad950bf27166776ba0117a16537b37ddaebe552` |
| 207 | DAVE MIRRA FREESTYLE BMX (U) | late route bind | 3,886,244 | `77D187B2` | `92a401674dce43cd6c8239b1954fca133228285569db74e3c7f36a4f867e7fbf` |
| 425 | F1 RACING CHAMPIONSHIP (E) | late route bind | 2,064,580 | `69A8D955` | `cf06ad94dd54ca6dec5e6c4161cf58594bec1cb6fe31c8ae9b34cf3a5131511d` |
| 1018 | ROADSTERS (E) | restart row | 840,576 | `702D56A6` | `3ef48a632796a951b68ae3d5b3499b12caa3eae0c1a3a6c114bcfd465222595d` |
| 1019 | ROADSTERS RC7 (U) | restart row | 815,104 | `F918AAE8` | `6534c7c73abc65718017925d0c0af86c3b6d1c9e09407ee648f51a5fdc46da56` |
| 1017 | RIPPIN' RIDERS (U) | restart row | 1,395,392 | `21E782DA` | `91526a90852eb2213430178c21d2fd91e1894dba720eaf61d35ca7c157686bfb` |
| 1173 | SNOW SURFERS (E) | restart row | 1,396,352 | `D3654606` | `96b6c7987f1b4db3dcbc842240b295324324a2644a53821b8f3175e8e13b6155` |
| 1216 | SPEC OPS2: OMEGA SQUAD (E) | restart row | 1,004,180 | `FAE050B6` | `c856462f6ca3c0f4197b8b6fffd03bcae98aeffaff4af1d33459f23d946af13f` |
| 1077 | SEGA EXTREME SPORTS (E) | control C1 | 1,952,868 | `67E1AA49` | `bd118791949bc6527deb002f877582e3630ce39ed7d8b373cad56714fa7e21e2` |
| 859 | POD SPEEDZONE (U) | control C2 | 1,758,340 | `E41C2053` | `7c20be7e7bf8160c0d2b6f1ea405ec8bfe4bf02094f29423a9d6ec557e8b5cac` |

The CRC-32 is the one `KUI/SURVEY/STREAM.TXT` names a program by. The
stage checks also ran Unreal Tournament (E, 1388), Hydro Thunder (PAL,
571) and PenPen (PAL, 867) as controls, from the same bundle.

## Files

| File | What it does | Output | Spec |
|---|---|---|---|
| `programs.py` | The 14 and the two controls: size, CRC-32, SHA-256, and K-UI's answer in each route426 output given (today's first) | `outputs/programs.txt` | 2, 3.1 |
| `probe_today.c`, `probe_today.sh` | K-UI's record builder's deciding steps today, each on its own: the extent, the heap scans, the call proof, the SCI family | `outputs/probe-today.txt` | 3.1 |
| `models.txt`, `run_models.sh`, `leasecmp.py` | The start-up model for the 14, to 1.5 billion steps, without and with the stage's three lease calls; the comparison of the two runs | `outputs/leasecmp.jsonl`, `outputs/leasecmp-table.txt` | 3.1, 3.8 |
| `oneslot.py` | For the three two-slot programs, a scratch copy with the second slot's word zeroed, so that K-UI's heap scan (`heap_entries`) gives `models.txt` the allocator's entries. The model runs the original programs | (deleted after use) | 3.1 |
| `crt0peek.py` | A few start-up forms, read in place | (not kept) | 3.2 |
| `zero_tail_census.py` | Every program of the 426 that ends in `0xDEADDEAD`: the words naming the marker, their loads, the zero run, today's answer | `outputs/zero-tail-census.txt` | 3.2 |
| `ztform.c`, `ztform.sh` | The prototype's zero-tail check on seven programs at their prefixes, then with each of 12 changes made in memory | `outputs/zero-tail-form.txt` | 3.3 |
| `rows.py` | The four rows' values (prefix, its SHA-256, the whole file) and their C text | `outputs/rows.json`, `outputs/rows-c.txt` | 3.4 |
| `proto.patch` | The prototype of the spec's commits 1 and 2, on the scratch base | (a tree) | 3.3 to 3.7 |
| `module_bit26.py` | The host-only reader copy with bit 26 | (scratch) | 3.6 |
| `make_route426zt.py`, `route426zt.sh`, `compare426.py` | K-UI's launch check over the 426 by round 3's harness, the replay as the prototype stage does it; the row-by-row comparison | `outputs/route426-base.jsonl`, `outputs/route426-proto-bit26.jsonl`, `outputs/compare-*.txt` | 2, 3.5, check 4 |
| `dump_records.sh`, `build_stage_check.sh`, `stage_check.c`, `stage_check.sh` | K-UI's records for named programs through the stage's own steps (extent, selection, replay, release head, coherence, placement, stack rule), built from the accepted and from the prototype stage source | `outputs/stage-named-proto.txt`, `outputs/stage-named-accepted-stage.txt` | 3.6, 3.7, check 6 |
| `stage426.sh` | The same for every record of the 426 (no stack pointer) | `outputs/stage426.jsonl`, `outputs/stage426.txt` | 3.9, check 6 |

Notes on the outputs:
- `route426-base.jsonl` equals pd 1.07 round 4's
  `../cdda-early-sdk-pd107-round-4/outputs/check4-route-c2.jsonl` byte
  for byte (`9ddca2c12f26c1de17ef2e151ba25da2ba4418e581613b9a24e4dad9ce0bc6ff`).
- A refused row's `text` in the route426 outputs (and `programs.txt`) is
  K-UI's Background loading sentence, `native_cache_refusal()`. With CD
  music On, `games_retail.c` (line 2097) shows
  `native_cache_cdda_refusal()` instead. `standalone` is true for the 13
  refused programs of the 14, so that screen says "Only standalone New
  can take this game, but it has no CD music. Set CD music Off" (with
  "and Background loading Off" where the standalone New module is not
  installed).
- The harness replaces K-UI's start-row lookup (by the record's image)
  with its test fixture's (`tests/test_games_native_cache.c`, line 475),
  which answers no. So it logs "data-word proof" where the console K-UI
  logs "reviewed start-up pool". The record's bytes do not depend on it
  (spec 3.5).
- The stage outputs begin with the build lines the scripts print on
  standard error (the trees and switches); the rest is standard output.

## Running it again

From the repository root, with `B` the bundle's folder and `S` a scratch
folder outside the repository (the trees and the model's raw outputs stay
there; only the files in `outputs/` belong here):

    E=docs/evidence/cdda-f1-later-round-1-spec
    M=docs/evidence/cdda-early-sdk-pd107-round-3/retail-native-cdda-36dda6dc085a.kui
    export B2_CORPUS=$B
    mkdir -p $S/base && git archive 80513522 | tar -x -C $S/base
    rm -r $S/base/resources/Share-1280
    cp -a $S/base $S/proto && (cd $S/proto && git apply $OLDPWD/$E/proto.patch)
    python3 -I $E/module_bit26.py $M $S/bit26.kui

The outputs name each scratch tree by its scratch commit. A tree made
again gets another commit name (its tree hash is the one above once it is
a git repository with every file in one commit), and a tree that is not a
repository prints an empty name. No answer depends on the name.

1. Today's answers (3.1): `bash $E/probe_today.sh $S/base`.
2. The launch check over the 426, each about a minute:
   - `bash $E/route426zt.sh $S/base $M $S/base.jsonl`;
   - `bash $E/route426zt.sh $S/base $S/bit26.kui $S/base-bit26.jsonl`;
   - with `Z="-DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_ZERO_TAIL_ALLOWED=1"`:
     `EXTRA_DEF="$Z" bash $E/route426zt.sh $S/proto $M $S/proto.jsonl`
     and
     `EXTRA_DEF="$Z" bash $E/route426zt.sh $S/proto $S/bit26.kui $S/proto-bit26.jsonl`;
   - the withdraw value 0:
     `EXTRA_DEF=-DKUI_NATIVE_ZERO_TAIL=1 bash $E/route426zt.sh $S/proto $S/bit26.kui $S/withdrawn.jsonl`;
   - then `python3 -I $E/compare426.py $S/base.jsonl X` for each other
     output X: `proto.jsonl` gives `compare-proto-accepted-reader.txt`,
     `proto-bit26.jsonl` `compare-proto-bit26.txt`, `base-bit26.jsonl`
     `compare-base-kui-bit26.txt`, `withdrawn.jsonl`
     `compare-proto-withdrawn-bit26.txt`.
3. The 16 programs' table:
   `python3 -I $E/programs.py $S/base.jsonl $S/proto-bit26.jsonl`.
4. The stage over the named records (two builds each, a few minutes):
   `ZT=1 bash $E/stage_check.sh $S/proto $S/proto $S/bit26.kui 1399:8cffff8c 1400:8cffff90 1232:8cffff78 1233:8cffff78 1388:8cfffe6c 1077:8cffffe8 571:0 867:0 859:0`
   gives `stage-named-proto.txt`; the same with `ZT=0` and the reader
   tree `$S/base` in place of the second `$S/proto` gives
   `stage-named-accepted-stage.txt`. The stack pointers are the model's
   at the heap call (0: not modelled).
5. The stage over every record:
   `bash $E/stage426.sh $S/proto $S/base $S/proto $S/bit26.kui $S/stage426`
   (writes `stage426.jsonl`; prints `stage426.txt`).
6. The zero tail: `python3 -I $E/zero_tail_census.py $S/base.jsonl`;
   `bash $E/ztform.sh $S/proto 1399:3400128 1400:3399328 1232:3681216 1233:3682176 206:3712448 207:3755200 1398:3425280`;
   `python3 -I $E/rows.py $S/rows.json` (prints the C text).
7. The model (about ten minutes with eight at once):
   `bash $E/run_models.sh $S/model`. The model runs the original
   programs. `models.txt` takes each allocator's three entries from K-UI's
   heap scan (the F-1 study's `heap_entries.c`, compiled against
   `src/core/vmu_native_heap.c`); for the three two-slot programs (1017,
   1173, 1216) the scan ran on `oneslot.py`'s copies, whose slots are in
   its usage. These runs were made in scratch with the same command
   lines, model source and hardware words as `run_models.sh` writes; the
   script itself was not run again. `leasecmp.py` over those runs gives
   `outputs/leasecmp.jsonl` byte for byte.
8. The start-up code (3.2), short quotes only, for example
   `python3 -I $E/crt0peek.py $B/games/1399-T13002D-VIGILANTE-8-SECOND-OFFENSE/1ST_READ.BIN 8c0965e0 40`.

Every other output was made again with these scripts from the scratch
trees, and each equals the file here byte for byte.

## The executable size in the reader's stage (spec 3.6)

Every use of `exec_bytes` in the CD music reader's stage
(`vmu_native_heap_probe_stage.c` and what it includes), by when it runs,
at `80513522`. The prototype's selection changes it, on a zero-tail
launch only, after the extent proof.

- **Before the bootstrap: the whole file** (`retail_stage.c` 1763,
  `exec_bytes = manifest.boot_bytes`):
  - the boot CRC (1789) and the leftover clear (1418 to 1421), which
    clears from the file's end, so the tail and its marker stay as
    loaded;
  - the VGA, TV60, memory-fit, low-keep and port-split identification
    (`native_game_vga_stage.inc` 13 to 151), by exact size and CRC;
  - the movie scan and the survey's record
    (`toy_survey_stage.inc` 144): `STREAM.TXT` names the whole file;
  - other titles' checks by exact size (`retail_stage.c` 1829, 1856,
    1868, 2068, 2090, 2332, 2341, 2668).
- **In the relay, before the selection: still the whole file**:
  - the base relay's CRC after bootstrap 2, "ENTIRE EXECUTABLE VERIFIED"
    (`retail_stage.c` 2722, 2724), and the RAM patches where compiled
    (2833, 2834);
  - the CART route (`vmu_native_heap_probe_stage.c` 1167; the CART lease
    reader's only);
  - the extent proof (1195 to 1201).
- **After the selection: the prefix**, on a zero-tail launch:
  - the replay (`vmu_native_passive_stage.inc` 303, 327);
  - the release head's literal (177), the SDK coherence check (238;
    `vmu_native_sdk_coherence_stage.inc` 10 to 130), the live checks
    (255, 259, 263) and the allocation-failure hook (703);
  - the placement (`vmu_native_heap_probe_stage.c` 337 to 343) and the
    budget plan (697);
  - the SCI route admission at the heap call
    (`vmu_native_sdk_sci_route_stage.inc` 101, 107). The F-1 study ran it
    over the whole file (route 1 at the call, spec 3.8); step 0 runs it
    again over the prefix (`route_at_call.c`);
  - the VGA handoff after the relay returns
    (`native_game_vga_stage.inc` 163 to 185, called from
    `retail_stage.S` 381). It acts only on a profile the identification
    found; none of the catalogs names the four's products, sizes or
    CRCs.
- **Not reached by the four:** the fixed and arena plans (559, 572: only
  for an arena record or one without an initializer slot; the four's
  records have a slot); the scanning path (1224 to 1259
  and `native_cold_discovery.inc` 11), which runs only after a miss, with
  the whole file restored; Time Stalkers' preclear
  (`vmu_native_preclear_stage.inc` 98: it answers no for any other
  allocator); Toy Commander's read-ahead test
  (`vmu_native_readahead_stage.inc` 246, size 748,444); the evolution
  trace (one traced image's diagnostic).
- **Not in this route:** `native_ram_map_stage.inc` and
  `native_standalone_reader_stage.inc` (the standalone reader),
  `disc_vmu_return_stage.inc` (the disc stage, Virtual VMU On), the Smash
  and Windows CE files, and `vmu_maple_observe_stage.c` (another
  recipe's stage).

## The start-up code read (spec 3.2)

Read with `crt0peek.py`; the arithmetic between its forms was read from
the halfwords by hand.
- Vigilante 8: Second Offense (PAL), start-up code at `8C05AC60`:
  `mov.l @(8c05ac84),r15` (= `8C36E1A0`, the marker's address); the BSS
  bounds `8C118804` and `8C2CE3B8`; then `jsr` to `8C0965E0` and to
  `8C1006A0`. The US pressing: the same form, marker `8C36DE80`.
- Its routine at `8C0965E0`: `sts.l pr,@-r15`; a call to `8C100540`;
  the word at `8C055C74` masked with `E0000000`, or `0D000000`, less 4;
  `mov r1,r15` at `8C0965F6` (the stack at `8CFFFFFC`); calls to
  `8C08B000`, `8C08E580` and `8C08E520`; `lds.l @r15+,pr` from the new
  stack; `rts`.
- Star Wars Demolition (PAL), start-up code at `8C04D600`:
  `mov.l @(8c04d624),r15` (= `8C3B2BA0`, the marker's address); the BSS
  bounds `8C0EC620` and `8C331F60`; then `jsr` to `8C04EA60`. The US
  pressing: the same form, marker `8C3B2F60`.
- Its routine at `8C04EA60`: `sts.l pr,@-r15`; the same mask, or and
  less 4; `mov r1,r15` at `8C04EAAC`; `jsr @r5`, `jsr @r9`, `jsr @r8`;
  its saved registers and `pr` popped from the new stack; `rts`.

## Results in short

- **Today** (K-UI `fb41effd8238`): 13 of the 14 are UNSUPPORTED ("SDK not
  recognized"): DIRECT32 found with no call proof for 8, the heap scan
  ambiguous (−2) for 3, and for Star Wars ×2 the plain scan finds none
  and syMalloc 2.01's finds family 5 with no call proof. F1 Racing
  Championship is READY and stops in the stage at the route bind (the
  console, 9 December).
- **The prototype over the 426:** with bit 26, exactly 1399, 1400, 1232
  and 1233 go from UNSUPPORTED to READY (182 to 186), each replayed over
  its prefix and not stored; every other row is equal. With the accepted
  reader's word, with the withdraw value 0, or with today's K-UI and the
  new word: 0 rows change.
- **The stage:** the prototype stage replays the four over their prefixes
  and passes the release head, the coherence check, the placement and
  the stack rule with the reserve (today's rule refuses each). For the
  other 182 records it gives the accepted stage's answer. The accepted
  stage refuses the four's records (no replay over the whole file).
- **The zero-tail check** holds for the four, Dave Mirra ×2 and Vigilante
  8: Second Battle (J); each of the 12 changes behaves as intended.
- **The lease:** within the model's reach, for all 14, every game
  request the two runs share gets the same address with and without the
  lease, and none fails. Roadsters has the least room beside it (4.10 MB)
  and makes no request in reach.

## Not run here

F-1's review steps 4 and 5 and the budget plan for the four, and step 3
with this reader's switches (the spec's step 0); any build; the reader's
room; the witness test; the independent read; any console test. Requests
past the model's reach, a second heap start in play, any other code that
might read the first stack, and the five seeds that stopped before the
call were not looked at further.
