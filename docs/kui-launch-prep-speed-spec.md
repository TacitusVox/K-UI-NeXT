<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: K-UI launch preparation speed-up (one scan index, one GMCACHE listing, one timing file)

Written 15 December 2026 (CST). **Not built. Not run on a console.** For a build at high effort.
The evidence is in [`evidence/kui-launch-prep-speed-spec/`](evidence/kui-launch-prep-speed-spec/README.md).
It follows the launch preparation diagnosis
([evidence/cdda-kui-launch-prep-diagnosis/README.md](evidence/cdda-kui-launch-prep-diagnosis/README.md)),
its candidates K1, K2 and K3.

Tags: [code] this repository's source at `d95b3d6e`; [record] a delivery or console record; [console];
[count] a host count; [estimate] arithmetic on counts and stated rates; [inference]; [design] a choice made
here; [owner] the owner's words. The originals were read in place by the host harness, with `python3 -I`
for the corpus list. No game bytes are in the evidence.

## In short

- **The owner's request** [owner, 15 Dec]: "Maybe try 1 and 2 in one build? Kind of sick of taking videos
  though. I would like this effort to affect more than just this group of games though - possibly speed up
  everything". Then: include K1 and K2.
- **The cost.** On a launch that runs SDK discovery, K-UI walks the whole executable about 37 times
  [count, V8]. Walk lines (work paid on every halfword) are 95 to 99% of the discovery's instructions
  [count]. Discovery, the extent check and the zero-tail check are about 12.5 s of Vigilante 8's launch
  [count and calibration; the diagnosis measured 11.5 + 0.4 + 0.6 s].
- **Change 1, the scan index** [design]. One indexing pass lists, for each of 16 instruction and pointer
  classes, every position where it occurs. Every whole-image loop then visits only the positions its own
  first test could accept. Each loop keeps its whole body. The answers stay the same by construction, and a
  host comparison over all 426 programs proves it. K1 and K3 are subsumed (section 4).
- **Change 2, K2: one GMCACHE listing** [design]. One folder pass fills a fixed 4 KiB presence map. Each of
  up to 12 record names that the map shows absent is not asked of the card. A name that may be present gets
  today's exact reads.
- **Change 3, one timing file** [design]. The launch timing report is appended to the same file on every
  launch, instead of overwriting it. The owner copies one file at the end of the round. No videos.
- **Item 2, hashing while reading: not in this build** [code; design]. The CPU is not free during an SD
  read: it feeds every transmit byte with interrupts masked. The only overlap left is inside that loop.
  That is a new mechanism in the shared SD driver, with no precedent. It is a separate study (section 7).
- **Saving** [estimate]: Vigilante 8 about 11.5 s of about 21.5 s (CD music); Star Wars Demolition about
  8.3 s; Dave Mirra about 5.2 s; F1 Racing Championship about 4 s on a first launch; Suzuki under 1 s;
  Ms. Pac-Man about 2.5 s on a first launch. Every native route that runs discovery gains, not only CD music.
