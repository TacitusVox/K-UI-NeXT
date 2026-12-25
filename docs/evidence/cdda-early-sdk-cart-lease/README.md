<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CART lease: build evidence

13 December 2026 (CST, America/Chicago). Host and linked evidence only.
**No console test has run.** The spec is
[docs/cdda-early-sdk-cart-sound-buffer-study.md](../../cdda-early-sdk-cart-sound-buffer-study.md),
"Spec: a 0x37000 lease for CART and Super Speed Racing" (F1); the
delivery record is
[docs/cdda-early-sdk-cart-lease-delivery.md](../../cdda-early-sdk-cart-lease-delivery.md).

No program, disc data or save is in this folder. `inputs.txt` holds only
the sizes, CRC-32s and SHA-256s of the two programs' `IP.BIN` and
`1ST_READ.BIN`, which the model (check 3) read; they match the spec's
table.

## Baseline

- Remote Main fetched before the work: an ancestor of the branch, so no
  merge. `tools/check_gui_lines.py` passed at `43c53afc` and at the
  delivered K-UI `d72ce8cbc8c1` (`outputs/check8-gui-lines.txt`).
- Reader base: the CART round's recipe with the stop page, `990176ee5645`
  (`9b3b42a8…7b06274c`). K-UI base: installed `daa1ec0316e1`.
- The accepted CD music reader `2e92c839c1aa` is not rebuilt; its
  delivered bytes are re-supplied.

## Commits

| Commit | What it holds |
|---|---|
| `be05b528` | Reader: the switch `TOY_CART_LEASE` (off by default; needs `TOY_EARLY_SDK`, `TOY_CDDA_PAGE`, `TOY_WIRE_APART`): the 0x37000 lease in `include/kui/native_readahead_layout.h` (all three views), 34 slots, the kept counters and report offset, the descriptor's title flag, the stage's refusal page (`include/kui/native_cart_lease.h`), the host test `tests/test_native_cart_lease.c` and its target `test-native-cart-lease` |
| `520be5bf` | K-UI: the title route (`games_retail.c`, `native_background_route.h`, the title descriptor and toggle lease in `native_dual_reader.h` and `vmu_native_toggle.h`, the route flag in `games_native_cache.inc`, the repeat key text), and the route test's title cases |
| `d72ce8cb` | The reader-inputs record: `e2312829…a1a369` |
| this one | This folder |

## The two new files

| File | Build | Bytes | SHA-256 | Payload |
|---|---|---:|---|---|
| `retail-native-cdda-cart-be05b52800ec.kui` | `be05b52800ec` | 367,660 | `7806f089a52463c7f5b97143196e2f6e9313c66e1c817aa34827def790c397f5` | 367,596 bytes, CRC32 `248E4A31` |
| `kui-runtime-d72ce8cbc8c1.kui` (= `kui-boot-…`) | `d72ce8cbc8c1` | 3,877,004 | `689a70ba4765f2f11184ce17cf714b3b233ff249c1211ca80b980cd72d15a802` | 3,876,940 bytes, CRC32 `82D75FCF` |

The reader: `build.sh lease` in a clean worktree at `be05b528`. The
K-UI: `gui.sh` in a clean worktree at `d72ce8cb` (docs/gui-lines.md's
recipe).

## Layout and room (check 2)

- Lease 0x37000 (225,280 bytes). Data area `0x1A000`–`0x37000`
  (118,784 bytes, 232 blocks), all of it assigned:
  read-ahead slots 0–79,968 (34 × 2,352); stream state 79,968–81,920;
  block buffers 81,920–84,992; kept counters 84,992–86,016; the 32 KiB
  ring 86,016–118,784, ending at the lease's end. The spec's offsets
  hold; the asserts compiled under `-Werror`
  (`outputs/check2-static-asserts.txt`).
- In the module: `KDR1DUAL` lease `0x37000`, flags `1`; `KUIVMT01`
  lease `0x37000`.
