<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Speed Devils Online study

Run on 24 December 2026 (CST), on the host only, against the source at
`d6d839b8`. It backs [the study page](../../cdda-speed-devils-online-study.md).

The second reader ran it again on 25 December 2026 (UTC), there and on the
line as it then was (`691b5806`). Every output came out the same on both.
Part 6 of `run.sh` and the wider pool count are the second reader's.

A third read settled the points where those two differed, also on
25 December 2026 (UTC), and ran everything once more. It changed two outputs.
Part 5 of `facts.txt` now counts the blocks made at boot, as
`pool-census.txt` already did. `pool-census.txt` also shows what a race's
sound tables need, what option E gives, and how large a race's files are.

Nothing here ran on a console, nothing was built for delivery and no source
file changed. The folder holds addresses, sizes, hashes and short facts. It
holds no program bytes, no instruction listings and no disc text. The
programs are the owner's and stay private.

## Inputs

| Input | What it is |
|---|---|
| `LAUNCHER_FILES/sdo/` | The US disc's files (`T17718N` V1.002), sent by the owner on 24 December 2026, 19:38 CST. Sizes and hashes: [outputs/facts.txt](outputs/facts.txt), part 1 |
| `LAUNCHER_FILES/lt/`, `lt3/` | Looney Tunes Space Race (E): its game program and film player |
| `B2_CORPUS` | The start-up bundle of 20 November. The European disc is id 1221: its `1ST_READ.BIN`, `IP.BIN` and file list. Its `SDO.BIN` is not there. Speed Devils (US) is id 1220 |
| `KUI_LOG` | K-UI's compile lines. A dry run gives them, after `. .deps/kos/environ.sh`: `make -n -B -f Makefile.dc BUILD_ID=0 build/dc/src/apps/games_retail.o build/dc/src/core/<file>.o`, with one `<file>` for each core source the launch check links (listed in `route_paths.sh`; since 25 December 2026 also `vmu_native_discovery_pd202`) |

The reader file is the accepted one:
[`retail-native-cdda-1897440c59f4.kui`](../cdda-run-fix/retail-native-cdda-1897440c59f4.kui).

## Run it again

```
B2_CORPUS=<start-up bundle> LAUNCHER_FILES=<folder> KUI_LOG=<log> \
  bash docs/evidence/cdda-speed-devils-online-study/run.sh SCRATCH
```

It takes one to two minutes. `SCRATCH` has to be a new folder for each run.
The script copies `src`, `include` and `tests` there and applies the trial
rule to the copy. It deletes nothing: the copy, about 40 MB, stays. A second
run gave the same files, byte for byte.

## Files

| File | What it does or shows |
|---|---|
| `run.sh` | Everything below, in order |
| `facts.py` | Identities, the launcher's script described, the hand-over's addresses, the memory pool, the controller start-up, the drive watch and the clock |
| `match.py` | Compares routines with the other launchers and with three games that play |
| `rulescan.py` | Looks for the new start-up form in 448 programs |
| `census.py` | Who asks the game's memory pool for blocks, what is left beside the reader, and how big the disc's sound tables and picture files are, with Speed Devils (US) beside them. Then the sums behind the page's sections 6 and 8: a race's six sound tables, option E, and a race's files beside the block that option E cuts |
| `startup_blocks.py` | Second reader: writes the start-up model's log of pool requests in plain lines |
| `allocator_run.py` | Second reader: runs the game's own memory library on the host with those requests, alone and beside the reader's block, then asks it for pictures of four sizes |
| `refused_read.c` | Second reader: gives the reader's own disc service a read into the pool and a read to an address near 0 |
| `trial-rule.diff` | The trial layout rule, against `src/core/vmu_native_layout.c`, its header and the log line. Study only |
| `trial_record.c` | Writes the record K-UI's check builds, for the reader's own checks |
| `outputs/facts.txt`, `match.txt`, `rulescan.txt` | Their output |
| `outputs/pool-census.txt` | `census.py`'s output |
| `outputs/startup-blocks.txt`, `allocator-run.txt`, `refused-read.txt` | What the program asks its pool for at boot, the room that leaves, and which reads the reader refuses |
| `outputs/low-area.json` | The accepted [low-area sweep](../low-area-sweep-2026-12-09/) on this program |
| `outputs/stack-frames.txt` | The accepted [stack-frame count](../cdda-viva-stack-study-2026-12-19/) on this program |
| `outputs/gates-today.jsonl`, `gates-trial.jsonl` | Each of K-UI's checks on its own, without and with the trial rule |
| `outputs/route-today.jsonl`, `route-trial.jsonl` | K-UI's whole launch check with the accepted reader's file, first and repeat launch |
| `outputs/stage-check.txt` | The reader's own start checks on that record, with four controls |
| `outputs/reader-switches.txt` | Which switches the accepted reader's recipe names, and how often |

Reused as they are: `../cdda-group-e-round-3/build_gates.sh` with
`../cdda-group-e-study/ge_gates.c`, `../cdda-a1-direct-start/route_paths.sh`,
and `../cdda-f1-later-round-1-spec/stage_check.c`. On a source that has
`vmu_native_discovery_pd202.c`, `run.sh` works with copies of the first two
that also link that file. The start-up model is the emulator of the pd 1.07
rounds, built by `../cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py`.

## Limits

- The routines in the program were read by hand. `facts.py` and `census.py`
  check the addresses and numbers the page quotes, not the whole reading.
- The room beside the reader comes from the program's own requests, on the
  host. The largest plain picture inside the disc's picture files is not
  known. Which kinds of sound table a race loads was read in the program.
  Which files they are is not known.
- Option E was not built or tried. `census.py` only does its sums. The files
  it adds up for a race were picked by their names.
- The start-up model runs the program's own code for 80 million steps past
  the pool's start. One longer run, 4,000 million steps, saw no further
  request. The model reads no disc and never reaches a menu, so what is asked
  for later was read in the program, not seen.
- `refused_read.c` runs the reader's disc service alone. That the reader
  then stops the game was read in `src/loader/retail_resident.c`.
- `rulescan.py` and `match.py` compare instruction forms with addresses
  masked. A match says the code is the same kind, not that it runs.
- The trial rule was tried on this program only through the scan, and on the
  launcher and four controls through the checks. The 426-program route run
  belongs to the build.
- Not kept here: the second reader's own version of commits 1 and 2 with
  their tests. The page's section 9 names what they showed.
