<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Source inventory: what goes into the installed software (11 December 2026)

Status: **read-only inventory, groundwork for a later clean-up.** No
source, Makefile, test or tool was changed. Built on Opus at high effort,
ultracode off. Source: Main `4e721153` (branch
`claude/cool-pasteur-kxjg6b`).

Per-file result: [evidence/source-inventory-2026-12-11.json](evidence/source-inventory-2026-12-11.json)
(class, modules or recipes, evidence level for each of the 1,315 tracked
files under `src/`, `include/`, `third_party/` and `firmware/`, and for
every Makefile).

Evidence levels:
- **[build]**: the file was opened by the compiler (`cc1`) or linker (`ld`),
  or by `make` for a Makefile, while an installed module's recipe was built
  at `4e721153`.
- **[static]**: read from Makefiles, `#include` lines, tests, tools and docs.
- **[unverified]**: not established either way.

## In short

- **1,128 of 1,315 files (86%) are inputs of installed software** [build].
  Whole-file leftovers are few: 141 files (836 KB) under `src/` and
  `include/`.
- **Most leftover code lives inside shipped files**, behind switches. The
  shipped sources hold 8,698 conditional lines on 957 distinct `KUI_*` and
  `TOY_*` switches [static count]. This inventory does not measure which
  branches are dead.
- **Many "experiment" Makefiles are shipped.** The native readers' recipes
  include a chain of about 20 historical Makefiles
  (`Makefile.vmu-native-background-compact` down to `Makefile.vmu-toy`).
  56 of the 143 root Makefiles are opened by installed recipes [build].
- **The `toy_*` family is shipped.** The CD music reader on the card is
  built by `Makefile.vmu-native-toy-suite`. 85 `toy` files are SHIPPED,
  22 are not.
- **Two installed recipes did not compile at `4e721153`:** the Smash Swirl
  and VC2 children (details under Limits). **Fixed in `2335207c`** (see the
  correction there).
- **Any deletion under `src/loader/`, `src/bootstage/` or a non-test
  `Makefile.*` changes `reader_inputs_sha256`** in
  `config/distribution.json` (`tools/stage_distribution.py`,
  `reader_input_paths`). The full nightly refuses to stage until that
  record is updated.

## Method

1. **Installed modules.** Taken from the records below, not from the card.
   The card itself was not inspected.
   - K-UI: `docs/gui-lines.json` "installed".
   - CD music reader: `docs/cdda-bd-round.md`.
   - Six start-up-fix readers: `docs/evidence/freestyle-low-keep-2026-12-09/package-INVENTORY.json`.
   - Everything else: the RC1 distribution lock `config/distribution.json`
     and the binaries in `resources/distribution` (49 files; build IDs and
     payload CRCs read from their headers),
     `docs/distribution-maintenance.md` ("RC1 reader provenance"),
     `docs/accepted-progress.md` ("RC1 updater and console checklist").
   - Boot CD: `docs/boot-disc-v3.md`.
2. **Recipes.** From `tools/build_distribution_gui.sh`,
   `tools/rebuild_distribution_wince.py`, `tools/build_vga_sd.py`,
   `tools/build_vga_disc.py`, `tools/build_startup_fixes.py`,
   `tools/build_native_cdda_compat.py`, `tools/package.py`,
   `docs/evidence/cdda-bd-round/build.sh` and the Smash Makefile names.
3. **One build.** A scratch worktree of `4e721153` with `.deps` linked.
   Each installed recipe was built once under
   `strace -f -e trace=openat,open,execve,chdir`. 28 build steps; 26
   succeeded, 2 failed (Smash Swirl and VC2 children). The exact commands
   are in the JSON (`build_steps`, `build_variables`).
4. **What counts as SHIPPED.** A file opened by `cc1` or `ld` in an
   installed step, or a Makefile opened by `make`. Files only read by
   Python checks inside a recipe (for example `stage_distribution.py`
   hashing all reader inputs) do not count.
5. **Cross-checks.** The 1,826 `.d` files of the build name 1,055 source
   dependencies; all are in the traced set. 134 linker maps were read.
