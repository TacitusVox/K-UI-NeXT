<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: F-1 later kinds round 1b, Vigilante 8 as driver family 3 (the build)

The build checks of
[cdda-f1-later-round-1b-spec.md](../../cdda-f1-later-round-1b-spec.md)
(option C), 14 December 2026 (CST). Delivery record:
[cdda-f1-later-round-1b-delivery.md](../../cdda-f1-later-round-1b-delivery.md).
Step 0 (the spec's run.sh on the build's tree, with the standing
first-submission check): [../cdda-f1-later-round-1b-step0/](../cdda-f1-later-round-1b-step0/README.md).
Nothing here was run on a console.

No game bytes are kept here. The owner's programs were read in place or
as scratch copies made with `python3 -I`, deleted at the end. The
outputs hold ids, results, record digests, addresses, log lines and
module hashes only.

## The base and the conditions (spec section 1)

- The base is round 2's pair, accepted on 14 December: K-UI
  `31305dc93085` with the reader `76ed0379abc9`. The new word is
  `0xFD8003FF` (round 2's bits and bit 23).
- The branch was cut at `40599f74`. Before the K-UI build,
  `tools/check_gui_lines.py` named the regular-games line: its two
  commits since then were `0d93e51c` (round 2's acceptance, docs only)
  and `07cb20b0` (AGENTS.md, which the tool counts as code). The line was
  merged at `8eec1e9b` (no source, recipe or reader-input change:
  `git diff 7a8cebfa 8eec1e9b` touches AGENTS.md and three docs), and the
  K-UI was built there. `check_gui_lines.py` then passes
  (`outputs/gui/check-gui-lines.log`); remote Main `2a1679b4` is
  contained.
- The base rebuilt byte-identical (check 1).
- Step 0: every check passes; no refusal; the lock check answers STATE
  (-4) for 1399, 1400, 681 and 1232, never POINTER or CONFLICT.

## The commits

| Commit | What | Kind |
|---|---|---|
| `b08fa3dc` | the shared code and the reader (spec 3.2 to 3.6), under `KUI_NATIVE_EARLY_P2_FORM2`: the second start-up form in `startup_p2()` (53 fixed words, its loads from one table, the shared head-entry scan with no frame-pool exception, two anchors of three make a candidate); `kui_vmu_native_early_p2_form2_call()` (the heap call in closed form); the schema's second shape, the cache's start rows and the replay's closed-form check; bit 23; the entry's `0xFD8003FF` and its `#error` without the zero tail; the recipe flag `TOY_EARLY_P2_FORM2`; host tests, the runner's `form2` state | source |
| `ccc4bb8a` | K-UI's side (3.5): the switches on `vmu_native_discovery.o`, `vmu_native_resolution_cache.o` and `games_retail.o`, the withdraw value `KUI_NATIVE_EARLY_P2_FORM2_ALLOWED` (1 on `games_retail.o` only), `kui_native_early_p2_form2_allowed()` in `kui_native_reader_admits_sdk_proof()` (fresh and stored), the log line; host tests | source |
| `7a8cebfa` | the reader-inputs record (`config/distribution.json`, `59e07175…`) | record |
| `8eec1e9b` | the merge of the regular-games line (above) | merge |

Commits 1 and 2 are the round's one behaviour change and act only
together. The reader takes its label from its last source commit, so the
delivered reader is `ccc4bb8af0f3`, built in a clean worktree at
`7a8cebfa` and rebuilt to the same bytes at `8eec1e9b`
(`outputs/gui/gui.txt`).

### Departures from the prototype and the spec

- **The cache's row question** (`rows_asked`) keeps its original line in
  an `#else`, so that `vmu_native_resolution_cache.c` preprocesses equal
  to the base's with the switch off (check 2); the first version wrapped
  it in parentheses and failed check 2 for K-UI's object.
- **The reductions of 3.13** are in commit 1: the literal checks from
  one table, the head-entry scan shared with the first form, and the
  matcher's inputs reused by the closed form.
- **The resolution cache's originals test** hashes the program by its
  prefix marks (a NULL source is refused by the build).
- **The witness test** fails at its known statement at the base and
  here (base line 237, here 263, after this round's statements, which
  pass). Its pin of `vmu_native_discovery.c`'s whole file sits after
  that statement and was not changed (spec 4: "its other pins
  unchanged").
- **Disk:** `test_games_native_route.py` first stopped on a full disk
  and was rerun alone with its temporary folder on a RAM disk.

## Modules

- **K-UI** `8eec1e9b3db7`: 3,897,416 bytes, SHA-256
  `52ca41c5724d2ac09ba7fe2143361cd1b00cccafab85b3183350460c1c79038d`,
  payload 3,897,352 bytes, CRC32 `D04F8233`. docs/gui-lines.md's recipe
  in a clean worktree at `8eec1e9b` (`gui.sh`).
  `kui-runtime-8eec1e9b3db7.kui` and `kui-boot-8eec1e9b3db7.kui` here,
  identical.
- **The CD music reader** `ccc4bb8af0f3`: 371,516 bytes, SHA-256
  `815e1f0dd32e8cf3cf03a38c2682c1455c7bc9f2cdb19f4ad927011768ac5267`,
  payload 371,452 bytes, CRC32 `2FDD2C84`; word `0xFD8003FF`, lease
  0x47000; stage end `8CED6F08`. `build.sh new ccc4bb8af0f3`: round 2's
  recipe with `TOY_EARLY_P2_FORM2=1`.
  `retail-native-cdda-ccc4bb8af0f3.kui` here.
- The CART lease reader `be05b52800ec` (`7806f089…`) is retained on the
  card (check 7).

## Checks (spec section 5)

| # | Kind | Result | Output |
|---|---|---|---|
| step 0 | original-backed host model | **PASS** on the build's tree for 1398, 1399, 1400 and the controls 681 and 1232 | step 0's folder |
| 1 | linked | **PASS.** The base pair rebuilt byte-identical | `outputs/check1-builds.txt` |
| 2 | linked (the deciding check) | **PASS** at commits 1 and 2. The reader without `TOY_EARLY_P2_FORM2`, label `76ed0379abc9`, is byte-identical to `931b2753…`; `vmu_native_discovery.c` and `vmu_native_resolution_cache.c` (the reader's stage, K-UI) and `games_retail.c` (K-UI, with `games_native_cache.inc`), preprocessed without the switch, equal `31305dc9`'s, 5 of 5 | `check2.sh`; `outputs/check2-commit1.txt`, `check2-commit2.txt` |
| 3 | authored models; original-backed | **PASS.** `tests/run_native_exit_rules.sh` in all eleven states (the new `form2` state included), with the five originals, exit 0, at commits 1 and 2; the new test's authored cases and originals (1399, 1400 family 3 with the spec's calls, slot and pools; 1398 refused at `8C05B564`; MDK2 PAL and US first form); the cache, builder, launcher-cache and hint cases. `make test-shared-game-launch`: every part passes but the witness test's known statement | `outputs/check3-*.txt` |
| 4 | original-backed, production code | **PASS.** The 426 with the actual reader files. The new K-UI with `ccc4bb8af0f3`: exactly 1399 and 1400 change, family 2 → 3, records `c8e5c30a…` and `2010d005…`, with "Native reader: controller start-up, second form"; READY 191 = 191; equal row for row to step 0's run. The base K-UI with `ccc4bb8af0f3`: no row differs. The new K-UI with `76ed0379abc9`: the two READER_TOO_OLD with the standalone candidate. The CART title route's production admission on `be05b52800ec`'s bytes, and the new reader's on the CD music route (`route-packaged`) | `outputs/check4-compare.txt`, `outputs/check4-route-*.jsonl`, `outputs/gui/route-packaged.log` |
| 5 | original-backed, production code | **PASS.** `retail-native-dual.kui`, `retail-native-dual-a1.kui` and `retail-native-standalone.kui` publish no word: with that word, 1398, 1399 and 1400 read UNSUPPORTED with the standalone candidate under the base K-UI and the new one, no row differing | `outputs/check4-compare.txt`, `outputs/check5-route-*.jsonl`, `check5.py` |
| 6 | original-backed | **PASS** (step 0, on the build's tree). Exactly 1398 (−3), 1399 and 1400 (2 → 3) differ | step 0's `outputs/census.txt` |
| 7 | linked | **PASS.** `31305dc9` → `8eec1e9b`: the installed CD music reader `2169b7ca8619` (= its packaged bytes), the installed dual, the Test 84 dual and the physical root equal; the 24 Windows CE recipes, 0 differ; the CART lease reader rebuilt at `8eec1e9b` equals its packaged bytes (`7806f089…`) | `check7.sh`; `outputs/check7-readers.txt` |
| 8 | original-backed host model | **PASS.** The stage over the new K-UI's 191 records, built from the new reader's sources, at `8CED68E8` and at `8CED6F08`: every answer the same at both ends; 191 replay, release head, coherence and placement; 1399 and 1400 with the model's stacks pass (stack reserve true) | `outputs/check8-stage.txt` |
| 9 | linked | **PASS.** The reader's VGA handoff, catalog and packaged boot stage (`tools/check_native_test_vga.py` in the recipe); `make test-game-vga` at the K-UI's commit | `outputs/gui/game-vga.log`, `outputs/check9-vga-module.txt` |
| 10 | original-backed | **PASS.** `test_native_deferred_maple_startup.py` on MDK2 US's original, the switch off and on | `check10.py`; `outputs/check10-deferred-maple.txt` |
| 11 | linked | **Within the stop rule; over the 1.5 KiB target on both sides.** The stage grew 1,572 bytes (end `8CED68E8` → `8CED6F08`, 168,184 bytes below `8CF00000`): under the 3 KiB stop, 36 bytes over the target. The worker, aux, aux relocations, resident-sci and resident-legacy equal with labels replaced; the low hook identical. K-UI: the file grew 364 bytes, its code 2,540 bytes (under the 2.5 KiB stop by 20 bytes; the switched objects: `vmu_native_discovery.o` +1,798, `vmu_native_resolution_cache.o` +408, `games_retail.o` +304); its first segment grew 0x880 (2,176) bytes and has 0xA0 (160) bytes left below `8C21E000` (2,336 before). Round 3's K-UI part (about 1 KB) would not fit beside it | `room.sh`; `outputs/check11-room.txt` |
| 12 | linked | **As at the base.** The pin is unchanged and reads `96b4cefe…` at the base, `80c34f49…` here. With each stage ELF: `test_native_stage_cached_crc.py` passes at both; `test_smash_native_cached_replay.py` and `test_native_stage_discovery_scope.py` fail at both with the same messages; the preclear test skips at both | `outputs/check12-gateway.txt` |

## Not measured

- The base's other known failures were not rerun, as in rounds 1 and 2:
  `toy-wire-linked-check`, `route-rebind`, `make test-toy-test-switches`.
- Check 5's Virtual VMU On: the route harness models Virtual VMU Off on
  the combined route; the other modules' word (0) was run there. The
  standalone module's own launch path takes no record.
- Check 7's MDK2 and Toy Commander exact adapters: not rebuilt (pd 1.07
  round 3's `check8.sh`, which the spec names, does not rebuild them);
  they are retained files, and `--verify-gui` staged them by their
  pinned SHA-256.
- The 1.5 KiB room target: missed on both sides (check 11); no further
  reduction was made beyond the spec's three.
- No console run. Whether Vigilante 8's music plays is open: its sound
  code was not read.

## Files

`build.sh` (the reader recipe), `check2.sh`, `check5.py`, `check7.sh`,
`check10.py`, `gui.sh`, `room.sh`, `package.py`, `README.template.txt`;
the modules above; `package-README.txt`, `package-INVENTORY.json`,
`package-SHA256SUMS.txt` (the archive's text files); `outputs/`.
