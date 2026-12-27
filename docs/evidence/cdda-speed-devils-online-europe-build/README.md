<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Speed Devils Online (Europe): CD music

27 December 2026 (UTC). The owner: "Build Speed Devils". Before it: [the study](../../cdda-speed-devils-online-study.md), [the US disc's build](../cdda-speed-devils-online-build/README.md).
**Run on the owner's console the same day: accepted ([result](#the-console-round-27-december-2026)).** Product `T17713D 50` V1.003. Its files are the owner's and are not in this repository:

| File | Bytes | CRC-32 | SHA-256 |
|---|---:|---|---|
| `1ST_READ.BIN`, the launcher, the US disc's byte for byte | 506,932 | `EF2949E8` | `6c71116a39ce475d3082f05191fb7aaf454e1ac9afff6b18a2d31e48ce4cfbfb` |
| `SDO.BIN`, the game | 1,524,332 | `50B0DEFC` | `c4c8dfec6e89fc4ec4a368e91bfac2a4a2009f634754a38e73c1d53003e31d7a` |
| `IP.BIN` | 32,768 | `E37FD8CD` | `b5aae88d64015880b9d91d333cca9625aa8360dae63383c4af6fc4858d3f0fc9` |

Tags: [program] read in the disc's own program, [count] a run on a PC, [console], [inference].

## What was wrong, and the two changes

1. **The launcher copies the game over the reader** ([study, 3 and 4](../../cdda-speed-devils-online-study.md)). K-UI now starts `SDO.BIN` itself, as on the US disc: one row. The controllers' start-up is the US program's (layout rule D19), so that rule needed nothing.
   With CD music On the launcher's two films do not play.
2. **One menu picture has no room beside the reader.** Of all pictures in the disc's 44 picture files, one is not packed: `LOGO2`, 512 × 256, 262,144 bytes, in the menus' file ([list](results/pictures.txt)) [count].
   That fits the US disc's stop at its start screen, a refused disc read, on 26 December [console; the cause is an inference]. The game makes a block of 8 MB for its races at boot. The reader now makes it 128 KiB smaller: one value,
   the literal at `8C063F1C`, which one instruction reads (`8C063E56`) [program].

The game's own memory library, run on a PC with the program's own start-up requests beside the reader's block ([run](results/allocator-run.txt)) [count]:

| Race block | Small blocks | Room for the picture |
|---|---:|---|
| 8,388,608, as on the disc | 33,500 / 50,048 | **85,921 / 102,817 bytes short** |
| 8,257,536, as built | 33,500 / 50,048 | fits, 45,118 / 28,221 bytes left |

The two figures for small blocks are the study's (6): its allowance, and the most seen in Speed Devils (US). A cut of 98,304 bytes was tried first. It left 12,350 bytes, or missed by 4,515.
The six biggest sound tables a race could load missed by at most 24,800 bytes in the study; this cut covers that too.

**No 60 Hz row.** On a US console with a television cable the program starts at 60 Hz (`8C0BBF54` on), and its one switch between 50 and 60 Hz is behind its own question, which only a PAL console gets (`8C063B4C`) [program].
**The sound driver** is the file POD SpeedZone (US) plays with [record: study].

## Source

| Commit | What |
|---|---|
| `2293a6ef` | K-UI: the direct start's row |
| `8c9ed3eb` | The reader: the smaller race block, behind `TOY_SDO_FIT` |
| `3e028b33` | The recipe; the reader's build ID. The everyday reader's, with this row and the page for a refused disc request |
| `2dad4ab4` | K-UI: this disc takes that reader |
| `fdcf8065` | The reader-inputs record; K-UI's build ID |

`retail-native-cdda-sdo.kui`: build `3e028b33f6ed`, 376,560 bytes, payload 376,496, CRC-32 `D0E1389D`. **K-UI `fdcf8065eec0`: 4,121,452 bytes, 260 more** than `f66f592f2d16`.

## Checks on a PC

- **K-UI's whole launch check on the real program:** ready, at the first launch and at the second. As for the US disc, its record is not kept, so every start takes equally long ([route](results/route.jsonl)).
- **The reader's own start checks** pass on that record ([lines](results/stage-check.txt)).
- **The reader's code for the memory row, on the disc's own files:** it finds the row, changes one byte, and takes no program that differs ([lines](results/memory-row.txt)).
- **What stays beside the game** is byte for byte the reader without the row ([tests](results/tests.txt)).
- **Every other disc takes the file it took before** ([lines](results/trial-routes.txt)).
- **Every other reader keeps its bytes** ([list](results/other-readers.txt)), the [24 Windows CE readers](results/windows-ce.txt) too. Three lines say DIFFERENT: files replaced before this round.
- `check_gui_lines.py --commit fdcf8065eec0` ([K-UI](results/kui.txt)).

The exit-rule tests were not run: this round changes none of the files they compile.

`checks.sh` and `pictures.py` read the owner's files in place.

## The console round, 27 December 2026

The owner, on K-UI `fdcf8065eec0`: "Seems it worked, though there's semi-substantial input lag. I imagine it's not the CD music reader's fault - probably something
else we have to look into. For the purposes of this part of the project, consider it passed. I may have heard audio run dry once or twice." Then: "Could have just been
lag in the game itself causing the audio to feel like it skipped". The launch log names this file, build `3e028b33f6ed`, CRC-32 `D0E1389D`; K-UI took 8.5 s.
[Its report](console-2026-12-27/STREAM-slot-090-speed-devils-online.txt) [report]:

- 194 seconds of music up to the save, **no gap** (`UND` 0, `RST` 0). One play, no lost or refused read. What came after the save is not in it.
- **One timer let go.** The game set up its interrupt table again (`ST` `11724`: reason 7, timer 1), so the reader gave its spare timer up, during the last stream it had
  begun by the save. Without it a lost byte takes up to a frame to make good, as on [the Guilty Gear X sample disc](../cdda-ggs-gap-study/README.md). A short gap after the save is
  possible and not shown.
- **The lag is not explained.** The music's own card work took 5.6% of the time, 0.93 ms a controller frame on average, 2.8 ms at the longest: about as in Vanishing Point (5.1%, 2.96 ms),
  whose lag is not explained either. No run with CD music Off compares. It is on [the shelved list](../../shelved.md).
- Which tracks were raced, and whether one was in Canada, was not said. So the smaller block is not shown to be enough for the biggest tracks.

## Where it can fail

- **A race may fill the smaller block.** How full it gets is not known: a big track's five files are 6,948,238 bytes and each car adds 331 to 462 KB. The game then shows a line of its own about memory. That is why the first race is not in Canada, whose tracks are the biggest.
- **The count of small blocks** comes from Speed Devils (US), not from this game.
- **The launcher does small things that are skipped** (the study's nine points, 9): nothing found that the game misses [program].
- **The disc's internet part** was not looked at.
- **The US disc** has the direct start but not the smaller block, so it is expected to stop at the same picture. Its `SDO.BIN` is not on hand now, and it is outside the 183.
- No second reader of the change, and no run of the game on the PC beside the reader.

`package.py OUT KUI_RUNTIME` makes the ZIP, `KUI-CD-Music-Speed-Devils-Online-Europe-27DEC2026-1257-CST-fdcf8065eec0.zip`, 12,309,530 bytes, SHA-256
`b475e00936560efdcbf8f183edb02e35e1404df52703129ddbc61a66948b8300`: [its README](package-README.txt), [inventory](package-INVENTORY.json), [sums](package-SHA256SUMS.txt).
