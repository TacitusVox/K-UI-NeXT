<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the CD music reader delivers a game's disc read into sound memory (the build)

The build checks of [cdda-sound-memory-read-spec.md](../../cdda-sound-memory-read-spec.md),
15 December 2026 (CST). Delivery record:
[cdda-sound-memory-read-delivery.md](../../cdda-sound-memory-read-delivery.md).
Nothing here was run on a console. The independent read was not run here
(the coordinator starts it separately).

No game bytes are kept here. The owner's programs were read in place from
the unpacked CD-audio bundle of 20 November (a scratch folder on disk) by
compiled harnesses and `python3 -I` scripts kept outside its folder. The
outputs hold ids, results, record digests, addresses, log lines and module
hashes only. Scratch paths in the logs are replaced by `<worktree>`,
`<scratch>`, `<corpus>`, `<reader tree>` and `<K-UI … tree>`.

## The base and step 0 (`outputs/step0.txt`)

- A reader round on round 2b's reader `9d30e9155a1e` (`ed8915b1…d03c`,
  payload CRC32 `AA7728D9`, stage end `8CED8588`), with round 2b's K-UI
  `fdec3387be2a`, as the spec writes it.
- The branch `snd-build` starts at the spec's commit `2dd753c0`. Remote
  Main `12bda8fa` is already contained; no merge.
- `check_gui_lines.py --installed-has 9d30e915` fails before the build
  and again before packaging: the installed K-UI `5e555cf70a86` (S5's)
  lacks `9d30e9155a1e` (`outputs/check10-*.log`). `9d30e915` is an
  ancestor of `fdec3387`; the archive brings that K-UI.
- Round 2b's recipe (`cdda-f1-later-round-2b/build.sh new 9d30e9155a1e`)
  at `2dd753c0` gives `ed8915b1…d03c` (`outputs/step0-build.log`).
- Two compiled `KUI_RETAIL_MAP_VALIDATE` callers of `guest()`: the
  REQUEST's destination and GETSCD's buffer. No stream code is compiled
  (`KUI_RETAIL_CE` is not set). `ops.map` is written by the resident's
  init and the manifest copy only, before the stage's bind. `execute()`
  returns before its own `guest(…, 1)` under `KUI_RETAIL_GD_ASYNC`. The
  sound map's stop reaches the page's R8 and R9 cells. No stop rule fired.

## The commits

- `75d195c7` the sound-memory read, under `KUI_NATIVE_GD_SOUND_READ`
  (recipe flag `TOY_GD_SOUND_READ`): `guest()`'s non-RAM VALIDATE branch
  to the map (4.1 a), the start rebase (b), `write_out`'s source argument
  (c) (`retail_gd.c`, `retail_async.c`); the worker's sound map
  (`native_gd_sound.c`, `native_gd_sound.h`) (4.2); the descriptor KSM1 in
  the trace table and the stage's bind (`vmu_native_trace_hooks.S`,
  `vmu_native_passive_stage.inc`) (4.3); the trades T1 and T2 (4.6); the
  recipe flag, a generated `gd_sound_symbols.h` (`tools/gd_sound_symbols.py`)
  and three test targets (`Makefile.vmu-native-toy-suite`); tests
  `tests/test_native_gd_sound.c`, `tests/test_native_gd_sound_mutations.py`,
  `tests/test_native_gd_sound_linked.py`.
- `0c299fc3` the reader-inputs record (`config/distribution.json`,
  `7f0ec459…5d78` → `c364f4a7…5e13`). No source change.

The reader's label is commit 1's, `75d195c74fd5`, built from a clean
folder at commit 1 (`build.sh new 75d195c74fd5`, `outputs/build-commit1.log`):
378,152 bytes, SHA-256
`b8578e68812111521636742608a9cf2b69bd1e77fd4e96fc8509c7076d0b7ddf`,
payload 378,088 bytes, CRC32 `1ED8FEB3`, entry word `0xFFC003FF`
(unchanged), lease `0x47000`, stage end `8CED8908`. Kept here as
`retail-native-cdda-75d195c74fd5.kui`.

## Checks (spec section 7)