6. **Everything else is static.** Each remaining file was matched by full
   path, unique base name, `#include`/`.include`, `$(wildcard ...)` (globs
   over 40 files ignored) and the `.o` names in Makefiles. Uses pass
   through includes: a header included only by a test-only file is
   test-only. Two linker scripts whose names Makefile.dc builds with
   `$(if ...)` were classified by hand.

Classes:
- **SHIPPED**: input of an installed module's recipe (or licence of such a
  package). An upper bound: a compiled file can contribute no bytes.
- **BUILDABLE-NOT-INSTALLED**: named by a recipe whose output is not on the
  card, or included by a SHIPPED file only under a switch the installed
  recipes leave off.
- **TEST-ONLY**: named only by `tests/`, the top `Makefile` or a
  `*-test(s)` Makefile. Where tests and tools both name a file, it is
  TEST-ONLY.
- **TOOL-ONLY**: named only by `tools/`, CI or packaging.
- **ORPHAN**: named by nothing outside docs.

## Installed modules and their recipes

Build and payload CRC are from the module headers or the delivery
records. "At 4e721153" is the result of this inventory's build of the
recipe at the current source, not of the delivered source.

| Card path | Build | Payload CRC | Recipe | Record | At 4e721153 |
|---|---|---|---|---|---|
| `KUI/runtime.kui`, `KUI/boot.kui` (identical) | `1ea24df141e9` | `7A9B4F30` | `tools/build_distribution_gui.sh --candidate` (Makefile.dc `build/kui-runtime.elf`), `tools/runtime_package.py` | gui-lines.json, cdda-bd-round.md | built [build] |
| `KUI/apps/games/retail-native-cdda.kui` (CD music reader) | `2169b7ca8619` | `A1C08D08` | `Makefile.vmu-native-toy-suite` target `retail-toy-test-105.kui`, `switches.txt` plus the low-keep `TOY_*` switches | cdda-bd-round.md, evidence/cdda-bd-round/build.sh | built [build] |
| `retail-native-dual.kui` | `116aa23527c4` | `09526B2C` | `tools/build_startup_fixes.py` replaying `build_vga_sd.py`: `Makefile.vmu-native-background-compact` at `e79da8ce`, stage from `116aa235` | low-keep inventory | built [build] |
| `retail-native-dual-a1.kui` | `116aa23527c4` | `204979BB` | as above, `Makefile.vmu-native-background-compact-a1` at `ec04bb0b` | low-keep inventory | built [build] |
| `retail-physical.kui` | `116aa23527c4` | `EDCD8F83` | as above, Makefile.dc `retail-physical` at `e79da8ce` | low-keep inventory | built [build] |
| `zso-boot.kui`, `lzo-boot.kui` | `116aa23527c4` | `F4D40562`, `77E1ADE5` | as above, Makefile.dc `native-zso`, `native-lzo` at `e79da8ce` | low-keep inventory | built [build] |
| `retail-native-standalone.kui` | `116aa23527c4` | `BECA2782` | as above, `Makefile.native-standalone-general` at `bcbd183b` | low-keep inventory | built [build] |
| `retail-boot.kui` (Standard) | `5032d31d211d` | `86B04402` | `build_vga_sd.py`: `Makefile.vmu-native-vmu-lite-paced` at `ec04bb0b` | distribution.json, distribution-maintenance.md | built [build] |
| `KUI/apps/disc/native-disc.kui`, `native-disc-vmu.kui`, `native-disc-vmu-a1.kui` | `5032d31d211d` | `DC3F1B4E`, `D83DBAB6`, `968593F2` | `tools/build_vga_disc.py`: `Makefile.disc-native`, `Makefile.disc-vmu`, `Makefile.disc-vmu-a1` | distribution.json | built [build] |
| `ce-boot.kui` | `91b0540103f0` | `6829D405` | `rebuild_distribution_wince.py`: Makefile.dc `build/retail-ce/entry.elf` with its seven options | accepted-progress.md, distribution-maintenance.md | built [build] |
| `ce-cdda-armada/worms/wwp/bam4.kui` | `1ba2fa7e7040` | `830BD7EA`, `0074D23C`, `F219336E`, `23A93E11` | `Makefile.<family>-stream` | distribution-maintenance.md | built [build] |
| `ce-armada-all-on.kui` | `1ba2fa7e7040` | `8C21F910` | `Makefile.armada-cdda-vmu` | distribution-maintenance.md | built [build] |
| 18 `ce-cdda-<kernel>.kui` | `1c71ba3afa17` (10), `d7fd810eb837` (1), `9e89e778370f` (6), `949be40865cf` (1) | in the JSON headers | `Makefile.wwp-stream` / `Makefile.bam4-stream` with `KUI_WINCE_CDDA_<F>_KERNEL=<key>` | kernel records, distribution-maintenance.md | not built; the reference of each group was [static] |
| `cdda-native-mdk2.kui` = `retail-cdda-mdk2.kui` | `f8807cb16561` | `AF320CFD` | `tools/build_native_cdda_compat.py`: `Makefile.mdk2_cdda NATIVE_COMPAT=1` | distribution-maintenance.md | built [build] |
| `cdda-native-toy-raw.kui` = `cdda-toy-raw.kui`; `...-cooked` | `f8807cb16561` | `0F2775EB`; `4A77A2C6` | same tool: `Makefile.toy_pilot NATIVE_COMPAT=1` with its `TOY` flags (cooked adds `COOKED_DATA_PROFILE=1`) | distribution-maintenance.md | built [build] |
| `retail-smash-menu.kui` (also in K-UI) | `cc81e63ca4d2` | `79A3821D` | `Makefile.smash-menu-loader` | distribution-maintenance.md | built [build] |
| `retail-smash-native-menu.kui` (also in K-UI) | `cc81e63ca4d2` | `CA10F8D3` | `Makefile.smash-native-menu` | distribution-maintenance.md | built [build] |
| `retail-smash-swirl.kui`, `retail-smash-vc2.kui` (also in K-UI) and the two `*-vmu-helper.bin` | `cc81e63ca4d2` | `A1AC3591`, `4D9A5460`; the helpers are raw 48 KiB files without a header | `Makefile.smash-swirl-child`, `Makefile.smash-vc2-child` (helper from `Makefile.vc2-ce-vmu-helper`) | distribution-maintenance.md (archive only) | **compile error** [build-partial]; recipe inferred from Makefile names [unverified] |
| `probe.kui`, `image-probe.kui` | `d3c8472d8302` | `5FD47072`, `9CC3356A` | Makefile.dc `build/loader/entry.elf`, `build/loader/image_entry.elf`; `tools/package.py` | distribution-maintenance.md | built [build] |
| `tools.kui` | `d3c8472d8302` | `887D7616` | Makefile.dc `build/kui-diagnostic.elf`; `tools/package.py` | distribution-maintenance.md | built [build] |
| Boot CD (K-UI Bootloader v3) | `0e4ab5a57eba` | | Makefile.dc `build/kui-diagnostic.elf` and `stage1`; `tools/boot_disc.py` | boot-disc-v3.md | built [build] |

