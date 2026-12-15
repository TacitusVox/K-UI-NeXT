<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: fix S5, the heap call's route searches in a guarded cached scope (the build)

The build checks of [cdda-s5-cached-route-bind-spec.md](../../cdda-s5-cached-route-bind-spec.md),
14 December 2026 late evening CST (15 December UTC). Delivery record:
[cdda-s5-cached-route-bind-delivery.md](../../cdda-s5-cached-route-bind-delivery.md).
Nothing here was run on a console. The independent read was not run here
(the coordinator decides it).

No game bytes are kept here. The owner's programs were read in place from
the unpacked CD-audio bundle of 20 November (a scratch folder on disk) by
compiled harnesses and `python3 -I` scripts kept outside its folder. The
outputs hold ids, results, record digests, addresses, log lines and module
hashes only. Scratch paths in the logs are replaced by `<worktree>`,
`<scratch>`, `<corpus>` and `<checkout>`.

## The base and step 0 (`outputs/step0.txt`)

- A reader round on S1's accepted reader `84b6a23bde6c`
  (`cd62a170…9219affc`, payload CRC32 `CB34BB0A`), with S2's accepted K-UI
  `5e555cf70a86`, the K-UI of this round's run (the coordinator's brief: S2
  accepted 15 December; it overrides the spec's `24e67e824a4c`).
- The branch `s5-build` starts at `177618d0`. Remote Main `12bda8fa` is
  already contained (`git merge-base --is-ancestor`); no merge. No build
  input changed between the spec's `f6c87a08` and `177618d0`.
- `check_gui_lines.py --installed-has 40a75f06` passes before the build
  (`outputs/check10-gui-lines-before.log`) and again before packaging
  (`outputs/check10-gui-lines-before-packaging.log`). `40a75f06` is an
  ancestor of `5e555cf7` and of `24e67e82`.
- S1's recipe (`cdda-s1-zero-tail-cache/build.sh new 84b6a23bde6c`) at
  `177618d0` gives `cd62a170…9219affc` (`outputs/step0-build.log`).
- The S1 spec's `recipes.sh` at the tree gives output byte-identical to its
  `outputs/recipes.txt` (11,289 bytes, `83df2498…0fb0`). No stop rule fired.

## The commits

- `713ffc33` S5: the two scope entries in `native_proof_cache_scope.inc`
  (3.2), the leaf, the bind's and the wait's calls and the `COLD 40 CCR`
  line in `vmu_native_sdk_sci_route_stage.inc` (3.3, 3.6), the recipe flag
  `TOY_ROUTE_BIND_CACHED` (3.4), with host tests
  (`tests/test_native_heap_route_scope.py`, a witness statement in
  `tests/test_games_native_witness.py`).
- `f45cecf8` the reader-inputs record (`config/distribution.json`,
  `7f0ec459…5d78`). No source change.

The source is the spec's prototype (`../cdda-s5-cached-route-bind-spec/proto.patch`)
with the `#error` text worded as spec 3.2 writes it; with the prototype's
scratch label it rebuilds the prototype's bytes (`7e5ff2da…c792`).

The reader's label is commit 1's, `713ffc33dbcf`. It was built at commit 1
and again, from clean build folders, at commit 2 to the same bytes
(`outputs/build-commit1.log`, `outputs/build-commit2.log`):
377,044 bytes, SHA-256
`74aeedcafe33e88598fbf294e4dd2081b4194f4d17e3ae1764236f8f4a15f369`,
payload 376,980 bytes, CRC32 `E9CBD75C`, entry word `0xFF8003FF`, lease
`0x47000`, stage end `8CED84A8`. Kept here as
`retail-native-cdda-713ffc33dbcf.kui`.

## Checks (spec section 7)

