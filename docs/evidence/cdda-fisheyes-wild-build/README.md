<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Fisheyes Wild (Japan): CD music

27 December 2026 (UTC). The owner: "Build Fisheyes Wild". Before it: [the study of its group](../../cdda-b2-seven-games-study.md), [its memory map](../../cdda-b2-map-round.md#fisheyes-wild-27-december-2026).
**Run on the owner's console the same day: it plays ([result](#the-console-round-27-december-2026)).** Product `T9105M` V1.003, `1ST_READ.BIN` 1,816,900 bytes, CRC-32 `84C1BC63`. The program is the owner's and is not in this repository.
Tags: [program] read in the disc's own program, [count] a run on a PC, [console], [inference].

## It is Reel Fishing Wild's program at other addresses

The owner expected it. What the reader and K-UI ask of the program is the same [program]:

| | Fisheyes Wild (J) | Reel Fishing Wild (US), accepted |
|---|---|---|
| The call the reader borrows | `8C017086` | `8C016C7A` |
| The controllers' start-up form | rule D14 | rule D14 |
| Exits | family 2, three entries | the same |
| Stack at that call | the boot program's | the same |
| The reader's place | `8CF99000`-`8CFE0000`, the top of the game's memory | the same |
| Unwritten below the place, in the owner's map | **356 KiB** | 228 KiB |

So the disc needs no new rule: one row in the reader's list of places and one for K-UI's controller rule, by size and SHA-256. They are behind a switch of their own (`TOY_FISHEYES`, `GUI_FISHEYES`), in a reader file of its own, so that
no accepted file changes. The reader is Fire Pro Wrestling D's with the page for a refused disc request.

## Source

| Commit | What |
|---|---|
| `72e71a3b` | The two rows and the switches |
| `cd09ed62` | The recipe; the reader's build ID |
| `7149bccb` | K-UI's route |
| `f66f592f` | The reader-inputs record; K-UI's build ID |

`retail-native-cdda-few.kui`: build `cd09ed622edc`, 376,972 bytes, payload 376,908, CRC-32 `1DF6A63E`. **K-UI `f66f592f2d16`: 4,121,192 bytes, 304 more** than `38f4a2f549a3`.

## Checks on a PC

- **K-UI's launch check on the real program:** refused without the route, ready with it. The full check runs at every launch, as for Reel Fishing Wild, so a second start is no faster ([route](results/route.txt)).
- **The reader's own replay:** the place, the call and 60 protected spans outside it ([replay](results/arena-route.txt)).
- **What stays beside the game** is byte for byte the reader without the row ([tests](results/tests.txt)); one changed byte of the program gets no place.
- **Every other disc takes the file it took before** ([lines](results/trial-routes.txt)): one new line.
- **Every other reader keeps its bytes** ([list](results/other-readers.txt)), the [24 Windows CE readers](results/windows-ce.txt) too. Three lines say DIFFERENT: files replaced before this round.
- `check_gui_lines.py --commit f66f592f2d16` ([K-UI](results/kui.txt)).

The exit-rule tests ran in K-UI's own build state alone; the other 24 leave the changed lines out.

## The console round, 27 December 2026

The owner, on K-UI `f66f592f2d16`: "Fisheyes seems to work." The launch log names this file, build `cd09ed622edc`, CRC-32 `1DF6A63E`. [Its report](console-2026-12-27/STREAM-slot-089-fisheyes-wild.txt) [report]:

- 95.8 seconds of music up to the save, **no gap**. Five plays, four pauses; at the save it was playing, track 11.
- The sound driver is a MANATEE 2 of version 2.02.05, one the reader knows. That closes the open point below.
- How far the game was played was not said. The owner does not want to play it again, so no longer run is asked for.

## Where it can fail

- **The map shows one session,** and what was played in it was not said. If the game later needs the memory where the reader lives, both write there: garbled pictures or a hang, with no page.
- **The sound driver** is a MANATEE of 36,768 bytes. Other discs' drivers of that size are versions the reader knows (2.02.05, 2.02.07); this one's bytes were not seen [inference].
- **The disc has a second program,** its internet browser (`2_DP.BIN`) [disc list]. The reader does not serve it.
- No second reader of the change, and no run of the game on the PC beside the reader.

`package.py OUT KUI_RUNTIME` makes the ZIP, `KUI-CD-Music-Fisheyes-Wild-27DEC2026-1224-CST-f66f592f2d16.zip`, 12,309,343 bytes, SHA-256
`4d4c5fe63197a33eb5722c0593453e71a4934d7c9ddd102c5836fa0d0cf17f83`: [its README](package-README.txt), [inventory](package-INVENTORY.json), [sums](package-SHA256SUMS.txt).