Not source-built and out of scope: `probe.dat`, music, themes, the dump
databases, banks, settings and saves.

## Counts

Files under `src/`, `include/`, `third_party/`, `firmware/`:

| Class | Files | Bytes |
|---|---:|---:|
| SHIPPED | 1,128 | 13,511,923 |
| BUILDABLE-NOT-INSTALLED | 162 | 1,018,421 |
| TEST-ONLY | 14 | 80,890 |
| TOOL-ONLY | 7 | 2,405,005 |
| ORPHAN | 4 | 13,226 |

- SHIPPED by evidence: 1,081 [build], 39 [build-partial] (only from the
  failed Smash children), 8 [static] (licences and readmes of compiled
  packages).
- Steps with the most inputs: K-UI 595 files, CD music reader 284, Smash
  VC2 child 231 (partial), dual A1 230, dual 229, Smash native menu 229.
- 383 files are inputs of K-UI only; 50 of the CD music reader only (38
  of them `toy_*`).
- 52 compiled `.c`/`.S` files have no linker-map section attributed to them.
  Most are in LTO links or renamed objects, so this is not evidence of dead
  code. They are marked `map_note` in the JSON.
- TOOL-ONLY bytes are mostly `third_party/fatfs-downloads/ff16.zip`
  (2.39 MB), the offline mirror `tools/fetch_deps.py` uses for the FatFs
  that is compiled into K-UI. Keep it.

Root Makefiles (143):

