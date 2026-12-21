# SCI4 in the Standard reader without the virtual VMU: build and host checks (20 December 2026)

What was built from [`docs/sci4-off-spec.md`](../../sci4-off-spec.md) (section 12) and what the host
checks show. Everything here is host-checked or a count of a link. **Nothing here ran on a Dreamcast.**

## Commits

| Commit | What |
|---|---|
| `04778281` | Commit 1. The layout gate's twin (`tools/check_retail_loader_layout.py`) and its fixtures in `tests/test_retail_package.py`. A check; no reader byte. |
| `ed076f3b` | Commit 2. SCI4 for the unpaced capture in `src/experimental/sci3/sci3.c`, the model and its two own checks, `tests/run_sci3.sh`, ten more deliberate faults, and the test recipe `Makefile.retail-physical-sci4-test`. |

After each commit the reader-inputs digest printed
`e3d7cf57769b1e0c4da15976ea06eaa81cded40a1d1c01feb1ea584da958f273`: no delivered recipe changed. Main
`fa29279` is in the branch.

### Where the build differs from the sketch

The spec allowed the build to take [`sketch.patch`](../sci4-off-spec/sketch.patch) as it is. It did, with
these differences:

- **The stack check takes the SCI3 marker by membership** (`SCI3_MARKER in symbols`), not by
  `symbols.get(...) == 1`. `tools/report_retail_sizes.py` passes a set of names, and the sketch's form
  raised `AttributeError` in `tests/test_retail_low_resident.py`. The spec's evidence had run only
  `tests/test_retail_package.py`; the build ran every test that imports the gate. In the gate the marker's
  exact form is checked before the stack check runs.
- **Two tidies in the gate with the same answers**: the two `if sci3` branches are one, and the reader of
  `_capture`'s symbol refuses a name without its terminating zero, as the marker reader does.
- **One comment in `sci3.c`** no longer gives the cost of a call between two clocks as "a fifth of the
  byte's time", a figure that was never measured. Same line count; no code changes.
- **The fixtures** the sketch lacked: three tests and one assertion in `tests/test_retail_package.py`
  (32 tests pass), and the test ELF writer in `tests/test_image_loader_layout.py` can give a function its
  size.

At the sketch's build label the three modules of commit 2 are the sketch's modules byte for byte
([sketch-label.txt](sketch-label.txt)).

## Modules [host]

