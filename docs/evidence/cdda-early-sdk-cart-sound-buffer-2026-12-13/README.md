<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: CART's SOUND.BIN buffer `00048B40` (13 December 2026)

For [the study](../../cdda-early-sdk-cart-sound-buffer-study.md). Host
work only: no build, no console run. This folder holds scripts,
addresses, counts, hashes and short instruction quotes. It holds no
program bytes, disc data, trace lines or saves.

## Inputs

Read only with `python3 -I` or by the model, from a scratch folder
outside the repository (`inputs.txt`, written by `inputs.py`):

| Program | File | Bytes | CRC-32 | SHA-256 |
| --- | --- | --- | --- | --- |
| CART Flag to Flag (U, MK-51007) | 1ST_READ.BIN | 1,219,876 | `FAB286DD` | `7a6ff44f0aec04b1ba302081be97642133dc45258912b302f2ee02e3bbfee881` |
| | IP.BIN | 32,768 | `DC6C30BC` | `4e999eaf502d914c7642b2ae28063857f1a506435d1428011e9bda5fe61906cd` |
| | SOUND.BIN | 1,052,600 (0x202 sectors) | `0453628B` | `90c3b3f48e9777a8960fbd3dbddaabde3e23e7dbe1e4f7ab595f06c090338d3a` |
| Super Speed Racing (HDR-0013) | 1ST_READ.BIN | 1,219,236 | `0F4FD98F` | `bd56d6a2eb30fb718da4fbda5d3811e57d62ab9fa860307966e72362564d6262` |
| | IP.BIN | 32,768 | `64885405` | `e7742aaba966233d600250de6adb7f15708d99087ceb03826fe6e1e068eea3a9` |
| | SOUND.BIN | 1,052,600 | `0453628B` | same as CART's |
| Wetrix+ (US, T8111N) | 1ST_READ.BIN | 1,475,872 | `BAF2C701` | `231ee77a342d91a5d983d41d3de2ffde768bf4c14b288344cd9c71f4c66e7173` |
| | IP.BIN | 32,768 | `BB158B0E` | `6dc3a63ee79d7a3e58be47dc1a2020eb9c21ed590b7a66aa489f710ff71490ad` |

SOUND.BIN was only measured and hashed. The model reads IP.BIN and
1ST_READ.BIN and nothing else. All runs are original-backed host runs of
the actual programs, not console runs.

The console facts come from
`../cdda-early-sdk-cart-stop-page/console-2026-12-13/pages.txt` and
`../../cdda-early-sdk-round-1-delivery.md` (round 1's CART row).

## Files

| File | What it is |
| --- | --- |
| `make_emu_sound.py` | Writes `emu_sound.c` from the F-1 study's model (`../cdda-f1-study-2026-12-11/emu.c`) by anchored text patches. Adds `EMU_HW`, `EMU_SKIP`, `EMU_LEASE` and `EMU_ALLOCLOG`; its docstring says what each does. |
| `run.sh` | Builds both models, runs check A and the nine model runs, then `summarize.py`. |
| `summarize.py` | Keeps the short lines of each run: addresses, sizes, step counts. |
| `model-runs.txt` | `summarize.py`'s output for the nine runs. |
| `units.py`, `units.txt` | The pool arithmetic: units, shortfall, largest lease, and the read-ahead slots a smaller lease leaves. |
| `inputs.py`, `inputs.txt` | Sizes, CRC-32 and SHA-256 of the inputs. |
| `quotes.txt` | 61 short instruction quotes, one group per point in the study. |
| `refs.txt` | Where CART names its pool routines, from the exit study's `refs.py`. |

## How to rerun

From the repository root, with the games in a scratch folder:

    sh docs/evidence/cdda-early-sdk-cart-sound-buffer-2026-12-13/run.sh <games> <scratch out>
    python3 -I docs/evidence/cdda-early-sdk-cart-sound-buffer-2026-12-13/units.py
    python3 -I docs/evidence/cdda-early-sdk-cart-sound-buffer-2026-12-13/inputs.py <games>/<folder> ...

`<games>` holds `455-MK-51007-CART-RACING`,
`1280-HDR-0013-SUPER-SPEED-RACING` and `1444-T8111N-WETRIXPLUS`. The raw
model outputs hold trace lines with instruction words. They stay in the
scratch folder. Built with `cc` (GCC 13.3.0), `-O2 -w`. `run.sh` takes
about 15 seconds. A fresh run on 13 December gave `model-runs.txt`
byte for byte.

## Check A

With none of the new variables set, `emu_sound` prints what `emu` prints,
for CART up to its pool initializer (20 million steps). `run.sh` prints
"check A: same output". Result: same output.

## The model's assumptions

- `EMU_HW`: five fixed hardware answers the model cannot know.
  - `A05F8000` = `17FD11DB` and `A05F8004` = `00000011`: the graphics
    chip's ID and revision. Without them, `8C101DE8` loops forever, since
    `8C362294` is set from them.
  - `A05F689C` = `0000000B`: a revision byte. If its low byte is under
    10, `8C0B3E60` jumps through `*(8C124B80)` = `8C000000`.
  - `A0710000` = `A0710004` = 0: a clock pair. `8C069820` reads it until
    two reads match.
- `EMU_SKIP`: the disc library's set-up (`8C08FF22`, Super Speed Racing
  `8C08FCA2`) returns 0 at once. The model has no drive, so
  `8C01E192`–`8C01E1A8` called it again and again; a return of 0 ends
  that loop. Wetrix+ gets a skip at
  `8C000000`, which it never enters (count 0).
- `EMU_LEASE`: at the pool initializer's first return, the model makes
  the stage's three calls in the stage's order: allocate(pool − lease −
  0x40), allocate(lease), release(the first). The stage's code itself is
  not run. Round 1's console page and the earlier record show the same
  calls and addresses for 0x47000. [console] [record]
- The request sizes are constants in the program, so these answers only
  let the model reach them.
- Runs stop 33 million steps after the pool initializer (Wetrix+: 300
  million), just after the SOUND.BIN call. Nothing later is modelled.

## Not here

- No build or console run.
- No program bytes, disc data, trace lines or saves.
- Wetrix+'s start-up demand: the model stalls in a wait loop at
  `8C134Bxx`/`8C1360FA` before its first allocation.
