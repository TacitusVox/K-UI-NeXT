<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: step 0 of the pd 1.07 round 3 build (13 December 2026)

The deeper memory check of [the round 3 spec](../../cdda-early-sdk-pd107-round-3-spec.md)
(section 5, step 0), before commit 1. Host work only: no build, no
console run. This folder holds scripts, addresses, sizes, counts and
hashes. It holds no program bytes, disc data, trace lines or saves.

## The question

With the CD music reader's 0x47000 lease at the bottom of the pool, does
any pool request of Incoming (583), Puyo Puyo 4 (940, 941), Seventh Cross
(1107) or Tetris 4D (1315) fail, or move, that does not without the
lease? (The spec's stop rule; [lease-starves-pool.md](../../lease-starves-pool.md).)
And does any of them touch the pool's last 32-byte unit, past RAM?

## The answer

**No request fails or moves, in any of the five, for every request the
model reaches.** In each program the game's allocator entries are the
same with the lease as without it, one by one: kind, size or pointer,
caller and returned address. No request returns 0 in any run. The stop
rule does not fire. [program] [count]

| Program | Pool (begin to end, bytes) | The game's requests | Distinct requests | Largest | Files opened | Free with the lease after the last entry | Lowest free with the lease |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 583 Incoming (J) | `8CAF7D60` to `8D000020`, 0x5082C0 | 21 | 19 | 0x30D400 | 19 | 1,730,432 | 306,656 |
| 940 Puyo Puyo 4 (J, 6107109) | `8C3041C0` to `8D000020`, 0xCFBE60 | 3,502 | 12 | 0x401000 | 4 | 5,088,512 | 3,517,248 |
| 941 Puyo Puyo 4 (J, HDR-0014) | `8C397EE0` to `8D000020`, 0xC68140 | 1,470 | 13 | 0x493F60 | 5 | 7,655,968 | 6,219,936 |
| 1107 Seventh Cross (J) | `8C7C77E0` to `8D000020`, 0x838840 | 7 | 7 | 0x284B70 | 151 | 5,575,232 | 4,450,848 |
| 1315 Tetris 4D (J) | `8C1E2DE0` to `8D000020`, 0xE1D240 | 22 | 22 | 0x520960 | 3 | 6,665,248 | 4,684,224 |

- "The game's requests" counts allocate calls after the heap call; the
  repeated ones are Ninja's set-up block, freed and taken again at the
  same address each scene (940: 0x3D0A60 ×3,491; 941: 0x493F60 ×1,458).
  Each program's list is in `model-runs.txt`. [program] [count]
- Free bytes count 1.01's 32-byte units with a one-unit header. "Lowest"
  is the least free at any entry with the lease; it is also the distance
  from the lease's end to the lowest block header the game was given.
  [count]
- The stage's three calls land as designed in all five: the placeholder
  above, the lease at the pool's bottom (583 `8CAF7D80`, 940 `8C3041E0`,
  941 `8C397F00`, 1107 `8C7C7800`, 1315 `8C1E2E00`), then the placeholder
  freed. [program]
