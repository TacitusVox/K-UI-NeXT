<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Readers `ff76b427d4c2` (four discs) and `e4f2d9876aca` (Roadsters), K-UI `34d0631a92ed`

What and why: [the round](../../cdda-b2-build.md). **Not run on a console.** All checks below ran on a PC.

| | |
|---|---|
| ZIP | `KUI-CD-Music-Virtual-On-Fishing-Rally-26DEC2026-1847-CST-34d0631a92ed.zip`, 12,753,913 bytes, SHA-256 `964727b827902ffd45f9f0c5b49969879676d981790ceffb186df702189cf6c7` |
| `KUI/boot.kui` = `KUI/runtime.kui` | 4,114,592 bytes (+872 against `8e4523f98fcf`) |
| `retail-native-cdda-b2.kui` (new) | build `ff76b427d4c2`, 376,064 bytes, CRC-32 `68F9C006`: Reel Fishing Wild (US), South Park Rally (US), Virtual-On (US, Japan) |
| `retail-native-cdda-rd.kui` | build `e4f2d9876aca`, 378,044 bytes, CRC-32 `BDED4E10`: Roadsters (Europe, US); takes the place of `e3ad7bb55cfe` |
| Every other reader | not in the ZIP, not changed |
| To go back | K-UI `8e4523f98fcf` and reader `e3ad7bb55cfe`, in the ZIP |

## Source, one change each

| Commit | What |
|---|---|
| `3f8b3b37` | Reader: the four places, `TOY_B2_ARENA` |
| `11afb037`, `9cc82724` | K-UI: layout rules D14 and D20, `GUI_B2_ARENA` |
| `98e59d9c`, `0301939d` | K-UI: the exits of South Park Rally and Virtual-On (US) |
| `ff76b427`, `e4f2d987` | The recipes of the two readers |
| `cdbe2308`, `154902bf` | K-UI: the readers' rows and the route |
| `34d0631a` | The reader-inputs record; K-UI's build ID |

K-UI is built with `NATIVE_STANDARD_MANIFEST=docs/evidence/sci4-test-kui/vga-standard-sci4-test.h`, as `8e4523f98fcf` was.

## Checks

- **The two readers against their accepted parents,** under one label: everything that stays beside the game is byte for byte the
  same. The start-up part differs in one table for b2 and in Roadsters' two tables for rd4 ([parts](results/same-parts.txt)).
- **Every other reader:** the 45 delivered or accepted before rebuild to their bytes ([list](results/other-readers.txt)).
- **The owner's own programs:** K-UI's code builds each record, and K-UI's and the reader's start-up code both replay it. One
  changed byte of the program never gives a place ([run](results/arena-route.txt)).
- **K-UI's launch check:** ready at the first and the second launch, and refused as before without the route. Roadsters and Fire Pro
  Wrestling D keep the records they had ([answers](results/launch-answers.txt)).
- **South Park Rally's two controller addresses** (`bind_rally.py`): the reader's check accepts the model's values and refuses
  eight others: each cell off or zero, each of the SDK's own words off, and the SDK not started ([run](results/bind-rally.txt)).
- **All 50 discs with a reader of their own** get the right file, unaltered, and refuse a wrong or missing one. Discs without one
  still get the everyday reader ([routes](results/trial-routes.txt)).
- **The places** touch neither the program, its controller buffers nor the start-up program, whose memory ends at `8CED80C8`
  ([linked checks](results/linked.txt)).
- **The exit-rule tests** in all 25 build states pass.
- **The Python tests:** 1,842 ran, none failed, 142 were skipped, the same numbers as the round before.
- `make test-game-vga`, the K-UI link test, `--verify-gui` and `check_gui_lines.py` pass; the K-UI contains main `b499e244323b`
  ([K-UI](results/kui.txt)).

## The independent read

One reader, before delivery. Nothing that blocks it. It confirmed each place against the real programs and the maps, the claim about South
Park Rally's first routine, that wrong controller addresses end in a page, and that no other program's launch changes. Two warnings,
both in [the round's page](../../cdda-b2-build.md#where-it-can-fail) and the first in the ZIP's README: Reel Fishing Wild has 228 KiB of
room below the reader at most, and Virtual-On (Japan)'s place is the end of its buffer for 3D points. No code changed after it.

## Limits

- The 426 programs of the library are not on the machine that builds, so they did not run through this K-UI. Each new piece asks for
  one program's size and SHA-256.
- The games did not run on the PC beside the reader. The places rest on one map session each.
- `tests/test_toy_route_rebind_linked.py` says no to both readers, as it does to their parents: it is pinned to a reader of 11 December.

`package.py OUT KUI_RUNTIME` makes the ZIP; [its README](package-README.txt), [inventory](package-INVENTORY.json) and
[sums](package-SHA256SUMS.txt).
