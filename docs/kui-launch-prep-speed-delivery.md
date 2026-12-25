<!-- SPDX-License-Identifier: GPL-3.0-only -->
# K-UI launch preparation speed-up: the scan index, one GMCACHE listing, one timing file (delivery)

Built and packaged 15 December 2026 (CST; packaged 01:11 CST, America/Chicago). **Not yet run on the console.**
The independent read of the source commits was not run here (the coordinator runs it).

- Spec: [kui-launch-prep-speed-spec.md](kui-launch-prep-speed-spec.md). The owner asked for one K-UI build with
  the scan index and K2, without item 2 (hashing while reading).
- The build checks and their outputs: [evidence/kui-launch-prep-speed](evidence/kui-launch-prep-speed/README.md).
- The base, as the spec's section 1: the head of `claude/hopeful-franklin-iw92h9` at `9a423df9`, which holds S2's
  accepted K-UI line (`5e555cf70a86`, the installed K-UI), round 2b's K-UI line (`fdec3387be2a`, the DIRECT32
  heap restart rows, bit 22; delivered, not yet accepted) and S5's accepted CD music reader `713ffc33dbcf`
  ([accepted-progress.md](accepted-progress.md), 15 December). So CONTROL is `5e555cf70a86` with round 2b's K-UI
  rows and the timing file; the new K-UI is CONTROL with the index and K2.

## What changed

Three behaviour commits, each but the first behind its own switch, then a record and a merge. K-UI only.

- `dc992ce6` (commit 1, no switch; timing builds only): `launch-timing.txt` appends each launch's block
  (`FA_OPEN_APPEND`, a 256 KiB cap, the readback of the appended bytes only), with two new metric lines,
  `metric.scan_index_entries` and `metric.gmcache_skipped`. **CONTROL is this commit** (with the merge below).
- `d92673ce` (commit 2) under `KUI_NATIVE_SCAN_INDEX` (Makefile.dc `GUI_SCAN_INDEX ?= 1`, on the ten discovery
  and patch objects, `games_retail.o`, `disc_vmu_launcher.o` and the new `native_scan_index.o`): one index of
  16 word classes over the program image, built at its first use; 74 whole-image scan loops visit only their
  class's positions, in the same order. With host tests (`make test-native-scan-index`). Readers build with it off.
- `a2ea2243` (commit 3, K2) under `KUI_NATIVE_GMCACHE_LIST` (Makefile.dc `GUI_GMCACHE_LIST ?= 1`, on
  `games_retail.o`): where a launch can ask for more than one stored record name, one `f_opendir`/`f_readdir`
  pass over `0:/KUI/GMCACHE` fills a 4 KiB presence map, and names not on it are not asked. With host tests
  (`make test-games-native-cache-k2`).
- `4d8a905e` the reader-inputs record. No source change.
- `58dc6829` merges `claude/hopeful-franklin-iw92h9` at `66da9a51`, which `check_gui_lines.py` named before
  packaging (the shelved sound-memory read). One conflict, the reader-inputs record, set to the merged tree's
  `fb2e75f3…4433`. It changes no K-UI object but the build label: see below. **The new K-UI is this commit.**
- `4a668b1a` (branch `kspeed-control`): `dc992ce6` with the same merge, no conflict. **CONTROL's source.**

### The merge and the comparison with the earlier builds

Both K-UIs were rebuilt from clean `build/` directories and compared with their pre-merge builds (new
`4d8a905eaea2`, `fbb5019f…`; CONTROL `dc992ce6b025`, `a95f4ae5…`):

- Every K-UI object is byte-identical (debug sections removed), except `main-runtime.o`, `games_library.o` and
  `games_retail.o`, whose only difference is the build label (0 bytes once it is masked). `retail_gd.c` and
  `retail_async.c` reach no K-UI object.
- New K-UI: sections, segments and every symbol's address and size are equal; the other bytes are the label's
  own characters (20 in `.text`, literal words in `main-runtime.o`) and the package CRC.
- CONTROL: sections, segments and sizes equal; 43 read-only symbols sit 4 bytes lower, because the linker's
  string tail-merge now folds the string "59" into the new label's tail "…8459" (evidence
  `outputs/merge/control-rodata-shift.txt`). It follows from the label alone.
