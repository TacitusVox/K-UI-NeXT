<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Stunt GP (Europe) with CD music, paper study

Scripts and outputs behind [the study](../../cdda-stunt-gp-study.md). 24 December 2026 (CST). Host work only: no reader
or K-UI was built, nothing ran on a console, and nothing here changes `src/`. The program is the owner's and private. It
is read in place. These files hold addresses, sizes, hashes, counts and answers only.

## Inputs

| Input | Size | CRC-32 | SHA-256 |
|---|---:|---|---|
| The source tree | - | - | commit `d6d839b8`; on 25 December also `691b5806` |
| `1ST_READ.BIN` | 2,290,668 | `350C57B6` | `41de18ab...8c855dfc` |
| `AUDIO64.DRV` | 20,824 | `E6E90572` | `af8f9044...59a6ba413` |
| `IP.BIN` | 32,768 | `AB3BBCE7` | `437f1fac...36a2b4a81` |
| The everyday CD music reader `1897440c59f4` | - | - | `../cdda-run-fix/retail-native-cdda-1897440c59f4.kui` |
| Six other programs, as a check | - | - | numbers 1216, 066, 473, 1230, 1231 and 891 of the owner's library |

Full hashes are in `outputs/facts.txt`. `CORPUS` below is the unpacked bundle of 20 November with `games/`. `PROGRAM` is
this disc's `1ST_READ.BIN` in it. `SCRATCH` is an empty folder outside the repository.

## Run everything again

    bash run.sh CORPUS SCRATCH OUT
    bash recipe_check.sh TREE SCRATCH

`run.sh` makes every file of `outputs/` but `recipe-check.txt`, in about two minutes. While it runs, `SCRATCH` holds
private copies of the program and of the game's memory (170 MB); it deletes them at the end. `recipe_check.sh` takes
under a minute and needs a checkout with `.deps`. On 24 December both ran again from empty folders and gave the same ten
files. On 25 December (UTC) the second reader ran both again from empty folders on this source: the same ten files. On a
copy of `691b5806` the six that depend on the source came out the same too (`model`, `record-proof`, `large-row`,
`stage-proof`, `launch-proof`, `recipe-check`). The newer source has one more file to compile,
`vmu_native_discovery_pd202.c`. `build.sh` and `launch_proof.sh` take it where it exists. `second-read.txt` is new since
then.

## Files

| File | What it answers | Rerun it alone |
|---|---|---|
| `facts.py`, `facts.txt` | The disc and its files. Where the program, its cleared memory and its pool lie. Every way into the 1,324 bytes after the cleared memory. The seven changed half-words and who uses each word. The two controller buffers. The pool and its room with the change. The port picker and the music numbers | `python3 facts.py CORPUS` |
| `disc_calls.py`, `disc-calls.txt` | Each function of the game's disc library, the drive commands in it, and who calls it | `python3 -I disc_calls.py PROGRAM` |
| `sound.py`, `sound.txt` | Each function of the game's sound library and who calls it. That no transfer to sound memory can start | `python3 -I sound.py PROGRAM` |
| `twins.py`, `twins.txt` | Which of the 103 discs heard with CD music, or copies of them, carry the same library code | `B2_CORPUS=CORPUS python3 -I twins.py ..` |
| `second_read.py`, `second-read.txt` | The second reader's questions: how deep the stack goes; what makes the game leave, with its button check run on all 32 cases; which memory requests are tested; second starts; the memory a controller transfer may use | `python3 -I -B second_read.py PROGRAM` |
| `edit.py` | The seven half-words. Writes private copies with some or all of them | used by the others |
| `model.sh`, `model_read.py`, `model.txt` | The program in an SH-4 model, from its first instruction to its first controller transfer: as it is, with the memory row, and with the reader's memory taken and junk in the unused memory | `bash model.sh CORPUS DIR` |
| `build.sh`, `record_proof.c`, `record-proof.txt` | The launch record: how it is made, that it is the original's, that it replays, the pool rules, and the reader's own check of the two buffers | through `run.sh` |
| `large-row.inc` | The record as K-UI's table wants it: addresses, sizes and hashes | `record_proof --row PROGRAM` |
| `stage_proof.c`, `stage-proof.txt` | The reader's own start-up functions on the game's memory at the pool's start | through `run.sh` |
| `launch_proof.sh`, `launch_proof.c`, `rows.c`, `boot_programs.py`, `launch-proof.txt` | K-UI's own launch check, today and with the change, on this program and the six others; the two rows on this program and on the 425 others | through `run.sh` |
| `prototype.patch` | The page's commits R1, R2 and K1 as they ran here. Not applied to the tree | `patch -p1` at `d6d839b8`, `0378d052` or `691b5806`; then delete the `.orig` files |
| `recipe_check.sh`, `recipe-check.txt` | What the new reader switch changes in make's command list, on and off, and the sixteen bytes K-UI reads in the entry program | above |
| `SHA256SUMS` | The hash of every other file here | `sha256sum -c SHA256SUMS` |

The outputs are in `outputs/`.

## What to know before trusting it

- **The reader with the rows was not built.** `launch_proof` writes the extension word into a copy of the everyday
  reader's bytes. `recipe_check.sh` shows the entry program really puts it there. Both rows together take 156 bytes,
  compiled once by the second reader, no script kept.
- **The record comes from a private copy** with the seven changes and with one more half-word: the step that takes the
  debug text off the stack is made a do-nothing. That last one is never in a game that runs. It only lets K-UI's own
  code read the controllers' call. `record_proof` then compares the record with what K-UI finds in the original.
- **The model has no drive, no picture and no controllers, and of the sound chip only a few answers.** It stops at the
  first controller transfer. Its emulator is `../cdda-f1-study-2026-12-11/emu.c` with additions made by
  `../cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py`. `model.txt` begins with the hash of the result.
- **`stage_proof` runs plain C on the host**, not the linked SH-4 code. `build.sh` compiles it with K-UI's switches.
  The second reader compiled it once with the start-up part's own, as make lists them with `TOY_STUNT_GP=1`: the same
  output, no script kept. The build repeats it with the real reader.
- **`second_read.py` follows direct calls only.** 166 calls through a register are counted, not followed. It uses
  `../cdda-viva-stack-study-2026-12-19/whole.py` and the small SH-4 interpreter in `tests/sh4_mini.py`.
- **`facts.py` checks addresses found by reading.** Its search for ways into the unused bytes covers whole words, near
  branches and loads, and far branches whose distance is in the program. A distance worked out at run time would escape
  it.
- **The room in `facts.txt`** is worked out from file sizes and the sizes the program asks for. The files' contents are
  not on hand.
- **`twins.py` compares code, not behavior.** It leaves addresses out of the comparison.