Built from a clean checkout of `ed076f3b` by the test recipe, build label `ed076f3bb0fb` (the recipe's
default, the commit's first twelve hex digits). [modules.txt](modules.txt) has the sha256 of each file.

| `retail-physical.kui` | Recipe | Payload | CRC32 | sha256 |
|---|---|---:|---|---|
| Control: today's driver | `make -f Makefile.retail-physical-sci4-test KUI_SCI3=0` | 102,672 | `3f8f56db` | `cf4cdcea…5cb1` |
| SCI3 alone | `... KUI_SCI4=0` | 101,644 | `1fa97415` | `c198ebc3…831e` |
| **SCI4** | `make -f Makefile.retail-physical-sci4-test` | 101,884 | `c5d903da` | `906a8351…76f3` |

- The control is byte-identical to `make -f Makefile.dc retail-physical` from the same commit, and that
  module is the same before and right after the three test builds (`cmp`).
- The three other residents (SCIF, IDE, the plain Background reader) are the same bytes in all three
  modules.
- Two clean checkouts at different paths gave the same three modules. Their ELF files differ, because
  the debug information names the checkout's path; the modules hold no debug information.
- The number of compiler and linker commands a test build runs depends on what the tree held before
  (13 to 15 here). It is not a check.

### The test recipe and `force-build-id` [code]

The SCI resident has one fixed place, `build/retail/resident-sci.bin`, because the stage names it. The
recipe relies on `Makefile.dc` linking every resident again on every run: each resident's display object
depends on the phony target `force-build-id` (`Makefile.dc` L236, L493, L826-869), and the recipe makes
`sci3.o` depend on it too. So no build of either recipe can pick up the other's resident. **If
`Makefile.dc` ever stops forcing that relink, this recipe needs a stamp file that names the driver the
resident was linked with.**

## Budgets against spec 12.3 [count; host]

[stop-rules.txt](stop-rules.txt), by [stop_rules.py](stop_rules.py) from this folder's outputs:

| Rule | Found | |
|---|---|---|
| SCI4's SCI resident: code at most 10,388 bytes, and below today's 11,144 | 10,356 | met |
| Free under the hook stack at least 760 bytes | 792 | met |
| BSS 3,176 bytes | 3,176 | met |
| The layout gate's stack sum at most today's 1,108 | 976 | met |
| `_capture` at most 1,024 bytes and a leaf | 552, a leaf | met |
| The control is `Makefile.dc`'s module byte for byte, before and after the test builds | yes | met |
| The Virtual VMU On test modules and stage 1's module rebuild to their recorded bytes | 3 of 3 | met |
| The reader-inputs digest is unchanged after each commit | yes | met |
| `tests/run_sci3.sh`: every comparison identical, every build's own checks pass | 10 and 14 | met |
| `tests/run_sci3_faults.sh`: every fault caught | 77 of 77 | met |
| `tests/test_retail_package.py` passes, the new fixtures included | 32 tests | met |
| Both K-UI builds' own checks admit the three packaged modules | 6 of 6 | met |

[sizes.txt](sizes.txt) has the rest of the spec's section 3 table; every figure is the sketch's:

| SCI resident | Today | SCI3 | SCI4 |
|---|---:|---:|---:|
| Code, bytes | 11,144 | 10,116 | 10,356 |
| Free under the hook stack, bytes | 12 | 1,016 | 792 |
| Map slots that would fit (12 bytes each) | 65 | 148 | 130 |
| Instructions in the whole module (the instruction gate) | 28,554 | 28,120 | 28,229 |

## Gates [host]

- **The layout gate** passes for all three modules; its answers are in [modules.txt](modules.txt). For
  SCI4 it reads `"sci3": {"sci": {"sci4_capture": {"bytes": 552, "function": "_capture", "leaf": true}}}`,
  for SCI3 alone `"sci3": {"sci": {}}`, and the control's answer has no such key.
- **Four changes planted against the linked gate** (the check through the cached address, through the
  caller's pointer, the helpers left to the compiler, the capture not kept as a function) are each
  refused ([gate-faults.txt](gate-faults.txt), identical to the spec's).
- **Every module the gate judges today gets the same answer from it as before commit 1**:
  `build/retail`, `build/retail-bench`, `build/retail-ce` (with `--ce`) and `build/retail-physical`,
  each compared with the gate of `1682e5fd` ([gate-unchanged.txt](gate-unchanged.txt), by
  [gate_unchanged.sh](gate_unchanged.sh)).
- **The instruction gate** passes for all three modules (counts above).
- **The package audit** `tools/check_retail_physical.py` refuses all three modules at the same stage
  symbol, `stage:_native_vga_profile`, as it refuses today's module with any driver (spec 8.4). With the
  six start-up symbols of the stage put aside by the spec's wrapper, which is no gate, the rest passes
  for all three ([package-audit.txt](package-audit.txt)).

## Host model [host]

- `tests/run_sci3.sh` ([host.txt](host.txt), identical to the spec's): ten comparisons with the delivered
  drivers, all identical; the unpaced SCI4 reader against the delivered unpaced reader in 40 scenarios,
  4,069 lines, wire bytes included. Fourteen builds pass their own checks: the unpaced SCI4 reader 8, with
  retry 9; the paced SCI4 reader 9, with retry 10. The 1,536 late-store cases and the block whose CRC16
  is 0 are among them.
- `tests/run_sci3_faults.sh` ([faults.txt](faults.txt), identical to the spec's run): 77 of 77 deliberate
  faults caught, the ten new ones among them: eight stopped by the model with two builds failing their own
  checks, and the two that hand on a CRC16 of 0 as a failure caught by two builds' own checks. Exit 0.

## What must not move [host]

[unchanged.txt](unchanged.txt), from the same tree: the reader-inputs digest; the Virtual VMU On test
modules rebuilt to their delivered bytes (SCI4 `83784d5f…64d2`, SCI3 `8a56c4f9…3dd7`, at
`BUILD_ID=0f22e1181db5`); stage 1's module (`553b2b0b…07cc`, at `BUILD_ID=2b6b9115bd54`);
`tests/test_retail_package.py`, 32 tests.

## K-UI and the distributed module [host]

- **Admission** ([admission.txt](admission.txt), by the spec's
  [`admission.py`](../sci4-off-spec/admission.py)): the two checks of K-UI `8132389774cc` (installed) and
  `90dc5a7618f5` (the Virtual VMU On test's) for a Virtual VMU Off Standard module, the package layout
  and the capability record, admit all three modules with every answer as for the distributed module.
  No K-UI change is needed.
- **Against the distributed `retail-physical.kui`** ([distributed.txt](distributed.txt)): the control's
  four residents hold the distributed module's code; every differing run is version or build text, or an
  address that moved with that text. The stage in front of them is today's (58,152 bytes against
  56,504).

## VGA [host]

The rule of AGENTS.md for a changed native reader ([vga.txt](vga.txt), by [vga.py](vga.py)):

- `make test-game-vga`: PASS (64 profiles). Main is in the branch.
- In each of the three modules, which is the file K-UI selects with Virtual VMU Off: the stage's relay
  refers to the VGA handoff, the linked stage defines the handoff, the candidate and the catalog, and the
  packaged module carries the linked stage.
- The SCI4 and SCI3 stages link the control's 159 VGA symbols with the same names and sizes. Their loaded
  bytes are the same except `_kui_native_vga_handoff`, whose literal pool points at the three VGA BSS
  words, which lie lower with the smaller resident: 800 bytes in the SCI4 module, 1,024 in the SCI3 one. The 2,816-byte profile table is identical.

## How the files were made

On clean checkouts of `ed076f3b`, with the SH toolchain on `PATH` and KOS's `environ.sh` sourced:

| Files | Command |
|---|---|
| `sketch-label.txt` | `docs/evidence/sci4-off-build/sketch_label.sh`, run first |
| `modules.txt`, `sizes.txt`, `capture.dis`, `gate-faults.txt`, `package-audit.txt`, `admission.txt`, `distributed.txt`, `unchanged.txt`, `host.txt` | `docs/evidence/sci4-off-spec/collect.sh <folder>` in the same tree, afterwards (105 seconds, exit 0) |
| `gate-unchanged.txt` | `make -f Makefile.dc build/retail/entry.elf build/retail-bench/entry.elf build/retail-ce/entry.elf retail-physical`, then `docs/evidence/sci4-off-build/gate_unchanged.sh` |
| `vga.txt` | `python3 docs/evidence/sci4-off-build/vga.py build/retail-physical-control-test build/retail-physical-sci4-test build/retail-physical-sci3-test`, then `make test-game-vga` |
| `faults.txt` | `tests/run_sci3_faults.sh <folder> 4` in a second clean checkout |
| `stop-rules.txt` | `python3 docs/evidence/sci4-off-build/stop_rules.py docs/evidence/sci4-off-build` |

The first run of `collect.sh` on the other checkout gave the same files but for its header lines (the
script then still named `sketch.patch` in them) and the ELF hashes, which carry the checkout's path.

## Not run

- Nothing on a console. SCI3's block profile has not run on a console in any reader, and this reader has
  not run on a console built from today's source.
- An independent read (spec 15: not named for this build).
- `tools/check_retail_physical.py` as a whole passes for none of the three (above).
