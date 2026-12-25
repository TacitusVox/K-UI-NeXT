<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Early SDK pd 1.07 round 2: build evidence

13 December 2026 (CST, America/Chicago). Host and linked evidence only.
**No console test has run.** The spec is
[docs/cdda-early-sdk-pd107-spec.md](../../cdda-early-sdk-pd107-spec.md);
step 0, the PenPen memory check, is
[cdda-early-sdk-pd107-penpen-memory-2026-12-13](../cdda-early-sdk-pd107-penpen-memory-2026-12-13/README.md).
The delivery is [docs/cdda-early-sdk-pd107-round-2-delivery.md](../../cdda-early-sdk-pd107-round-2-delivery.md).

The originals (the owner's CD-audio bundle of 20 November, 426 start-up
programs) were read in place by host programs that take their paths as
arguments and by `python3 -I`, from scripts kept here, outside the game
folders. No program, disc data or save is in this folder. The outputs
hold ids, results, addresses, counts, log lines and SHA-256 values.

## Baseline

- Base reader: the CART fix `8f3c7caca525` (8f3c7cac), rebuilt by the
  CART round's recipe: `8af84653…c49d`, 366,372 bytes, its recorded
  bytes (check 1).
- Base K-UI: `d72ce8cbc8c1` (installed, accepted 13 December), source
  `d72ce8cb`. Its CART title route is kept.
- Round start `f5052fc8`; `check_gui_lines.py` passes for the new K-UI.

## Commits

| Commit | What it holds |
|---|---|
| `fd99427b` | Step 0: the PenPen memory check (evidence) |
| `372697be` | The reader's side (spec 3.1, 3.2, the shared parts of 3.4 and 3.5, 3.7, 3.8), under `TOY_PD107`, with host tests |
| `75155542` | K-UI's side (3.3, the discovery parts of 3.4, the rule of 3.5, 3.6), under `KUI_NATIVE_PD107_DISCOVERY` (K-UI only), with host tests |
| `3ec361b0` | The reader-inputs record: `1ed4fe32a1959b200bbc734d0b1f1209b5d48eed1e79d01cea536255efe6f186` |
| this one | This folder |

## The two modules

| File | Build | Bytes | SHA-256 | Payload |
|---|---|---:|---|---|
| `retail-native-cdda-372697beaff9.kui` (the CD music reader) | `372697beaff9` | 368,328 | `df4e520a60e1f4ac12cb75713266a30a8663103894070774033c2fe1d65dbba5` | 368,264, CRC32 `0FCE9C54` |
| `kui-runtime-3ec361b0fabb.kui`, `kui-boot-3ec361b0fabb.kui` (K-UI, identical) | `3ec361b0fabb` | 3,896,192 | `79bbe3793fe7c8f6c89deebf3278442710e726ff34028e0e6fdb120af1a14d24` | 3,896,128, CRC32 `16658C6C` |

