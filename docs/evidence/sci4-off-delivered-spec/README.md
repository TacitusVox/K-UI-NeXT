# Evidence for the spec of SCI4 in the distributed Virtual VMU Off reader (20 December 2026)

What [`docs/sci4-off-delivered-spec.md`](../../sci4-off-delivered-spec.md) rests on.
The module of that spec is not built and not delivered. This folder holds a
sketch of the tool as a patch, the host checks run on that sketch, and the
scripts that made them.

**Nothing here ran on a console.** Every output in this folder is a host run:
a build, a comparison of bytes, a count from the linker, or K-UI's own
admission code run on the host. What the console said about the driver itself
on 20 December is in
[`../sci4-off-test/console-2026-12-20.md`](../sci4-off-test/console-2026-12-20.md).

## The sketch

`sketch.patch` (sha256 `5ad935a7…226e`) applies to commit `7ce090c0` on branch
`claude/project-thread-f3qmr9`. It adds two files and changes one:

| File | What the sketch does there |
|---|---|
| `tools/build_sci4_physical.py` (new) | The tool of spec section 7: replays the distributed `retail-physical.kui`, exchanges the SCI resident's driver for SCI4, and accounts for every other byte. |
| `tests/test_sci4_physical_account.py` (new) | The account's rule on made-up words, and the rule run again on a folder the tool wrote. |
| `Makefile.retail-physical-sci4-test` | One optional variable, `KUI_SCI_BUILD_ID`: the build text of the exchanged resident. Unset, the recipe's commands are unchanged. |

The tool takes the driver, the recipe and the layout gate from a commit and
names the module after that commit. So the patch has to be committed before
`collect.sh` runs:

    git apply docs/evidence/sci4-off-delivered-spec/sketch.patch
    git add -A && git commit -m "sketch"

The outputs here were made at a local commit, `f2f39f983023`, which is not
pushed. A commit made from the patch by someone else has another hash, so its
module carries another label and has another sha256. Sizes, counts and every
comparison below do not depend on the label, which always has twelve
characters. The build writes these changes as commits of its own (spec
section 12).

## Files

| File | What it is | Tag |
|---|---|---|
| `collect.sh` | Regenerates every output below from a tree with the patch committed; with the argument `faults` also `tool-faults.txt`. Exit 0 on 20 December, 2 minutes 30 seconds with the faults. | [host] |
| `tool.txt`, `summary.py` | The tool run twice: the figures of its record, then the two outputs compared file by file. The module, every `.bin`, `account.txt` and `qualification.json` are identical. Ten kept `.elf` differ in their debug sections only and four `.map` in the names LTO gives its partitions per run. | [host] |
| `qualification.json` | The first run's whole record. | [host] |
| `account.txt` | Every word in front of the residents that differs from the parent's: 2 sizes and 105 addresses, each with the symbol it belongs to. | [host] |
| `account-test.txt` | `tests/test_sci4_physical_account.py`: 5 kinds of word accepted, 9 refusals, and the rule run again on the tool's output with the recorded counts. | [host] |
| `sizes.txt` | Code, BSS, free room and the functions whose sizes differ: the parent's SCI resident, the new one, and the three builds the console ran on 20 December. By [`../sci4-spec/sizes.py`](../sci4-spec/sizes.py). | [host] |
| `tested.txt` | The new module's four residents against the build whose SCI4 module (`906a8351…`) the console ran on 20 December, by [`../sci4-off-spec/compare_distributed.py`](../sci4-off-spec/compare_distributed.py): every differing run is version or build text, or an address that moved by the 4 bytes that text grew. No other difference. Then the size of the part in front of the residents in both, and the texts the tested module's stage has that this one has not. | [host] |
| `admission.txt` | K-UI's own two checks for a Virtual VMU Off Standard module, cut out of the source of K-UI `8132389774cc` and of the test K-UI `90dc5a7618f5` by [`../sci4-off-spec/admission.py`](../sci4-off-spec/admission.py), run on the new module with the distributed one as reference. | [host] |
| `stage-objects.txt`, `stage_objects.py`, `replay_tree.py` | The stage's thirteen objects as compiled, section by section. The parent's tree against the same tree after the exchange: twelve are the same and the thirteenth differs only in the embedded residents. The parent's tree against the tree whose module the console ran: nine are the same, among them the four that bring up and read the card. `replay_tree.py` leaves the tool's tree on disk for this. | [host] |
| `tool-faults.txt`, `tool_faults.py` | Nine faults planted while the tool runs. Each is stopped by its own check; a run without a fault passes first. | [host] |
| `unchanged.txt` | With the patch in the tree: the reader-inputs digest; the driver file against `ed076f3b`; the three test modules of 20 December rebuilt to their recorded bytes by the changed recipe; the seven distributed SD readers rebuilt to the distribution's bytes by `tools/build_vga_sd.py`. | [host] |

## To reproduce [host]

With the SH-4 toolchain on `PATH` and KOS's `environ.sh` sourced, in a tree
at `7ce090c0` with the patch committed:

    docs/evidence/sci4-off-delivered-spec/collect.sh /tmp/out faults

`collect.sh` takes its helper scripts from the folder it is in, so it can be
called from another checkout than the one it runs in.

## What was tried once and is not a script

- **The exchange by hand**, before the tool existed: the reader's recorded
  source with Main's VGA stage in a worktree, the three files copied in, the
  recipe run. It gave the sizes this folder records.
- **A first form of the account** took the module's own length as a second
  size. No word holds it: both size words are the stage's length, in the entry.
  The rule now names that one size.
- **A first form of the tool** compared the parent's directory before and
  after the exchange instead of setting the parent's files aside. The files
  are now copied out before the exchange is built.
- **Linked functions instead of objects.** A comparison of the two linked
  stages function by function reported differences that were only the
  distance between two functions. The comparison of objects before the link
  (`stage_objects.py`) has no such noise.
- **The package audit** (`tools/check_retail_physical.py`), on the hand-made
  tree: on the parent's directory and on the exchanged one. It refuses both
  with the same sentences. The recorded source's own audit asks for clean
  committed source and, with `--allow-dirty`, for the ordinary layout; the
  branch's audit says the image "lacks exact current compile provenance:
  resident-scif". So it is no gate for this module (spec 9.5).

## Not done

- No console run of anything in this folder.
- No package and no README for the owner: they belong to the build and the
  delivery (spec sections 11 and 12).
- No independent read.
- The package audit is not in `collect.sh` and was not run on the sketch's
  module as the tool writes it (see above for the one try by hand).
- The sketch's module was not delivered. Its label is the local commit
  `f2f39f983023`; the build's module will carry its own.
