<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the pd 1.07 round 3 spec (13 December 2026)

Host work for [the round 3 spec](../../cdda-early-sdk-pd107-round-3-spec.md),
the RAM-end tolerance. No build, no source change, no console run. This
folder holds scripts, addresses, sizes, counts and hashes. It holds no
program bytes, disc data, trace lines or saves.

The five programs (Incoming 583, Puyo Puyo 4 940 and 941, Seventh Cross
1107, Tetris 4D 1315) were read in place, from the owner's CD-audio
bundle of 20 November, by host programs that take their paths as
arguments and by `python3 -I`, from scripts kept outside the game
folders. `inputs.txt` gives their sizes, CRC-32 and SHA-256.

## The questions

1. Do the five touch the 32 bytes past main RAM (`8D000000` to
   `8D00001F`), or the first 32 bytes of RAM, where the console's mirror
   puts them (`8C000000` to `8C00001F`)?
2. With the CD music reader's 0x47000 lease at the bottom of the pool,
   does any pool request the model reaches get another address, or fail,
   that succeeds without it? (As the PenPen memory check asked:
   [lease-starves-pool.md](../../lease-starves-pool.md).)
3. Does any of the five write the stage's window (`0CE00000` to
   `0CFF0000`) or the SCI reader's low resident (`0C004000` to
   `0C008000`) before its heap call?

## The answers, as far as the model reaches

1. **No access** to either 32-byte range in any of the ten runs, from
   the start of the program to where each run ends [program, count:
   `model-runs.txt`, "top unit"]. Each game's first request is carved
   from the top of the pool and its block ends at `8D000020`; the bytes
   it asked for end 32 bytes past RAM (583, 940, 941, 1315) or 16 bytes
   past (1107) [program, count: `free.txt`]. The game had not written
   them by the end of the run. Whether it does later is not known.
2. **No.** Every request each run reaches returns the same address with
   the lease as without it [program, count: `model-runs.txt`]. The
   stage's three calls land as designed: the placeholder above, the
   lease at the pool's bottom, the placeholder freed. Free bytes after
   the requests reached, with the lease: 1,753,664 (583), 5,107,136
   (940), 7,768,704 (941), 5,579,360 (1107) and 5,689,856 (1315); 290,848
   bytes (the lease and its header) fewer than without it in each
   [count: `free.txt`].
3. **No** write to either window before the heap call, and none to the
   low resident after it, in all ten runs [program, count: `free.txt`].

## The arithmetic the five share

[program, read by hand; short quotes only]
- The start-up code reads the break cell (940: `8C1449EC`) and makes
  X = ([cell] | 80000000) & ~31, then `R4 = X + 32` and
  `R5 = (([cell] & E0000000) | 0D000000) − X − 32` (940: `OR R1,R5` with
  R1 = `0D000000`, `SUB R0,R5`, `ADD #-32,R5`, and `ADD #32,R4` in the
  call's delay slot at `8C010220`). So R4 + R5 = `8D000000` in all five:
  16 MB is written into the program.
- That is a pool that ends exactly at the end of RAM for an allocator
  whose pool begins at R4. syMalloc 1.01 puts its first block header at
  R4 + 32 and keeps R5 bytes, so its pool ends at `8D000020`.
- syMalloc 1.01 keeps no end address: the end is the first block's size
  word (R5 / 32 units). It allocates from the top of a free block, and
  coalesces by comparing addresses. In the runs, no allocator step read
  or wrote at or past `8D000000`.

## Method

The PenPen memory check's model
([`make_emu_pd107.py`](../cdda-early-sdk-pd107-penpen-memory-2026-12-13/README.md):
the F-1 study's `emu.c` with the CART study's `EMU_HW`, `EMU_SKIP`,
`EMU_LEASE`, `EMU_ALLOCLOG`, and its own `EMU_JUMP`, `EMU_FS`).
`make_emu_r3.py` adds one opt-in option:

- `EMU_TOPWATCH=1`: count every read and write whose physical address is
  in `0D000000` to `0D00001F` (which the model maps onto `0C000000` to
  `0C00001F`, as the console's mirror) or in `0C000000` to `0C00001F`,
  with the first and last program counter and step of each. One line on
  stderr at the end.

Without it, the output is the PenPen check's model's. Check A compares
the two on 940 to 60 million steps with the allocator log: same output.

What each run assumes [program]:
- The CART study's five fixed hardware answers, as the PenPen check.
- 583: the call at `8C061F12` returns 0 at once (a routine that runs from
  the uncached area, which the model does not run).
- 940, 941, 1107, 1315: one wait for a word that only an interrupt
  changes is stepped past (`run.sh` names it). The model has no
  interrupts.
- No file system stand-in (`EMU_FS` is not set): no file is opened or
  read. A request sized from file data would not be reached.
- The stage's three calls at the heap call's return, in the stage's
  order: allocate(R5 − 0x47000 − 0x40), allocate(0x47000),
  release(the first). The stage's own code is not run.

Where the runs end [count: `model-runs.txt`]:
- 583: at an instruction the model does not know (`8C06052C`), at
  step 247,625,781, after three requests.
- 940: the step limit, 1.5 billion steps, after four requests.
- 941, 1107, 1315: the step limit, 3 billion steps, after 8, 2 and 12
  requests (941 also frees and takes one 0x100800 block three times).

No run reached a title screen. The deeper check is step 0 of the build
(the spec, 5).

The heap call's R4 and R5 in each run equal `landing107.json`'s call
[count: `model-runs.txt`, first line of each run]. The stack pointer at
the call is `8C00F3A0` to `8C00F3D0`, in the stage's IP window.

## Not established

- Requests after where each run ends: menus, play and their loads. The
  "gradually" case of `lease-starves-pool.md` is not answered for these
  five. Incoming has the smallest pool (5,276,352 bytes) and the least
  room after its first request (1,753,664 bytes with the lease).
- Whether any of the five writes the last 16 or 32 bytes of its top
  block, and so the first 32 bytes of RAM through the mirror. The model
  saw no such write before its runs ended.
- What the boot ROM leaves in `8C000000` to `8C00001F`, and whether a
  game relies on it.
- Requests whose size comes from file data, and pool calls through
  pointers the model did not reach.
- Anything on a console.

## Files

| File | What it is |
| --- | --- |
| `make_emu_r3.py` | Writes `emu_r3.c`: the PenPen check's model with `EMU_TOPWATCH` |
| `run.sh` | Builds the models, runs check A and the ten runs, then `summ.py` and `free.py` |
| `summ.py` | The short lines of each run: the pool call, the stage's calls, the allocator entries, the top-unit counts, the end |
| `model-runs.txt` | Check A's result and `summ.py`'s output for the ten runs |
| `free.py`, `free.txt` | The pool arithmetic: the pool's end, the top blocks, the free bytes, the window writes |
| `inputs.py`, `inputs.txt` | Sizes, CRC-32 and SHA-256 of the inputs; IP.BIN's product number, version, date and title |
| `admitted.py`, `admitted.txt` | From round 2's check 6 rows: the programs admitted today whose pool ends at `8D000000` or covers the stage's window; POD SpeedZone's pool |

The ten runs were made in the scratch folder with the commands `run.sh`
holds, run in parallel; `run.sh` writes them as one script and was
checked by a dry run (the same commands), not rerun as a whole. Check A
and `emu_r3.c`'s regeneration were rerun when this folder was written.