| Class | Makefiles |
|---|---:|
| SHIPPED (opened by make in an installed step) | 56 |
| BUILDABLE-NOT-INSTALLED | 40 |
| TEST-ONLY (`Makefile` and the `*-test(s)` files) | 47 |

The four `config/*.mk` files are SHIPPED (K-UI).
`firmware/kui-wifi/test/Makefile` is TEST-ONLY.

The top `Makefile` was opened during the K-UI step, but by a sub-make in
`.deps` after a directory change. It is the host test harness (and the
`update` KUP targets), not an installed recipe.

**Makefiles no doc or manifest ties to an installed module:** all 40
BUILDABLE-NOT-INSTALLED ones (listed in the JSON with their includers and
the tests or tools that name them). Three Makefiles are named in no doc
outside `docs/evidence`: `Makefile.armada-bind`, `Makefile.armada-excerpt`
(both not installed) and `Makefile.worms-stream` (SHIPPED; the WinCE rebuild
tool names it by pattern).

## Deletion candidates

All BUILDABLE-NOT-INSTALLED and ORPHAN files under `src/` and `include/`:
141 files, 835,848 bytes [static]. 60 of them are reached only through
a switch inside a SHIPPED file (`switch_off_in_shipped` in the JSON).
Removing those means editing SHIPPED sources.

By family:

| Family | Files | Bytes | Through a switch in a SHIPPED file | Main recipes |
|---|---:|---:|---:|---|
| `src/experimental/` (VMU harness, import prep, persist proof, read probe) | 19 | 201,950 | 0 | `Makefile.vmu`, `Makefile.vmu-read-probe` (CI `vmu-prototype.yml`) |
| `toy_*` | 22 | 136,266 | 18 | other `TOY_*` switches of `native_readahead_aux.c`, `toy_movie_iso_stage.inc`, `vmu_native_passive*`; `Makefile.disc-native` (`toy_wire_probe`) |
| `armada_*` | 19 | 108,280 | 9 | `Makefile.armada-maple-{fence,hook,observe,traffic}`, `Makefile.armada-bind`, `Makefile.armada-excerpt` |
| `vmu_*` | 12 | 97,446 | 2 | `Makefile.vmu`, `Makefile.vmu-toy` (`vmu_maple_observe_stage.c`) |
| `smash_*` | 18 | 77,727 | 6 | `Makefile.smash-ce-return-probe` (probe on), `SMASH_CARD_SESSION=1`, native GIN |
| `disc_*` | 8 | 41,968 | 2 | `Makefile.disc-native` (toy trace), `Makefile.disc-vmu` (`disc_vmu_entry`) |
| `vc2_*` | 11 | 41,948 | 6 | `Makefile.vc2-ce-vmu-helper` (texture and write probes), the VC2 watch |
| `vmu_native_*` | 13 | 35,502 | 4 | `Makefile.vmu-native-worker`, `-passive`, `-persistent`, `-isolation-*` |
| `native_*` | 7 | 33,094 | 6 | session binding, RAM map |
| `wce_probe_*` | 2 | 32,376 | 2 | the WinCE data probe switch |
| `retail_*` | 7 | 18,456 | 1 | Makefile.dc `retail-bench`, other linker-script variants |
| other | 3 | 10,835 | 2 | |

Top 10 by size (none is an input of an installed recipe):

| File | Bytes | Class | Named by |
|---|---:|---|---|
| `src/experimental/vmu_harness/main.c` | 43,521 | BUILDABLE | `Makefile.vmu` |
| `src/experimental/vmu_import_prep/host.c` | 38,662 | BUILDABLE | `Makefile.vmu`; tests |
| `src/experimental/vmu_import_prep/main.c` | 36,513 | BUILDABLE | `Makefile.vmu`; tests |
| `src/loader/toy_wire_probe.c` | 32,283 | BUILDABLE | `Makefile.disc-native` (not in its installed build); tests |
| `src/loader/vmu_maple_observe_stage.c` | 31,964 | BUILDABLE | `Makefile.vmu-toy` |
| `src/loader/smash_phase_file.c` | 25,070 | BUILDABLE | `Makefile.smash-card-session` (`SMASH_CARD_SESSION=1`), `Makefile.smash-native-menu`; tests |
| `src/experimental/vmu_read_probe/host.c` | 24,777 | BUILDABLE | `Makefile.vmu-read-probe` |
| `src/loader/wce_probe_reader.inc` | 21,621 | BUILDABLE (switch) | `retail_async.c`, `sci_sd_bus.c` under the WinCE probe switch; tests |
| `src/loader/toy_suite_burst.inc` | 19,735 | BUILDABLE (switch) | `native_readahead_aux.c` |
| `src/experimental/vmu_harness/host.c` | 17,809 | BUILDABLE | `Makefile.vmu` |

