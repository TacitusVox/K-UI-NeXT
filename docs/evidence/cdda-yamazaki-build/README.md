<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: CD music reader Y for Yamazaki (Japan), the build (host only)

For [section 7 of the study](../../cdda-yamazaki-study.md). Nothing here ran on a console. The owner's programs are
private: read in place, with no program bytes, opcodes, disassembly or disc data here.

- **Reader Y:** `retail-native-cdda-y-091554d03891.kui`, on the card `KUI/apps/games/retail-native-cdda-y.kui`. 375,472
  bytes, payload 375,408, CRC-32 `0FCF14DC`. Built by `build.sh y DIR`; the same bytes twice, in new folders.
- **K-UI:** `kui-runtime-805766aa1783.kui` (boot.kui and runtime.kui). 4,040,904 bytes, payload 4,040,840, CRC-32
  `78CAA5BD`.
- **Commits:** `0849b06e` the switch and the row; `091554d0` the recipe, the reader's label; `56dcaa41` K-UI's route;
  `805766aa` the reader-inputs hash, from `75c9ed3b...` to `c0267822...`.
- The readers of check 1 were rebuilt at `56dcaa41`. The K-UI is from `805766aa`, which changes the hash only.

| Check (study 7.4) | Result file | What ran | Answer |
|---|---|---|---|
| 1 | `results/accepted-runs-readers.txt`, `delivered-readers.txt`, `three-more-readers.txt` | `../cdda-run-fix/check-run-fix-readers.sh`, `../cdda-b1-build/readers15.sh`, `three_more.sh` | 30 readers rebuilt, all the same bytes: 12 with runs, 15 without, round B1's, the everyday stand-alone `8ba142e721b5`, Deep Fighter's `f6419bb24044` |
| 1, Windows CE | `results/wince-inputs.txt` | `wince_inputs.py`: make's files, makefiles and each compile line's `-M` list, 24 recipes | None reads a changed file. Nothing was rebuilt |
| 2 | `results/y-vs-long-map.txt` | File comparison with the long map alone, same label | The five resident parts are equal. Only the stage differs, and the entry that holds it |
| 3 | `results/row.txt` | `../cdda-odd-yamazaki/fit_row.c`, `tests/test_game_memory_fit.py`, `tests/test_stage_memory_fit.py` | One byte changes. The nine rows on their nine real programs: each takes its own only |
| 4 | `results/model.txt` | `../cdda-odd-yamazaki/model.sh` | The same text as the study's: four blocks, none 0 |
| 5 | `results/routes-426.txt` | `routes_all.sh` on base `d6d839b8` and on the K-UI, `routes_compare_y.py` | 426 programs on the standard reader and 25 disc rows on their own readers: only Yamazaki's line differs, by its reader file |
| 6 | `results/trial-route.jsonl` | `trial_routes.py` with the packaged files | Yamazaki takes Y; a wrong or missing file is refused with its text and nothing is started. Rogue Spear takes D |
| 7 | `results/map-wire.txt` | `map_wire.sh` | 99 + 107 pieces (206 slots) and 224 slots encode, decode and read back; 225 is refused. The standard reader refuses both |
| 8 | `results/vga.txt`, `stage-size-stack.txt` | `make test-game-vga`, `tools/check_native_test_vga.py`, `stage_stack.py` | VGA passes. Sizes as in the study. Every stage function's frame equals the long map's |
| 9 | `results/check-gui-lines.txt`, `kui.txt` | See the file | Pass |
| extra | `results/deep-fighter-admission.txt`, `trial-route.jsonl` | `../cdda-b1-map-round/admission.py --gui 805766aa1783`; `trial_routes.py` | The K-UI admits `f6419bb24044`; Looney Tunes takes `5708ddc599b8`; round B1's six take `9b45e89e94cc` |

## Limits

- **Check 4** runs the program and the emulator, not the reader: the halfword is poked, as in the study. The model has
  no interrupts and no drive.
- **Check 5:** Yamazaki's launch record is the same. The key it is stored under is not, as it depends on the reader
  file, so its first launch with Y builds the record again. Star Gladiator 2 (two pressings) and Plasma Sword answer
  POOL_OVERLAP on their reader in this harness, before and after.
- **Check 6:** the programs are authored ones of each row's size and CRC-32. The run that reaches staging replaces the
  row's two pins (`../cdda-run-readers/scripts/trial-override.patch`, in a scratch tree) and the SDK's answer. The real
  program's record is check 5's. No test that `make` runs ties K-UI's Yamazaki row to this reader file; this check does.
- **Check 7:** the owner's card is known only by its count, 107 pieces. Which track has the extra pieces is not known;
  the layout is an invented one with that count. The code is reader Y's source with its stage's switches, compiled for
  the host, not the linked SH-4 code.
- **Check 8:** `tools/check_vmu_native_stage_stack.py` refuses the standard recipe and Y with the same message, so it
  proves nothing about either. The frames compared in its place are not a bound on the deepest call chain.
- **Check 9:** there is no `make verify-gui`; `tools/stage_distribution.py --verify-gui` ran, as in earlier rounds.
- The linked part of `tests/test_stage_hook_putback.py --build` holds the old SCI driver's low reader addresses and
  stops on Y and on the standard SCI3 reader alike. It is not one of the nine checks.

## The independent read

A second reader read `0849b06e`, `091554d0` and `56dcaa41` and found nothing that blocks. It confirmed for itself the
row on the owner's file, the single load of the literal, the 12,128 bytes left, that the switch reaches the stage's
objects only, both guards, the route table's values against the built file, and the map (107 and 125 pieces decode,
126 is refused).

It did not check the start-up model's run, the 426 programs, the Windows CE recipes, the K-UI's build or
`check_gui_lines.py`. Those rest on the builder's own runs.

## Not established

Anything on a console: the long map with SCI3 and runs, the picture, the dry rings, movies beside the music, and the
game's exit to the console's menu. The study's section 8 has the whole list.
