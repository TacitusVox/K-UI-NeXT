<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the CD music reader for the two V-Rally discs, the build (host only)

For [section 7 of the study](../../cdda-v-rally-study.md): Test Drive V-Rally (US) and V-Rally 2 Expert Edition (Europe).
Nothing here ran on a console. The owner's programs are private: read in place, with no program bytes, listings or disc
data here.

- **Reader:** `retail-native-cdda-vr-597176e37754.kui`, on the card `KUI/apps/games/retail-native-cdda-vr.kui`.
  376,144 bytes, payload 376,080, CRC-32 `070BA6AB`. SHA-256
  `b7d90f4c61ade3da608f708fa4dea8e30579c7e59af5bea87dca266c8ed5311f`. Built by `build.sh vr DIR`; the same bytes twice,
  in new folders.
- **K-UI:** none was built. One K-UI is to come from the merge of this and other fixes.
- **Reader commits:** `2e96eba1` the two places, their memory rows and the stop page; `16041db0` sound channels 62 and 63;
  `597176e3` the recipe, the reader's label.
- **K-UI commit:** `14e5327b` the places in the launch check, the reader's file, the two discs' rows and the route.
  `4d64fce8` changes one test only.

| Check (study 7.5) | Result file | What ran | Answer |
|---|---|---|---|
| 1 | - | not here | It needs the merged K-UI |
| 2 | `readers.txt` | three recipes' own `build.sh` on this tree | Round B1 `9b45e89e94cc` and everyday `1897440c59f4`: the delivered bytes. Reader r `1a35e65b2b25`: the bytes of [its build](../cdda-rogue-spear-build/README.md). The other accepted readers and the 24 Windows CE recipes were not built here |
| 3 | `readers.txt` | reader vr against round B1's recipe, same label | Only the start-up part differs, by 452 bytes. Both small readers, the resident part and the read-ahead part: the same bytes |
| 4 | `tests.txt` | the tests named there | The table takes the two programs with this switch and refuses them without it. Each memory row is found on its own disc alone, whole, and the programs that then run have the study's CRC-32s, `05060CBC` and `2E87C2B4`. The stop page comes for a missing row, another game's row, a changed halfword and another size. K-UI and the start-up part each replay both records, with 60 protected areas outside the place |
| 5 | `study-scripts.txt` | `rows.py`, `fit_row.c`, `records.sh`, `model.sh` of the study | The stored outputs again |
| 6, the files | `trial-route.jsonl` | `trial_routes.py` with the packaged files | Both discs take `597176e37754`. A wrong or missing file is refused with its text and nothing is started. The rows of the readers r, b1, pd202, y and s keep their files |
| 6, the 426 programs | - | not here | For the merged tree |
| 7 | `room.txt` | `../cdda-cleopatra-build/stage_stack.py` | The start-up part ends at `8CED8128`, 1,081,048 bytes below its limit. 1,856 bytes are free under the worker's stack, as without the switch. No function's stack grows |
| 8 | `vga.txt`, `tests.txt`, `shared-game-launch.txt` | `make test-game-vga`, `tools/check_native_test_vga.py`, `tests/test_games_native_witness.py`, `make test-shared-game-launch` | Pass. `stage_distribution.py --verify-gui` needs the K-UI |

Result files are in `results/`. `SHA256SUMS` covers every other file in this folder.

## What differs from the study's patch

- The patch was made at `691b5806`. On this tree some pieces are placed by hand: round B1's table test now has a list of
  rows for each reader, and Rogue Spear's rows stand beside these.
- **The route has its own block and line in the log:** "CD music: this program takes the V-Rally reader". The patch shared
  round B1's.
- **`tests/test_stage_memory_fit.py`** wanted only the search and the hand-over to read which row was found. The new stop
  reads it too, so an option can now name one more function.
- **`records.sh`** no longer links as stored: the Virtual-On study's tool lists K-UI's files, and Cleopatra Fortune's work
  added one. The rerun used a scratch copy with that file added.

## Limits

- **Check 5:** `model.sh` runs the game's start-up only, without the reader, as the study says.
- **Check 6:** the programs are authored ones of each row's size and CRC-32. The run that reaches staging replaces the
  row's two pins and the SDK's answer. The real programs' launch check and records are in `tests.txt`.
- **Check 7:** `tools/check_vmu_native_stage_stack.py` refuses both builds with the same message, so it proves nothing
  about either.
- **Check 8:** the whole K-UI was not linked. The two objects that take the switch pass a syntax-only compile with it on
  and off.

## Not established

Anything on a console: the picture, the music, the memory card, a long race. The study's sections 7.7 and 8 have the run
and the stops. It waits until one game of round B1 has played. The independent read has not been done.