ORPHAN (4): `include/kui/vmu_native_cache.h`, `src/core/vmu_native_cache.c`,
`src/apps/games_native_vmu.inc` (they only include each other) and
`src/loader/vc2_ce_vmu.ld` (the build uses `vc2_ce_vmu.ld.S`).

Outside `src/` and `include/`, not proposed for deletion here:
- `firmware/kui-wifi/main/` and its build files (20 files, BUILDABLE): the
  Wi-Fi board firmware (ESP-IDF, CI `wifi-firmware.yml`). Not card
  software. Its `kwlink` library is SHIPPED in K-UI.
- `third_party/lwext4`: `ext4_journal.c`, `ext4_mkfs.c`, `ext4_mbr.c` and
  two headers are vendored but not compiled (95 KB).

Makefile candidates (BUILDABLE-NOT-INSTALLED, 40 files, 56,944 bytes),
for example `Makefile.vmu-native-isolation-*` (9), `Makefile.armada-maple-*`
(4), `Makefile.vmu-native-vmu-lite-{pio,unpaced,full-submit}`,
`Makefile.vmu-native-toy-{cache,header}`, `Makefile.vc2-texture-probe`,
`Makefile.vc2-reader-control`, `Makefile.vmu-silver`. Some are named by
tests or tools (for example `Makefile.vmu-native-session-controls` by five);
those must go with them.

## Duplicates worth folding later

Found by name and constant patterns [static]. "SHIPPED" means the file is
an input of an installed recipe. Whether that copy is in the installed
bytes depends on its switches.

| Helper | Files | SHIPPED | Not shipped |
|---|---:|---:|---:|
| CRC-32 table or polynomial (`0x77073096`, `0xEDB88320`) | 27 | 24 | 3 |
| Little-endian `get32`/`put32`/`le32`/`read32` | 87 | 80 | 7 |
| Range checks `overlap`/`overlaps`/`disjoint` | 38 | 35 | 3 |
| `get64`/`put64` | 25 | 24 | 1 |
| Byte-copy helpers (`*copy*`) | 24 | 23 | 1 |
| Timers `pause_ms`/`now_us`/`now` | 19 | 18 | 1 |
| Hex formatting | 10 | 8 | 2 |
| `read_exact` | 7 | 7 | 0 |

The CRC-32 copies that are SHIPPED, by module:
- K-UI: `src/core/data.c`, `hash.c`, `recovery_crc.c`, `native_return.c`,
  `native_session.c`, `game_ram_patches.c`, `resident_image.c`,
  `loader_probe.c`, `retail_image.c`, `third_party/miniz/miniz.c`,
  `firmware/.../kwlink.c`, `include/kui/armada_ce_excerpt_pool.h`.
- Readers: `src/loader/stage_fast_crc32.h` (nearly every reader),
  `src/core/retail_image.c`, `hash.c`, `data.c`,
  `armada_ce_live_sound.h` (CE CD music), `vmu_volatile_chain.c` (native
  VMU), `toy_pilot_worker.c`, `toy_loader_schedule_report.c` (legacy CD
  music), `wce_probe_fat.c` (CD music reader; no map section attributed),
  `ce_return_crc32.h`, `vc2_ce_maple_profile.h`, `vc2_ce_vmu_handoff.h`
  (Smash CE), `image_client.c` (image probe).
- Boot CD: `src/bootstage/stage1_load.c`, `third_party/lwext4/src/ext4_crc32.c`.

Not shipped: `include/kui/armada_ce_maple_proof.h`,
`src/core/vc2_ce_vmu_write_probe.c`, `src/loader/wce_probe_reader.inc`.

One byte-identical pair: `src/loader/client.ld` and
`src/loader/image_client.ld` (both SHIPPED, the two probes).

**Folding a SHIPPED copy changes accepted bytes.** Under AGENTS.md that is
one behaviour change per commit with its own console comparison.

