<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: fix S1, the stage's zero-tail check in the extent scope's cached scope (the build)

The build checks of [cdda-s1-zero-tail-cache-spec.md](../../cdda-s1-zero-tail-cache-spec.md),
14 and 15 December 2026 (CST). Delivery record:
[cdda-s1-zero-tail-cache-delivery.md](../../cdda-s1-zero-tail-cache-delivery.md).
Nothing here was run on a console. The independent read was not run here
(the brief left it to the coordinator).

No game bytes are kept here. The owner's 426 programs were read in place
by compiled tools and `python3 -I` scripts kept outside their folder.
K-UI's record files and the stage check's inputs stayed in scratch
folders and were deleted. The outputs hold ids, results, record digests,
addresses, log lines and module hashes only. Scratch paths in the logs
are replaced by `<worktree>`, `<scratch>`, `<corpus>` and `<checkout>`.

## The base and step 0 (`outputs/step0.txt`)

- A reader-only round against K-UI `24e67e824a4c`. The base reader is
  A1's `75805fbde542` (`b284a4a3…361443dd`, payload CRC32 `F3DC12C1`).
  S1 is built beside round 2b and tested on its own; nothing is stacked
  on round 2b (the coordinator's brief overrides the spec's note that S1
  waits for it).
- The branch `s1-build` starts at `04cab01c`. Remote Main `12bda8fa` was
  merged first (`01d86798`); the `config/distribution.json` conflict
  took the merge's `--print-reader-inputs` digest `dd7f3196…4cdd`.
- `check_gui_lines.py --installed-has 40a75f06` passes, before the build
  (`outputs/check10-gui-lines-before.log`) and again before packaging
  (`outputs/check10-gui-lines-before-packaging.log`).
- A1's recipe (`cdda-disc-check-a1/build.sh new 75805fbde542`) at the
  merged tree gives `b284a4a3…361443dd` (`outputs/step0-build.log`).
- The spec's `recipes.sh` at the merged tree gives output byte-identical
  to the spec's `outputs/recipes.txt` (11,289 bytes, `83df2498…0fb0`).
  No stop rule fired.

## The commits

- `84b6a23b` S1: the scope entry `kui_vmu_native_cached_zero_tail`
  (`native_proof_cache_scope.inc`, a copy of the extent scope with the
  zero-tail proof literal, 3.2), the call in `native_zero_tail_select()`
  (`vmu_native_passive_stage.inc`, 3.3), the recipe flag
  `TOY_ZERO_TAIL_CACHED` (3.4), with host tests
  (`tools/check_vmu_native_cache_gateway.py`,
  `tests/test_native_zero_tail_scope.py`, a witness statement).
- `7da1cf88` the reader-inputs record (`config/distribution.json`,
  `96063407…50e8`). No source change.

The reader's label is commit 1's, `84b6a23bde6c`. It was built in the
round's worktree detached at commit 1 (`outputs/build-commit1.log`) and
again at commit 2 to the same bytes (`outputs/build-commit2.log`).

The reader: 376,392 bytes, SHA-256
`cd62a1706476f4d00b1b4a0eeea7f31491a69ec5c8e991b6bdbb25889219affc`,
payload 376,328 bytes, CRC32 `CB34BB0A`, entry word `0xFF8003FF`, lease
`0x47000`.

## Checks (spec section 7)

