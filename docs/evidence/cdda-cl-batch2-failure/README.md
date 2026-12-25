# C-L batch 2 failure: host evidence

Host checks only, 19 December 2026. No console run. No game bytes are
stored here. The programs were read in place with `python3 -I`. See
[../../cdda-cl-batch2-failure.md](../../cdda-cl-batch2-failure.md).

Trees: K-UI `0bc8f83d42a4` (batch 2) and `91be66b004e8` (batch 1),
each as a detached worktree. Reader files: the batch 2 ZIP's
`retail-native-cdda-c/j/l.kui` and batch 1's `d` to `i` files.
Make log: the K-UI build's own `make.log` (production switches per object).

## Scripts

| File | What it does |
| --- | --- |
| `trial_route.py` | Builds the real Games launcher (`games_retail.c` through `tests/test_games_native_cdda_route.c`) with the switches the K-UI build gave `games_retail.o`. For each trial row it makes an authored disc: an invented program of the row's size and CRC-32, and IP.BIN product, version and region patched in. CD music On, New (X), Virtual VMU Off. The real reader file sits at its card path. Run A: production table. Run B: the row's SHA-256 pin replaced by the authored program's, SDK check answered "ready". Run C: another kit's file at the path. |
| `b2diag_route.c` | The harness unit for `trial_route.py`. Wraps the SDK check builder so run B can answer "ready". |
| `trial-override.patch` | The scratch-tree hook run B uses (`B2DIAG_TRIAL_OVERRIDE`). Not for production. |
| `make_real_route.py`, `real_route.sh` | Step 0's SDK check route with the real reader payload as the package, step 0's switch set. |
| `real_route_prod.sh` | The same, with each source compiled with its own production switches from the make log. |
| `ppcmp.sh` | Preprocesses and compiles each SDK check source under step 0's switches and under production's, for comparison. |

Environment: `B2_CORPUS` is the owner's unpacked 20 November corpus.
`REPO_TREE` is this repository. Nothing in the scripts names a host path.

## Outputs

| File | What it shows |
| --- | --- |
| `table-vs-corpus.txt` | All 14 trial rows: size, CRC-32 and full SHA-256 match the corpus program. [count] |
| `trial-route.jsonl` | Runs A, B and C for all 14 rows on K-UI `0bc8f83d42a4`. A stops at the SHA-256 pin. B prepares and stages each kit. C refuses with "C-L trial reader mismatch". [count] |
| `trial-route-defines.txt` | The production switches used for `games_retail.c`. |
| `logs/` | The launcher's log for runs A and B, kits C, J, L and F. The disc title in the log is the fixture's. |
| `sdk-check/*.jsonl` | The SDK check per program. `C/J/L/D/F/G/H/I.jsonl`: production switches, real kit payload. `step0-switches-*.jsonl`: step 0's switches. `std.jsonl`: the standard CD music reader on `0bc8f83d42a4`. `std-91be66b0.jsonl`: the standard reader on `91be66b004e8`. |
| `sdk-check-summary.txt` | One line per program and run. Every kit target is READY with both switch sets and the same record. On `91be66b004e8` the five batch 2 programs are UNSUPPORTED. [count] |
| `switch-compare.txt` | Compiled code, step 0 switches against production switches, per source. [count] |
| `report-files.txt` | The three report files received on 19 December: hash, ID line, and whether each equals a packaged blank. [count] |

## Limits

- The authored disc names its program `1ST_READ.BIN`. Airforce Delta
  and Deadly Skies boot `0.000`. The real disc layout was not used.
- Run B's "ready" is a harness answer. The SDK check on the real
  programs is a separate run (`sdk-check/`). The two were joined by
  argument, not in one process.
- Nothing here runs a reader's stage. That is console-only.