| Check | Result | Output |
|---|---|---|
| 1 Switch off | PASS: S1's recipe without the flag, label `84b6a23bde6c`, gives `cd62a170…affc` at commits 1 and 2; the new reader is `74aeedca…f369` at both | `check1-switch-off.txt` |
| 2 Preprocessing, switch off | PASS: 2,172 units of the S1 spec's recipes' dry runs (installed recipes and K-UI); 2,145 equal, 0 different; 18 open a changed file (11 `retail_stage.S`, 5 `vmu_native_heap_probe_stage.c`, 2 `disc_vmu_stage_asm.S`), all equal. 27 fail alike in both trees for want of generated headers; the 2 of them that open a changed file (`retail_stage.S` for the Smash swirl and VC2 children) were rerun with their generated header and are equal; the other 25 include no changed file | `check2.txt`, `check2-vc2.txt` |
| 3 Host cases | PASS: `test_native_heap_route_scope.py`: both entries pinned to the standalone scope's code (272 bytes each; only halfwords 236 and 268 differ, plus 82 and 112 in the discovery entry for its 44-byte output); each 720 model cases (108 engaged), 21 of 21 mutations rejected (11 NOPs, exit CCR `0x000`, `0x800`, `0x008`, `0x908`, `0x105`, enable `0x009`, `0x901`, the leaf through P2, admitted CCR `0x100`, the purge removed); the bind alone names the discovery scope, the wait alone the finder scope, only the leaf names the discovery, only the finder scope names the finder; with `--old-elf` both markers absent and the base's direct calls present; the bind's closed depth 1,156 bytes (limit 1,172). `--recipe`: the dry run with the flag carries the define on 76 units including the stage's `vmu_native_heap_probe_stage.c` and `retail_stage.S`; without it none; the flag without `TOY_ZERO_TAIL_CACHED=1` or `TOY_LATE_ROUTE=1`, or with value 2, is refused. Existing, unchanged: zero-tail and extent scopes 6,144 cases and 20 rejections each; standalone SDK scope 648 cases, 14 + 6 rejections (on a standalone stage built at commit 2 for this check); fresh-discovery scope model 792 cases, 38 mutations and 260 byte rejections, at the base and with S5 (the whole test stops at its source pin of `vmu_native_heap.c` in both, a known failure); the late route test in the `disccheck` state, 605 checks, on the five late originals; the route's reader tests, 33,366 checks. The witness test passes the S5 statement and stops at its known `layout.count` statement (line 333; line 322 at the base) | `check3-*` |
| 4 The linked answers, unchanged | PASS: `same_code.py`: the discovery, the finder, `native_read`, SHA-256 (three functions) and the admission are SAME CODE; the wait differs only in its call literal (and 3 relocated words, `check4_wait.py`); `literals.py` gives 3.3's map | `check4-same-code.txt`, `check4-literals.txt` |
| 5 K-UI's answers with the actual file | PASS: route E with K-UI `5e555cf70a86`'s tree (`git archive 5e555cf7`, with `-DKUI_NATIVE_ZERO_TAIL_MARKS=1` as its `games_retail.o`) and the new reader: 426 rows, 0 differ from S1's `check5-route-E-s1.jsonl`; READY 195. The same with `24e67e824a4c`'s tree: the same rows byte for byte. Production admission of the packaged reader on the CD music route (and `be05b52800ec` on the CART route), in both K-UI trees: PASS, 140 cases | `check5-*` |
| 6 The stage's answers at both ends | PASS: 195 records, the same records and answers at `8CED8228` and `8CED84A8`; the `8CED8228` rows equal S1's check 6 rows | `check6-*` |
| 7 Other modules keep their bytes | PASS: between `f6c87a08` and commit 2 the installed CD music reader `2169b7ca8619` (= its packaged bytes), the installed and Test 84 duals and the physical root are equal; 24 Windows CE recipes, 0 differ; the CART lease reader rebuilt = `be05b52800ec`'s packaged bytes (`7806f089…97f5`). `f8807cb16561` is not touched | `check7-readers.txt` |
| 8 VGA | PASS: `check_native_test_vga.py` on the new reader (handoff, catalog, packaged boot stage); `make test-game-vga` | `check8-*` |
| 9 Room | Within 3.7's stop rule: stage +652 bytes (stop 768), as the prototype; end `8CED8228` → `8CED84A8`, 162,648 bytes below `8CF00000`; worker, resident-sci and resident-legacy equal with the label replaced; auxiliary byte-identical; front page 2,236 of 4,096; low hook byte-identical | `check9-room.txt` |
| 10 gui-lines | PASS twice | `check10-*` |

### Notes on the checks

