# Design B1: evidence

For [the B1 delivery](../../cdda-sakatsuku-b1-delivery.md), 6 December 2026.
None of it ran on a console, apart from `console-2026-12-06/`: the owner's
video of B1 on Sakatsuku, read in `reading.txt`. The video is not kept here.

No game bytes, game code or disassembly are in this folder. The game
outputs carry only titles, addresses, sizes, digests and results. The
`.kui` files are this repository's own software.

## Scripts

| Script | What it does |
|---|---|
| `stage.sh CORPUS READER_BUILD SCRATCH` | Writes the stage checks: `map.txt`, `late-set.txt`, `pre-set.txt`, `buffers.txt`, `limitcheck.txt`, `placement.txt`, `sweep_b1.json` and `sweep_b1.txt`. `SCRATCH/build.log` must hold the reader build's log, because the link check reuses its link line |
| `requal.sh` | The reader recipes round 2 requalified, before B1 (`38961359`) and after it (`ac07d57f`), in clean worktrees. Writes `readers.txt` |
| `gui.sh` | Builds the K-UI in a clean worktree of `389f5acb`, rebuilds the installed `0d54cb6e4771` for the object comparison, and writes `gui.txt` |
| `package.py WORKTREE OUTDIR README.template.txt B1_READER OLD_GUI` | Makes the archive; writes `package-*` |
| `limitcheck.py` | Checks each BSS object steps 3 and 5 name against the limit |
| `sweep_b1.c`, `run_sweep_b1.py`, `tally_b1.py` | Run K-UI's own window functions over the 426 programs, with the window end read from each reader's bytes, compared with A2's sweep |

`READER_BUILD` is the build directory of `recipe.txt`
(`build/b1-41d5b94ad737`). `CORPUS` is the owner's unpacked CD-audio
bundle. The option B study's scripts (`late2.py`, `buffers.py`) are used
from `../cdda-sakatsuku-option-b/`. The diagnosis's `placement.c` is used
from `../cdda-sakatsuku-diagnosis/`.

## Outputs

| File | What it holds |
|---|---|
| `recipe.txt` | The CD music reader's recipe, as built |
| `builds.txt` | The baseline, the byte comparisons after commits 1 and 2, the delivered reader's hash, and VGA |
| `map.txt` | The live and BSS ends, the five buffers, the record, `allocation_safe`'s bottom call, and the link check at three limits |
| `late-set.txt`, `pre-set.txt`, `buffers.txt` | The study's descent on the B1 stage |
| `limitcheck.txt` | The same function sets as before, and every named object below the limit |
| `placement.txt` | The reader's placement check on both Sakatsuku programs, with the stage ending at `8CE80000` |
| `sweep_b1.json`, `sweep_b1.txt` | K-UI's answers on the A2 pair and the B1 pair, per program |
| `readers.txt` | The requalified recipes' hashes, and the new reader-inputs digest |
| `host-tests.txt` | The K-UI host tests |
| `gui.txt` | The K-UI build, `check_gui_lines`, the object comparison and `--verify-gui` |
| `package-README.txt`, `package-INVENTORY.json`, `package-SHA256SUMS.txt` | As in the archive |
| `kui-runtime-389f5acbe5d2.kui`, `retail-native-cdda-41d5b94ad737.kui` | The delivered K-UI and reader (withdrawn 6 December 2026) |
| `console-2026-12-06/reading.txt` | The owner's video of 6 December, page by page, and its reading |
| `console-2026-12-06/STREAM.TXT` | The owner's report file, returned the same day: slots 011 and 012 are the two B1 launches |
