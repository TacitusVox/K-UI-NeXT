<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the CD music reader for Rogue Spear (Europe), the build (host only)

For [section 6 of the study](../../cdda-rogue-spear-study.md). Nothing here ran on a console. The owner's programs are
private: read in place, with no program bytes, listings or disc data here.

- **Reader:** `retail-native-cdda-r-1a35e65b2b25.kui`, on the card `KUI/apps/games/retail-native-cdda-r.kui`.
  376,448 bytes, payload 376,384, CRC-32 `D6B6A094`. SHA-256
  `3b1b9f0d4d4d0104ef98924713272f9abaaaa6a36c1bd45c54d2cf21cd3be050`. Built by `build.sh r DIR`; the same bytes twice, in
  new folders.
- **K-UI:** none was built. One K-UI is to come from the merge of this and other fixes.
- **Reader commits:** `ab98b7e4` its fixed place; `7e340665` the borrowed call gets its address back; `d36e8346` the heap
  starts above the reader, and the changes are carried over the game's restart; `bdf35225` sound port 62; `1a35e65b` the
  recipe, the reader's label.
- **K-UI commits:** `e1f8e6a8` the place in the launch check, and the reader's file; `d7936948` the direct start and the
  disc's row. `d9bcce6e` changes one test only.

| Check (study 6.5) | Result file | What ran | Answer |
|---|---|---|---|
| 1, 12 (part) | - | not here | They need the merged K-UI |
| 2 | `readers.txt` | the four recipes' own `build.sh` on this tree | Everyday `1897440c59f4`, round B1 `9b45e89e94cc`, Yamazaki `091554d03891` and Cleopatra Fortune `2109d2a0ef78`: the delivered bytes. The other accepted readers were not rebuilt here |
| 3 | `readers.txt` | reader r against its recipe without `TOY_ROGUE_SPEAR=1` | Both low readers and the read-ahead part: the same bytes. The stage grows by 756 bytes. The worker keeps its size; one function differs, the one with the check of the literal |
| 4 | `tests.txt` | the tests named there | The three tables take this program and refuse the others. K-UI's launch check refuses `RELEASE.BIN` without the route, and with it is ready at `8C3D9500` |
| 5 | `installer.txt` | `record.sh`, then `installer.py` on `RELEASE.BIN` | The linked stage, worker and low reader ran in an interpreter, from the arming of the call to the game's next instruction. The borrowed word holds `8C2F90A4`. 52 words differ from the file: exactly the 52 the carry list names |
| 6 | `relaunch.txt` | `relaunch.py` on that memory | Two relaunches in a row: no word lost, none added, the same values, the reader's memory untouched. The worker's own check of its 15 words passes each time |
| 7 | `broken.txt`, `relaunch.txt` | `broken.sh`; each of the list's ten entries taken out | Each is caught (below) |
| 8 | `record.txt` | `record.sh`; `tests/test_native_b1_arena_route.py --rogue-spear` | K-UI makes the record and replays the same 688 bytes. The stage's own code replays it too |
| 9, the files | `trial-route.jsonl` | `trial_routes.py` with the packaged files | The disc takes `1a35e65b2b25`. A wrong or missing file is refused with its text and nothing is started. The rows of the readers b1, pd202, y and s keep their files |
| 9, the 426 programs | - | not here | For the merged tree |
| 10 | `map-wire.txt` | `map_wire.sh` | 212 and 224 slots encode, decode and read back; 225 is refused |
| 11 | `room.txt` | `../cdda-cleopatra-build/stage_stack.py` | The stage ends at `8CED8948`. 1,088 bytes are free under the worker's stack, as without the switch. No function's stack grows |
| 12 | `vga.txt`, `shared-game-launch.txt` | `make test-game-vga`, `tools/check_native_test_vga.py`, `make test-shared-game-launch` | Pass |

Result files are in `results/`. `SHA256SUMS` covers every other file in this folder.

**Check 7, what each break gives:**

| Broken | Caught by |
|---|---|
| The put-back left out of the stage | `installer.py`: `8C212BAC` differs and is not in the list |
| The put-back's write does not reach memory | the stage stops with page 9 and `5E` |
| The worker still looks for the hook in the literal | the worker's own check refuses, on `8C212BAC` |
| The put-back left out, and the game makes its call again | the low reader draws its stop page |
| A list entry missing | the words are lost, seen by the comparison. For the six entries of the reader's own hooks the worker's check refuses too; it does not know the four entries of the memory row |

`tests/test_native_rogue_spear.py` refuses a carry routine that does not fit its 160 bytes. It has 132.

## The same reader with a 60 Hz picture (2 January 2027)

`recipes/r60` is `r` with `TOY_ROGUE_SPEAR_TV60=1` ([why](../../wince-pal-60hz.md)). On an NTSC console with a TV cable the
game starts its display in mode `30`, not `72`: 60 Hz, all 480 lines. Two more entries in the carry list keep that over the
restart before a mission. Reader: `retail-native-cdda-r60-1cf6b6b6d4f2.kui`, 376,572 bytes. **Parked until after 3.0**: K-UI
checks reader R's build, size and CRC-32, so it needs a K-UI with the new numbers. Nothing ran on a console.

| What ran | Result file | Answer |
|---|---|---|
| Both recipes; the tests on them | `tv60-build.txt` | With the switch off the reader is the one of the tree before it, byte for byte |
| `installer.py --tv60` | `tv60-installer.txt` | 58 words differ from the file: exactly the 58 that the list names |
| `relaunch.py` on that memory | `tv60-relaunch.txt` | Two restarts in a row: no word lost, the picture's two among them. Without its entry each is lost |
| The same without `--tv60` (a VGA cable, or a PAL console) | - | The two words stay the program's own, over both restarts |

`GINXFER.BIN` is an authored stand-in here (`stand_in_xfer.py`): no disc's file was at hand. Reader `r` gives the recorded
result with it.

## What the study did not say

- **The switch reaches the read-ahead part's objects too.** The worker's compiler flags are also that part's. The macro is
  not used there, and its bytes are the same.
- **`GUI_ROGUE_SPEAR` follows `GUI_B1_ARENA`.** The place is a row of round B1's table, so K-UI cannot keep it without
  that table.
- **With `GUI_ROGUE_SPEAR=0` the disc has no reader of its own.** Its row and its direct start go together. The old reader
  D's descriptor is gone either way, as the study asks.

## Limits

- **Checks 5 and 6:** an interpreter of SH-4 code without caches, interrupts, drive or sound. `installer.py` says what it
  leaves out: the game's hardware start-up is one return, and the last step of the installer (timeline, serial route and
  read-ahead start) is skipped, because it writes the reader's own memory and two words of the vector table. The record
  comes from K-UI's code compiled for the host. The table's scan of the whole program is replaced by its answer, which
  `tests/test_vmu_native_heap_b1_arena.c` checks on the same program.
- **Check 6:** `GINXFER.BIN` is two other discs' file, 8,436 bytes, CRC-32 `688C64ED`. This disc's own was not supplied.
  Each run ends at one instruction of that file the interpreter does not know, after the copy.
- **Check 9:** the programs are authored ones of each row's size and CRC-32. The run that reaches staging replaces the
  row's two pins and the SDK's answer. The real program's record is check 8's.
- **Check 11:** `tools/check_vmu_native_stage_stack.py` refuses both builds with the same message, so it proves nothing
  about either.
- **Check 12:** the whole K-UI was not linked. The three objects that take the switch compile with it on and off.

## Not established

Anything on a console: the direct start, the picture, the music, the restart before a mission, memory in a large mission.
The study's section 7 and its console run have the list. The independent read has not been done.