| Check | Result | Output |
|---|---|---|
| 1 Switch off | PASS: without `TOY_GD_SOUND_READ` the tree gives `ed8915b1…d03c` at commit 1 and at commit 2 | `check1-switch-off.txt` (`check1.sh`) |
| 2 Preprocessing, switch off | PASS: 2,410 units of the installed recipes and K-UI (the spec's `recipes.sh`, equal to its record, plus round 2b's and S5's dry runs), 0 with the new switch; 2,383 equal, 0 different, 27 fail alike in both trees (missing generated headers or sources). 102 open a changed file, all equal but one that fails alike (the Smash menu loader's `retail_async.c`), rerun with its generated header: equal, 58,381 bytes | `check2.txt`, `check2-smash.txt` |
| 3 Host cases | PASS: the new host test 1,780,062,919 assertions; 16 of 16 mutations caught; `test-retail-gd` 677,796, async 1,385, subcode 1,104, pace 1,541; `test_retail_pace.py` 75,846; the CD music output host test; the heap tests (direct 7, call 5, start 4, routine 10, restart 12 with 10 skipped, as round 2b's) | `check3.txt`, `check3-heap.txt` |
| 4 The linked pins | PASS: of 64 resident functions only `guest`, the two dispatchers and `write_out` changed; the rebase literals `00FFFFFF`→`1FFFFFFF`, `8C000000`→`80000000`; `guest`'s RAM path the same code under a register renaming; `write_out` passes the source; the map frame-free, chained to `8C005CCA` with R4..R7 unchanged; the stop stub jumps to the low failure `8C005ADC`; KSM1 at `8C10D158`, its entry relocated; the stage binds after `native_restart_bind`, before the worker call; the low stack 324 of 352 (base 316). The source half: every `ops.map` caller and writer of the recipe's units | `check4-linked-pins.json`, `check4-callers.txt` |
| 5 K-UI's answers | PASS: route E with K-UI `fdec3387be2a`'s tree and the new file: 426 rows, 0 differ from round 2b's; READY 198; Roadsters 1018 and 1019 READY with round 2b's records. Production admission of the packaged reader on the CD music route (and `be05b52800ec` on the CART route): PASS, 140 cases | `check5-*` (`check5.sh`) |
| 6 The stage at the new end | PASS: 198 records, the same records and answers at `8CED8588` and `8CED8908`; equal to round 2b's check 6 at `8CED8588` | `check6-*` (`check6.sh`) |
| 7 Other modules keep their bytes | PASS: the installed CD music reader `2169b7ca8619` (its packaged bytes), the installed dual `f8807cb16561`, the Test 84 dual and the physical root rebuild to the same bytes at `2dd753c0` and commit 2; the 24 Windows CE recipes, 0 differ; the CART lease reader rebuilt at commit 2 equals `be05b52800ec`'s packaged bytes. Within the reader: `native-ra-aux.bin`, the front page and the low hook byte-identical; `resident-legacy.bin` equal with the build label replaced | `check7-readers.txt` (`check7.sh`), `check9-room.txt` |
| 8 VGA | PASS: `check_native_test_vga.py` on the new reader (handoff, catalog, packaged boot stage); `make test-game-vga` (64 profiles) | `check8-*` |
| 9 Room | PASS: resident image end `8C007E00` (0 bytes free) after T1 and T2; T3 not taken; worker +608 (stop 640), its `.bss` end `AC10FD80`, 2,752 bytes below its stack; stage.bin +880 = worker blob +608, its relocation table +32, the stage's own +240 (stop 384); end `8CED8588` → `8CED8908` | `check9-room.txt` (`room.sh`) |
| 10 gui-lines | FAIL as expected, before the build and before packaging: the installed `5e555cf70a86` lacks `9d30e9155a1e`; the archive brings `fdec3387be2a` | `check10-*.log` |

## Packaging

`package.py` assembles the archive; `package-README.txt`,
`package-INVENTORY.json` and `package-SHA256SUMS.txt` are copies of its
text members; `outputs/package.txt` and `outputs/package-verify.txt` hold
its output and the extracted archive's verification.

## Not established here

- Any console behaviour.
- The G2 bus rules (FIFO wait, 8-word bursts, DMA-idle check) are
  modelled on the host; whether the console's sound memory takes the
  bytes as modelled is for the run.
- Check 2: 27 units fail alike in both trees and were not compared, but
  for the one that opens a changed file (rerun, equal).
- The independent read.
