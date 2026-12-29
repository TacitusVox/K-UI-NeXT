<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Mortal Kombat Gold (Europe): CD music

27 December 2026 (UTC). The owner sent the European disc's files to finish the CD music work. The US discs: [their accepted build](../cdda-mk-gold-channels/README.md), [the study](../../cdda-mk-gold-study.md).
Tags: [program] read in the disc's own program, [count] a run on a PC, [console].

**Run on the console on 27 December and accepted: [it plays with music, no gap](#the-console-round-27-december-2026).** Product `T9701D` V1.006, `1ST_READ.BIN` 6,327,873 bytes, CRC-32 `5E5E3C93`. The program is the owner's and is not in this repository.

## It is US V1.006, moved a little

Every routine that the US change touches lies at the same address with the same code [program]. The sound library lies `4C0` higher and the game's data `5E0` higher. The sound driver file is the US one, byte for byte.

| | US V1.006 | Europe |
|---|---|---|
| Sound files one sector at a time: 33 halfwords at `8C061064` | | the same |
| The library's writer for sound memory, at `8C06116C` | `8C1746DA` | `8C174B9A` |
| Sounds off channels 62 and 63: `8C0606D4`, `8C060858` | `8840` to `883E` | the same |
| The start-up flag before the way out | `8C21F03C` | `8C21F61C` |
| Highest memory the game uses | `8CCAAD80` | `8CCAB380` |
| The reader's place | `8CDB9000`-`8CE00000` | the same; 1,079 KB below it stay unused |

## Source

| Commit | What |
|---|---|
| `02582414` | The rows, under a switch of their own (`TOY_MK_EUROPE`), so that the accepted file for the US discs keeps its bytes |
| `174f6ed7` | The recipe; the reader's build ID |
| `fbd97259` | K-UI's route and the reviewed launch record |
| `9c5b7a5da889` | The reader-inputs record; K-UI's build ID |

Reader `174f6ed7ddbc`: 378,948 bytes, payload 378,884, CRC-32 `29715CA2`, `KUI/apps/games/retail-native-cdda-mke.kui`. **K-UI `9c5b7a5da889`: 4,119,836 bytes, 1,452 more** than `486945561b22`; about 1.5 KB of it is the launch record.

## Checks on a PC

- **The changed loading routine beside the untouched one**, on this disc's own program: 45 reads give the same bytes, 32 of them into sound memory; 8 failing reads give 0 as before ([run](results/rows.txt), `mk_rows.py`).
- **The channels:** 1,300 calls to the game's own play routines, three ways. Before the change 34 sounds are on the music's two channels, after it none ([run](results/channels.txt), `channels.py`).
- **The memory:** the game's fixed blocks and the movie player's own size function ([run](results/memory.txt), `memory.py`).
- **K-UI's launch check on the real program:** refused without the route; ready with it, from the reviewed record, at the first and the next launch ([route](results/route.txt), [record](results/records.txt)). Both US programs
  keep their answers, and their two records come out unchanged when made again.
- **The reader's own replay** on the memory the start-up leaves: the place, the call and 60 protected spans outside it ([bind](results/bind.txt)).
- **The linked reader** holds the three rows, its low part none; exit and layout rule tests in all 25 build states, memory-fit, TV, VGA, native-witness, refusal-text, arena and game-stack tests ([lines](results/tests.txt)).
- **Every disc with a reader of its own takes the file it took before** ([lines](results/trial-routes.txt)); only this disc's line is new.
- **Every other reader keeps its bytes:** 51 CD music and stand-alone readers ([list](results/other-readers.txt)) and the [24 Windows CE readers](results/windows-ce.txt). The two lines that say DIFFERENT are the first recipe of each Guilty Gear X disc, which
  its fix replaced.
- `check_gui_lines.py --commit 9c5b7a5da889` ([K-UI](results/kui.txt)).

## The console round, 27 December 2026

The owner: "Europe MK Gold works". K-UI `9c5b7a5da889`, reader `174f6ed7ddbc`, module CRC-32 `29715CA2`, by `launch-timing.txt`; the
[report](console-2026-12-27/STREAM-slot-079-mk-gold-europe.txt) [console]:

| | |
|---|---:|
| Music | 201.2 s, 25 plays |
| Times the music buffer ran dry | 0 |
| Channels taken, keys dropped | 0, 0 |
| Blocks read again | 30 (0.15 a second) |
| Card streams with a spare timer / without | 132 / 0 |
| From the launch to the reader's start | 13.2 s, 9.9 s of it K-UI reading and checking the 6.3 MB program |

## Not done

- No second reader of the change: the values were found by laying the program beside the accepted one.
- What the US discs leave open is open here: the game's sound library closes all 64 channels around movies, so a short break in the music there can remain.
- Picture mode: the game's own; no 50 or 60 Hz row was made or looked for.

`package.py OUT KUI_RUNTIME` makes the ZIP: [its README](package-README.txt), [inventory](package-INVENTORY.json), [sums](package-SHA256SUMS.txt).
