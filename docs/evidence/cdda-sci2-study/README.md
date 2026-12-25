<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the CD music study of SCI2

For [cdda-sci2-study.md](../../cdda-sci2-study.md), 18 December 2026
(CST). Host steps only: nothing here ran on a console, and no source,
recipe or reader in the repository was changed. No game program, disc
data or save is in this folder. The console reports it reads are the
owner's STREAM.TXT files already kept under `docs/evidence/`.

## How to run it again

    bash docs/evidence/cdda-sci2-study/run.sh . SCRATCH

`SCRATCH` is an empty folder outside the repository. The script writes
only there and into `outputs/`. A second run on 18 December gave the same
bytes for every output.

## The scripts

| File | What it does |
|---|---|
| `run.sh` | Every step below, in order |
| `slots.py` | One row for each saved slot of each console STREAM.TXT (73 files, 391 slots), read as `tools/toy_cdda_report.py` reads them |
| `summary.py` | Totals of those slots, by the rule after a lost byte (A: no fixed wait; B: the fixed wait with a spare timer only, from Test 101; C: the fixed wait for every audio stream, the S5 reader's rule, from `f44a296bc308`). A slot saved in two files counts once. Also the fit of re-reads against overruns, and every slot whose ring ran dry |
| `timing.py` | The study's derived figures: wire times, SCI2's slot sizes and token bound, the old stream's run-end losses, and the run-end estimate for each loud slot. Inputs are named in the script; outputs marked [estimate] rest on the assumption printed beside them |
| `s5_room.sh` | Checks the rebuilt S5 reader against the delivered bytes, then prints its free room and what its card code is made of |
| `attribute.py` | The bytes of each executable section of a linked ELF, by source file, from the DWARF line table |
| `sci2_size.sh` | SCI2's read path compiled for the SH-4 with the reader's code flags, at -Os and -O2, linked with --gc-sections behind the harness |
| `sci2_read_harness.c` | The link harness: open, card init, prepare, a streamed read, a bounded read, close. Never run |

## The outputs

| File | What it holds | Cited in the study |
|---|---|---|
| `outputs/slots.tsv` | The 391 slot rows | 1 |
| `outputs/summary.txt` | The totals by rule, the fits, the dry slots | 1, 6 |
| `outputs/timing.txt` | The derived figures and the estimates | 2, 3, 6 |
| `outputs/s5-rebuild.txt` | The rebuilt S5 reader's build, CRC32 and SHA-256 | 2 |
| `outputs/s5-room.txt` | S5's part sizes, free room and card code by file | 2 |
| `outputs/sci2-size.txt` | SCI2's sizes before and after the link, and its largest functions | 2 |

## Inputs

- The console reports: every `docs/evidence/**/STREAM*.TXT` at
  `a0f7cd0e934c` (73 files).
- The CD music reader S5: source `713ffc33dbcffd9fc99cf1db1c1c2a3f55796bfa`
  (`git archive`), built by
  `docs/evidence/cdda-s5-cached-route-bind/build.sh new 713ffc33dbcf`.
  Delivered SHA-256
  `74aeedcafe33e88598fbf294e4dd2081b4194f4d17e3ae1764236f8f4a15f369`
  ([record](../../cdda-s5-cached-route-bind-delivery.md)). The rebuild
  matches it.
- SCI2 at `a0f7cd0e934c` (git blob, then SHA-256 of the file):

| File | Blob | SHA-256 |
|---|---|---|
| `src/experimental/sci2/sh4.c` | `c35b6be5464f` | `80cbdd420e535c157daca81c8c958a4764c3fce4ad55ccf36f192e7f751fa6e9` |
| `src/experimental/sci2/card.c` | `4eb5e4ef9231` | `ba283efc97856ac76aafc11600fb76c9e90b274b425308c22430c92a8515abe7` |
| `src/experimental/sci2/reader.c` | `ebc2545db316` | `34a5c9d82df1bbf2cbb46e85e75f1a601adf0c66fb77d41451914d0b8a0439e9` |
| `src/experimental/sci2/sh4.h` | `99512d793b8a` | `03e02ec8663586ebb3e76dd081bcee676bc542d269f7b4ff930acb49ddd32f24` |
| `src/experimental/sci2/sci2.h` | `1dfcead886c0` | `991045d936bf3959c554cb947264fdf84b2abf97a05175bfa295c1ab94c211db` |
| `src/experimental/sci2/reader.h` | `a96c47ad2dfd` | `a2fb7983803eb886cb9c1c1172d1bc1a2c34486bacd06bb4e07d46f0ab9fc4af` |
| `src/loader/minic.c` | `02c2e84bb589` | `331caa10ead8e0fe84f6f9f6bb15d30ecc7c28c0fab80bf70791e5ca61b2e259` |

- The toolchain: `.deps/sh-elf`, sh-elf-gcc 15.2.0.

## Notes on the steps

- The S5 round's `build.sh` was committed after `713ffc33`, so `run.sh`
  runs this tree's copy against the archive. `tools/record_build.py` asks
  git for a commit name; outside a checkout that fails, so `run.sh` sets
  `GIT_DIR` to this repository. The name it reads goes into a scratch
  record only; the reader's bytes equal the delivered ones.
- SCI2 is compiled with the reader's code flags but without `-g`,
  `-Werror` and LTO. `-g` and `-Werror` do not change code; LTO may make
  it somewhat smaller. The sizes are of code linked behind a harness that
  is never run.
- `attribute.py` reads LTO output, where a function inlined from another
  file counts under that file.
- The estimates in `timing.py` are arithmetic on stated inputs. The
  run-end estimate assumes lost bytes spread evenly over the time the
  stream receives. Two loud slots (Godzilla Generations, Suzuki Alstare)
  have fewer re-reads than that assumption allows; they are marked `*`.
