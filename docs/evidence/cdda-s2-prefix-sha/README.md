<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: CD music fix S2, the zero-tail prefix's SHA-256 from the whole-file pass (the build)

The build checks of [cdda-s2-prefix-sha-spec.md](../../cdda-s2-prefix-sha-spec.md), 14 to 15 December 2026
(America/Chicago: 14 December evening CST). Delivery record:
[cdda-s2-prefix-sha-delivery.md](../../cdda-s2-prefix-sha-delivery.md). Nothing here was run on a console. The
independent read was not run here (the coordinator runs it).

No game bytes are kept. The owner's programs were read in place from the unpacked CD-audio bundle of 20 November (a
scratch folder on disk, not `/dev/shm`) by the compiled harnesses and tests, with their paths taken from the corpus
list by `python3 -I`. The outputs hold ids, results, digests, counts, log lines and module hashes only.

## The base, and what changed since the spec

- **The base pair** is K-UI `24e67e824a4c` (`ffe0156e…`, CRC32 `AE031F93`) with the CD music reader `75805fbde542`
  (`b284a4a3…361443dd`), accepted 15 December. S2 is built beside round 2b and S1 as its own K-UI candidate from
  that base; round 2b, S1's reader and group E are not in it (S1's reader source sits on the branch behind its own
  recipe flag and is not a K-UI object).
- **Remote Main** is `12bda8fa`, already merged in the branch at `50a47102` (through S1's merge `01d86798`).
  `outputs/main-launch-path.txt`: Main's K-UI changes are `browser_companion.c` (export paths) and the VGA cable
  query's compiler guard in `games_retail.c`; its theme fixes are host tools. Every file of the launch path
  (admission, the records, the SHA-256 passes: `games_native_cache.inc`, `games_native_repeat.inc`,
  `sha256_prefix.h`, `vmu_native_heap.c` and the rest) is unchanged from `24e67e82` to `50a47102`; A1's
  `vmu_native_exit.h` addition is under the reader-only `KUI_NATIVE_DISC_CHECK_PASS`. So the console comparison
  against CONTROL `24e67e824a4c` measures S2 (and Main's browser code and the crossed layout, which the launch does
  not use) [code].
- **The crossing.** Main's merge alone adds 544 bytes of K-UI code, so the merged base's K-UI already crosses
  `8C21E000` under round 3's section 0 rule (`.init` at `8C220000`, three LOAD segments). No build at `50a47102` or
  later can equal `24e67e824a4c`'s bytes. As the brief directs (and as the round 2b amendment's README explains),
  step 0 and check 1 compare against **the merged base's own K-UI**, built at `50a47102`: build `50a471027a98`,
  3,906,204 bytes, SHA-256 `26a3454b718db0e266a9b5cc09dee4a3668cfa54ac482351671f2fb6f4e7814f`, CRC32 `7624BFCD`.
  The crossed layout is kept; S2 adds no second 8 KiB step (check 6).
- **check_gui_lines.py** passed at `50a47102`. Before the build it named the coordinator's line at `98cae0f3`
  (AGENTS.md's one-launch rule and S1's Part A record; no source or build input). It was merged as `5e555cf7`; the
  check then passes, and again before packaging (`outputs/check9-*.log`). The delivered K-UI is built at that merge.

## The commits

| Commit | What | Kind |
|---|---|---|
| `0b5abffe` | S2 (spec 3.2 to 3.4): `start_row_extent` and `kui_vmu_native_heap_start_row_extent` take the marks under `KUI_NATIVE_ZERO_TAIL_MARKS` and get the prefix digest with `kui_sha256_prefix_digest`; the one call passes `&image_marks`; `Makefile.dc` `GUI_ZERO_TAIL_MARKS ?= 1` on `vmu_native_heap.o` and `games_retail.o`; `#error` without `KUI_NATIVE_ZERO_TAIL`. Host tests: the start-row test's marks cases and the runner's new `marks` state, the cache fixture's seam, the witness statement | source |
| `2fba4079` | the reader-inputs record (`config/distribution.json`, `ce477e6c…72d8`) | record |
| `5e555cf7` | merge of the coordinator's line `98cae0f3` (AGENTS.md, a docs record) | merge |

The source is the spec's prototype (`s2-proto.patch`) unchanged, plus the tests below.

