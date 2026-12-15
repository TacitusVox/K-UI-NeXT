<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Diagnosis: K-UI's time from the A press to the CD music reader (15 December 2026)

The owner: "how about from when I press 'A' to when the bootstrap finally
starts? That's also a substantial amount of time." This is a read-and-measure
diagnosis. Nothing was built, packaged or delivered, and no console test was
asked for. Source: this repository at `98cae0f3` (K-UI `24e67e824a4c`'s
launch sources; the S1, S2 and S3 changes are not in it).

Tags: [console] a console result already in this repository or the S1
videos; [code] this repository's source; [count] a host instruction count of
K-UI's own code on the owner's original programs; [estimate] a count or byte
total times a rate measured on the console; [inference].

## In short

- **What the screen shows** [console: the S1 Part A contact sheet, Vigilante 8
  PAL]. "A Launch" at 0 s; "Preparing selected game launch..." from 1 s to
  25 s with nothing changing; black at 26 s; the reader's first screen
  ("LAUNCHER HAS SHUT DOWN ... LOADING OWNER IP AND EXECUTABLE") at 27 s.
  The video cannot split the 25 s.
- **Where the time goes** [estimate; checked against the one console
  launch-timing file on this route]. For Vigilante 8 PAL, a first launch:
  SDK discovery about 11.5 s, the executable read about 4.2 s, K-UI's other
  phases about 2.3 s, SHA-256 of the whole file 1.6 s, the prefix SHA-256
  1.6 s (S2's), the hand-over about 1 s, card lookups that miss about 0.8 s,
  the zero-tail check 0.6 s, the extent proof 0.4 s. The sum at median rates
  is about 24 s against the video's 26 ± 1 s.
- **The largest part is SDK discovery**, not hashing. It scales with the
  program and its family: 4.7 s for Dave Mirra, 8.1 s for Star Wars
  Demolition, 11.5 s for Vigilante 8 [estimate]. For Vigilante 8 about 3.7 s
  of it repeats one whole-image scan four extra times [count].
- **S2 covers 1.5 to 1.7 s** on every zero-tail launch. **S3 covers nothing
  on the owner's runs.** It only acts on a repeat launch with the same K-UI
  and the same reader build, because the record's key includes the reader's
  build and CRC [code: `games_native_repeat.inc:74`, `:129`]. The owner runs
  one launch per game, and most rounds bring a new reader.
- **Not only zero-tail.** Every CD music launch without a stored record pays
  the read, both hashes and discovery. Because the key changes with each
  reader build, that is nearly every launch on the owner's card: F1 Racing
  Championship about 13 s, Suzuki about 6.6 s to the reader's screen
  [estimate]. The zero tail adds
  about 2.6 s (extent, zero-tail check, prefix hash). It also never stores a
  record. The three zero-tail titles are the largest programs (3.4 to 3.9
  MB), and Vigilante 8 has the costliest discovery of any program counted.
- **Top candidates for what S2 and S3 leave uncovered** (section 4): the
  early start-up scan computed once (V8 about 3.7 s), the GMCACHE lookups in
  one directory pass (about 0.7 s on every CD music launch) and the layout
  passes' repeated scans (up to 1.2 to 2.2 s). Each changes K-UI only, under
  a K-UI switch.

## 1. What K-UI does, in order

[code] From the A press (`kui_smash_launch_timing_request(..., input_at)`,
`src/dreamcast/main.c:6541`) to the reader's first screen, on the CD music
route (CD music On, Background New (X), Virtual VMU Off):

| # | Part | Code | Timing name |
|---|---|---|---|
| 1 | Session request, recent-item key, selection saved to the card | `main.c:4616-4628` | `phase.request_setup` |
| 2 | Mount; VMU setting; image open (GDI and each track file); IP metadata; VGA companion | `games_retail.c:1206-1257` | `phase.metadata` |
| 3 | CD music admission by size (the CRC only for the CART sizes) | `games_retail.c:1262-1318` | `phase.metadata` |
| 4 | Read and admit the CD music reader module (376,232 bytes) | `games_retail.c:1367-1462` | `phase.module_load`, `module_verify` |
| 5 | IP CRC | `games_retail.c:1601` | `phase.ip_check` |
| 6 | Track map from the FAT (20 tracks on Vigilante 8) | `games_retail.c:1816-1858` | `phase.track_map` |
| 7 | Read the whole executable from the GDI's data track | `games_native_cache.inc:423` | `detail.executable_read` |
| 8 | SHA-256 of the whole file, with 64 KiB marks; CRC-32 | `games_native_cache.inc:433`, `:437` | `detail.executable_sha256`, `_crc32` |
| 9 | Ask the card for a stored record: 12 GMCACHE names, all missing on a first launch | `games_native_cache.inc:440-577` | `detail.sdk_replay` |
| 10 | Extent proof | `games_native_cache.inc:593`; `vmu_native_program.c:193` | `detail.program_extent` |
| 11 | Zero-tail cut: the zero-tail check, then a fresh SHA-256 of the prefix | `games_native_cache.inc:614`; `vmu_native_heap.c:1436-1443` | in `phase.mde_extent` |
| 12 | SDK discovery (the builder with every rule this reader allows) | `games_native_cache.inc:658` | `detail.sdk_discovery` |
| 13 | Admission checks; seed the module; no record stored for a zero-tail row | `games_native_cache.inc:913` | `phase.mde_proof` |
| 14 | Map encode, launch report, recent item, audio shutdown | `games_retail.c:2249-2310`; `main.c:4671-4679` | `report_cleanup`, `activity`, `audio` |
| 15 | Write `KUI/apps/games/launch-timing.txt` (outside its own intervals) | `main.c:4680` | not timed |
| 16 | Hand-over: KOS teardown, the stage starts, SD and video set up, first screen | main thread, the stage | not timed (video: the black frame) |

The delivered K-UI is built with `KUI_SMASH_LAUNCH_TIMING=1`
(`tools/build_distribution_gui.sh:18`). So every native launch, CD music
included, writes parts 1 to 14 to `launch-timing.txt`, and the next launch
overwrites it [code].

## 2. The breakdown

### 2.1 What exists on the console

- **The S1 Part A videos** [console]: M1 − M0 is about 26 s for Vigilante 8
  PAL. It is at least 18 s (Dave Mirra PAL), 20 s (Dave Mirra US) and 21 s
  (Star Wars Demolition PAL), because those videos start during K-UI's page.
  The page does not change during the phase, so the videos cannot split it.
- **No launch-timing file of these programs, or of K-UI `24e67e824a4c`, is
  in the repository.** The one on this route is Ms. Pac-Man (19 tracks,
  1,375,232 bytes, no stored record, K-UI `2ef39f4e2f3c`, 9 December):
  action-to-ready 9,328 ms
  ([file](../freestyle-low-keep-2026-12-09/launch-timing-route3-control.txt)).
- **Its phases** [console]: setup 132, metadata 531, track map 441, module
  load 365, module verify 431, IP 57, other 53, read 1,634, SHA-256 647,
  CRC-32 78, the 12 lookups that missed 757, discovery 3,369, report 61,
  activity 195, audio 26 ms. The record write after it was 474 ms. A
  zero-tail launch has no record write.
- **Rates from 46 earlier console files** (round 3 diagnosis,
  `timing-rates.txt`) [console]: read 1.23 ms per KiB (1.18 to 1.67), SHA-256
  0.46 (0.41 to 1.02), CRC-32 0.04.
- **Refused CD music launches**, from Diagnostics logs [console]: metadata
  about 0.53 to 0.70 s and track map 0.53 to 0.56 s with 14 to 24 tracks
  (8e1161da, f178e0bc, daa1ec03). Both grow with the track count: 4.1 s and
  2.1 s with 99 tracks (f7ed1419).
- **Storage and image** [console]: every log and the reader's first screen
  say SCI microSD; every CD music launch logs a GDI with raw tracks. The read
  rate is that transport's: K-UI reads about 0.8 MB/s, and the stage reads
  the same file again at about the same rate (27 s to 31 s on V8's video).

### 2.2 Host counts and their calibration

[count] `kprep_run.sh` runs one first launch per program through K-UI's own
`native_cache_prepare_repeat`, using the S3 spec's fixture (the production
builder; reader `75805fbde542`'s published word and lease; Virtual VMU Off).
It runs under callgrind and reads the inclusive instruction count of each
K-UI function ([outputs](outputs/)). The answers match the S2 and S3 step 0
runs: 12 names asked, one build, no record stored for the six zero-tail rows,
and SHA-256 over 6.99 to 7.66 MB.

**Calibration** [console against count]. Console discovery time divided by
the host builder count gives 10.03 to 10.91 ns per host instruction over
eight programs. It is 10.47 for Ms. Pac-Man on this route
([estimate.txt](outputs/estimate.txt)). The spread is narrow across two K-UI
builds, both VMU settings and programs from 0.4 to 2.4 MB, so the same factor
is used for discovery, the extent proof and the zero-tail check. Hashing uses
the console's per-KiB rates.

**A check** [estimate against console]: on Ms. Pac-Man the model gives read,
hash and CRC 2,325 ms against 2,395 measured. Its discovery is the
calibration point itself.

### 2.3 The table: Vigilante 8 PAL (T13002D, 3,531,172 bytes, prefix 3,400,128, 20 tracks), a first launch

Ranked by time. "Median" uses the median rates. The range uses the lowest and
highest console rates (for discovery, the 10.03 to 10.91 ns spread).

| Rank | Part | Code | Source | Seconds, median (range) |
|---|---|---|---|---|
| 1 | SDK discovery | `games_native_cache.inc:658` → `vmu_native_resolution_cache.c` `discover` | [estimate]: 1,084 M host instructions × 10.57 ns | **11.5** (10.9 to 11.8) |
| 2 | Executable read, SCI microSD, raw GDI | `games_native_cache.inc:423` | [estimate]: 3,448 KiB × 1.23 ms | **4.2** (4.1 to 5.8) |
| 3 | K-UI's other phases (parts 1 to 6, 14) | table in 1 | [console] Ms. Pac-Man's (19 tracks): 2,292 ms | **2.3** |
| 4 | SHA-256, whole file | `games_native_cache.inc:433` | [estimate]: × 0.462 ms per KiB | **1.6** (1.4 to 3.5) |
| 5 | SHA-256, prefix again (S2's) | `vmu_native_heap.c:1441` | [estimate] | **1.6** (1.4 to 3.5) |
| 6 | Hand-over to the reader's first screen, and the timing file write | part 15, 16 | [console] the video's black frame, ±1 s | **about 1** |
| 7 | 12 GMCACHE names asked, all missing | `games_native_cache.inc:440-577`, `games_native_repeat.inc:173` | [console] 2ef39f4e's 757 ms for 12; the card has more records now | **0.8** (more on today's card) |
| 8 | Zero-tail check | `vmu_native_heap.c:1439` → `vmu_native_program.c:128` | [estimate]: 58 M × 10.57 ns | **0.6** |
| 9 | Extent proof (its `reclaimed` attempt included) | `vmu_native_program.c:193` | [estimate]: 34 M | **0.4** |
| 10 | CRC-32 | `games_native_cache.inc:437` | [estimate] | **0.1** |
| | **Sum** | | | **about 24** (23 to 30) |
| | **Video** M1 − M0 | | [console] | **about 26** |

The sum at median rates is 1 to 2 s short of the video. The same gap shows on
Dave Mirra US (below). Possible causes, none measured: GMCACHE misses on
today's larger folder; discovery on `24e67e824a4c` (calibrated on two older
K-UIs); this card's metadata and map times; the timing file write.

### 2.4 The other programs (first launch, median; full lines in [estimate.txt](outputs/estimate.txt))

| Program | Bytes | Discovery | Read | SHA whole | SHA prefix (S2) | Lookups | Zero-tail + extent | Other phases + hand-over | Sum | Video M1 − M0 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| Vigilante 8 PAL | 3,531,172 | 11.5 | 4.2 | 1.6 | 1.6 | 0.8 | 1.0 | 3.3 | **24.0** | about 26 |
| Vigilante 8 US | 3,530,372 | 11.5 | 4.2 | 1.6 | 1.6 | 0.8 | 1.0 | 3.3 | 24.0 | not run |
| Dave Mirra PAL | 3,843,492 | 4.7 | 4.6 | 1.7 | 1.7 | 0.8 | 1.1 | 3.2 | **17.9** | at least 18 |
| Dave Mirra US | 3,886,244 | 4.7 | 4.7 | 1.8 | 1.7 | 0.8 | 1.1 | 3.2 | **18.0** | at least 20 |
| Star Wars Demolition PAL | 3,812,260 | 8.1 | 4.6 | 1.7 | 1.7 | 0.8 | 0.9 | 3.2 | **21.1** | at least 21 |
| F1 Racing Championship PAL (control) | 2,064,580 | 5.3 | 2.5 | 0.9 | — | 0.8 | 0.1 | 3.1 | **12.7** | not timed |
| Suzuki PAL | 1,033,152 | 1.3 | 1.2 | 0.5 | — | 0.3 | 0.0 | 3.2 | **6.6** | not timed |
| Ms. Pac-Man US (check) | 1,375,232 | 3.4 | 1.7 | 0.6 | — | 0.8 | 0.0 | 2.8 | 9.2 | 9.3 s measured, A press to ready |

[estimate] "Other phases + hand-over" is 2.2 to 2.3 s from Ms. Pac-Man's
console phases (less about 0.1 s for 12 to 15 tracks), plus about 1 s for the
hand-over. Ms. Pac-Man's row is its own phases and record write, with no
hand-over, against its measured action-to-ready. Each sum includes CRC-32
(0.04 to 0.14 s). Suzuki
asks 5 names (a row image). F1 Racing Championship and Suzuki store a record,
so a repeat launch with the same reader skips their discovery.

### 2.5 Inside discovery [count; `outputs/discovery-breakdown.txt`]

| Program | Builder, host M | Layout passes | Exit discovery | Early start-up scans | Start-up row | Heap and call |
|---|---:|---:|---:|---:|---:|---:|
| Vigilante 8 PAL (early P2, second form) | 1,084 | 536 | 125 | 306 (three calls outside the layout passes) | 66 | 50 |
| Dave Mirra PAL | 443 | 177 | 139 | — | 72 | 55 |
| Star Wars Demolition PAL (syMalloc 2.01) | 769 | 490 | 145 | — | 72 | 63 |
| F1 Racing Championship PAL (layout rule D4) | 502 | 363 | 89 | — | — | 50 |

- **The repeated early start-up scan** [count, code]. `startup_p2` scans the
  whole image for the start-up routine, about 81.5 M host instructions each
  time on Vigilante 8. It runs 5 times in one build: once in
  `kui_vmu_native_discover_prefixed`, then again through
  `early_p2_call_sites` for `kui_vmu_native_early_p2_layout_call_valid`
  (`vmu_native_layout.c:736`), `kui_vmu_native_early_p2_calls_valid`
  (`vmu_native_resolution_cache.c:438`), and twice through
  `kui_vmu_native_early_p2_form2_call` (once directly, once again inside
  `early_p2_form2_call_valid`, `:441`). The same image, size and driver go
  in each time, so the answer is the same (`vmu_native_discovery.c:344-398`).
  - Four extra scans and the second form-2 slot scan come to 357 M, about
    3.6 to 3.9 s.
  - Only early-P2 programs pay this. Vigilante 8 PAL and US are the
    zero-tail ones.
- **The repeated layout passes** [count, code]. `layout_from_bound`
  (`vmu_native_layout.c:686`) runs each later variant of
  `uniform_from_bound` and `variable_from_bound`. Each variant repeats the
  same three whole-image scans (wrapper, upper routine, root call sites)
  before its own flagged scan (`:521-620`).
  - The repeated calls cost 117 M on Vigilante 8, about 178 M on Star Wars
    Demolition and about 205 M on F1 Racing Championship (`outputs/`).
  - What hoisting the common scans would save is at most that much: 1.2,
    1.9 and 2.2 s. The part that is truly common was not separated.
  - Dave Mirra resolves on the first pass, so this does not apply to it.

## 3. What S2 and S3 cover, and what is left

| Part | S2 | S3 | On the owner's runs (one launch per game, a new reader most rounds) |
|---|---|---|---|
| Prefix SHA-256 (1.5 to 1.7 s, zero-tail) | covered, every launch | skipped on a repeat | **covered by S2** |
| Discovery (4.7 to 11.5 s zero-tail; 1.3 to 5.3 s others) | — | skipped on a repeat with the same K-UI and reader | **uncovered**: each new reader build changes every record key (`games_native_repeat.inc:74`, `:129`) |
| Zero-tail check and extent (0.9 to 1.1 s) | — | skipped on a repeat | uncovered |
| GMCACHE misses (0.8 s at 9 December's card; S3 adds 5 names on a first launch) | — | — | uncovered |
| Executable read (4.2 to 4.7 s) and SHA-256 of the whole file (1.6 to 1.8 s) | — | — | uncovered; needed for the key and the proof |
| Other phases (about 2.3 s) and the hand-over (about 1 s) | — | — | uncovered |
| Unaccounted (1 to 2 s on V8 and DM US) | — | — | unknown |

Left uncovered on a Vigilante 8 first launch after S2: about 22 s of 26.

## 4. Candidate fixes for the uncovered parts

Ranked by saving on a first launch (the owner's case). None is specified.
Nothing was built. The discovery sources (`vmu_native_discovery.c`,
`vmu_native_layout.c`, `vmu_native_resolution_cache.c`) are also reader
inputs (`Makefile.vmu-native-passive` and the others). A K-UI-only change
therefore needs a K-UI switch, readers rebuilt equal and the reader-inputs
record, as S2 does for `vmu_native_heap.c`.

| # | Candidate | Saving per first launch [estimate] | Module | Risk to accepted behaviour | Overlap with S2/S3 |
|---|---|---|---|---|---|
| K1 | **Compute the early start-up scan once per build.** Keep `startup_p2`'s answer for the image in hand and reuse it in `early_p2_call_sites` and the form-2 call. Same answers, four fewer whole-image scans. | V8 PAL/US 3.6 to 3.9 s; other early-P2 programs in proportion; DM, SW 0 | K-UI only (switch) | Low: a deterministic function's result reused within one call. Host proof: the 426 two-launch comparison shows every record identical. | None. S3 would skip it on a repeat. |
| K2 | **One GMCACHE directory pass instead of 12 (S3: 17) `f_stat` misses.** Read the folder once and answer each key from the list. Each miss now scans the whole folder over SCI. | about 0.7 s at 9 December's card, every CD music launch, first or repeat; more as the folder grows | K-UI only | Low: lookups only, same files, same reads on a hit | Complements S3 (absorbs its 5 extra names) |
| K3 | **Hoist the layout passes' common scans** (wrapper, upper routine, root sites) out of the repeated `uniform_from_bound` and `variable_from_bound` calls. | up to 1.2 s (V8), 1.9 s (SW), 2.2 s (F1 RC); DM 0. Not separated; perhaps half | K-UI only (switch) | Medium: reviewed proof passes whose order is part of the rule ("every image with an earlier proof keeps exactly that proof"). Needs the 426 comparison and a careful read. | None |
| K4 | **Records that survive a reader update.** Today a new reader build makes every program rediscover once. A key without the reader build, with the reader's admission checked on replay (`kui_native_reader_admits_sdk_proof` already runs on replay). | discovery on every first launch after a reader change: 1.3 to 5.3 s (non-zero-tail); with S3, the zero-tail six too | K-UI only | High: the key binds the reader on purpose. An old record replayed with a reader whose rules differ needs a new safety argument. | Extends S3's benefit to the owner's practice |
| K5 | **K-UI carries the six zero-tail rows' records** (the rows are already a reviewed table) and replays them in place of discovery on a first launch. | 4.7 to 11.5 s minus a replay (0.1 to 2 s) | K-UI only | High: a new mechanism. About 6 KB of K-UI room (K-UI is at its 8 KiB step; S2 crosses it). Any change to the builder must regenerate the table. | Supersedes S3 for these six |
| K6 | Share one pass between the extent proof and the zero-tail check | at most 0.3 s | K-UI only | Low to medium | None |

Not candidates now:
- **The executable read** (4.2 to 4.7 s). It is bound by SCI microSD at the
  rate every K-UI has measured (1.18 to 1.67 ms per KiB). No K-UI-only change
  was found.
- **The stage's own reload of the executable** (about 4 s on V8's video). It
  is reader-side and outside this question.

One reader-side observation [inference, not measured]: on V8's video, the
time from "VERIFIED ZERO TAIL" to COLD 40 is 6 s against Dave Mirra's 3 s.
The stage's replay check calls `kui_vmu_native_early_p2_calls_valid` and
`early_p2_form2_call_valid` (`vmu_native_resolution_cache.c:588`, `:591`),
which are three start-up scans in K-UI's count. That would fit K1's cause in
the reader. Outside this question's scope.

Recommended order, if the owner wants any: K1, then K2. Each is one K-UI
behaviour change with its own console comparison (AGENTS.md). K3 only after
a closer study of which scans are truly common. K4 and K5 are design
questions for the owner.

## 5. The one console measurement that would split the phase

The delivered K-UI already writes `KUI/apps/games/launch-timing.txt` for every
CD music launch [code]. So:

- **One launch of Vigilante 8 PAL** on the current K-UI and reader, with the
  same settings as S1 Part A. Then, before any other launch, copy
  `KUI/apps/games/launch-timing.txt` from the card. The next launch
  overwrites it.
- It gives each part of section 1 from 1 to 14 in ms: the read, both SHA
  passes, the lookups (`detail.sdk_replay`), discovery
  (`detail.sdk_discovery`), the extent and zero-tail phase (`phase.mde_extent`
  less `detail.program_extent`), metadata, track map and the module.
- The video's M1 − M0 less `total.action_to_ready` is then parts 15 and 16.
- No control: it observes and changes nothing. A second game (Dave Mirra
  PAL, one launch, the same step) would check the discovery estimate on a
  program of another family. It is optional.

Not asked for here.

## 6. Not measured

- No console timing of any part of K-UI `24e67e824a4c` on these programs. Every
  per-part time above is an estimate: discovery from eight console points of
  two older K-UIs; read and hashes from 46 older files.
- The cost of a GMCACHE miss on today's card (the folder has grown since 9
  December).
- The metadata and track map times on these exact images (Ms. Pac-Man's
  19-track values are used).
- The `launch-timing.txt` write and the hand-over, apart from the video's
  ±1 s black frame.
- The 1 to 2 s gap between the sum and the video on V8 and Dave Mirra US.
- K3's truly common share (an upper bound only).
- F1 Racing Championship's and Suzuki's K-UI phase on the console (no video
  or timing file exists). Their estimates are first launches with a new
  reader; a repeat with the same reader skips discovery.

## Files

| File | What it is |
|---|---|
| `kprep_count.c` | One first launch of K-UI's `native_cache_prepare_repeat` through the S3 spec's fixture (CD music route, or `VMU=1`); prints the answer only |
| `kprep_run.sh` | Builds it at `-O2` with A1's check 4 K-UI switches and runs each program under callgrind; one jsonl line of answers and per-function instruction counts |
| `kprep_tree.sh` | The call tree around discovery for one program (`outputs/discovery-breakdown.txt`) |
| `kprep_estimate.py` | Calibration and the per-program estimates (`outputs/estimate.txt`) |
| `outputs/count-cdda-zero-tail.jsonl` | 206, 207, 1232, 1233, 1399, 1400 |
| `outputs/count-cdda-other.jsonl` | 425, 1284, 1285 and the eight calibration programs, CD music route |
| `outputs/count-vmu-on-calibration.jsonl` | the calibration programs with `VMU=1`: the same builder counts (Ms. Pac-Man is refused there, as on the console with VMU On) |
| `outputs/estimate.txt`, `outputs/discovery-breakdown.txt` | as above |

Commands, as run (corpus read in place, `B2_CORPUS` the 20 November bundle):

```
kprep_run.sh <tree> <work1> 206 207 1232 1233 1399 1400 > outputs/count-cdda-zero-tail.jsonl
kprep_run.sh <tree> <work2> 425 1284 1285 765 828 764 1354 155 859 1112 651 > outputs/count-cdda-other.jsonl
VMU=1 kprep_run.sh <tree> <work3> 765 828 764 1354 155 859 1112 651 > outputs/count-vmu-on-calibration.jsonl
kprep_tree.sh <work> 1399; ... 206; ... 1232; ... 425        -> outputs/discovery-breakdown.txt
python3 -I kprep_estimate.py outputs > outputs/estimate.txt
```

No game bytes are kept. The outputs hold program IDs, sizes, answers and
instruction counts only. The reader module used is
`docs/evidence/cdda-disc-check-a1/retail-native-cdda-75805fbde542.kui`
(SHA-256 `b284a4a3…361443dd`).