- Worker: `native-worker.bin` 53,472 bytes, unchanged; **2,980 bytes**
  free to its stack (2,976 from the aligned end), as the stop page.
- Low resident 15,868 bytes, read-ahead aux 30,656 bytes, SD profile
  4,096 bytes: sizes unchanged; their bytes differ (the lease size and
  label are compiled in; `outputs/check2-module-parts.txt`).
- Stage: `stage.bin` 359,172 → 359,404 bytes (+232: `.text` +96, the
  refusal page; `.rodata` +136); binary end `8CE57BEC` (limit
  `8CF00000`); live end `8CED5F08` → **`8CED5FE8`** (limit `8CFE0000`).

## Checks (the brief's list, nothing added)

| # | Kind | Result | Output |
|---|---|---|---|
| 1 | linked | **PASS.** Switch off, with the reader commit: stop page `990176ee5645` → `9b3b42a8…`, `8f3c7caca525` → `8af84653…`, `87b0cf7e4123` → `971504bf…` (all the delivered bytes); the `2e92c839c1aa` recipe gives `c064d9a6…` both with the commit and at its parent `43c53afc` | `outputs/check1-switch-off.txt` |
| 2 | linked | **PASS.** Asserts, `module_parts.py`, `stage.elf` sections and room as above | `checks.sh`; `outputs/check2-*.txt`, `outputs/room.txt` |
| 3 | host | **PASS.** The study's model with the lease read from the built module (0x37000) and the study's three stage calls: CART's 0x8E0000 allocation gets `8C39D780`, SOUND.BIN's buffer `8C3E62C0`; Super Speed Racing the same, as with no lease | `model.sh`; `outputs/check3-model.txt` |
| 4 | host | **PASS.** `make test-native-cart-lease`; `make test-games-native-cdda-route` (synthetic modules, 142 cases on FAT32 and exFAT, the 10 title cases on each) | `outputs/check4-*.txt` |
| 5 | linked | **PASS.** `make test-game-vga` (64 profiles); `tools/check_native_test_vga.py` on the title build | `outputs/check5-*.txt` |
| 6 | linked | **PASS.** `runtime_package.py verify` on the title module and the K-UI; `stage_distribution.py --verify-gui` (1,556 Standard manifest checks) | `outputs/check6-*.txt` |
| 7 | linked | **PASS.** K-UI's production route with the packaged bytes: `be05b52800ec` on the title route, `2e92c839c1aa` on the CD music route and every other case (140 cases; R9 does not apply to a module with `KUIHAP01`) | `outputs/check7-route-packaged.txt` |
| 8 | linked | **PASS.** `check_gui_lines.py` for `d72ce8cbc8c1` | `outputs/check8-gui-lines.txt` |

Known failures not run, as the brief says: `tests/test_games_native_witness.py`,
the toy-wire linked check, the route re-bind test at default sizes,
`make test-toy-test-switches`.

## Where the spec was read

- The kept counters sat behind 64 staged raw sectors (the resume
  staging's bound). At 84,992 they leave room for 36: the title build
  bounds staging to 36 sectors (`toy_resume_verify.inc`). Staging runs
  only for Toy Commander's program owner, never for these two.
- The low resident and the legacy low reader take the lease size too
  (they are compiled without the stream switch); each has a title
  branch with the same lease and its own data size.
- `tools/toy_cdda_report.py` reads `STREAM.TXT`'s text rows and holds
  no arena offset: it decodes both layouts unchanged. The worker's report
  writer follows the compiled offset (`toy_suite_report_save.inc`).
- The stage identifies the program by size and CRC-32 (the CRC it
  verifies before the relay), as K-UI does.
- The repeat key already differed (lease, module CRC and build); the
  title text makes the separation explicit. The mapping-hint path runs
  only with Virtual VMU On, which the title route refuses, so it is
  unchanged.
