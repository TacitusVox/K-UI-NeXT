<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the PenPen memory check (13 December 2026)

Step 0 of the pd 1.07 round 2 build
([spec](../../cdda-early-sdk-pd107-spec.md)), before any source change.
Host work only: no build, no console run. This folder holds scripts,
addresses, sizes, counts and hashes. It holds no program bytes, disc
data, trace lines or saves.

## The question

With the general CD music reader's 0x47000 lease, does any start-up pool
request of the three PenPen TriIcelon programs fail that succeeds with no
lease? (CART Flag to Flag passed every K-UI check, then its 0x8E0000
arena request returned 0 under the same lease:
[study](../../cdda-early-sdk-cart-sound-buffer-study.md),
[lease-starves-pool.md](../../lease-starves-pool.md).)

## The answer

**No, for every request the model reaches.** In all three programs the
model reaches eight pool requests, from the heap call through the title
screen's loads. Each returns the same address with the 0x47000 lease as
with none. After the lease and those eight requests, about 11.76 to
11.78 MB of each pool stay free (91.6% of the pool). [program] [count]

| Program | Pool (begin to end, bytes) | Requests reached | Their bytes | Largest | Free after them, no lease | Free after them, 0x47000 lease |
| --- | --- | --- | --- | --- | --- | --- |
| 868 PenPen TriIcelon (J) | `8C1FC8E0` to `8CE40020`, 0xC43740 | 8 | 790,908 | 0x982F0 | 12,067,968 | 11,777,120 |
| 869 PenPen trial version (J) | `8C1FBA40` to `8CE40020`, 0xC445E0 | 8 | 790,912 | 0x982F0 | 12,071,712 | 11,780,864 |
| 870 PenPen TriIcelon (J), syInt 1.02 | `8C1F0D40` to `8CE30020`, 0xC3F2E0 | 8 | 790,856 | 0x982F0 | 12,050,496 | 11,759,648 |

- The pool is the heap call's R4 + 32 and R5, as `landing107.json`
  gives it. [program] [record]
- The stage's three calls land as designed: the placeholder above, the
  lease at the pool's bottom (868 `8C1FC900`, 869 `8C1FBA60`, 870
  `8C1F0D60`), then the placeholder freed. [program]
- syMalloc 1.01 counts as 1.05 does in the model: 32-byte units with a
  one-unit header, allocated from the tail. The placeholder and the
  lease fill each pool exactly (`units.py` asserts it). [program] [count]
- The quarter rule passes all three (a quarter of each pool is about
  3.2 MB). [count]

The requests (`model-runs.txt`): 0x800 and 0xCC00 (the game's start-up),
0x982F0 (Ninja's set-up), 0x20 (870: 0x10), 0x1B000 (a file buffer for
`2000ItemPen.bin`), 0x48 and 0x224 (870: 0x44 and 0x204; 869: 0x228),
and 0x800 (a file buffer for `3010title.bin`). The textures and models
of the first screens load to the fixed address `8CE40000`, above the
pool, not into it. [program]

## Method

The CART study's start-up model: the F-1 study's `emu.c` with the CART
study's patches (`make_emu_sound.py`: `EMU_HW`, `EMU_SKIP`, `EMU_LEASE`,
`EMU_ALLOCLOG`). `make_emu_pd107.py` adds two opt-in options:

- `EMU_JUMP=from=to`: step past a wait for a word that only an interrupt
  changes. The model has no interrupts.
- `EMU_FS=open,read,sizes`: a stand-in for the game's file system. Open
  returns a handle record holding only the file's size from the disc's
  directory (`startup-info.json`'s inventory, through `sizes.py`); read
  returns "done" at once and loads nothing.

Without either variable, the output is the CART study's model's. Check A
compares the patched model with the F-1 model on 868 to its pool
initializer: same output.

What each run assumes [program]:
- The CART study's five fixed hardware answers (graphics chip ID and
  revision, a version byte, a clock pair).
- The file system's set-up (868 `8C097168`, 869 `8C0962C8`, 870
  `8C08B828`) returns 0 at once. The start routine retries it until 0
  and exits the game on −23.