- So the earlier checks (the 426, shadow, mutations, K2, fixtures, counts, the K-UI delivery checks) carry over,
  **by this comparison**. Rerun after the merge: the switch-off identity, `check_gui_lines.py`, the route test with
  both packaged readers on both K-UIs, room, and the readers' bytes.

## Room and segment addresses

The owner accepted the K-UI's second 8 KiB step on 15 December 2026, in place of the spec's 3.7 stop rule, as
round 3's crossing was treated: the second segment starts at `8C222000`, the three LOAD segments keep their
sections and order, and `runtime.kui` grows by 8,192 bytes plus the read-only and data growth. Met:

| | `.text` | LOAD 1 | LOAD 2 | LOAD 3 | `runtime.kui` |
|---|---|---|---|---|---:|
| CONTROL `4a668b1a8459` | 8C010000 to 8C21E960 | 8C010000 [.text] | 8C220000 [.init .fini .rodata .eh_frame] | 8C3C8240 [.ctors .dtors .data .got .bss] | 3,906,616 |
| new `58dc682931a2` | 8C010000 to 8C2202E0 (+6,528) | 8C010000 [.text] | **8C222000** [same] | 8C3CA23C [same] | 3,914,804 (+8,188 = 8,192 − 4) |

Room left on the new K-UI: 7,456 bytes of code below `8C222000`; payload 3,914,740, 279,564 bytes under 4 MiB;
memory 8,282,564, 106,044 bytes under 8 MiB. The growth by object is in the evidence README.

## Checks

The spec's section 9; details and outputs in the evidence. In short:
- 1, 2: the 426 with `713ffc33dbcf`, index off and on, CD music and Virtual VMU On, first and repeat launches:
  0 rows differ (result, record, log lines, names asked, stored keys, card files); READY 195 and 79. The shadow:
  0 failures on both routes.
- 3: every mutation is caught, on the 426 by the shadow or the comparison, except the first-step mutation, which
  only `make test-native-scan-index` catches (no scan in the 426 has a class position at its first step).
- 4: fixtures; the launch-preparation check with K-UI's switches, K2 off and on.
- 5: K2 on the 426, two launches: 0 rows differ; the f_stat calls fall by exactly the names skipped (5,049 on
  first CD launches, 3,308 on repeats); 187 repeat hits read the same bytes; no listing on the VMU route.
- 6: the timing file's host test.
- 7: readers across both the three commits and the merge: the installed CD music reader `2169b7ca8619`'s recipe,
  the duals and the physical root keep their bytes; 24 Windows CE recipes 0 differ; S5's recipe at its delivered
  commit gives `713ffc33dbcf`'s packaged bytes and the CART recipe `be05b52800ec`'s. The merge changes reader
  inputs only for the shelved sound-memory read's CD music recipe, which is not in this archive.
- 8: switch-off identity: both switches off at `58dc6829` with CONTROL's ID give CONTROL's bytes `d1c92f2c…`
  (0 compile lines with a switch on); the route test with the production admission of `713ffc33dbcf` and
  `be05b52800ec` on both K-UIs' trees (140 cases each); `--verify-gui`; VGA; boot = runtime.
- 9: `check_gui_lines.py` PASS at `58dc682931a2` (main `12bda8fa3a1c`, hopeful-franklin `66da9a518b0a`,
  great-darwin `3f757bc2ac0a`). Its run before the merge failed and named the line (kept as
  `outputs/check-gui-lines-before-merge.log`).

## Counts after [count]

Host instructions, callgrind, one first launch per program, with K-UI's switches; the scan sum is the program
builder, the program extent, the start-row extent and the zero-tail check. Every answer is unchanged.

| Program | CD music: before → after (index) M | Virtual VMU On: before → after M |
|---|---|---|
| Vigilante 8 PAL (1399) | 1,238 → 273 (146) | 639 → 183 |
| Star Wars Demolition PAL (1232) | 919 → 217 (154) | |
| Dave Mirra PAL (206) | 611 → 262 (166) | 276 → 187 |
| F1 Racing Championship (425) | 509 → 198 (111) | 197 → 131 |
| Suzuki Alstare PAL (1284) | 128 → 91 (55) | |
| Ms. Pac-Man (765) | 322 → 158 (70) | 194 → 85 |
| Shadow Man (1112) | | 184 → 141 |
| ChuChu Rocket! (155) | | 157 → 127 |

