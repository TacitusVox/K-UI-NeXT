<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Speed Devils Online (US): CD music

27 December 2026. The European disc's fix for the US one, after [the European disc was accepted](../cdda-speed-devils-online-europe-build/README.md#the-console-round-27-december-2026).
The owner sent the files for it. Before it: [the study](../../cdda-speed-devils-online-study.md), [the direct start](../cdda-speed-devils-online-build/README.md).
**Run on the owner's console the same day: accepted ([result](#the-console-round-27-december-2026)).** Product `T17718N` V1.002, one disc outside the 183. Its files are the owner's and are not in this repository:

| File | Bytes | CRC-32 | SHA-256 |
|---|---:|---|---|
| `SDO.BIN`, the game | 1,523,980 | `2520A748` | `af48ce1ff6d7c982c5d628bf7e9a81a4ac25e8e4a87001f58102fe8aa7c808d5` |

Tags: [program] read in the disc's own program, [count] a run on a PC, [console], [inference].

## What was wrong, and the change

K-UI already starts `SDO.BIN` itself on this disc. It then stopped at its start screen, a refused disc read, on 26 December [console]. The cause is taken to be the menus' one plain picture,
262,144 bytes, which has no room beside the reader [inference]: the European disc had the same shortfall and plays with this fix [console].

- **The change:** the game's race block of 8 MB is 128 KiB smaller. One value, the literal at `8C063EE0`, which one instruction reads (`8C063E1A`) [program].
- **The pictures are the European disc's by size.** The two discs hold the same 1,708 files. Seven differ in size: `SDO.BIN`, a film, a warning sound track, three car lists by one or two bytes, and one menu file by 362 bytes [count]. The pictures were not read from this disc.
- **A file of its own,** so that the accepted European file keeps its bytes.

The game's own memory library, run on a PC with the program's own start-up requests beside the reader's block ([run](results/allocator-run.txt)) [count]:

| Race block | Small blocks | Room for the picture |
|---|---:|---|
| 8,388,608, as on the disc | 33,500 / 50,048 | **85,537 / 102,434 bytes short** |
| 8,257,536, as built | 33,500 / 50,048 | fits, 45,503 / 28,608 bytes left |

## Source

| Commit | What |
|---|---|
| `99a2f02c` | The reader: the smaller race block, behind `TOY_SDO_US_FIT` |
| `46dd1d7d` | The recipe; the reader's build ID. The European file's, with this disc's row for that one's |
| `41b493c7` | K-UI: this disc takes that reader |
| `9c99ac45` | The reader-inputs record; K-UI's build ID |

`retail-native-cdda-sdu.kui`: build `46dd1d7d0211`, 376,556 bytes, payload 376,492, CRC-32 `942397EC`. **K-UI `9c99ac4544a2`: 4,121,588 bytes, 136 more** than `fdcf8065eec0`.

## Checks on a PC

- **K-UI's whole launch check on the real program:** ready, at the first launch and at the second. Its record is not kept, so every start takes equally long ([route](results/route.jsonl)).
- **The reader's own start checks** pass on that record ([lines](results/stage-check.txt)).
- **The reader's code for the memory row, on the disc's own files:** it finds the row, changes one byte, and takes no program that differs ([lines](results/memory-row.txt)).
- **What stays beside the game** is the reader without the row, byte for byte but for the build ID ([tests](results/tests.txt)).
- **Every other disc takes the file it took before** ([lines](results/trial-routes.txt)).
- **Every other reader keeps its bytes** ([list](results/other-readers.txt)), the [24 Windows CE readers](results/windows-ce.txt) too. Three lines say DIFFERENT: files replaced before this round.
- `check_gui_lines.py --commit 9c99ac4544a2` ([K-UI](results/kui.txt)).

The exit-rule tests were not run: this round changes none of the files they compile. `checks.sh` reads the owner's files in place.

## Where it can fail

- **A race may fill the smaller block,** as on the European disc, whose run did not say whether a Canada track was raced.
- **The game may take the reader's spare timer,** as the European disc did: a short gap in the music is then possible.
- **The input lag** the owner noted on the European disc is likely here too [inference]. [Its cause is not known](../../shelved.md).
- **The disc's internet part** was not looked at. No second reader of the change.

`package.py OUT KUI_RUNTIME` makes the ZIP, `KUI-CD-Music-Speed-Devils-Online-US-27DEC2026-1350-CST-9c99ac4544a2.zip`, 12,309,858 bytes, SHA-256
`26cef1f9849ec421d1a74e0fc6afdbd4b66ea3f344b6f85bc478ead1e04b5e0d`: [its README](package-README.txt), [inventory](package-INVENTORY.json), [sums](package-SHA256SUMS.txt).

## The console round, 27 December 2026

The owner, on K-UI `9c99ac4544a2`: "Speed Devils Online USA works just as the European version does. Input lag, but otherwise works". The launch log names this file,
build `46dd1d7d0211`, CRC-32 `942397EC`; K-UI took 8.4 s. [Its report](console-2026-12-27/STREAM-slot-091-speed-devils-online.txt) [report]:

- 89 seconds of music up to the save, **no gap** (`UND` 0, `RST` 0), two plays, no refused read.
- The game took the reader's spare timer, as on the European disc (`ST` `11724`). A short gap after the save is possible and not shown.
- **The lag is not explained.** The music's card work took 5.5% of the time, 0.92 ms a controller frame on average, 3.0 ms at the longest: the European disc's figures.
- Which tracks were raced was not said.
