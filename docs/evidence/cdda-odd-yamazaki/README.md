# Evidence: Yamazaki (Japan) with CD music, paper study

For [the study](../../cdda-yamazaki-study.md). 24 December 2026 (CST).
Host work only. No reader or K-UI was built for delivery. The owner's
program (`473-HDR-0050-YAMAZAKI`, 911,140 bytes, CRC-32 `D6A1CBD6`) is
read in place. These files hold addresses, sizes and answers, never
program bytes.

| File | What it answers | Rerun |
|---|---|---|
| `facts.py`, `facts.txt` | The pool beside each lease, the row's literals, the map slots | `python3 -I facts.py CORPUS` |
| `model.sh`, `model.txt` | The program's start-up in the evidence emulator: today beside each lease, and with the row | `model.sh CORPUS SCRATCH` (5 s) |
| `work_area.py`, `work-area.txt` | Every use of the 3D work area by its base, with the offsets it can have | `B2_CORPUS=CORPUS python3 work_area.py` (5 s) |
| `work-area-any-slot.txt` | The same, with each read the script cannot place taken as any kept base pointer | the same with `--any-slot` |
| `work-area-maybe.txt` | The same again, keeping a base value where two paths meet and only one holds it (added by the second reader) | the same with `--any-slot --maybe` |
| `fit-row.patch` | The prototype of the reader's switch and row. **Not applied to the tree** | `git apply` in a scratch tree |
| `fit_row.c`, `fit_row.txt` | The row through the reader's own header, on the real program | In a tree with the patch: `gcc -DKUI_NATIVE_YAMAZAKI_FIT=1 -Iinclude fit_row.c -lz`, then the program and its `IP.BIN` |
| `trial_builds.py`, `trial-builds.txt` | Room in three trial builds | See below |

`CORPUS` is the unpacked 20 November bundle with `games/`.

**The trial builds:** `../cdda-run-fix/build.sh`'s command with
`recipes/standard` and the label `1897440c59f4`, three times: as it is,
with `TOY_LONG_MAP=1`, and with `TOY_LONG_MAP=1 TOY_YAMAZAKI_FIT=1` in a
tree with the patch. The first gives the delivered reader byte for byte.

**The second reader** (25 December 2026, UTC) reran every row above in a
separate tree, the three trial builds included. All outputs were equal.
The option `--maybe` was added then. Without it, the walk drops a base
value where two paths meet and only one holds it, and does not say so.

**Limits of `work_area.py`:** it follows a pointer in registers and on
the routine's own stack. It lists the one pointer kept elsewhere
(`8C2B59A8`), and follows it through the 19 vertex routines and 34
polygon routines that the library's tables name. The jumps through those
tables show as "not a constant". No path that holds a base value meets a `braf`
(one would be listed). It does not know what a halfword read from the disc's
models can be, so it takes every value.
