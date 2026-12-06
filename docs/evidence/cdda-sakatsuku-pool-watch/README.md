# The pool-watch run: evidence

For [the pool-watch delivery](../../cdda-sakatsuku-pool-watch-delivery.md),
6 December 2026. None of it ran on a console.

No game bytes, game code or disassembly are in this folder. The game
outputs carry only titles, addresses, sizes, digests and results. The
gateway's disassembly in `checks.txt` is this repository's own code. The
`.kui` file is this repository's own software.

## Scripts

| Script | What it does |
|---|---|
| `build.sh COMMIT ID` | Builds the readers of checks 1-2 in a clean worktree at `COMMIT`: the pool-watch reader (B1's recipe with `TOY_POOL_WATCH=1`, `BUILD_ID=ID`), then B1's, A2's CD music and the installed New recipes with the switch off. Writes `builds.txt` |
| `checks.sh ID` | Checks 2-5 and 7 on the pool-watch build: lease, span and live end; the patch site (`check3.c`) in both discs' programs; the linked gateway against Sakatsuku's tail; the stage's self-test call; the walk's fixtures; VGA. Writes `checks.txt` |
| `check3.c` | Check 3: finds the tail32 allocator, compares the 12 bytes and the mask halfword, looks for any branch or literal into the window in the whole program, and decodes the encoder's veneer back to the gateway |
| `check6.sh READER` | Check 6: K-UI `389f5acbe5d2`'s own window functions (`../cdda-sakatsuku-b1/sweep_b1.c`, compiled at that commit) and the diagnosis's placement check on both Sakatsuku programs. Writes `check6.txt` |
| `requal.sh COMMIT` | The reader recipes requalified (`../cdda-data-word-round-2/final.sh`) before the round (`d3b70867`) and at `COMMIT`, in clean worktrees. Writes `requal.txt` |
| `package.py WORKTREE OUTDIR README.template.txt READER A2_GUI` | Makes the archive; writes `package-*` |

The game programs come from the owner's unpacked CD-audio bundle in the
session's scratch folder, and are not kept here.

## Outputs

| File | What it holds |
|---|---|
| `builds.txt` | Check 1: the switch-off builds' hashes against their recorded ones, and the pool-watch reader's |
| `checks.txt` | Checks 2-5 and 7 |
| `check6.txt` | Check 6 |
| `requal.txt` | The reader-inputs record's requalification |
| `gui-lines.txt` | `check_gui_lines.py --commit 389f5acb` |
| `retail-native-cdda-5b44639a2379.kui` | The delivered reader |
| `package-README.txt`, `package-INVENTORY.json`, `package-SHA256SUMS.txt` | The archive's own files |

The K-UI `389f5acbe5d2` bytes are kept in
`../cdda-sakatsuku-b1/kui-runtime-389f5acbe5d2.kui`.

## Record edit

At the build, `checks.sh` printed the disassembly of Sakatsuku's 13-halfword
tail, and check 4 was read from it. The script and `checks.txt` now give the
tail's sha256 and a halfword comparison with the gateway's replay. The
comparison was computed afterwards from the same 26 bytes, and both discs
give the same hash.
