# CD music runs: build evidence

Record: [`docs/cdda-run-build.md`](../../cdda-run-build.md). Host checks only; not run on a console.

| File | What it is |
|---|---|
| `retail-native-cdda-5feb45896865.kui`, `.txt` | the test reader (KUI_CDDA_RUN=1, C1's other arguments) and its identity lines |
| `package.py` | assembles the ZIP: `python3 docs/evidence/cdda-run-build/package.py OUTDIR 985EA4B7A8D8743C13F08928258C8EDD` from the repository root (adapted from `cdda-sci3-c1/package.py`) |
| `README.template.txt` | the owner's README before substitution |
| `package-README.txt`, `package-INVENTORY.json`, `package-SHA256SUMS.txt` | the ZIP's own three text files |
| `results/builds.txt` | SHA-256 of the parts of four builds: `d-off`, `d-run` (label 0c3dccf39d6a, at D), `final-off`, `final-run` (label 5feb45896865) |
| `results/room15.txt` | the 15 CD music recipes, switch off and on: low residents, helper and worker room, module bytes |
| `results/delivered-readers.txt` | the 15 delivered readers rebuilt at 5feb458 against `reader-builds-c3.txt` |
| `results/stage-account.txt` | every differing word of `stage.bin`, off against on |
| `results/run-host-tests.txt` | `make toy-cdda-run-host-tests` (11.1 to 11.4, 11.6) |
| `results/linked-checks.txt` | 11.5: stack bound, cached gate, page scripts |
| `results/existing-host-tests.txt` | six existing CD music host targets, switch off and on |
| `results/test-game-vga.txt` | `make test-game-vga` and the recipe's VGA check |
| `scripts/` | `c1args.sh` and `build.sh` (C1's recipe), `build15run.sh` (the spec's, with the switches path fixed), `gates.sh`, `stage_account.py`. Written for this workspace's paths (`/home/user/…`). |

The control reader is `docs/evidence/cdda-r3-merge/retail-native-cdda-78b9fec622e6.kui`, not copied here.

ZIP: `KUI-CD-Music-SCI3-Runs-22DEC2026-1149-CST-5feb45896865.zip`, 461,772 bytes, SHA-256
`b54b2c875edfd84960dd165bd7d121ad30ab373faff4aff870de399f51deaed0`. A rerun of `package.py` gives other ZIP
bytes (its timestamps), with the same member files. Checks run on the ZIP: `sha256sum -c` on its
`SHA256SUMS.txt`; `tools/runtime_package.py verify` on both readers (5feb45896865 4969CA4F; 78b9fec622e6
CBA66E0A); `tools/toy_survey.py read` on its blank `STREAM.TXT` (0 of 100 slots used).