- Three waits stepped past: the vertical-blank counter in Ninja's set-up
  (868 `8C0C38E6`, 869 `8C0C2A1A`, 870 `8C0B86EA`) and the frame loop's
  two waits (868 `8C104D3E` and `8C104DE0`; 869 and 870 at the matching
  places, `match.py`).
- File sizes come from the disc's directory; file contents are not
  loaded. A request sized by the file (`8C013422`: the file's sectors ×
  2,048) has its real size. A request sized by data inside a file would
  not.
- The stage's three calls at the heap call's return, in the stage's
  order, as the CART study makes them: allocate(R5 − 0x47000 − 0x40),
  allocate(0x47000), release(the first). The stage's own code is not
  run.

The runs end where the title screen's code first branches on data from
a file the model did not load (`braf` on a marked register: 868
`8C0A31EE`, 869 `8C0A234E`, 870 `8C0981D6`), about 37.7 million steps
in. Nothing later is modelled.

## Not established

- Requests after the title screen: the game's menus, its races and
  their loads. The model cannot go past the first data-driven branch.
  This is the "gradually" case of `lease-starves-pool.md`; the pool has
  11.7 MB of room at that point, but the game's peak is not known.
- Requests whose size comes from file data: none was reached, but the
  model would not show such a size correctly.
- Pool calls through pointers the model did not reach.
- Anything on a console.

The pd 1.07 spec (check 2b) says "the F-1 model reaches none of the
ten". On 868 the plain F-1 model reaches the pool initializer within 20
million steps (check A's run). That statement was about the live image
at the heap call beyond the mode words, which this check does not
examine.

## Files

| File | What it is |
| --- | --- |
| `make_emu_pd107.py` | Writes `emu_pd107.c` from the F-1 model with the CART study's patches and `EMU_JUMP`, `EMU_FS` |
| `run.sh` | Builds the models, runs check A and the six runs, then `summarize.py` |
| `summarize.py` | Keeps the short lines of each run: the pool call, the stage's calls, the allocator entries, the files opened, the end |
| `model-runs.txt` | `summarize.py`'s output for the six runs |
| `units.py`, `units.txt` | The pool arithmetic |
| `sizes.py` | Names and sizes from the extraction record's directory inventory |
| `match.py` | Finds 868's model addresses in 869 and 870 by their instruction bytes (prints addresses only) |
| `inputs.py`, `inputs.txt` | Sizes, CRC-32 and SHA-256 of the inputs |

## Inputs

Read in place with `python3 -I` or by the model, from a scratch folder
outside the repository. Program SHA-256 values match
`docs/evidence/cd-audio-corpus-2026-11-20/games.json`.

| Program | 1ST_READ.BIN bytes | CRC-32 | SHA-256 |
| --- | --- | --- | --- |
| 868-T17001M-PENPEN-TRIICELON | 2,017,440 | `3684CC07` | `83615450d30863834a17ae96aafb5cbe712f50cd2e9203fb43511c03230cf967` |
| 869-6107102-PENPEN-TRIAL-VERSION | 2,013,696 | `40DA2A27` | `068bfb0cefb2823d791476c15816d9ce19018870b35b695a2e65009f183740a8` |
| 870-T17001M-PENPEN-TRIICELON | 1,969,424 | `DA92B511` | `43c545460da57af0d1f9117baceedfc553b10c1121927ebae5280c4a4cc2ef8b` |

IP.BIN and `startup-info.json` are in `inputs.txt`. All runs are
original-backed host runs of the actual programs, not console runs.

## How to rerun

From the repository root:

    sh docs/evidence/cdda-early-sdk-pd107-penpen-memory-2026-12-13/run.sh <games> <scratch out>
    python3 -I docs/evidence/cdda-early-sdk-pd107-penpen-memory-2026-12-13/units.py

Built with `cc` (GCC 13.3.0), `-O2 -w`. `run.sh` takes about 7 seconds.
A second run gave `model-runs.txt` byte for byte.
