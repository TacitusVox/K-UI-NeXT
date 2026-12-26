<!-- SPDX-License-Identifier: GPL-3.0-only -->
# K-UI `2caa104d983b`: menu order, six songs, a random first song

What was asked for and what each commit does: [the menu record](../../menu-changes-2026-12-25.md#asked-for-on-25-december).
Everything here is host-checked; nothing has run on a console.

**This ZIP was never sent.** The same changes go to the owner in K-UI `91586fca9239`, with the fix for Star Gladiator 2 and
Plasma Sword: [its record](../cdda-sg2-room-build/README.md).

| | |
|---|---|
| ZIP | `KUI-Menu-Songs-25DEC2026-2137-CST-2caa104d983b.zip`, 18,778,915 bytes, SHA-256 `619a7352c1b2cd735df3a4fb9e3785ce08839d2f2432dbaf2f523891375235f0` |
| `KUI/boot.kui` = `KUI/runtime.kui` | 4,113,552 bytes (+916 against `e842d183f6c4`), SHA-256 `6b7316e072241514bc4b2565229519f290d25af575ac1ba8ccde8c29f64cbc2a` |
| New files | six songs in `KUI/apps/music/`, 9,007,778 bytes |
| To go back | K-UI `e842d183f6c4`, in the ZIP |
| Readers | none in the ZIP; none changed |

## Files

| File | What it is |
|---|---|
| `kui-runtime-2caa104d983b.kui` | the K-UI as delivered |
| `package.py`, `README.template.txt` | the ZIP's assembly (`package.py OUTDIR KUI_RUNTIME`) |
| `package-README.txt`, `package-INVENTORY.json`, `package-SHA256SUMS.txt` | the ZIP's own texts |
| `results/kui.txt` | the build command, its switches, the check against the staged readers, the K-UI lines check |
| `results/pages-changed.txt` | the drawn pages that differ from the commit before |

## Checks [PC]

- The complete `make test`: 1,838 Python tests and every C test pass but one. The one: a source rule that
  only `include/kui/target.h` may test the compiler's own console flag, broken in the boot disc program
  (`src/bootdisc/session.c`), not in K-UI. Fixed after the run; the rule's own test passes since, and the complete run
  was not repeated. Both boot programs, rebuilt with the fix at `dd67953ed0af`, are byte-identical to the visit 1 ZIP's.
- A first build of this K-UI used the build script's default list of Standard readers instead of the one the
  delivered K-UIs use (`docs/evidence/sci4-test-kui/vga-standard-sci4-test.h`). It was thrown away before delivery and
  the K-UI built again with the right list; `results/kui.txt` is the second build.
- Page pictures: 196 of 4,837 drawn pages differ, 28 page names in each of seven looks. All show the options page, the
  scan page or the "No box art yet" line, whose texts changed. The new digests are in `tests/test_shell_pixels.c`.
- Songs: all six return to the sound chip's starting state at their end, as the shipped songs do, and stay out of
  clipping. Breakwater and Rain Check end in one pad byte, which K-UI counts in the file's checksum and does not play.
- The random first song: 400 draws for each soundtrack reach every song of it and no other; a drawn song that cannot be
  read is passed over; the rest of the rotation follows.

## Not measured

Whether the clock really differs from start to start on the owner's console, the loudness of the six songs beside the
others, and anything heard or seen on a console.