The reader: `build.sh new` in a clean worktree at `3ec361b0` (the CART
round's recipe with `TOY_PD107=1`, label the reader's side). Its
descriptor: lease 0x47000, no title flag, published word `0xF00003FF`
(bit 28 and exit rule bit 9 beside round 1's). K-UI: `gui.sh` in a clean
worktree at `3ec361b0` (`source_dirty` false).

## Room (spec 3.11, check 11)

`outputs/room.txt`, against `8f3c7caca525`:
- stage: `stage.bin` 358,116 → 360,072 (**+1,956**; `.text` +896,
  `.rodata` +1,060); stage end `8CED5AE8` → `8CED6288`. Under the 4 KiB
  stop.
- worker: `native-worker.bin` 52,512 → 52,768 (**+256**); free to the
  stack 3,940 → 3,684 bytes. Under the 1 KiB stop.

## Checks (spec 5, and the brief's additions)

| # | Kind | Result | Output |
|---|---|---|---|
| 1 | linked | **PASS.** `build.sh base` at `8f3c7cac`: `8af84653…c49d`. Switch off (`build.sh off`, the new source without `TOY_PD107`, label `8f3c7caca525`): the same bytes | `outputs/check1-builds.txt` |
| 2 | original-backed | **PASS.** `early_family()` over the 426: the new source with the loop switch only equals the base in 426 of 426 (−1 10, 0 256, 1 160); with the unrolled switch it differs in exactly the ten, each now 1 with the plain handler (−1 → 1). 870's EXPEVT stub is not the reviewed one (`EFFF` at +12, sci107.json) and it gains its initializer. The CART round's static counts: 129 reviewed and 31 loop unchanged; one new row of 10 | `check2.sh`, `sci_table.c`, `check2_compare.py`; `outputs/check2-*` |
| 2a | authored model | **PASS.** Unrolled on (fixtures Monaco (US), `--loop` CART (U), `--unrolled` PenPen 868): 835,047 checks, the six unrolled cases. Loop only: 830,881, equal to the base test and source. Both off: 827,803, equal to the base | `check2a7.sh`; `outputs/check2a7.txt` |
| 2b | original-backed (modelled image) | **PASS**, 10 of 10: with the nesting arm's stores applied (nest107.json's handler and stack top), `early_family()` gives 1 with the nesting handler selected. Incoming has no stack top in nest107.json: 0 there (the word is not read) | `outputs/check2-compare.txt`, `check2-nest-run.tsv` |
| 2c | linked | **PASS.** Preprocessed `native_sdk_sci_family.c` and `native_sdk_sci_route.c` without the unrolled switch equal `8f3c7cac`'s, with and without the loop switch | `outputs/check2-check2c.txt` |
| 3 | original-backed, production code | **PASS.** Family 5's discovery resolves in exactly the ten; today's and pd 1.09's discovery and layout unchanged in 426 of 426; the layout passes in nine (not Monaco 753), gun flag 0 | `k107.sh`, `k107_run.c`, `k107_compare.py`; `outputs/check345-*` |
| 4 | original-backed, production code | **PASS.** syMalloc 1.01 found in exactly 11 (the ten and Dream Passport 292), family 7 layout 4; the start-up call proof gives landing107.json's pool in all nine with one, none for Godzilla and Monaco; every other heap result unchanged in 426 of 426 | as 3 |
| 5 | original-backed, production code | **PASS.** Family 21 in exactly the ten (with the three windows the reader patches, as the study passed them): 8 plain, 2 by the island proof (1107, 1315), as landing107.json; every other exit result unchanged in the other 416 | as 3 |
| 6 | original-backed, production code | **PASS.** K-UI's launch check over the 426 with the packaged reader's bytes, base K-UI `d72ce8cb` against `3ec361b0`: exactly 868, 869 and 870 gain a record (family 5, heap 7/4, exit 21, replayed, stored); 1107, 1315, 583, 940, 941 refused at the pool's span ("ends past main RAM"); Godzilla and Monaco refused as the base refuses them; every other row equal. And K-UI's production admission of the exact new reader on the CD music route with `be05b52800ec`'s actual bytes on the title route: 140 cases pass | `route426.sh`, `route426.c`, `check6_compare.py`; `outputs/check6-*`, `outputs/gui/route-packaged.log` |
| 7 | authored model | **PASS.** Family 4's tail with S+12 and S+14 equals pd 1.07's window on the linked worker (same R0, R2, R3, R5, MDST store R13, S+14 store) | `outputs/check2a7.txt` |
| 8 | linked | **PASS.** `f5052fc8` → `3ec361b0`: the installed CD music reader `2169b7ca8619` (= its packaged bytes), the installed dual, the Test 84 dual and the physical root equal; the 24 Windows CE recipes do not differ; the retained CART lease reader rebuilt at `3ec361b0` equals `be05b52800ec`'s packaged bytes | `check8.sh`; `outputs/check8-readers.txt` |
| 9 | linked | **PASS.** `make test-game-vga`; `tools/check_native_test_vga.py` on the new reader: VGA handoff, catalog and packaged boot stage | `outputs/gui/game-vga.log`, `outputs/check9-vga-module.txt` |
| 10 | linked | **PASS** as round 1's check 8 read it: the three pins that hold at the base (Maple discovery, extent, stage's check) still hold; the layout step's text still hashes to `23f5ba56…` (87157b67's). The witness test fails at its old statement, line 175 (line 149 at the base, 26 lines added before it by this round's statement, which passes) | `outputs/check10-*` |
| 11 | linked | **PASS**, as Room above | `room.sh`; `outputs/room.txt` |
| + | linked | `runtime_package verify` on the K-UI, the new reader and `be05b52800ec`; `--verify-gui` of the K-UI against the staged software; the CD music route test with synthetic modules (142 cases); `check_gui_lines.py` | `outputs/gui/` |
| + | linked | The switch's reach in K-UI's 264 compiles: all with `KUI_NATIVE_PD107=1`; `KUI_NATIVE_PD107_DISCOVERY=1` on exactly five (`vmu_native_resolution_cache.c`, `vmu_native_layout.c`, `vmu_native_heap.c`, `vmu_native_discovery_pd107.c`, `games_retail.c`); `KUI_NATIVE_PD107_ALLOWED=1` on `games_retail.c` only | `outputs/gui/switch-reach.log` |
| + | host | `tests/run_native_exit_rules.sh` in all seven states, its new pd107 state included, passed in the working tree whose source equals `75155542` | (not kept: a log of the run) |

The package's extract-and-verify is `package-verify.txt`.

## Known failures seen

Failing before this round, not repaired:
- `tests/test_games_native_witness.py` at its old statement (above).
- `tests/test_native_stage_discovery_scope.py` fails at the base too, on
  a stale `vmu_native_heap.c` source pin. Not touched.
- Not run (the spec's checks do not name them): `toy-wire-linked-check`
  (known stop at `test_toy_cdda_page_relocate.c:135`),
  `test_toy_route_rebind_linked.py`, `make test-toy-test-switches`, and
  the stage-end tests at the new stage end `8CED6288`.

## The independent read

Not run by this build's agent: it had no way to start a separate agent.
Run afterwards on 13 December 2026 by a separate agent at high effort:
no defect, four notes. See the delivery record. Its run of
`tests/run_native_exit_rules.sh` ended with exit 0; the tail is
`independent-read-exit-rules-tail.txt`.