- **Commits** [owner's decision]: three source commits, one behaviour change each, built together into
  one K-UI. Readers unchanged.
- **Console round**: seven cold launches over two parts, one timing file, no video. Part A on a CONTROL
  K-UI (the timing commit alone), Part B on the new K-UI.
- **Effort**: the build, high. The independent read of the source commits, high.

## 1. Baseline and scope

- The base [design]: the current head of `claude/hopeful-franklin-iw92h9` when the build starts. It merges
  S2's K-UI line (`5e555cf70a86`) and round 2b's K-UI line (`fdec3387be2a`, bit 22 admission). The
  measurements here are at `d95b3d6e` with the harness switches of both lines on
  (`KUI_NATIVE_ZERO_TAIL_MARKS`, `KUI_NATIVE_HEAP_RESTART_DIRECT`).
- Lines [AGENTS.md]: `python3 tools/check_gui_lines.py` rules. Merge any line it names before the build.
- The installed K-UI [record]: `5e555cf70a86` (`docs/gui-lines.json`). The installed CD music reader
  [record]: `713ffc33dbcf`, capability word `0xFF8003FF`, READY 195 over the 426
  ([cdda-s5-cached-route-bind-delivery.md](cdda-s5-cached-route-bind-delivery.md)). The CART lease reader
  `be05b52800ec`. None of them changes.
- K-UI only. The discovery sources (`src/core/vmu_native_*.c`) are also reader inputs. So each change sits
  under a K-UI switch that is off by default in the source, and on only for K-UI objects in `Makefile.dc`.
  Every reader rebuilds to its bytes. The build keeps a reader-inputs record.
- Scope [AGENTS.md]: Games loading paths. No menu, startup, branding or updater change.

## 2. Where the time goes today

Host counts with the S5 reader `713ffc33dbcf`, one first launch, CD music route (`before-cdda.jsonl`)
and Virtual VMU On route (`before-vmu.jsonl`). Seconds at 10.57 ns per host instruction, the median of
8 console discovery points (range 10.03 to 10.91) [the diagnosis].

| Program | Bytes | Route | Result | Discovery (M) | Extent + zero-tail (M) | Scans total (M) | Scans (s) | Names asked | Stored |
|---|---:|---|---|---:|---:|---:|---:|---:|---|
| Vigilante 8 PAL (1399) | 3,531,172 | CD music | READY | 1,084 | 96 | 1,180 | 12.5 | 12 | no |
| Dave Mirra PAL (206) | 3,843,492 | CD music | READY | 443 | 105 | 548 | 5.8 | 12 | no |
| Star Wars Demolition PAL (1232) | 3,812,260 | CD music | READY | 769 | 86 | 856 | 9.05 | 12 | no |
| F1 Racing Championship PAL (425) | 2,064,580 | CD music | READY | 502 | 7 | 509 | 5.4 | 12 | yes |
| Suzuki Alstare PAL (1284) | 1,033,152 | CD music | READY | 127 | 0.5 | 128 | 1.35 | 5 | yes |
| Ms. Pac-Man US (765) | 1,375,232 | CD music | READY | 322 | 0.5 | 322 | 3.4 | 12 | yes |
| ChuChu Rocket! (155) | 1,532,256 | VMU On | READY | 156 | 0.5 | 156 | 1.65 | 1 | yes [inference] |
| Shadowman (1112) | 1,610,812 | VMU On | READY | 183 | 0.5 | 184 | 1.94 (console 1.84) | 1 | yes [inference] |
| Vigilante 8 PAL (1399) | | VMU On | refused | 605 | 34 | 639 | 6.75 | 1 | never |
| Dave Mirra PAL (206) | | VMU On | refused | 237 | 39 | 276 | 2.9 | 1 | never |

- "Stored no" [count]: the zero-tail rows (V8, DM, SW) are never stored. They pay the whole discovery on
  every launch. A refused discovery is never stored either.
- "Stored yes": the next launch with the same reader build replays the record. Discovery then runs only on
  the first launch, and again after every reader delivery (the record key holds the reader's build).
- The US versions (1400, 207, 1233) count within 1% of the PAL ones [count].
- The other costs on V8 [the diagnosis; S2 on]: read 4.2 s, whole-file SHA-256 1.6 s, CRC-32 0.1 s,
  GMCACHE misses about 0.8 s (12 names at about 63 ms), other phases 2.3 s, hand-over about 1 s.

## 3. Change 1: the scan index

### 3.1 What the loops look like [code]

The builder has about 70 whole-image loops, plus the extent and zero-tail checks. On V8 it runs about 37
whole passes: `startup_p2` 5 times, the start-up head scan 5 times, layout loops 573, 541 and 567 three
times each, heap 196, form-2 434 and heap 628 twice each, and others once [count, gcov]. Each loop is one
of two kinds:

- **Anchored search.** The first test is an exact or masked halfword value. Examples: `0x2fe6`
  (`mov.l r14,@-r15`), `0x4f22` (`sts.l pr,@-r15`), `0x420b`/`0x430b` (`jsr`), `(op&0xf0ff)==0x400b`,
  `(op&0xff00)==0xd300`, the start-up anchors `{0x2f86,0x6122,0x251b,0x2fe6,0x6242,0x20e9}`.
- **Reference scan.** The first test is a branch, `mova` or PC-relative load whose target falls in a
  window, or an aligned word that points into the image.

The loop inventory, with each loop's first test and its class, is in the evidence
(`loop-inventory.md`).

### 3.2 The classes [design; counts over the 426]

Each class is a (mask, value) set on aligned halfwords, except WORD.

| Class | Members | Median share of halfwords |
|---|---|---:|
| 2fe6, 4f22, 420b, 430b, 432b, 9028, 741f, d206 | that exact halfword | 0.33% (2fe6), 0.41% (4f22) |
| p2 | `0x2fe6, 0x6242, 0x20e9, 0x2f86, 0x6122, 0x251b` | 0.52% |
| jsr | `(op&0xf0ff)==0x400b` | 1.8% |
| d3xx, d1xx | `(op&0xff00)==0xd300`, `0xd100` | 1.2%, 0.45% |
| trans | `bra`/`bsr` (`(op&0xe000)==0xa000`), `bt`, `bf`, `bt/s`, `bf/s`, `mova` | 6.4% |
| movl | `(op&0xf000)==0xd000` | 4.5% |
| movw | `(op&0xf000)==0x9000` | 1.6% |
| WORD | 4-aligned words with `(v&0x1fffffff)` in `[0x0c000000,0x0d000000)` | 3.6% of halfwords |

- WORD is a superset of every pointer test in the loops: `ram()`, `phys()`, `direct()` and `span()` all
  imply it for a K-UI image at `0x8c010000` [code]. All word scans step by 4 from an image-aligned start
  [code].
- Over the 426 [count, `index426.jsonl`]: entries per halfword median 0.235, max 0.383. Entries median
  149,616, max 659,450.

### 3.3 Layout and memory [design]

- Postings are stored per class as 2-byte offsets within 128 KiB pages, with a small page directory per
  class (16 classes x pages x 4 bytes). Positions stay in ascending order.
- Size over the 426 [count]: median about 0.30 MB, max 1.32 MB (The King of Fighters 2002, 3,440,692
  bytes). With 4-byte positions the max would be 2.64 MB.
- A hard cap [design]: if the counting walk finds more than n/4 entries (index above about 0.5 x n bytes),
  no index is built. Over the 426 the largest is 0.383 x n/2 entries, so every program fits.
- Where it lives: one `malloc` during preparation, after the executable is read. It is freed at the
  `finished:` label of `native_cache_prepare_repeat`, before the launch. The reader's memory geometry is not
  touched.
- K-UI's free heap at that moment is not measured [unmeasured]. If the allocation fails there is no
  index and every loop steps as today. The answers are the same either way. A metric records which path
  ran (section 6).

### 3.4 Building it [design; prototype count]

- Lazily, at the first converted loop that scans the registered image. So a GMCACHE hit builds nothing.
- Two walks: a counting walk, then a filling walk, plus one 4-aligned word walk each.
- The classifier must fit in the SH-4's 16 KiB operand cache. The scratchpad prototype used a 64K-entry
  table (128 KiB), which is fine on the host and wrong on the console. The build uses a table of at most
  1 KiB: a 256-entry table on the high byte that names the candidate classes, then exact checks.
- Prototype count [count, scratchpad only, not repository code]: V8, 132,111 entries, 47.7 M host
  instructions for the whole build. The prototype is in the evidence (`index_proto.c`) as a record of the
  measurement. The repository code is written fresh from this spec.
- Console cost [estimate]: 0.3 to 1.0 s on V8 with the small classifier. The after counts below include
  the prototype's 47.7 M.

### 3.5 The iterator [design]

One small API in a new K-UI file (for example `src/core/native_scan_index.c` with
`include/kui/native_scan_index.h`):

- `kui_native_scan_index_attach(p, n)` registers the executable buffer. `..._detach()` frees the index.
  Only `native_cache_prepare_repeat` and the physical disc preflight (`disc_vmu_launcher.c:131-136`)
  attach.
- An iterator takes: the caller's buffer and length, a set of up to about 4 classes, a start, an end, a
  step (2 or 4), a direction, and an offset (for anchors tested at `at-34` or `at-72`, as `startup_p2`'s
  form 1).
- It yields, in the loop's own order, each position whose first test could pass: the merged postings of
  its classes, with duplicates removed, filtered by the step's parity and the loop's bounds.
- It uses the index only when the caller's buffer lies inside the attached image and its start has the
  right parity (2 for halfword classes, 4 for WORD). Otherwise it yields every position from start to end
  by step, as today.

Each converted loop keeps its exact body, including its first test. Only the `for` header changes.

### 3.6 Why the answers are the same [design]

- A position the iterator skips is one where the loop's first test fails. On those positions the
  original loop does nothing: no counter, no state, no early exit. So skipping them changes nothing.
- Each converted loop is listed with its first test and the class union that contains it. A loop
  converts only if its first test implies membership. A loop whose first test is not a class (for example
  one that tests several unrelated values) stays a walk. The build lists those with their count.
- Order is kept. A loop that stops at its first match stops at the same position. A loop that walks
  backwards walks the postings backwards.
- The image must not change while the index lives. K-UI does not write to the executable buffer between
  the read and `finished:` [code, inference from `games_native_cache.inc`]. The host shadow mode
  (section 9) catches any loop where that does not hold.
- No index, or a refused buffer, gives today's stepping. So allocation failure, sub-buffers and copies
  are safe.

### 3.7 The switch and room

- `KUI_NATIVE_SCAN_INDEX`, default 0 in the source. `Makefile.dc` sets `GUI_SCAN_INDEX ?= 1` on K-UI's
  objects of the discovery files, `games_retail.o` and `disc_vmu_launcher.o`. Readers build with it off.
- Room [estimate]: about 3 to 4.5 KB of code for the index, the iterator and the converted headers. The
  branch head's `.text` end is not measured here. Round 2b's K-UI ended at `8C21E7A0` (6,240 bytes below
  `8C220000`) and S2's at `8C21E2C0` [record]; the merge should leave about 6,000 bytes [inference].
- Stop rule: no new 8 KiB step in `runtime.kui`. If the three commits cross it, stop and report before
  packaging.

## 4. K1 and K3 inside the index

- **K1** (compute the early start-up scan once): **subsumed in cost.** `startup_p2` still runs 5 times,
  because its callers pass different windows and forms. Each call now visits only the p2 postings (0.52%
  of halfwords) instead of every halfword. What is left [count and estimate]: the repeated candidate work,
  about 6 M instructions on V8 (about 0.06 s). That part is **not subsumed**. Caching the result would
  remove it, but it would add a second mechanism. Not worth it.
- **K3** (hoist the layout passes' common scans): **subsumed in cost.** The three layout variants still
  each run their loops 573, 541 and 567. Each visit now costs only the postings. What is left: the
  repeated candidate checks, about 0.3 to 3 M instructions per program [estimate]. **Not subsumed**, and
  small.
- Neither K1's nor K3's structure is changed. That keeps the proof simple: every function is called as
  today, with the same arguments, in the same order.

## 5. Change 2 (K2): one GMCACHE listing

### 5.1 Today [code]

- `native_cache_prepare_repeat` asks the card for records under
  `0:/KUI/GMCACHE/<64 lowercase hex>.nvr` (`games_native_repeat.inc`, `native_repeat_path`).
- It asks only when `pending` is set (an ordinary reader: Standard, dual, or CD music; not Smash native,
  not a VMU package) and the source is not inside `/kui/gmcache`.
- Order: row keys (`row_image`), the plain key, the proof key, layout rules D2, D1, D3, D4, heap v2.01
  twice, early SDK twice, pd 1.07 twice. Up to 12 names. Each `native_repeat_read` starts with `f_stat`.
- A miss costs a full directory search. On 9 December's card, about 63 ms per name (757 ms for 12)
  [record, `2ef39f4e`].

### 5.2 Reach [code]

| Route | Names asked | K2 effect |
|---|---:|---|
| CD music reader (including the CART lease title route) | 12 (Suzuki 5) | every launch, until a hit |
| Standard, dual and standalone New (CD music Off) | 1 | none: no listing |
| Smash native | 0 (owner cache) | none |
| VMU package (silver, toy) | 0 | none |
| Virtual VMU On disk records (`native-cache/v%u/<sha>.nvr`) | separate lookup | none |
| WinCE, compressed, scrambled, CDI, non-SCI | 0 | none |

### 5.3 The design [design]

- Before the first lookup, K-UI knows whether more than one name can be asked: `row_image`,
  `proof_allowed`, `heap_v201`, `early_sdk` or `pd107`. Only then does it list the folder. A one-name
  route does exactly today's I/O.
- One pass with `f_opendir` and `f_readdir` over `0:/KUI/GMCACHE`. For each entry whose name is exactly
  64 hex digits and `.nvr`, in any letter case, set one bit in a 4 KiB map (32,768 bits), indexed by the
  name's first 15 bits.
- Any other entry is ignored, except: a name with a non-ASCII character marks the map "unknown". (FatFs
  compares names after its own case folding; refusing non-ASCII keeps the map from missing a name that
  `f_stat` would find.)
- `f_opendir` gives no path or no file: every name is absent. That is today's answer (`f_stat` fails).
  Any other error, or a `f_readdir` error: "unknown".
- `native_repeat_read` then asks the map first. Bit clear: return false, as a failed `f_stat` does, with
  no card access. Bit set, or map unknown: today's `f_stat`, `f_open`, `f_read`, key and seal checks.
- Nothing is written to the folder between the listing and the reads [code: records are published after
  the launch].

### 5.4 Identical files and reads on a hit [design]

- A file that `f_stat` would find is a directory entry with that exact name under FatFs's folding. Its
  name is 64 hex digits and `.nvr`, all ASCII, so the listing sets its bit. So no hit is lost.
- On a hit, the read path is unchanged: the same `f_stat` (directory, size), `f_open`, `f_read`, key
  check and seal. The same bytes reach the replay.
- A clear bit only removes a call that would have failed. The record chosen, the log lines and the
  stored records are the same.

### 5.5 Memory and growth [design; estimate]

- Memory is fixed: the 4 KiB map, plus FatFs's `DIR`, `FILINFO` and its LFN buffer (about 1 KiB). It does
  not grow with the folder.
- Time grows with the folder, once instead of up to 12 times. The false-hit rate grows too: about 0.3%
  per name at 100 records, 3% at 1,000. A false hit costs today's one `f_stat`.
- A `f_readdir` pass decodes each long name, so it costs about one to two misses.

### 5.6 Saving [estimate]

- A CD music launch that asks 12 names and finds none (V8, DM, SW, and any first launch): about
  (12 - 2) x 63 ms, about 0.6 to 0.7 s at 9 December's folder. More as the folder grows.
- Suzuki (5 names): about 0.2 s. A launch that hits on its first name: none.
- Other routes: none.

### 5.7 The switch

`KUI_NATIVE_GMCACHE_LIST`, default 0. `Makefile.dc` sets `GUI_GMCACHE_LIST ?= 1` on `games_retail.o`.
A metric records the names the map skipped (section 6).

## 6. Change 3: one timing file for every launch

### 6.1 Today [code]

- A K-UI built with `KUI_SMASH_LAUNCH_TIMING=1` writes `KUI/apps/games/launch-timing.txt` after every
  native or WinCE launch, prepared or refused (`smash_launch_timing.c`). The owner's K-UIs are built that
  way [record, the S2 recipe].
- It opens the file with `FA_CREATE_ALWAYS`. Each launch erases the previous one. That is why the owner
  would have to copy the card after every launch.
- The write is outside `action_to_ready`, and the report says so.

### 6.2 The change [design]

- Open with `FA_OPEN_APPEND`. Write the same block (header to its `crc32:` line). Each block stays
  complete and self-checking, so existing parsers read each block as before.
- Check: the file size is the old size plus the block, and the appended bytes read back equal. Only the
  new bytes are read back, so the I/O per launch is about today's.
- Cap: if the file would pass 256 KiB (about 100 launches), start it fresh with `FA_CREATE_ALWAYS`.
- Smash's own report file follows the same rule.
- Two new metrics: `metric.scan_index_entries` (0: the index was not used) and
  `metric.gmcache_skipped` (names the map ruled out).
- No switch: the timing code is only in timing builds.

### 6.3 What the owner copies [design]

The whole file `KUI/apps/games/launch-timing.txt`, once, at the end of the round. Nothing to edit or pick.
STREAM.TXT is not needed: the reader does not change.

The record reads these lines from each block:

- Identity: `build:`, `image:`, `product:`, `reader:`, `virtual_vmu:`, `source_module_path:`,
  `source_module_build:`, `metric.module_crc32`.
- Totals: `state:`, `total.action_to_ready`.
- Phases: `phase.mde_read_hash`, `phase.mde_extent`, `phase.mde_proof`.
- Details: `detail.executable_read`, `detail.executable_sha256`, `detail.executable_crc32`,
  `detail.sdk_replay`, `detail.program_extent`, `detail.sdk_discovery`.
- Metrics: `metric.sdk_cache_hit`, `metric.scan_index_entries`, `metric.gmcache_skipped`.
- `crc32:`, to check the block.

### 6.4 What it does not cover

- The hand-over: KOS teardown, the stage's start and the reader's first screen (about 1 s on V8). This
  build does not change it.
- The stage's own phases (COLD, reload) and bootstrap to game.
- The report's own write.
- Gameplay. The owner says in words whether each game reached its title with music.

## 7. Item 2: hashing while reading [code; estimate]

- The read path: `sd.c read_blocks` calls `kui_loader_sd_read_multi`, then `sci_sd_bus.c dma_block`.
  DMA channel 1 drains the receive side. The CPU feeds every dummy transmit byte in `feed_read`, polling
  TDRE, with interrupts masked. After each 512-byte block the CPU bit-reverses it and checks CRC16.
- So the CPU is busy for the whole transfer. There is no free time to hash in, between blocks or behind
  the DMA.
- A fused SHA-256 and CRC-32 pass over warm data saves at most about 0.1 s on V8 (cache misses only).
  Not worth a commit.
- The only real overlap: hash the previous block's bytes inside `feed_read`'s TDRE waits (about 128
  cycles per byte at 12.5 MHz). Upper bound: V8 1.7 s, DM 1.9 s, Suzuki 0.5 s.
- That means changing the shared, interrupt-masked SD receive loop. There is no accepted precedent. A wrong
  step there corrupts reads for every route. `sci_stream.c` (a receive-only stream proved in readers) and
  the `kui_sci_async` probe are the only CPU-free mechanisms; neither is in K-UI's production read path.
- **Not in this build.** If the owner wants it: a separate study, at max effort, that settles the feed
  loop's timing on the console. Ask first.
- Its proof plan, for that study: identical SHA-256, CRC-32, S2's 64 KiB marks and the zero-tail prefix
  digests over the 426, and for every read size and offset the SD driver serves.

## 8. Reach across routes

| Route | Index | K2 | When it pays |
|---|---|---|---|
| CD music reader, zero-tail rows (V8, DM, SW) | yes | yes | every launch (never stored) |
| CD music reader, stored programs (F1, Suzuki, Ms. Pac-Man) | yes | yes | discovery on the first launch; K2 until the hit |
| CART lease title route | yes | yes | as CD music |
| Standalone New, dual, Standard (VMU Off) | yes | no (1 name) | first launch |
| Virtual VMU On, READY | yes | no | first launch |
| Virtual VMU On, refused | yes | no | every launch, up to the refusal |
| Smash native | yes | no | first launch (no saved mapping) |
| Physical disc with Virtual VMU | yes | no | each preflight [inference] |
| WinCE | no | no | WinCE prepares by its own route |
| Compressed, scrambled, CDI, non-SCI | no | no | no K-UI discovery |
| Timing file | all routes with a timing report | | every launch |

- After every reader delivery the record keys change. Every game's next launch is a first launch and
  pays the whole discovery. The index shortens all of those.
- No route needs an opt-in [global launch policy].

### 8.1 Expected saving per game [estimate]

Scans only (discovery, extent, zero-tail), host before, model after, at 10.57 ns. The after model keeps
the candidate lines, scales the walk lines by each loop kind's posting share x 1.5, and adds the
prototype's build count (`after-est.jsonl`). The range in brackets is the calibration's 10.03 to 10.91 ns.

| Program | Route | Before (M) | After (M) | Before (s) | After (s) | Scan saving (s) | K2 (s) | Total (s) |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| Vigilante 8 PAL | CD music | 1,180 | 156 | 12.5 | 1.65 (1.57 to 1.71) | 10.8 | 0.65 | 11.5 every launch |
| Star Wars Demolition PAL | CD music | 856 | 129 | 9.05 | 1.37 | 7.7 | 0.65 | 8.3 every launch |
| Dave Mirra PAL | CD music | 548 | 114 | 5.8 | 1.2 | 4.6 | 0.65 | 5.2 every launch |
| F1 Racing Championship PAL | CD music | 509 | 132 | 5.4 | 1.4 | 4.0 | up to 0.65 | about 4.6, first launch |
| Suzuki Alstare PAL | CD music | 128 | 46 | 1.35 | 0.49 | 0.86 | up to 0.2 | about 1, first launch |
| Ms. Pac-Man US | CD music | 322 | 84 | 3.4 | 0.89 | 2.5 | up to 0.65 | about 3.1, first launch |
| Shadowman | VMU On | 184 | 57 | 1.94 | 0.6 | 1.3 | 0 | 1.3, first launch |
| ChuChu Rocket! | VMU On | 156 | 56 | 1.65 | 0.59 | 1.1 | 0 | 1.1, first launch |
| Dave Mirra PAL | VMU On (refused) | 276 | 72 | 2.9 | 0.76 | 2.1 | 0 | 2.1 every launch |
| Vigilante 8 PAL | VMU On (refused) | 639 | 105 | 6.75 | 1.1 | 5.6 | 0 | 5.6 every launch |

- A non-CD-music standalone New game: not counted here. Its first launch runs the same builder, so it
  should gain like the CD music rows of the same program [inference]. Repeat launches replay and gain
  nothing.
- The calibration was made on today's code. The new code mixes fewer, more varied instructions. If it ran
  at twice the time per instruction, V8's after would be 3.3 s and its saving still about 9 s.

## 9. Correctness proof plan (part of the build)

1. **The 426, both routes, first and repeat launch.** CD music with `713ffc33dbcf`, and Virtual VMU On.
   Each program: the same result, log lines, record wire bytes, flags, GMCACHE names asked (in order) and
   stored records, with the index on and forced off. READY stays 195 with `713ffc33dbcf`. 1018, 1019 and
   169 stay refused (no bit 22).
2. **Shadow mode** (host only). Each converted loop runs both ways at each call, through the iterator and
   by stepping, and asserts the same state after. Over the 426, both routes. Zero differences.
3. **Mutations the shadow must catch**, one by one: a dropped posting, an extra or odd posting, a wrong
   class mask, an off-by-one bound at either end, reversed order, the wrong step parity, the wrong anchor
   offset, a stale index after a write to the image. Each must fail the shadow or the 426 comparison.
4. **Authored fixtures**: an anchor at the last legal position and one past it; WORD at 4-aligned and
   2-mod-4 positions; pointer words with area bits `0x20`, `0x40`, `0xC0` and none; odd pointer values; a
   window past the end; a sub-buffer that starts inside the image at an odd offset; an image of 0, 2 and 6
   bytes; the entry cap (more than n/4 entries); allocation failure.
5. **K2 fixtures**: folder absent; folder empty; upper-case names; a directory named like a key; a
   record of the wrong size; a non-ASCII name; `f_readdir` failing midway; 1,000 entries; a false hit.
   Each gives the same `native_repeat_read` answers and, on a hit, the same calls and bytes. The 426
   two-launch run gives the same reads on every hit.
6. **Timing file**: append after an old single block; two blocks; the cap; a short write; a readback
   mismatch; each block's `crc32` line; the existing report tests still pass.
7. **Readers**: every reader rebuilds to its bytes with the switches off (the installed CD music reader
   `713ffc33dbcf`, `be05b52800ec`, the duals, the physical root, the WinCE recipes). The production
   admission of `713ffc33dbcf` and `be05b52800ec` against the packaged K-UI is unchanged.
8. **Delivery checks**: VGA (`make test-game-vga`), `check_gui_lines.py` before the build and before
   packaging, room (section 3.7), boot.kui identical to runtime.kui.

Instruction counts after: the build reruns `kspeed_count.sh` on the six CD music and six VMU rows and
records them beside the estimate. That is a count of the real code, not a new study.

## 10. Commits [owner's decision]

The owner asked for one build. Each source commit holds one behaviour change. They are built together
into one K-UI, and tested together on the console. In order:

1. The timing file (section 6). Its K-UI is the round's **CONTROL**.
2. The scan index (section 3), with its host tests and shadow mode.
3. K2 (section 5), with its fixtures.
4. Records: the reader-inputs record, the build record, `docs/gui-lines.json`. No source change.

The independent read covers commits 1 to 3.

## 11. The console round (no videos)

### 11.1 The baseline

- No timing file exists for `5e555cf70a86` or `24e67e824a4c` [record]. The only one on this route is
  Ms. Pac-Man on `2ef39f4e2f3c` (action to ready 9,328 ms).
- The installed K-UI overwrites its file each launch, so using it as the baseline would mean copying the
  card after each launch.
- So the baseline runs once, in Part A, on CONTROL: the base plus commit 1 only. Same code as the new
  K-UI except the index and K2.

### 11.2 Old and new paths in one build

Not proposed. Read and hashing do not change here. For discovery, a K-UI that also ran the old loops would
add about 11 s to each V8 launch, and would still need a second K-UI to show the launch without them.

### 11.3 Records between the parts

A program whose record CONTROL stores would replay in Part B. Then Part B would not run discovery. So the
measured games are ones that never store: the zero-tail rows on CD music, and a program that Virtual VMU
refuses.

### 11.4 The launches

One launch per game, each from a cold boot. Before each part the owner checks the Diagnostics page's first
line (no photo): Part A names CONTROL's build, Part B the new build.

Part A, CONTROL K-UI (3 launches):

1. Vigilante 8: Second Offense PAL (1399). CD music On, Background loading New, Virtual VMU Off.
2. Star Wars Demolition PAL (1232). Same settings.
3. Dave Mirra Freestyle BMX PAL (206). CD music Off, Background loading Off (Standard), Virtual VMU On.
   This is the non-CD-music route. K-UI refuses it after discovery, as today [count; the console page is
   inferred]. The refusal page is the expected result.

Part B, new K-UI (4 launches): the same three, in the same order and settings, then:

4. Control: Suzuki Alstare Extreme Racing PAL (1284), CD music On, Background loading New, Virtual VMU Off.
   Why: it exercises the new K-UI's record path (K2's listing and then a stored record, or a first store)
   and plays with CD music. It is the only control.

Then the owner copies `KUI/apps/games/launch-timing.txt` and says in words, per game, whether it reached
its title with music (or, for Dave Mirra, the refusal).

### 11.5 Predictions [estimate]

| Game | Line | Part A | Part B |
|---|---|---:|---:|
| Vigilante 8 PAL | `detail.sdk_discovery` | about 11.5 s | about 1.0 to 1.7 s (3.3 s at most) |
| | `detail.program_extent` | about 0.4 s | under 0.1 s |
| | `detail.sdk_replay` | about 0.7 to 0.8 s | about 0.1 to 0.15 s |
| | `total.action_to_ready` | about 21 to 22 s | about 9.5 to 11.5 s |
| Star Wars Demolition PAL | `total.action_to_ready` | | about 8 s shorter than Part A |
| Dave Mirra PAL, VMU On | `detail.sdk_discovery` | about 2.6 to 2.9 s | about 0.7 to 0.8 s |
| Suzuki Alstare PAL | `metric.sdk_cache_hit` | | 1 if its record is on the card, else 0 |
| all Part B | `metric.scan_index_entries` | | above 0 |

### 11.6 Failure table

| Seen | Meaning | Next |
|---|---|---|
| Part B `scan_index_entries` is 0 | the allocation failed; no index | measure free heap at prep; no saving claimed |
| Part B discovery not shorter | the iterator falls back, or the classifier is slow on SH-4 | count the fallback; host check of the converted headers |
| Part B discovery shorter, total not | time moved elsewhere | compare the phase lines |
| A different result or page than Part A | an answer changed | stop; withdraw the K-UI; host shadow on that program |
| `sdk_replay` not shorter on V8/SW | the listing ran "unknown" or slow | read `gmcache_skipped` |
| Suzuki does not reach its title, or no music | record path or replay | compare its record with the host's |
| A block missing, or its `crc32` wrong | the append failed | the log names it; the round's other blocks stand |
| The Diagnostics line names another build | wrong K-UI on the card | rerun that part |

## 12. What stays unmeasured

- The index's real console cost. The after numbers are a model on host counts.
- K-UI's free heap during preparation.
- The GMCACHE folder's size today, and so K2's saving today.
- The standalone New route's discovery count, and the physical disc route's.
- The hand-over and bootstrap-to-game (not in the timing file; not changed).
- Hashing while reading (item 2): not built.
- Repeat launches: not run. Stored-record replays do not use the index.

## 13. Effort per step [AGENTS.md, 14 December table]

- The build from this spec: **high**.
- The independent read of commits 1 to 3: **high**.
- Packaging and the delivery record: medium.
- The console result's reading: medium, unless a page shows an unexplained stop.
- Item 2's study, if the owner asks for it: max. Ask first.

## 14. Open questions for the owner

1. Item 2 (hashing inside the SD feed loop, up to about 1.7 s on V8): a separate study at max effort, or
   leave it?
2. Dave Mirra with Virtual VMU On is the non-CD-music launch. It ends at the refusal page by design. Is that
   acceptable, or would you rather a game that starts (which would need its record removed between the
   parts)?
3. The ZIP follows S2's pattern: the new K-UI in `KUI/`, CONTROL in `CONTROL/KUI/`, nothing else.