**Prefix lengths (the brief's item 2).** The start-row test's `marks` state (`tests/test_vmu_native_heap_start_row.c`,
`prefix_sweep`) builds a zero-tail file of Dave Mirra US's whole size and passes `start_row_extent` with the file's
marks for 14 prefixes, every one a 32-byte multiple (the zero-tail check's own alignment): 0 and 32 past a 64-byte
block, below, at and past a 64 KiB mark, Vigilante 8 US's 3,399,328 (32 past a block) and Dave Mirra US's 3,755,200;
each refuses a one-byte change of the row's digest, and the resume rehashes exactly the part past the last mark.
It then compares the resumed digest with one plain streaming pass for every length in windows around 0, the 1st,
5th and 51st 64 KiB marks, 3,399,328 and the file's end: 1,066 lengths, every residue mod 64 among them, all equal.
Re-Volt's prefixes (group E) are not S2's rows; the property tested is the same for any length.

## Modules

- **K-UI** `5e555cf70a86`: 3,906,204 bytes, SHA-256
  `f1b41de771524c66cb91f1adf915ff41e617e3fedbcc5966cf66f7b8ad9717ad`, payload 3,906,140, memory 8,273,892,
  CRC32 `3A558CA4`. docs/gui-lines.md's recipe in a clean worktree at `5e555cf7` (`gui.sh`).
  `kui-runtime-5e555cf70a86.kui` and `kui-boot-5e555cf70a86.kui` here, identical.
- **CONTROL** K-UI `24e67e824a4c`: round 3's `kui-runtime-24e67e824a4c.kui` and `kui-boot-24e67e824a4c.kui`
  (`ffe0156e…`), unchanged.
- No reader is built or delivered. The CD music reader `75805fbde542` and the CART lease reader `be05b52800ec`
  stay on the card; both rebuild to their bytes at `5e555cf7` (check 7).

## Checks (spec section 7)

| # | Kind | Result | Output |
|---|---|---|---|
| step 0 | linked | The merged base's K-UI built at `50a47102` (`26a3454b…`, above); Main `12bda8fa` contained; `check_gui_lines.py` PASS | `outputs/check1-switch-off.txt`, `outputs/check9-gui-lines-before.log` |
| 1 | linked (the deciding check) | **PASS.** `GUI_ZERO_TAIL_MARKS=0` with `BUILD_ID` and `KUI_CLEAN_HEAD` `50a471027a98` gives `26a3454b…` byte for byte at commit 1 and at commit 2. Switch on (commit 1, same ID): `f9057e6b…` | `kui_build.sh`; `outputs/check1-switch-off.txt` |
| 2 | linked | **PASS.** The flag on exactly 2 compile lines, `vmu_native_heap.c` and `games_retail.c`, at commit 1 and in the delivery build; 0 with the switch off | `outputs/check2-switch-reach.txt`, `outputs/gui/switch-reach.log` |
| 3 | authored models; original-backed | **PASS.** `tests/run_native_exit_rules.sh` in all 14 states (the new `marks` state included), with the V8, MDK2 and five late originals, exit 0: in `marks`, 1,566 start-row checks, the prefix sweep above, 206 and 207 pass with their whole file's marks (prefixes 3,712,448 and 3,755,200); the cache test with the seam taking the marks. `test_sha256_prefix.c` unchanged and passing. The witness test passes the S2 statement and stops at its known layout statement (line 301; at the base, the same statement at line 293) | `check3.sh`; `outputs/check3-exit-rules.txt`, `outputs/check3-sha256-witness.txt` |
| 4 | original-backed, production code | **PASS.** A1's route E with the S2 tree, `-DKUI_NATIVE_ZERO_TAIL_MARKS=1` and `75805fbde542`: 0 rows differ; the output is byte-identical to A1's `check4-route-E-a1.jsonl` (`3d5c65a6…`, so not kept again); READY 195 | `check4.sh`; `outputs/check4-compare.txt`, `outputs/check4-route-E-s2.log` |
| 5 | original-backed, production code | **PASS.** The S3 spec's `s23_run.sh` on the 426, base tree `50a47102` and the S2 tree; `compare_s2.py`: no difference apart from the SHA-256 bytes of the six zero-tail rows, each lower by its prefix less the part past its last 64 KiB mark (3,342,336 to 3,735,552 bytes), both launches alike. Both row files are byte-identical to the spec's `two-base.jsonl` and `two-s2.jsonl` (not kept again) | `check5.sh`; `outputs/check5-compare.txt`, `outputs/check5-run.log` |
| 6 | linked | **Within the stop rule.** Code +224 bytes (stop 512); `.text` ends `8C21E2C0`, 7,488 bytes below `8C220000`; three LOAD segments, sections and order kept; read-only and data +0; `runtime.kui` +0 (the base has crossed: growth = read-only and data growth alone; no second step). Payload 3,906,140 of 4 MiB (288,164 left), memory 8,273,892 of 8 MiB (114,716 left). Against `24e67e824a4c`: +8,224 bytes (Main's crossing), code +768 | `room.sh`; `outputs/check6-room.txt` |
| 7 | linked | **PASS.** `04cab01c` → `5e555cf7`: the installed CD music reader `2169b7ca8619` (= its packaged bytes), the installed dual, the Test 84 dual and the physical root equal; the 24 Windows CE recipes, 0 differ; A1's reader rebuilt equals `75805fbde542` (`b284a4a3…`); the CART lease reader rebuilt equals `be05b52800ec` (`7806f089…`) | `check7.sh`; `outputs/check7-readers.txt` |
| 8 | linked | **PASS.** `gui.sh` at `5e555cf7`: check-gui-lines, reader-inputs, build and package, `boot.kui` = `runtime.kui`, `runtime_package verify` on the K-UI and both readers, `--verify-gui` against the staged software (1,556 checks), the switch's reach, the zero-tail log line present, `make test-games-native-cdda-route` with the synthetic modules (142 cases) and with `75805fbde542` and `be05b52800ec` (140 cases), `make test-game-vga` | `gui.sh`; `outputs/gui/` |
| 9 | linked | **PASS** before the build (after the merge above) and before packaging | `outputs/check9-*.log` |

Packaging: `package.py` (its two literal word guards were removed after packaging, to keep product names out of the
file; the check is recorded in `outputs/package-verify.txt`); the archive extracted and verified (`outputs/package-verify.txt`); copies of its text
files as `package-*`.

## Deviations

- **The switch-off base** is the merged base's K-UI `50a471027a98`, not `24e67e824a4c`'s bytes (the brief; above).
  Step 0 did not rebuild `24e67e824a4c` (the spec had done so on `04cab01c`, `ffe0156e…`); the CONTROL file is
  round 3's delivered file, checked by its SHA-256.
- **The merge `5e555cf7`** of the coordinator's line, as check_gui_lines.py required; the K-UI's build ID is the
  merge's. Commit 2's switch-off build ran while that merge was made in the worktree (no build input changed).
- **Check 3** ran in the worktree from before commit 1 was recorded; the sources it compiled are commit 1's, and
  nothing after changes a test or source. The start-row test's window sweep first failed on a bug of its own (it
  advanced its plain pass from the file's start); fixed before commit 1.
- **Check 7** compares `04cab01c` (the spec's base) with the delivered merge `5e555cf7`, which also spans Main's
  and S1's changes; all equal.
- **The console plan** is one launch per game, by the owner's standing request of 15 December (AGENTS.md): A1 to
  A3, B1 to B3, then C1; the spec's first-and-repeat pairs are dropped.
- **The archive name** follows the brief, `KUI-S2-prefixsha-…`, not the spec's form.
- Check 4's and check 5's row files are not kept: each is byte-identical to a recorded file named above.

## Not measured

- No console run. Every saving is the spec's estimate (1.5 to 1.7 s per zero-tail launch at the median rate).
- A crossed K-UI has not run on a console (round 2b's K-UI may run first).
- The independent read of `0b5abffe` (the coordinator runs it).
- The base's other known failures were not rerun, and `make test-shared-game-launch` was not run as a whole: the
  step named the spec's checks only.
- A copied `launch-timing.txt` per run (the spec, section 10).

## Files

| File | SHA-256 |
|---|---|
| `README.template.txt` | `1447b8aea0f4ba892be41d789fd70b5990ad26c93346e2cc89cf9aff4b9c5660` |
| `check3.sh` | `7f38e21d24c67e3c374b2fd65dd7fef91a021e3a363afae4f958647845e6d14a` |
| `check4.sh` | `bb33c85f72aea9faa9c0388a16593d0ea02c47f3c056ac6606d0b585a63fa4fd` |
| `check5.sh` | `0005cdb602ee5f0a7f09b33b1dc1a0baa73440412478cbb6eaac3489c865e567` |
| `check7.sh` | `da741b5b50ddac4a68503e11470b376010340893a73302964a425686abe47d94` |
| `gui.sh` | `e786c74a7f67c8688596b434745cd65808a233e4e0b821f4346e737e54b9c187` |
| `kui-boot-5e555cf70a86.kui` | `f1b41de771524c66cb91f1adf915ff41e617e3fedbcc5966cf66f7b8ad9717ad` |
| `kui-runtime-5e555cf70a86.kui` | `f1b41de771524c66cb91f1adf915ff41e617e3fedbcc5966cf66f7b8ad9717ad` |
| `kui_build.sh` | `6ce92a53ce7ad375409b902eb1616634cad23d44d9eb0549979c36ce0e28f121` |
| `outputs/check1-switch-off.txt` | `d4b05c6530e9c8afc23aee23e8006661c017ae95f25d6aa9c5b7e52a2886f165` |
| `outputs/check2-switch-reach.txt` | `642a22357302cc17a2016b1a688e9603e34fb654d1572ef87b898268b7607493` |
| `outputs/check3-exit-rules.txt` | `bf6c20404b52d258b9cf7b96d050d9b83575967e24a1876714ef3b9739a743da` |
| `outputs/check3-sha256-witness.txt` | `eebbf74f2f10871eb3ca891666e1d9c676839b7d5a62299311d498930e56603e` |
| `outputs/check4-compare.txt` | `1b1d8bcf67e9fa779962b8b2618af444131465f28c971f841caa51edfb39dcb9` |
| `outputs/check4-route-E-s2.log` | `db0c3872d9e7830391bf122f1e4feda6c699b943424d08ebdcd42fed1a93a3a7` |
| `outputs/check5-compare.txt` | `f67858f172930089efbb17803fc9379d9d6ffea0be30fda7c6676d5d63f1d2ee` |
| `outputs/check5-run.log` | `e853631cee89fb9d1d5ae8a59ff40d9808e3ec551460d54557a4570ebb5d9108` |
| `outputs/check6-room.txt` | `7517769cf5176aac9f39aac38f618163c4be7c5fc26f10c2a50f02f77c50e0c1` |
| `outputs/check7-readers.txt` | `5723385ccdcfa6f6452d1199ebcfe7a6752718775fc3f3e69ebe5283065d801e` |
| `outputs/check9-gui-lines-before-packaging.log` | `94a28d2d74930f0672308c12e22bea06e6b966d64e827129426ca6bacef6f753` |
| `outputs/check9-gui-lines-before.log` | `b1c0d3c428245c0945e99b89673b4d9d5e609ef888fdfa6f02639ddebd2f4d80` |
| `outputs/gui/boot-verify.log` | `3f055d22700d1dff4c24f788f3ae9144d2e1eec1abc033a455895214c41e6e08` |
| `outputs/gui/cart-verify.log` | `5df86b48ae02bf72407790129c135365666a52726c26939079dec808b3e91a43` |
| `outputs/gui/check-gui-lines.log` | `a856c0f5d775616b3fb0de897cd0db5179e93f539274256352d81d45f6a6657f` |
| `outputs/gui/game-vga.log` | `f93e6ad1a723a6be60e5ae9c816288709e5d44deecf82114ab6bec91ca1db7a0` |
| `outputs/gui/gui-package.log` | `3f055d22700d1dff4c24f788f3ae9144d2e1eec1abc033a455895214c41e6e08` |
| `outputs/gui/gui-verify.log` | `3f055d22700d1dff4c24f788f3ae9144d2e1eec1abc033a455895214c41e6e08` |
| `outputs/gui/gui.txt` | `ed7a6c3c2f7f522249a305f76bbdea394f6c440329e3d868529dbee98f834f90` |
| `outputs/gui/reader-inputs.log` | `e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855` |
| `outputs/gui/reader-verify.log` | `eaf3158826282150de651eac67b944d08d890091422339c3ad0171b7121b19c3` |
| `outputs/gui/route-packaged.log` | `191b3ce3514346594f1eaf0acaeef572dbdb6d06cf4ccab18b67acf27fc0bb04` |
| `outputs/gui/route-synthetic.log` | `8caf10298e3f57045983ac0de1a859c1d6f4e791b97037255af6daa4540bf5f1` |
| `outputs/gui/switch-reach.log` | `400ebf23b5d5a4a5f6df917faa7b5ef3730036aae042e012789cda6b2d67ea2e` |
| `outputs/gui/verify-gui.log` | `b7fa1bd84d343f797bc89aab39a1690c0a27e26b9c4d6bf5f8d39cef84b496c6` |
| `outputs/gui/zero-tail-line.log` | `4355a46b19d348dc2f57c046f8ef63d4538ebb936000f3c9ee954a27460dd865` |
| `outputs/main-launch-path.txt` | `81d21f183a3fbda77ed52c50e9b5b219f26a4cc6c360bb940fb82321c9081f51` |
| `outputs/package-verify.txt` | `b70049e45af5fbf47c0b77805f9a5c9379dd5a11d5616d29fe98652def285a30` |
| `outputs/package.txt` | `2247e82cdfd1df8212133da846eda624b71fb3f1bb78576e6fcd4c767b0af2ea` |
| `package-INVENTORY.json` | `d0d55a4da3f0c7e382277ef42459652deb0c1bdd0edd773b0de90469690d6345` |
| `package-README.txt` | `ee0beba3f103d681a33dd325a74174a75efde9abbd22d7ec97678b10f22f0047` |
| `package-SHA256SUMS.txt` | `f930a029e060bc034786c28bab18236e1083ed587a7c00a619f218d6ca9ed090` |
| `package.py` | `7472dd9470b05350e026008e44f5aeec58b56a821d3a435bd286438f919aa0f1` |
| `room.sh` | `41eb8ca3649f45efd2ef0ee5fb1e131ded9fac83f79afd419582fab7f241062a` |