**The index build costs about three times the spec's prototype** (146 M on Vigilante 8 against 48 M), and it is
built at its first use, inside the program extent. So on the console `detail.program_extent` grows (V8 about
0.4 s to about 1.6 s [estimate]) while `detail.sdk_discovery` falls; the spec's 11.5 predictions for those two
lines do not hold one by one; the total is what to read.

## Delivered

- `KUI-launchprep-15DEC2026-0111-CST-58dc682931a2-control-4a668b1a8459.zip`, 11,739,616 bytes, SHA-256
  `cdb3dd3f4612df9b27ccba59286a1781e8b04efb53d01084643d119e93491e64`.

| Path | Status | Build | Bytes | SHA-256 | CRC32 |
|---|---|---|---:|---|---|
| `KUI/runtime.kui`, `KUI/boot.kui` | changed (Part B), identical | `58dc682931a2` | 3,914,804 | `4a09f6aa…5172b1e` | `86CB1131` |
| `CONTROL/KUI/runtime.kui`, `CONTROL/KUI/boot.kui` | control and Part A, identical | `4a668b1a8459` | 3,906,616 | `d1c92f2c…8cee5fea7c8` | `4DAD7298` |
| `KUI/apps/games/retail-native-cdda.kui` | exact copy of the installed reader (Part A) | `713ffc33dbcf` | 377,044 | `74aeedca…8f4a15f369` | `E9CBD75C` |

- Retained, not in the archive: the CART lease reader `be05b52800ec`, every other reader, adapter and helper
  under `KUI/apps`, the Windows CE and Smash Pack modules, banks and selection records, settings, virtual VMU
  cards, saves, the existing timing file and games.
- No KUP, no updater catalog entry, no bank, no activation record, no user data.
- Before each part the owner checks the Diagnostics page's first line (no photo): Part A
  `Running K-UI 3.0 RC1 SD runtime build 4a668b1a8459`, Part B `Running K-UI 3.0 RC1 SD runtime build 58dc682931a2`.
- Verified: extracted to a fresh folder, `sha256sum -c SHA256SUMS.txt` all OK, no extra file;
  `runtime_package verify` on all five `.kui` files; boot = runtime in both pairs; the reader equals S5's evidence
  copy (`evidence/kui-launch-prep-speed/outputs/package-verify.txt`).
- Packager: `evidence/kui-launch-prep-speed/package.py`; copies of README, INVENTORY and SHA256SUMS there as
  `package-*`.
- `docs/gui-lines.json`: `installed` is now `58dc682931a2`.

## The run

The spec's 11.4, with no videos. Each launch from a cold CD boot from the copied root (not Restart K-UI); one
launch per game. Part A on CONTROL, then Part B on the new K-UI, then C1. `KUI/apps/games/launch-timing.txt` is
copied once, at the end; both K-UIs append to it. Bring back that file and one line per launch.

| Run | K-UI | Disc | Settings |
|---|---|---|---|
| A1 | `4a668b1a8459` (CONTROL) | Vigilante 8: Second Offense (PAL, T13002D) | CD music On, New, Virtual VMU Off |
| A2 | `4a668b1a8459` | Star Wars Demolition (PAL, T13010D-05) | the same |
| A3 | `4a668b1a8459` | Dave Mirra Freestyle BMX (PAL, T8120D-50) | CD music Off, Standard, Virtual VMU On: the refusal page |
| B1 to B3 | `58dc682931a2` | the same three | the same |
| C1 | `58dc682931a2` | Suzuki Alstare Extreme Racing (PAL, T17703D-50) | CD music On, New, Virtual VMU Off |

- **Why the A runs:** no timing file exists for `5e555cf70a86`, and CONTROL differs from the new K-UI only by
  the index and K2. Round 2b's rows admit only DIRECT32 heap-restart programs, none of the four games here.
