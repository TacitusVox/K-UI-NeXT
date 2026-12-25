<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: CD music reader M for Star Gladiator 2 and Plasma Sword, four discs, the build (host only)

For [section 7 of the study](../../cdda-nine-mb-programs-study.md). Nothing here ran on a console. The owner's programs
are private: they are read in place, and nothing of them is kept here but addresses, sizes and hashes.

- **Discs:** Star Gladiator 2 (Japan), its trial, Plasma Sword (US) and Plasma Sword (Europe).
- **Reader:** `retail-native-cdda-m-9279b5b7d51b.kui`, on the card `KUI/apps/games/retail-native-cdda-m.kui`. 376,980
  bytes, payload 376,916, CRC-32 `7FFE63D9`. SHA-256
  `3795ad9954fee1f114cc7333f791ea5eecbca4eab9faa978af9b06f19a9446ee`. Built twice by `build.sh m DIR`: the same bytes.
- **Reader commits:** `374c3a47` Plasma Sword (E)'s memory row; `0fc57d4a` its second memory start; `b712777e` the report's
  four lines; `9279b5b7` the recipe, the reader's label.
- **K-UI commits:** `edbcb7f1` the four discs take the file (K1); `2cea429f` the refusal counts every file (K2). No K-UI was
  built. The study's K3, the reader-inputs hash in `config/distribution.json`, is not made here.

## Run it again

    bash build.sh m BUILD_DIR > m.log
    B2_CORPUS=DIR bash checks.sh BUILD_DIR SCRATCH OUT
    B2_CORPUS=DIR bash launch_records.sh WORK > WORK/rows.inc   # then copy it to src/apps/games_native_large_rows.inc
    python3 -I trial_routes.py TREE MAKELOG OUT

Since the merge with the shared reader "rows", `launch_records.sh` makes all eight records of the table, this reader's four
first, and also takes that reader's file (`../cdda-rows-build/`). `results/launch-records.txt` is from before the merge and
shows this reader's four; their digests are the same in the merged table.

`DIR` is the folder that holds `games/`. `checks.sh` takes about two minutes and leaves K-UI's `make -n` log in
`SCRATCH/kui-n.log`; that is `MAKELOG`. The track map check is `../cdda-yamazaki-build/map_wire.sh MAKELOG m.log
STANDARD.log READER`, where `STANDARD.log` is the log of the everyday reader's build.

## Checks (the study's 7.4)

| Check | Result file | What ran | Answer |
|---|---|---|---|
| 1, part | - | The everyday recipe on this tree, new switches off, label `1897440c59f4` | The accepted file, byte for byte. The other accepted readers were not rebuilt here |
| 1, Windows CE | `wince-inputs.txt` | `../cdda-yamazaki-build/wince_inputs.py` against the base `6adfec95` | None of the 24 recipes reads a changed file |
| 2 | `room.txt` | The study's `room.py` | As in the study's section 5: 224 map places, extension bits 4, worker span `10D00`, stack 1,984 bytes with 288 free below it, 160,920 bytes left in the boot part |
| 3 | - | The study's `rerun.sh` | Ten times `same` |
| 3, final file | `fit-rows.txt`, `trial-rows.txt`, `freeze-rows.txt`, `launch-records.txt`, `launch-answers.txt` | `checks.sh`: the study's scripts on this tree and this file | The same lines as the study's, but for the reader's label, CRC-32 and file name. The four discs answer READY, first and repeat, at both memory limits |
| 3, second start | `second-start.txt` | `tests/test_native_heap_start.py` on the linked reader, five programs | Pass. Plasma Sword (E): four starts in a row, interrupts on and masked |
| 3, report lines | `freeze-rows-test.txt` | `tests/test_toy_freeze_rows.py` on the linked reader, four programs and an authored one | Pass, 8 cases each |
| 4 | `reader-tests.txt`, `kui-tests.txt` | The tests the study names | Pass, but for the 11 US cases of `tests/test_native_heap_restart.py`: see below |
| 6 | `trial-route.jsonl` | `trial_routes.py` with the packaged files | The four discs take `9279b5b7d51b`. The old M (`914a28b493c2`), the everyday reader and Cleopatra Fortune's at that path are refused, and so is a missing file. Each gives its text and nothing is started |
| 7 | `map-slots.txt`, `map-wire.txt` | The study's `map_slots.c`; `map_wire.sh` | The US disc needs 263 of 224 places as it lies on the owner's card, and starts with track 3 in 93 pieces or fewer. The 224-place page reads back right, in the reader's code |
| 8 | `vga.txt`, `vga-overlap.txt` | `make test-game-vga`, `tools/check_native_test_vga.py`, `vga_overlap.c` | Pass. No halfword of a row lies in a VGA patch |

Result files are in `results/`. `SHA256SUMS` covers every other file in this folder. In `map-wire.txt` the name `Y`
stands for this reader; the script was written for Yamazaki's.

## What the study did not say

- **The study's `second_start.py` cannot run on this tree.** It puts the memory row into the program itself, and the test
  it stands on now does that too. That test, with the fifth row, takes its place.
- **The four report lines** take at most 281 bytes by the study. With eight digits in every number and six addresses
  they take 293. The report has 1,012, and a line that does not fit is left out whole.
- **`tests/test_native_heap_call.py` and `test_native_heap_direct.py`** took any reader with the DIRECT32 replay for
  Cool Boarders Burrrn's. They now tell this one apart.

## Limits

- **`tests/test_native_heap_restart.py`:** the US Unreal Tournament program it was written for is not on hand; the one
  that is has another hash. Its 11 US cases fail for that reason, on the everyday reader too. The PAL cases pass.
- **Check 6** uses authored programs of each row's size and CRC-32. The run that reaches staging replaces the row's two
  checksums and the SDK's answer. The real programs are in `launch-answers.txt`.
- **`launch-answers.txt` does not run the map step.** Plasma Sword (US) says READY there. `map-slots.txt` is its answer
  for the card as it is.
- **The report's lines** were read back from a stack the test makes, in the order of each game's own interrupt entry.
  No game was stopped on a console.
- **The second start** runs in a small SH-4 model: no interrupts, no controller, no drive.

## Not done here

The rebuild of the 30 other accepted and delivered readers, the sweep of all 426 programs, the reader-inputs hash,
`tools/check_gui_lines.py` and the K-UI build. They are for the merged tree. The independent read has not been done.