## Limits

- **The installed bytes were built from older sources.** The readers come
  from `e79da8ce`, `ec04bb0b`, `bcbd183b`, `eeed38bd` with later stage
  changes, the CE readers from `1ba2fa7e`, `1c71ba3a`, `9e89e778` and
  others, the probes and `tools.kui` from `d3c8472d`, the boot CD from
  `0e4ab5a5`. This inventory lists the inputs of the same recipes at
  `4e721153`. It did not compare output bytes with the delivered ones.
- **Correction, 11 December 2026 (`2335207c`).** Of the two errors below:
  - `smash_card_receipt` undeclared came from this inventory's own build. It
    left out `SMASH_CARD_SESSION=1`, which the recipe needs
    (`docs/smash-card-session-build.md`, the table of the four collection
    builds). That table is the Smash recipe; it is not only inferred from
    Makefile names.
  - `ip` undeclared was real: the automatic VGA stage (`5032d31d`) was
    switched on for the CE children. `2335207c` excludes them, as the
    collection's other roles already were.
  - With the documented options all four Smash roles build at `2335207c`.
    Their sizes differ from the accepted `cc81e63ca4d2` stages (the source
    has moved since 6 November), and the 39 [build-partial] inputs were not
    re-classified.
- **Smash Swirl and VC2 children fail at `4e721153`** [build]:
  `src/loader/vc2_ce_vmu_persist_stage.inc:166` (`smash_card_receipt`
  undeclared) and `src/loader/retail_stage.c:1791` (`ip` undeclared). Their
  39 partial-only inputs are labelled [build-partial]. Files only the rest
  of those builds would open may be misclassified as BUILDABLE; the Smash
  rows above are [unverified] for that reason. The installed Smash bytes
  are the accepted `cc81e63ca4d2` ones; they were not rebuilt.
- **The 18 WinCE kernel variants were not built.** Their Makefiles and
  kernel tables are SHIPPED through the reference builds [static].
- **SHIPPED is an upper bound.** A compiled file can be emptied by its
  switches or dropped by `--gc-sections`. Code behind switches inside
  SHIPPED files was not measured.
- **Static matching is heuristic.** Paths built at run time by tools, or
  names built by `$(if ...)` in Makefiles, can be missed. Two such linker
  scripts were classified by hand. Check each candidate with `git grep`
  before deleting it.
- **The card was not inspected.** Its state is taken from the delivery
  records. Banks, older modules and `ce-probe.kui` were not considered.
- `tests/` and `tools/` themselves were not classified.

## Recommended clean-up order

Each step keeps every SHIPPED byte unchanged until the last.

1. **Record the before-image.** Build every installed recipe at the
   clean-up base (as in this inventory) and keep the output hashes. Build
   the Smash roles with the options of `docs/smash-card-session-build.md`;
   they build again from `2335207c`.
2. **Delete the 4 ORPHAN files** after a `git grep`. Rebuild, compare
   hashes: no change expected.
3. **Delete whole non-installed recipes with their exclusive sources,
   tests and tools**, one family per commit: `src/experimental/` with
   `Makefile.vmu` and `Makefile.vmu-read-probe` (and their CI workflow),
   then the `Makefile.armada-maple-*`, `Makefile.vmu-native-isolation-*`
   and other leaf Makefiles that no installed chain includes. Rebuild all
   installed recipes; outputs must be byte-identical. Update
   `reader_inputs_sha256` in `config/distribution.json` in the same commit
   where `src/loader/`, `src/bootstage/` or a non-test Makefile changes.
4. **Remove switch-only branches from SHIPPED files** (the 60
   switch-reached files, then other dead `#if` branches), one switch per
   commit. Outputs must stay byte-identical; then no console round is
   needed.
5. **Flatten the shipped Makefile include chains** (for example the 20
   levels under `Makefile.vmu-native-background-compact`). Byte-identical
   outputs again.
6. **Fold duplicates in SHIPPED code last.** This changes accepted bytes:
   one change per commit, with the console comparison AGENTS.md requires.

Not done here (each would need the owner's go-ahead): a byte comparison of
the `4e721153` outputs with the delivered modules, a fix or rebuild of the
Smash children, the kernel-variant builds, and a measurement of dead
switch branches.