- **Why C1 (the one control):** it takes the new K-UI's record path (K2's listing, then a stored record or a
  first store) and plays with CD music. Host checks 1, 5 and 7 cover every other program's answers, records and
  the readers' bytes.
- Vigilante 8 and Star Wars Demolition never store a record, and Dave Mirra is refused, so Part B runs discovery
  as Part A did.

**Expected** [estimate, from the after counts]: Vigilante 8 `total.action_to_ready` about 21 to 22 s in Part A,
about 10 to 12 s in Part B; Star Wars Demolition about 7 to 8 s shorter; Dave Mirra's refusal about 1 s sooner
(the spec said about 2 s); `metric.scan_index_entries` above 0 in every Part B block that runs discovery (`metric.sdk_cache_hit: 0`); a stored-record hit, likely for C1, runs no discovery and shows 0, which is not an allocation failure (independent read, finding 1); the time after the reader's
first screen unchanged; each game reaches its title with music. The reading table is the spec's 11.6 and the
archive's README.

## Console result and acceptance

15 December: Vigilante 8 23.1 s to 11.2 s, Star Wars Demolition 19.6 s to 10.7 s, Dave Mirra 16.8 s to 11.3 s;
Suzuki 4.6 s (stored record). All four reached their titles with music. The owner: "All played, accept".
**Accepted** ([evidence](evidence/kui-launch-prep-speed/console-2026-12-15/README.md)).

## Independent read

15 December, high effort: **clean, nothing blocks delivery** ([report](evidence/kui-launch-prep-speed/independent-read.md)). Its two record findings are applied in the run and Not established sections.

## Not established

- Any console behaviour. **Every time is an estimate** from host counts; the index's console cost in particular.
- K-UI's free heap during preparation; a failed index allocation would show `scan_index_entries` 0.
- The GMCACHE folder's size on the card, and so K2's saving there.
- The standalone New route and the physical disc route's discovery counts.
- Repeat launches (not run, by the owner's request of 15 December).
- That every route running discovery gains. The index costs about five whole-image walks (146 M instructions on
  Vigilante 8), paid at the first converted loop even when few walks follow. On the host, 2 of 187 repeat hits
  still build it (MDK2 PAL and US, about 115,000 entries), and early refusals build it too (4 Wheel Thunder,
  157,405 entries). Whether those launches are slower than on CONTROL is unmeasured; only 12 rows were counted.
  A later option: build the index only when a second converted loop opens (independent read, finding 2).
- `scan_index_entries` 0 has several causes (failed allocation, the cap, no converted loop ran); there is no
  separate fallback metric. The disc preflight, the fallback path and loops not called in the 426 sweep rest on
  the independent read, not on the sweep.
- The CD music reader recipe at the merge (the shelved sound-memory read); not built, not delivered.
- The independent read of `dc992ce6`, `d92673ce`, `a2ea2243`.

## Deviations from the spec

- **Room:** the K-UI crosses a second 8 KiB step (to `8C222000`), against the 3.7 stop rule. The build stopped
  there and reported it; the owner accepted the step on 15 December 2026 ("Accept the step") on round 3's
  crossing terms, above. The three commits were not changed.
- The line `claude/hopeful-franklin-iw92h9` at `66da9a51` was merged before packaging at `check_gui_lines.py`'s
  request (the coordinator's instruction), into both the new K-UI and CONTROL; the earlier checks carry over by
  the label comparison above, and CONTROL's read-only symbols sit 4 bytes lower by the label's string merge.
- The README's times come from the after counts, not the spec's 11.5 table; the index build costs about three
  times the spec's estimate and lands in the program extent.
- The shadow checks the visited positions and their order against each loop's first test; with the 426's on/off
  comparison it stands for the spec's "runs both ways and asserts the same state".
- The first-step mutation is caught only by the fixtures, not on the 426.
- K2 has a host test seam, `NATIVE_REPEAT_SKIPPED` (a no-op in K-UI); it also sets the map bit for a directory
  named like a record (its read then fails as today). The map's allocation failure path (no map: today's I/O)
  is not exercised by a fixture.
- The archive also carries S5's installed CD music reader `713ffc33dbcf` as an exact copy, so that the card
  matches the host checks.
