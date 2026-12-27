<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Looney Tunes Space Race and Razor Freestyle Scooter (US): CD music

27 December 2026. Two US discs that [the count of 183 missed](../../cdda-what-is-left.md). Their European versions play with fixes of their own; the owner asked for both US games and sent the files.
**Console-run on 27 December 2026 and accepted by the owner ([result](#the-console-round-27-december-2026)).** The files are the owner's and are not in this repository:

| Disc | File | Bytes | CRC-32 | SHA-256 |
|---|---|---:|---|---|
| Looney Tunes Space Race, `T15116N` V1.000 | `1ST_READ.BIN`, a launcher | 108,344 | `645925A3` | `b1948018c9df00e05816278f49a34480bb38e54c0da85354bf094bbe8090fbc7` |
| | `SPACERACE.BIN`, the game | 2,225,388 | `D530F1A4` | `c2d6f81fd816f621eccada7a99a8b3a3f78c4f41087620faeda9545ddbc42465` |
| Razor Freestyle Scooter, `T40219N` V1.000 | `1ST_READ.BIN` | 849,824 | `E3BBD1F1` | `b93aa97ddd23016fa8b9b9d59e14792e10f38ffa36747e86b381abac4aabec9c` |

Tags: [program] read in the disc's own program, [count] a run on a PC, [console], [inference].

## What was wrong, and the change

**Looney Tunes Space Race.** The launcher is the European disc's, byte for byte; the game program is its own [count].

- **K-UI starts `SPACERACE.BIN` itself**, as on the European disc. The launcher would load it over the reader. Its film does not play with CD music On.
- **The game asks for all its memory but 30 KiB in one piece** [program], more than is free beside the reader's block. The change is [the European one](../../cdda-looney-tunes-l1-spec.md): one value, at `8C078DD4`
  here, which one instruction reads (`8C078D66`). The game asks for 290,880 bytes less, 2% of its heap.

The disc's own start-up, run on a PC ([run](results/model.txt), `model.sh`) [count]:

| Run | The request | Where the start-up gets to |
|---|---|---|
| No reader | 14,382,720 bytes, given | the display and controller set-up |
| The reader's block, the program as it is | **refused** | stays in its heap set-up |
| The reader's block and the change | 14,091,840 bytes, given | the display and controller set-up, at the same steps |

**Razor Freestyle Scooter.** Its program is Freestyle Scooter (Europe)'s, byte for byte [count]. That game cleared memory the reader uses, and plays with two instructions taken out [console]. The same two edits here
(`8C0A476C`, `8C0AA350`).

**One new file for both.** The accepted European files keep their bytes.

## Source

| Commit | What |
|---|---|
| `a6f24569` | The reader: Razor's two edits, behind `TOY_LOW_KEEP_RAZOR_US` |
| `96cce8ff` | K-UI: Looney Tunes starts at its own game program |
| `29c857ca` | The reader: Looney Tunes' smaller request, behind `TOY_SPACE_RACE_US_FIT` |
| `81bc89e6` | The recipe; the reader's build ID. The everyday reader with `TOY_GD_STOP_PAGE=1` and the two discs' rows |
| `cb75b747` | K-UI: the two discs take that reader |
| `1b633907` | The reader-inputs record; K-UI's build ID |
| `d83cdcda` | A test: this disc may share Freestyle Scooter (Europe)'s program |

`retail-native-cdda-us.kui`: build `81bc89e6b7a3`, 376,688 bytes, payload 376,624, CRC-32 `691F415E`. **K-UI `1b6339077629`: 4,121,872 bytes, 284 more** than `9c99ac4544a2`.

## Checks on a PC

- **K-UI's whole launch check on the real programs:** ready, at the first launch and at the second. Looney Tunes' record is not kept, so every start takes equally long ([route](results/route.jsonl)).
- **The reader's own start checks** pass on those records ([lines](results/stage-check.txt)).
- **The reader's code for both rows, on the discs' own files:** each disc finds its own row, exactly two halfwords change, and a program with one other byte finds none ([lines](results/rows.txt)).
- **What stays beside the game** is the reader without the rows, byte for byte but for the build ID ([tests](results/tests.txt)).
- **Every other disc takes the file it took before** ([lines](results/trial-routes.txt)).
- **Every other reader keeps its bytes** ([list](results/other-readers.txt)), the [24 Windows CE readers](results/windows-ce.txt) too. Three lines say DIFFERENT: files replaced before this round.
- `check_gui_lines.py --commit 1b6339077629` ([K-UI](results/kui.txt)).

The exit-rule tests were not run: this round changes none of the files they compile. `checks.sh` and `model.sh` read the owner's files in place.

## Where it can fail

- **Looney Tunes: a race that needs the 2%** would freeze with no page. The European disc raced for 99 s with the same cut [console].
- **Looney Tunes: the model stops at the controller set-up.** What the US program does after it was not compared with the European one.
- **Razor:** nothing known; the same program played in Europe's disc [console]. The US disc's own files were not compared with that disc's.
- No second reader of the change.

`package.py OUT KUI_RUNTIME` makes the ZIP, `KUI-CD-Music-Looney-Tunes-and-Razor-US-27DEC2026-1409-CST-1b6339077629.zip`, 12,310,300 bytes, SHA-256
`597976ccb7b07f54af46d78f37d95121e73fd57a597bc490c543214617afc034`: [its README](package-README.txt), [inventory](package-INVENTORY.json), [sums](package-SHA256SUMS.txt).

## The console round, 27 December 2026

The owner: "Okay both of those games work." Both ran on K-UI `1b6339077629` and reader `81bc89e6b7a3` [console]:

| Disc | Music played | Music restarts | Music ran dry | K-UI's own time |
|---|---|---:|---:|---:|
| Razor Freestyle Scooter ([slot 092](console-2026-12-27/STREAM-slot-092-razor.txt)) | about 90 s, one play, one pause and resume | 0 | 0 | 4.8 s |
| Looney Tunes Space Race ([slot 093](console-2026-12-27/STREAM-slot-093-looney-tunes.txt)) | about 87 s, one play | 0 | 0 | 9.3 s |
