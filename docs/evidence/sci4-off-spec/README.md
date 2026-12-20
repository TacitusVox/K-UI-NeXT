# Evidence for the SCI4 spec of the Virtual VMU Off reader (20 December 2026)

What [`docs/sci4-off-spec.md`](../../sci4-off-spec.md) rests on. SCI4 for this
reader is not built. This folder holds a sketch of it as a patch, the host
checks run on that sketch, and the record of what the owner's console said the
same afternoon about the Virtual VMU On test.

**Nothing here ran on a console as SCI4 for this reader.** Every line tagged
[host] is a host check: a model, a count from the compiler or the linker, or
a run of this repository's own code on the host. [console] lines are the
owner's results.

## The sketch

`sketch.patch` (sha256 `5fbd135c…1927`) applies to commit `5a18ab43` on branch
`claude/project-thread-f3qmr9`:

    git apply docs/evidence/sci4-off-spec/sketch.patch

It changes six files and adds one:

| File | What the sketch does there |
|---|---|
| `src/experimental/sci3/sci3.c` | `KUI_SCI4` for the unpaced capture: the feed with the check between two clocks, and the check's tail. The paced capture's SCI4 and everything else compile to the same bytes as before. |
| `tests/sci3_model.h` | A test may name one block of zeros (its CRC16 is 0). |
| `tests/test_sci3_block.c` | Two own checks: a block whose CRC16 is 0, and a store that comes late by less than a byte at each of 512 positions. The lent-port part of the bit-order check is kept to the reader that lends. |
| `tests/run_sci3.sh` | Builds the unpaced SCI4 reader, with and without retry, and compares it with the delivered unpaced reader. |
| `tests/sci3_faults.py` | Ten more deliberate faults: nine in the unpaced SCI4 capture and one in the paced SCI4 feed. |
| `tools/check_retail_loader_layout.py` | The layout gate's twin: SCI3 and SCI4 in the ordinary SCI resident, and what it reads in SCI4's capture. |
| `Makefile.retail-physical-sci4-test` (new) | The test recipe: `Makefile.dc`'s `retail-physical` module with SCI3 or SCI4 in its SCI resident, or neither. |

The patch is a sketch for measuring and checking the design. The build writes
these changes as commits of its own (spec section 12).

## Files

| File | What it is | Tag |
|---|---|---|
| `collect.sh` | Regenerates every output below except `faults.txt` (which it does with the argument `faults`) from a tree with the patch applied. Exit 0 on 20 December, twice; 74 and 89 seconds. | [host] |
| `modules.txt` | The module built four ways from one tree: `Makefile.dc`'s own, then the test recipe's control, SCI3 and SCI4, then `Makefile.dc`'s again. For each: the count of compiler and linker commands, the instruction gate's line, the layout gate's whole answer, the packaged file's figures and hashes, the driver's symbols. Then the byte comparisons. | [host] |
| `sizes.txt`, `extents.py` | Code, BSS, free room and the functions whose symbol sizes differ, by [`../sci4-spec/sizes.py`](../sci4-spec/sizes.py). Then the same by address, by `extents.py`: the symbol sizes add up to 252 bytes and the code grows by 240, because the linker's relaxation took 12 bytes out after those sizes were written. | [host] |
| `capture.dis`, `capture-paths.txt` | SCI4's capture as linked, and the instructions the CPU runs for one byte on each of its paths. | [host] |
| `gate_faults.sh`, `gate-faults.txt` | Four changes planted in the capture and built by the test recipe. The layout gate stops each build. | [host] |
| `host.txt` | `tests/run_sci3.sh`: ten comparisons with the delivered drivers and fourteen builds' own checks. Exit 0. | [host] |
| `faults.txt` | `tests/run_sci3_faults.sh`: 77 of 77 deliberate faults caught, the ten new ones among them. Exit 0; about nine and a half minutes at four jobs. Run on the sketch's final `sci3.c` and tests, before the gate learned to print what it read; that change is in no file this run uses. | [host] |
| `package-audit.txt`, `physical_aside.py` | `tools/check_retail_physical.py` on the three test modules: it refuses all three for the same stage symbol. With the six start-up symbols of the stage put aside by the wrapper, the rest of it passes for all three. The wrapper is no gate. | [host] |
| `admission.py`, `admission.txt` | K-UI's own two checks for a Virtual VMU Off Standard module (the package layout and the capability record), cut out of the source of the installed K-UI `8132389774cc` and of the test K-UI `90dc5a7618f5`, run on the three packaged modules and on the distributed one. | [host] |
| `compare_distributed.py`, `distributed.txt` | The control's four residents against the four inside the distributed `retail-physical.kui` (`fa0ef218…`): every differing run is version or build text, or an address that moved by the 4 bytes that text grew. Then the size of the part in front of the residents in both, and the texts today's has gained there. | [host] |
| `unchanged.txt` | With the patch in the tree: the reader-inputs digest; the delivered Virtual VMU On test modules (SCI4 and SCI3) and stage 1's module rebuilt to their recorded bytes; `tests/test_retail_package.py`. | [host] |
| `console-2026-12-20.md` | The owner's two diagnostics files and messages about the Virtual VMU On test, and what they do and do not say. | [console] |

Since the build of 20 December, `collect.sh`'s two header lines say which
commit the tree is at and whether it has local changes; before, they named
`sketch.patch`, as the outputs of this folder still do.

## To reproduce [host]

With the SH-4 toolchain on `PATH` and KOS's `environ.sh` sourced, at
`5a18ab43` with the patch applied:

    docs/evidence/sci4-off-spec/collect.sh /tmp/out faults

## What was tried once and is not a script

- **The earlier forms of the feed** (spec section 13): a read of memory for
  every byte, the check skipped while the transmitter was ahead, a hint from
  TEND, words taken by position without the channel's count. Each was
  compiled into the same reader and its loop counted in the disassembly. Their
  files are not in this folder.
- **The first form of the recipe** wrote into `build/retail-physical` and
  guarded the shared resident with a stamp file. It was replaced when
  `Makefile.dc` turned out to link every resident again on each run
  (`force-build-id`, spec 8.2).
- **A build with no goal named**, before `.DEFAULT_GOAL` was set after the
  `include`: `make -n` listed 2,352 commands of `Makefile.dc`'s `all`. With
  the line where it is now the recipe builds its one module, and any other
  goal is an error.
- **The Skies black screen** (`console-2026-12-20.md`): the lease's `slow`
  test against SCI4's use of the port state's `slow`, and the new capture's
  register order against the delivered one's, both by reading the source.

## Not done

- No console run of anything in this folder.
- No package, no README for the owner, no VGA check: they belong to the build
  and the delivery (spec sections 11 and 12).
- No fixture in `tests/test_retail_package.py` for the gate's new branches.
  The four planted changes above were real builds. The fixtures are the
  build's (spec 8.3).
- No independent read.
- The sketch's modules were not delivered. Their build label is the tree's
  commit, `5a18ab4374a3`; the build's modules will carry their own.
