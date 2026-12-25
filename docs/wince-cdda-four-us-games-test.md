<!-- SPDX-License-Identifier: GPL-3.0-only -->
# WinCE CD music: Rainbow Six, Quarterback Club 2000, KISS Psycho Circus and Nightmare Creatures II (25 Dec 2026)

**Status: built and checked on the host. Console: not run. Not delivered.**

Four US games, each with one thing the earlier records did not need. All four
modules use the new reader: SCI3 ([record](wince-sci3.md)) and the music by runs
([record](wince-music-runs.md)).

| Module | Game | CD music tracks | Group and sound build | What is new |
|---|---|---:|---|---|
| `ce-cdda-f9fc0db1cda9.kui` | Rainbow Six (US, T40401N) | 31 | World Party, `ARCADE_HITS_2` | very little memory, RAM end `0x8c500000` |
| `ce-cdda-3bc1b35610c9.kui` | NFL Quarterback Club 2000 (US, T-8101N) | 1 | Worms Armageddon, [its own](evidence/wince-cdda-worms-sound-build-2026-12-24.md) | the first other DirectSound build in that group |
| `ce-cdda-0fe894cfd697.kui` | KISS Psycho Circus (US, T41901N) | 29 | World Party, [`KISS_PSYCHO_CIRCUS`](evidence/wince-cdda-wwp-sound-builds-2026-12-24.md#build-kiss_psycho_circus) | a RAM end above the pool; reads into video memory |
| `ce-cdda-5908b5d30c5f.kui` | Nightmare Creatures II (US, T9504M) | 85 | World Party, `ARCADE_HITS_2` | 89 tracks: the 96-slot map, **needs a new K-UI** |

## Builds

All with `KUI_CE_SCI3=1 KUI_CE_CDDA_RUNS=1`, label `9b3b3d198afa`:

| Module | Bytes | Payload CRC | SHA-256 |
|---|---:|---|---|
| `ce-cdda-f9fc0db1cda9.kui` | 137,636 | `4F47468F` | `fcb3dc725963c5fd61aeca0fc2fd492578b4935759086fb0245907aa0e196235` |
| `ce-cdda-3bc1b35610c9.kui` | 137,908 | `9312914C` | `550493405507be6fc3137dc5e1700f43ce3e62cb3bba8a8456b1df708dd41f10` |
| `ce-cdda-0fe894cfd697.kui` | 137,708 | `5EDE2346` | `b05fc95012ab2e7565e6c8fc082405085e5722b2e0ce86960a4f80d40269cd64` |
| `ce-cdda-5908b5d30c5f.kui` | 137,652 | `D3952F79` | `9a99af92e7e6a986b4d83c42f95fcefe7a16bab63a90a3e420b4f64543bbaa31` |

KISS Psycho Circus's has both kinds of reads into video memory
([record](wince-vram-stream.md)): the stream pieces its movies need, by default
for this kernel, and ordinary reads (`KUI_CE_CDDA_VRAM_READ=1`).

## Memory

The music takes 512 KiB for its pool and about 345 KiB of the game's memory for
its sound buffer.

| Game | Free with music off | Left with music |
|---|---|---|
| Rainbow Six | never measured; Windows CE has 3,840 KiB at boot, before the game | less than 2,983 KiB for the whole game |
| Quarterback Club 2000 | 3,796 KiB at the end of [data session 1](wince-data-session-1.md) | about 2,940 KiB |
| KISS Psycho Circus | 3,688 KiB, 2.6 s after its start (the session stopped there) | about 2,700 KiB |
| Nightmare Creatures II | 5,864 KiB at the end of the session | about 5,000 KiB |

- **Rainbow Six is the game most at risk.** Its Windows CE ends at `0x8c500000`,
  and its programs map `0x8c540000` to `0x8d000000` for themselves, so the pool
  cannot go higher: it is `0x8c480000` to `0x8c500000`. The music takes 857 of
  3,840 KiB. Whether the game can spare that is not known. Expected signs if it
  cannot: a stop or missing graphics or sounds while loading, with CD music On
  only.
- **KISS Psycho Circus** gives up 128 KiB more than the others. Its Windows CE
  ends at `0x8cff0000`, but K-UI's stage has its own end and its stack above
  `0x8cfd0000`, so the pool stays at `0x8cf50000` and Windows CE does not get the
  memory above it back.

## Nightmare Creatures II's 89 tracks

The background reader's own map holds a disc's tracks and the pieces its data
files lie in on the card, 64 slots in all. This disc needs 92: 89 tracks and 3
data files. The module is built with 96 slots (`KUI_CE_CDDA_MAP_SLOTS=96`, the
generic module's size), and carries the generic module's record of it.

- **K-UI must read that record.** One that does not refuses the disc with
  "Windows CE background map has 64 slots for 89 tracks and their data extents".
  The change is in `src/apps/games_retail.c`. K-UI `bfebfd03014a` has it
  ([record](wince-main-merge-2026-12-25.md)); none has run on a console yet.
- The three data files may lie in at most 7 pieces on the card together. On an
  empty card they normally lie in 3.
- The complete map, from which the music plays, has 256 slots and needs 178.
- The larger map takes 384 bytes. With it the reader's data ends at `0x8c00d740`,
  192 bytes below its limit; with the reads into video memory as well, at
  `0x8c00d7a0`. The older reader has no room for it, so this module exists only
  with SCI3.

## Gates

- **Existing readers.** All 24 accepted Windows CE recipes, built with the label
  `cecompare000` from the same tree, match the payload digests recorded for main
  in [check 7](evidence/cdda-s1-zero-tail-cache/outputs/check7-readers.txt).
- **The modules.** The linked instruction, loader layout, call and stream checks
  pass for all four. The stream check also requires a module with the larger map
  to carry its record, and every other module to carry none.
- **K-UI admission.** `test-wince-packaged-prepare` with each module and the
  owner's kernel, raw and 2048-byte DATA: 930,581 to 942,054 checks each. The
  disc layouts are made up, with the real number of tracks: 89 for Nightmare
  Creatures II (92 of 96 slots), 35 for Rainbow Six (38 of 64) and 33 for KISS
  Psycho Circus (36 of 64); Quarterback Club 2000's module was checked on Worms
  Armageddon's layout. The same Nightmare Creatures II module without its
  map record is refused. `tests/test_games_retail.py` passes.
- **Host.** `test-wince-cdda-wwp-group` (26 kernels), `test-wince-cdda-worms-group`
  (4) and `test-wince-runtime-families` pass.
- **Not run:** the console, and the games' own executables.

## Questions for the console test

With CD music On: does each game boot and reach play, is there music at the
title and in play, are the other sounds right, and is there lag, a gap or
missing graphics against CD music Off? For KISS Psycho Circus also: do the
movies play?
