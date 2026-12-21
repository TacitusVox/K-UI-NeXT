<!-- SPDX-License-Identifier: GPL-3.0-only -->
# SCI4 in the distributed Standard reader, Virtual VMU Off: delivery record (20 December 2026)

Package `KUI-SCI4-Reader-VMU-Off-20DEC2026-1940CST-9209cc9e1e42.zip`, 111,536 bytes, sha256
`fe57603ff0747579f3c6d39fe9fd20f96e1cf1ae2b2a0ff91641ba8d4ab84b1c`. The distributed
`KUI/apps/games/retail-physical.kui` with SCI4 in its SCI resident (build `9209cc9e1e42`), and the
distributed file itself as the control. No K-UI. Console: not run yet.

- Spec: [sci4-off-delivered-spec.md](sci4-off-delivered-spec.md), section 11.
- Build record: [evidence/sci4-off-delivered-build/](evidence/sci4-off-delivered-build/README.md).
- Package evidence: [evidence/sci4-off-delivered-test/](evidence/sci4-off-delivered-test/): the README in
  the ZIP, its inventory and sums, and `make_package.py`, which made the ZIP.

## The launches [design]

As spec 11.3, with Background loading Off (Standard), Virtual VMU Off and CD music Off, on one K-UI.

| # | File on the card | Game | The return page's `BUILD` line |
|---|---|---|---|
| 1 | `CONTROL/KUI/apps/games/retail-physical.kui` (the release's) | Dead or Alive 2, into a match | `BUILD F8807CB16561` |
| 2 | `KUI/apps/games/retail-physical.kui` (the new module) | Dead or Alive 2, the same way | `BUILD 9209CC9E1E42` |
| 3 | the same, no copy | Skies of Arcadia, through the opening FMV | `BUILD 9209CC9E1E42` |

Launch 1 is the one control (spec 11.4): the card was rewritten on 20 December after the morning's
COST16 1,104, so the release's reader runs again on the same card. Pass (spec 11.5): launch 2 plays with
COST16 at most 1,048 and below launch 1's; launch 3 plays the FMV to its end. Expected from the tested
module: about 1,104, 936 and 867.

## Package inventory

[package-inventory.json](evidence/sci4-off-delivered-test/package-inventory.json),
[package-SHA256SUMS.txt](evidence/sci4-off-delivered-test/package-SHA256SUMS.txt),
[package-README.txt](evidence/sci4-off-delivered-test/package-README.txt).

| Path in the ZIP | Build | Payload | CRC | SHA-256 |
|---|---|---:|---|---|
| `KUI/apps/games/retail-physical.kui` | `9209cc9e1e42` (stage and three residents inside: `f8807cb16561`) | 100,220 | `08A51045` | `3110e06f…fc18` |
| `CONTROL/KUI/apps/games/retail-physical.kui` | `5032d31d211d` (inside: `f8807cb16561`) | 101,008 | `E6EC7B4D` | `fa0ef218…76f6` |

Also `README.txt`, `inventory.json` and `SHA256SUMS.txt`. No K-UI, game data, saves, cards, banks, KUPs or
settings. Changed on the card: `KUI/apps/games/retail-physical.kui` only. Everything else is retained.

## Which K-UI [host]

None is in the package, and the delivery needs no K-UI change: `tools/check_gui_lines.py --installed-has`
has no commit to ask about. The README names the Diagnostics page's first line for the owner's installed
K-UI, `8132389774cc`, and for the test K-UI `90dc5a7618f5`. Both admit the new module with every answer
they give the release's file ([admission.txt](evidence/sci4-off-delivered-build/admission.txt)).

## Checks before delivery [host]

- **The module** is the tool's output at `9209cc9e`, from a clean worktree. Three runs gave it; every stop
  rule of spec 12.3 is met ([build record](evidence/sci4-off-delivered-build/README.md)).
  `make_package.py` takes it only if its sha256 is the build record's.
- **The control** is the tree's `resources/distribution/apps/games/retail-physical.kui`; `make_package.py`
  takes it only if its sha256 is the parent the tool reproduced and the one `config/distribution.json`
  pins.
- **VGA**: Main `fa292790` is in the branch; `make test-game-vga` passes at `9209cc9e`; the account and the
  tool's check of the linked stage stand for the module's own stage (build record, "Before the package").
- **The ZIP** was read back: every entry's checksum matches `SHA256SUMS.txt`, the control equals the
  distribution's file, the module equals the tool's output, and the copy in the project's files equals
  the one written.

## What does not hold, said plainly

- Nothing of this module has run on a console.
- `tools/check_retail_physical.py` was not run on it: it refuses the release's module and this one alike
  (spec 9.5).
- The distribution does not change. The module enters it only after a console pass and the owner's word
  (spec 13).
