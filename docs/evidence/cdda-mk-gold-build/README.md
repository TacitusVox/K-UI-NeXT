<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Reader `8ad13adec18f` (Mortal Kombat Gold and South Park Rally, US), K-UI `bb1e4616e537`

What and why: [Mortal Kombat Gold](../../cdda-mk-gold-study.md) and [South Park Rally's lock](../../cdda-south-park-lock.md).
**Not run on a console.** All checks below ran on a PC.

| | |
|---|---|
| ZIP | `KUI-CD-Music-Mortal-Kombat-Gold-South-Park-26DEC2026-2023-CST-bb1e4616e537.zip`, 12,300,234 bytes, SHA-256 `7b994dbd51593cf12f03ea89437ea9d5b5d96582e78507f16e8917d57c22cb4b` |
| `KUI/boot.kui` = `KUI/runtime.kui` | 4,115,360 bytes (+768 against `34d0631a92ed`) |
| `retail-native-cdda-mk.kui` (new) | build `8ad13adec18f`, 378,524 bytes, CRC-32 `9575388A`: Mortal Kombat Gold (US, V1.006 and V1.001), South Park Rally (US) |
| Every other reader | not in the ZIP, not changed. `ff76b427d4c2` stays for Reel Fishing Wild and Virtual-On |
| To go back | K-UI `34d0631a92ed`, in the ZIP |

## Source, one change each

| Commit | What |
|---|---|
| `3b16caff` | Reader: Mortal Kombat Gold's changed loading routine and its place, `TOY_MK_GOLD` |
| `3f58a67d`, `0e76bff9` | K-UI: layout rule D15, and its correction to the early controller library; `GUI_MK_GOLD` |
| `ec154d92` | K-UI: the way out of Mortal Kombat Gold |
| `1ba7c479` | Reader and K-UI: South Park Rally's lock, `TOY_RALLY_LOCK`, `GUI_RALLY_LOCK` |
| `8ad13ade` | The reader's recipe |
| `3b94e036` | K-UI: the new file's row and the route |
| `bb1e4616` | The reader-inputs record; K-UI's build ID |

K-UI is built with `NATIVE_STANDARD_MANIFEST=docs/evidence/sci4-test-kui/vga-standard-sci4-test.h`, as `34d0631a92ed` was.

## Checks

- **The new reader against b2,** the reader the owner played three discs on, under one label. Everything that stays beside the game is byte
  for byte b2's plus the page for a refused disc call, which Hydro Thunder's, Centipede's and Roadsters' readers have
  ([parts](results/same-parts.txt)). All else that is new sits in the start-up part.
- **Every other reader:** all 47 delivered or accepted before rebuild to their bytes ([list](results/other-readers.txt)).
- **The three real programs:** K-UI's code builds each record, and K-UI's and the reader's start-up code both replay it. South Park Rally's gate
  goes into the real program; 215 changes to the row's places and 425 to the gate's, each alone, are refused ([linked](results/linked.txt)).
- **The controller buffers** (`bind.py`): the reader accepts the right addresses and refuses eight wrong states in each program
  ([run](results/bind.txt)).
- **K-UI's launch check:** ready at the first and the second launch. Reel Fishing Wild, Virtual-On, Roadsters and Fire Pro Wrestling D keep
  their answers and records ([answers](results/launch-answers.txt)).
- **All 52 discs with a reader of their own** get the right file, unaltered, and refuse a wrong or missing one. Against the last round only these
  three discs changed ([routes](results/trial-routes.txt)).
- **The places** touch neither the programs nor the start-up program, whose memory ends at `8CED8A68` ([linked](results/linked.txt)).
- **The exit-rule tests** in all 25 build states pass.
- **The Python tests:** 1,840 ran in one pass, 139 of them skipped. 11 stopped because six test files' helper programs had been cleared from `build/`;
  with the helpers built, all 31 tests of those files pass. No other failure.
- `make test-game-vga`, the K-UI link test, `--verify-gui` and `check_gui_lines.py` pass; the K-UI contains main `b499e244323b`
  ([K-UI](results/kui.txt)).

## The independent read

One reader, before delivery. **Nothing that blocks it, and no code changed after it.** It traced both launches from the start-up program's admission to
the first controller transfer, ran the original and the changed loading routine against each other, and ran the game's own start-up up
to the test of its flag: nothing writes the flag. Three small things, all left as they are:

1. **V1.006 drops the last piece of a sound bank whose size is not a multiple of 4** (up to 2,047 bytes), and reports success. Every bank of V1.001's
   disc has such a size; V1.006's list was not seen. It would be a sound that ends early.
2. **Quitting the game from its own menu** may end in a page with code 46 or 47: a controller request after the game has switched its controllers off.
   Both games do that only on the way out.
3. K-UI's log names the file "the Mortal Kombat Gold reader" for South Park Rally too.

It counted South Park Rally's two buffer addresses as unconfirmed. The page of 27 December does confirm them: the reader compares
them first (`src/core/vmu_native_live.c:31`), a difference has a result of its own, and the page showed the check after it.

## Limits

- The other programs of the library are not on the machine that builds. Each new piece asks for one program's size and SHA-256.
- The games did not run on the PC beside the reader. Mortal Kombat Gold's place rests on its code, South Park Rally's on one map session.
- `tests/test_toy_route_rebind_linked.py` says no to this reader, as it does to its parents: it is pinned to a reader of 11 December.

`package.py OUT KUI_RUNTIME` makes the ZIP; [its README](package-README.txt), [inventory](package-INVENTORY.json) and
[sums](package-SHA256SUMS.txt).
