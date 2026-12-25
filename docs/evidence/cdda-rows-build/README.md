<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the shared CD music reader "rows" for nine discs, the build (host only)

One reader file for nine discs whose fix is a small list of changes to the program, or six bytes at its end. Nothing here
ran on a console. The owner's programs are private: read in place, with no program bytes, listings or disc data here.

| Disc | Number | What the reader does for it | Study |
|---|---|---|---|
| Jet Coaster Dream 2 (Japan) | 607 | a smaller vertex table | [page](../../cdda-jet-coaster-dream-2-study.md) |
| Freestyle Scooter (Europe) | 464 | a second edit that keeps the game off the reader's low memory | [page](../../cdda-freestyle-study.md) |
| Speed Devils (US, Europe, Japan) | 1220, 1218, 1219 | more room in races, a fixed place for menu pictures; Europe stays at 60 Hz on a TV cable | [page](../../cdda-speed-devils-music-study.md) |
| Stunt GP (Europe) | 1252 | a higher pool, the send buffer moved, ports 62 and 63 left to the music | [page](../../cdda-stunt-gp-study.md) |
| Incoming (Europe, US) | 581, 582 | its last six bytes are known, so the lease does not meet the program | [page](../../cdda-large-programs-study.md) |
| Expendable (Japan) | 1098 | a smaller level block | [page](../../cdda-large-programs-study.md) |

- **Reader:** `retail-native-cdda-rows-4f931ddd3515.kui`, on the card `KUI/apps/games/retail-native-cdda-rows.kui`.
  376,892 bytes, payload 376,828, CRC-32 `B479612E`. SHA-256
  `36fca73e32b428bd747f04520f78fe7363895b3b3fe56616d06d20647f5e384a`.
- **Repeat it:** `bash build.sh rows EMPTY_DIR` from a tree with `.deps`. It is the everyday recipe with seven more switches
  (`recipes/rows`), and gave the same bytes twice, in empty folders.
- **Commits:** `5733e1e4` joins the two branches; `4f931ddd` the recipe, the reader's label; `70e77a03` K-UI's nine routes.
  No commit after `4f931ddd` touches the reader's sources.
- **K-UI:** none was built. One K-UI is to come from the merge of this and other fixes.
- **Room:** only the start-up stage grew, 367,152 to 368,636 bytes (+1,484). Its live end is `8CED8408`, below
  `8CFE0000`. The parts that stay beside the game are the everyday reader's, byte for byte.

## Checks

All on the host, from this tree, with the packaged file unless stated. Result files are in `results/`.

| What | Result file | How | Answer |
|---|---|---|---|
| Parts | `parts.txt` | both recipes built at the label `4f931ddd3515` | six parts the same bytes; only `stage.bin` differs |
| Stage | `build-tests.txt` | `tests/test_stage_{memory_fit,port_split,tv60,low_keep}.py`, `test_native_extension_word.py`, `tools/check_native_test_vga.py`, `../cdda-cleopatra-build/stage_stack.py` | pass. One stage frame differs: `native_resolution_replay`, 32 to 44 bytes |
| Lists on the real programs | `row-tests.txt` | `tests/test_game_{memory_fit,low_keep,port_split,tv60}.py`, `test_native_direct_tail.py`, `test_games_native_large_rows.py`, all options at once | every old halfword matches; each list is applied, and refused on a changed program |
| All 426 programs | `rows-on-programs.txt` | `rows_on_programs.sh` with the switches of the build log | 21 have a list or a six-byte row, 0 wrong. No program takes another's list |
| K-UI's choice of reader | `rows-on-programs.txt` | the same script; K-UI's own table and header reading | exactly these nine discs change. Jet Coaster Dream (the first) and L.O.L. keep the everyday reader |
| K-UI's launch check | `launch-check.txt` | `launch_check.sh`, whole and read in pieces, first and repeat launch | the nine are READY with this file. So are L.O.L., Jet Coaster Dream, Incoming (J) and Expendable (US, E). With the everyday reader both Incoming, Expendable (J) and Stunt GP are refused, as before |
| Records | `row-tests.txt`, `launch-check.txt` | digests | Stunt GP `2532c9e6`, Incoming `31da25b7` (E) and `f005be52` (US), L.O.L. `8b8612a0`, as the studies name them. The other six get K-UI's own record |
| What the stage does with them | `stage-proof.txt` | `stage_proof.sh`; Stunt GP's `model.sh`, `build.sh` and `stage_proof` | the same text as the studies, with this reader's stage end; "every check passed" |
| The launcher | `launcher-path.jsonl` | `trial_routes.py`: the actual launcher on a card image | each of the nine takes `4f931ddd3515`. A missing file, a wrong file and a wrong program are each refused with their text. The nine discs of readers y, s, b1 and pd202 keep theirs; Jet Coaster Dream and L.O.L. take the everyday file |
| Routes, lists and file agree | `route-test.txt` | `tests/test_games_native_rows_route.py`, in `make test-native-viva-stack` | pass; 13 deliberate mistakes all found |
| Suites | `make-tests.txt` | `make test-game-vga`, `test-native-viva-stack`, `test-shared-game-launch` | pass |

`SHA256SUMS` covers every other file in this folder.

## Limits

- **The launcher check** uses authored programs of each row's size and CRC-32. The run that reaches staging replaces the
  row's two pins and the SDK's answer, with a pool above the program for Incoming. The real programs' answers
  are `launch-check.txt`'s.
- **The stage proofs** run the reader's C code compiled for the host. The linked stage did not run. The frames are not a
  bound on the deepest call chain.
- **`tools/check_vmu_native_stage_stack.py` and `tests/test_stage_hook_putback.py --build`** refuse the everyday reader
  too, so they say nothing about this one.
- **Not run again on the joined tree:** the start-up models of the Jet Coaster Dream 2, Freestyle Scooter and Speed Devils
  pages. The lists they test are the ones linked here.
- **Not run here, for the merged tree:** the rebuild of the accepted readers and the 24 Windows CE recipes, the
  426-program launch sweep, `tests/test_stage_distribution.py` (the reader-inputs record is old), and a linked K-UI.

## Not established

Anything on a console: each game's start, its music, the picture of Jet Coaster Dream 2 and Speed Devils, a whole race or
level, saving, and leaving the game. The independent read has not been done.
