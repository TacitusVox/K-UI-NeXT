<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Speed Devils Online study

Run on 24 December 2026 (CST), on the host only, against the source at
`d6d839b8`. It backs [the study page](../../cdda-speed-devils-online-study.md).

Nothing here ran on a console, nothing was built for delivery and no source
file changed. The folder holds addresses, sizes, hashes and short facts. It
holds no program bytes, no instruction listings and no disc text. The
programs are the owner's and stay private.

## Inputs

| Input | What it is |
|---|---|
| `LAUNCHER_FILES/sdo/` | The US disc's files (`T17718N` V1.002), sent by the owner on 24 December 2026, 19:38 CST. Sizes and hashes: [outputs/facts.txt](outputs/facts.txt), part 1 |
| `LAUNCHER_FILES/lt/`, `lt3/` | Looney Tunes Space Race (E): its game program and film player |
| `B2_CORPUS` | The start-up bundle of 20 November. The European disc is id 1221: its `1ST_READ.BIN`, `IP.BIN` and file list. Its `SDO.BIN` is not there |
| `KUI_LOG` | K-UI's compile lines. A dry run gives them, after `. .deps/kos/environ.sh`: `make -n -B -f Makefile.dc BUILD_ID=0 build/dc/src/apps/games_retail.o build/dc/src/core/<file>.o`, with one `<file>` for each core source the launch check links (listed in `route_paths.sh`) |

The reader file is the accepted one:
[`retail-native-cdda-1897440c59f4.kui`](../cdda-run-fix/retail-native-cdda-1897440c59f4.kui).

## Run it again

```
B2_CORPUS=<start-up bundle> LAUNCHER_FILES=<folder> KUI_LOG=<log> \
  bash docs/evidence/cdda-speed-devils-online-study/run.sh SCRATCH
```

It takes about 40 seconds. It copies `src`, `include` and `tests` to
`SCRATCH`, applies the trial rule there, and removes the copy. A second run
gave the same files, byte for byte.

## Files

| File | What it does or shows |
|---|---|
| `run.sh` | Everything below, in order |
| `facts.py` | Identities, the launcher's script described, the hand-over's addresses, the memory pool, the controller start-up, the drive watch and the clock |
| `match.py` | Compares routines with the other launchers and with three games that play |
| `rulescan.py` | Looks for the new start-up form in 448 programs |
| `census.py` | Who asks the game's memory pool for blocks, and what is left beside the reader |
| `trial-rule.diff` | The trial layout rule, against `src/core/vmu_native_layout.c`, its header and the log line. Study only |
| `trial_record.c` | Writes the record K-UI's check builds, for the reader's own checks |
| `outputs/facts.txt`, `match.txt`, `rulescan.txt` | Their output |
| `outputs/pool-census.txt` | `census.py`'s output |
| `outputs/low-area.json` | The accepted [low-area sweep](../low-area-sweep-2026-12-09/) on this program |
| `outputs/stack-frames.txt` | The accepted [stack-frame count](../cdda-viva-stack-study-2026-12-19/) on this program |
| `outputs/gates-today.jsonl`, `gates-trial.jsonl` | Each of K-UI's checks on its own, without and with the trial rule |
| `outputs/route-today.jsonl`, `route-trial.jsonl` | K-UI's whole launch check with the accepted reader's file, first and repeat launch |
| `outputs/stage-check.txt` | The reader's own start checks on that record, with four controls |
| `outputs/reader-switches.txt` | Which switches the accepted reader's recipe names, and how often |

Reused as they are: `../cdda-group-e-round-3/build_gates.sh` with
`../cdda-group-e-study/ge_gates.c`, `../cdda-a1-direct-start/route_paths.sh`,
and `../cdda-f1-later-round-1-spec/stage_check.c`.

## Limits

- The routines in the program were read by hand. `facts.py` and `census.py`
  check the addresses and numbers the page quotes, not the whole reading.
- The room beside the reader is arithmetic over the program's own requests.
  The largest picture inside the disc's texture files is not known.
- `rulescan.py` and `match.py` compare instruction forms with addresses
  masked. A match says the code is the same kind, not that it runs.
- The trial rule was tried on this program only through the scan, and on the
  launcher and four controls through the checks. The 426-program route run
  belongs to the build.