- **Incoming has the least room.** At its lowest (step 96,969,926, just
  after `FX.MLT`'s 0x15C801 buffer) 306,656 bytes stay free with the
  lease, about one more lease (0x47000 + 32 = 290,848 bytes). The spec's
  1.75 MB was after its first three requests; this run reaches 21. No
  request failed. Its later requests, past where the run ends, are not
  known. [count]

### The top unit

`EMU_TOPWATCH` counts reads and writes at physical `0D000000` to
`0D00001F` (the pool's last unit, which the model maps onto RAM again)
and at `0C000000` to `0C00001F`.

- 940, 941, 1107, 1315: none, in either run. [program] [count]
- 583 Incoming: 32 byte reads of `0D000000` to `0D00001F` from
  `8C04F42C`, steps 130,757,317 to 130,757,534 without the lease
  (130,757,481 to 130,757,698 with it); no write; nothing at
  `0C000000` to `0C00001F`. Both runs the same. [program] [count]
  The code at `8C04F424` to `8C04F430` walks a text pointer forward until
  it meets a line feed (10). The model loads no file contents, so the
  text it walks is not the file's and has no line feed; the walk runs on
  to the end of RAM. On the console the file's text ends it earlier
  [inference]. By the spec, a top-unit access is the game's own, on a
  plain boot too: recorded, and step 0 goes on.

### Where each run ends

Every run stops at the step limit, 1.5 billion steps. [program]
- 583 Incoming: after opening its text files (`levels.txt` to
  `langlocal.txt`, step 99,565,869) it stays in its text parser's error
  path. The parser reads the model's empty file contents.
- 940 and 941 Puyo Puyo 4: they open the logo and title files
  (`segalogo.cnx`, `title_cpl.cnx`; 941 `msg_win.cnx`, `fontdraw.cnx`,
  `mode_kan.cnx`) and then cycle scenes, freeing and taking Ninja's
  set-up block.
- 1107 Seventh Cross: after `ND026_01.*` it opens `Change_1.pvr` 147
  times; its texture loader's loop is driven by file data the model does
  not load.
- 1315 Tetris 4D: it opens `sfd.PVR` and reaches its main task loop
  (about step 48.8 million). Its later requests are Ninja's top block
  again (0x4324E0, which also ends at `8D000020`) and three small ones.
- No run shows a title screen: the model has no video output to show
  one. Each run passes its first branch on file data, with the data the
  model gives (none); requests sized by data inside a file may differ on
  the console from what the model reaches. Requests sized by a file's
  length have their real size (the disc's directory). [inference]

## Method

The spec's model (`evidence/cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py`
over the PenPen memory check's `make_emu_pd107.py`, the CART study's
`make_emu_sound.py` and the F-1 study's `emu.c`). `make_emu_r3s.py` adds,
for this step:
- `EMU_FS`'s directory table holds 4,096 names (Incoming's disc has
  1,252 files, Seventh Cross's 2,772).
- `EMU_SKIP` takes 8 addresses.
- The allocator log keeps 65,536 entries; `step0.py` fails if it was
  full.
- `EMU_FSFLAG`: the handle record's open-flag offset (+0x4C in the Puyo
  Puyo 4 pressings' file system).

Check A runs the spec's 940 run with both models: same output.

What each run assumes [program], all in `run.sh` with their addresses:
- The CART study's five fixed hardware answers.
- The waits that only an interrupt or the video counter ends are
  stepped past (`EMU_JUMP`): Ninja's vertical-blank counter, the frame
  loop's two waits and the frame counter.
- The file system's set-up and its synchronous read return 0, and its
  status call returns 1 ("complete"); open and the asynchronous read are
  the `EMU_FS` stand-in: open gives the file's size from the disc's
  directory, read loads nothing.
- Incoming: the routine that runs from the uncached area is skipped, as
  in the spec's runs. Seventh Cross: its timed wait at `8C063D60` (a
  timer the model does not run) returns 0.
- "lease": the stage's three calls at the heap call's return, as the
  stage makes them: allocate(R5 − 0x47000 − 0x40), allocate(0x47000),
  release(the first).

## Not established

- Requests past where each run ends, and any request sized by data
  inside a file. [not established]
- What the console holds at `8C000000` to `8C00001F`, and whether any
  game writes its top unit later. [not established]
- No console run. The console round follows the build.

## Files

- `run.sh`: builds the two models and makes check A and the ten runs
  (read the originals in place; raw outputs go to a scratch folder
  outside the repository).
- `make_emu_r3s.py`: writes this step's model.
- `step0.py`: writes `model-runs.txt` from the raw outputs.
- `model-runs.txt`: the result.
- Inputs: the five programs' IP.BIN and 1ST_READ.BIN, the same files as
  the spec's `evidence/cdda-early-sdk-pd107-round-3-spec/inputs.txt`
  (sizes, CRC-32 and full SHA-256), rechecked by its `inputs.py` for
  this step: identical output. Original-backed host model; not a
  Dreamcast execution.