- Check 5 runs K-UI's launch check from K-UI's source tree in the route
  harness; the K-UI binary itself does not run on the host. The K-UI
  bytes delivered with this round were checked separately: S2's archive's
  `KUI/boot.kui` and `KUI/runtime.kui` are identical, SHA-256
  `f1b41de7…ad9717ad`, build `5e555cf70a86`, payload CRC32 `3A558CA4`, and
  equal S2's evidence copy (`package-verify.txt`).
- Check 7's first run left out the Windows CE step (the script sourced the
  KOS environment under `set -u`); `check7.sh` was fixed and the step rerun
  on the same worktrees (`check7-readers.txt` shows both).
- The standalone SDK scope is not in the CD music reader; its unchanged
  test ran on a standalone stage built at commit 2 with a check label, then
  removed. No standalone reader is delivered.
- No existing make-run stack audit names the bind or the wait for this
  recipe (the route pins in `check_vmu_native_sdk_sci_route.py` cover other
  profiles, which check 2 shows unchanged); the bind's closed depth is
  checked in the new test instead.
- Not rerun: `make test-shared-game-launch` as a whole, and the base's
  other known failures. The step named the spec's checks only.

## Package

`package.py` (S1's, with this round's README, S2's K-UI copied byte for
byte from its delivered archive, and S1's reader as CONTROL) wrote the
archive and `package-README.txt`, `package-INVENTORY.json`,
`package-SHA256SUMS.txt` (`outputs/package.txt`). Extract-and-verify:
`outputs/package-verify.txt` (8 files, all hashes OK, the three modules
verify, `boot.kui` = `runtime.kui` = S2's archive members, no model names).

## Scripts

`build.sh` (new LABEL / off), `check2.sh`, `check2-vc2.sh`,
`check3-existing.sh`, `check4_wait.py`, `check5-kui.sh`, `check6.sh`,
`check7.sh`, `room.sh`, `package.py`, `README.template.txt`. The spec
evidence's `same_code.py` and `literals.py` were run unchanged.

## Commands, as run

`W` is the worktree at commit 2, `S` a scratch folder, `SP` the spec's
evidence folder, `E` this folder.

    REPO=$W bash $E/build.sh new 713ffc33dbcf; REPO=$W bash $E/build.sh off       # at commits 1 and 2
    bash $E/check2.sh $W <base tree 177618d0> $S/c2 $W/build/s5-new $W/build/smash-native-menu $W/build/disc-vmu
    bash $E/check2-vc2.sh $W <base tree> $S/c2
    python3 tests/test_native_heap_route_scope.py --elf build/s5-new/stage.elf --old-elf build/s5-off/stage.elf --report ...
    python3 tests/test_native_heap_route_scope.py --recipe --report ...
    python3 tests/test_native_zero_tail_scope.py --elf build/s5-new/stage.elf --report ...
    B2_CORPUS=<corpus> bash $E/check3-existing.sh $W $S/c3
    python3 tests/test_native_standalone_sdk_cache.py build/native-standalone-general/stage.elf --report ...
    python3 $SP/same_code.py <off stage.elf/.bin> <new stage.elf/.bin> <names>; python3 $SP/literals.py ...
    python3 $E/check4_wait.py <off stage.elf/.bin> <new stage.elf/.bin>
    B2_CORPUS=<corpus> EXTRA=-DKUI_NATIVE_ZERO_TAIL_MARKS=1 bash $E/check5-kui.sh <5e555cf7 tree> 5e555cf70a86 <new reader> $S/c5
    B2_CORPUS=<corpus> bash $E/check5-kui.sh <24e67e82 tree> 24e67e824a4c <new reader> $S/c5
    make test-games-native-cdda-route CDDA_READER_MODULE=<new reader> CDDA_CART_MODULE=<be05b52800ec>   # in each K-UI tree
    B2_CORPUS=<corpus> bash $E/check6.sh $W build/s5-new/retail-toy-test-105.kui 8CED84A8 $S/c6
    SCRATCH=$S/c7 bash $E/check7.sh $W
    python3 tools/check_native_test_vga.py build/s5-new; make test-game-vga
    bash $E/room.sh $W 84b6a23bde6c 713ffc33dbcf
    C1_COMMIT=... C2_COMMIT=... python3 $E/package.py <out> <stream id> 713ffc33dbcf <S2's archive>
