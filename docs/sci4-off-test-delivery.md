<!-- SPDX-License-Identifier: GPL-3.0-only -->
# SCI4 console test, Virtual VMU Off: delivery record (20 December 2026)

Package `KUI-SCI4-Test-VMU-Off-20DEC2026-1636CST-ed076f3bb0fb.zip`, 224,011 bytes, sha256
`960c526c76feae6f7095aa561931faebb30fd8bdfd4cf8a2e487696a0080d747`. Three test builds of
`KUI/apps/games/retail-physical.kui` (build `ed076f3bb0fb`) and the release's own copy of that file for
a restore. No K-UI. Console: not run yet.

- Spec: [sci4-off-spec.md](sci4-off-spec.md), section 11.
- Build record: [evidence/sci4-off-build/](evidence/sci4-off-build/README.md).
- Package evidence: [evidence/sci4-off-test/](evidence/sci4-off-test/): the README in the ZIP, its
  inventory and sums, and `make_package.py`, which made the ZIP.

## The launches [design]

As spec 11.3. All on Dead or Alive 2, with Background loading Off (Standard), Virtual VMU Off and CD
music Off, on one K-UI.

| # | Folder | Module | Why |
|---|---|---|---|
| 1 | `1-CONTROL` | today's driver | The one control: the same reader from the same source and day, on today's card |
| 2 | `2-SCI4` | SCI4 | STEP, SECT, PACE and COST16 against launch 1's |
| 3 | `3-SCI3-ONLY-IF-ASKED` | SCI3 alone | Only if launch 2 stops, hangs or goes black: tells SCI3's base from SCI4's step |

The README says to back up the card's own `retail-physical.kui` first and to put it back at the end, to
photograph the return page after each launch, to save one diagnostics file at the end, and what to do
at a black screen.

## Which K-UI [host]

None is in the package. The owner's installed K-UI `8132389774cc` is recommended; the test K-UI of the
Virtual VMU On package, `90dc5a7618f5`, works too. The two checks by which each of them admits a Virtual
VMU Off Standard module (the package layout and the capability record) admit all three modules
([admission.txt](evidence/sci4-off-build/admission.txt)).

## Package inventory

[package-inventory.json](evidence/sci4-off-test/package-inventory.json),
[package-SHA256SUMS.txt](evidence/sci4-off-test/package-SHA256SUMS.txt),
[package-README.txt](evidence/sci4-off-test/package-README.txt).

| Path in the ZIP | Build | Payload | CRC | SHA-256 |
|---|---|---:|---|---|
| `1-CONTROL/KUI/apps/games/retail-physical.kui` | `ed076f3bb0fb` | 102,672 | `3F8F56DB` | `cf4cdcea…5cb1` |
| `2-SCI4/KUI/apps/games/retail-physical.kui` | `ed076f3bb0fb` | 101,884 | `C5D903DA` | `906a8351…76f3` |
| `3-SCI3-ONLY-IF-ASKED/KUI/apps/games/retail-physical.kui` | `ed076f3bb0fb` | 101,644 | `1FA97415` | `c198ebc3…831e` |
| `RESTORE-IF-NO-BACKUP/KUI/apps/games/retail-physical.kui` | `5032d31d211d` (inside: `f8807cb16561`) | 101,008 | `E6EC7B4D` | `fa0ef218…6f6` |

Also `README.txt`, `inventory.json` and `SHA256SUMS.txt`. No K-UI, game data, saves, cards, banks, KUPs or
settings.

## Checks before delivery [host]

- **The modules** were built by `Makefile.retail-physical-sci4-test` from a clean checkout of
  `ed076f3b` at its own label. `make_package.py` takes a module only if its sha256 is the one the build
  record holds. Two clean checkouts gave the same modules.
- **Every stop rule of spec 12.3 is met** ([stop-rules.txt](evidence/sci4-off-build/stop-rules.txt)).
- **VGA**, as AGENTS.md asks for a changed native reader: Main `fa29279` is in the branch;
  `make test-game-vga` passes (64 profiles); in each module the stage's relay refers to the VGA handoff,
  the linked stage defines the handoff, the candidate and the catalog, and the module carries that
  stage ([vga.txt](evidence/sci4-off-build/vga.txt)).
- **The ZIP** was read back: every entry's checksum matches `SHA256SUMS.txt`, and the copy in the
  project's files equals the one written.

## What does not hold, said plainly

- `tools/check_retail_physical.py` refuses all three modules at the same stage symbol, as it refuses
  today's module with any driver (spec 8.4). This package is a test of the driver, not a delivery of
  the reader.
- The modules are built from today's source. Their four residents hold the release module's code, but
  the stage in front of them is newer (spec 1.1). Launch 1 is there for that.
- Nothing of this has run on a console. The speed figures in the README are estimates.