| Check | Result | Output |
|---|---|---|
| 1 Switch off | PASS: A1's recipe without the flag, label `75805fbde542`, gives `b284a4a3…361443dd` at commits 1 and 2; the new reader is `cd62a170…affc` at both | `check1-switch-off.txt` |
| 2 Preprocessing, switch off | PASS: 2,172 units of the installed recipes' dry runs and K-UI; 2,145 equal, 0 different, 22 open a changed file (all equal). 27 fail alike in both trees for want of generated headers; the 2 of them that include a changed file (`retail_stage.S` for the Smash swirl and VC2 children) were rerun with their generated header and are equal; the other 25 include no changed file | `check2-commit2.txt`, `check2-vc2.txt` |
| 3 Host cases | PASS: the zero-tail scope and the extent scope each 6,144 instruction-model cases and 20 mutation rejections; the select calls the scope with no proof literal outside it; the base ELF has no marker and calls the proof. The proof's host tests in the zero-tail and disc-check states, rc 0. The witness test passes the new statement and stops at its known statement (`layout.count`, as at the base) | `check3-*` |
| 4 The linked answers, unchanged | PASS: `same_proof_s1.py` SAME PROOF (632 bytes, 0 differ); `linked_read_s1.py`: the select equals the base's apart from its call literal and 4 relocated words (+160) | `check4-*` |
| 5 K-UI's answers with the actual file | PASS: 426 rows, 0 differ from A1's; READY 195. Production admission of the packaged reader (`test_games_native_cdda_route.py`, 140 cases, CD music `84b6a23bde6c`, CART `be05b52800ec`): PASS | `check5-*` |
| 6 The stage's answers at both ends | PASS: 195 records, the same records and answers at `8CED8188` and `8CED8228`; the `8CED8188` rows equal A1's; `zt_baseline.py` gives the spec's 6 zero-tail records | `check6-*` |
| 7 Other modules keep their bytes | PASS: between `3b6a3017` and commit 2 the installed CD music reader `2169b7ca8619`, the installed and Test 84 duals and the physical root are equal; 24 Windows CE recipes, 0 differ; the CART lease reader rebuilt = `be05b52800ec`'s packaged bytes (`7806f089…97f5`) | `check7-readers.txt` |
| 8 VGA | PASS: `check_native_test_vga.py` on the new reader; `make test-game-vga` | `check8-*` |
| 9 Room | Within 3.7's stop rule: stage +160 bytes (spec estimate 140 to 144, stop 192); end `8CED8188` → `8CED8228`, 163,288 bytes below `8CF00000`; worker equal with the label replaced, auxiliary byte-identical, front page 2,236 unchanged, low reader equal with the label replaced, low hook byte-identical; file 376,232 → 376,392 | `check9-room.txt` |
| 10 gui-lines | PASS twice | `check10-*` |

### Notes on the checks

- The stage grew 160 bytes, not 140 to 144. `sh-elf-nm -S` shows one
  new text symbol (the 140-byte scope) and no other size change; the
  other 20 bytes are padding before the next 32-byte-aligned input
  section. `.rodata` and `.bss` moved by the same 160.
- `linked_read_s1.py` finds both scope copies: the extent scope at
  `8CE241C0` (proof `8CE0D5E8`) and the zero-tail scope at `8CE2424C`
  (proof `8CE0D370`). The zero-tail proof: 277 instructions, 16 stores
  through r15, a 60-byte frame, 2 calls. The scope's 0x909 window holds
  only these.
- `test_toy_test_switches` fails identically at the merged base and
  with S1 (the same file list): a known failure, not this change.
- Not rerun: `make test-shared-game-launch` as a whole, and the base's
  other known failures. The step named the spec's checks only.
- The scope test models the CCR writes and the purge; it does not model
  SR or MMUCR.

## Package

`package.py` (A1's, with this round's README and the CONTROL reader)
wrote the archive and `package-README.txt`, `package-INVENTORY.json`,
`package-SHA256SUMS.txt` (`outputs/package.txt`). The delivered module is
kept here as `retail-native-cdda-84b6a23bde6c.kui`. Extract-and-verify:
`outputs/package-verify.txt` (5 files, all hashes OK, both modules verify,
no other file).

## Deviations from the spec

- Main `12bda8fa` was merged before step 0: an extra merge commit.
- The `#error` for the switch without `KUI_NATIVE_ZERO_TAIL` sits just
  before the `#if KUI_NATIVE_ZERO_TAIL` block, not inside it, where it
  could never fire.
- The spec's `same_proof.py` and `linked_read.py` assume one scope copy
  and a select that calls the proof; `same_proof_s1.py` and
  `linked_read_s1.py` handle two copies and compare the select with the
  base's.
- The CE compare ran one recipe at a time with each build folder deleted
  after its digest (`check7_ce.py`): the shared disk was nearly full.
- Commits 1 and 2 were built in one worktree, detached at commit 1 and
  then at commit 2, not in two fresh worktrees (disk room). The
  admission and `make test-game-vga` ran in the worktree at commit 2,
  not in a K-UI worktree at `24e67e82`.
- The archive is named as the brief says (`s1cache`, DDMONYYYY-HHMM).

## Scripts

`build.sh` (new LABEL / off), `check2.sh`, `check2-vc2.sh`,
`check3-proof.sh`, `same_proof_s1.py`, `linked_read_s1.py`,
`check5-kui.sh`, `check6.sh`, `check7.sh`, `check7_ce.py`, `room.sh`,
`package.py`, `README.template.txt`.
