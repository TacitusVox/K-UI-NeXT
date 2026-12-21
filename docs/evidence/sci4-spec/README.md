# Evidence for the SCI4 spec (20 December 2026)

What [`docs/sci4-spec.md`](../../sci4-spec.md) rests on. SCI4 is not built. This
folder holds a sketch of it as a patch, the host checks run on that sketch and
the console record the spec's estimates start from.

**Nothing here ran on a console as SCI4.** Every line tagged [host] is a host
check: a model, a count from the compiler or the linker, or a run of the
reader's own code on the host. Lines tagged [console] are records of today's
delivered software.

## The sketch

`sketch.patch` (sha256 `7ffdbf06…9044`) applies to commit `aa3649d` on branch
`claude/project-thread-f3qmr9`:

    git apply docs/evidence/sci4-spec/sketch.patch

It changes four files and adds one:

| File | What the sketch does there |
|---|---|
| `src/experimental/sci3/sci3.c` | The `KUI_SCI4` switch: SCI4's feed, the bit-order request around the capture, the question asked with a data token, and a TDRE read wherever the transmitter has been turned on. With the switch off the file compiles to SCI3's bytes. |
| `tests/sci3_model.h` | The model learns the bit-order bit: a console that honours it and one that ignores it; the bit may change only with the port stopped; the port may start only one bit interval after a change; turning the transmitter on forgets earlier flag reads (`strict_witness`). |
| `tests/test_sci3_block.c` | SCI4's own check (`bit_order`), and the two lent-port scenarios told what the reader's own reads would have learnt. |
| `tools/check_native_vmu_only.py` | The capture audit's twin for SCI4: the marker, the stated credit bound, the bound and the uncached alias in the feed's body. |
| `Makefile.vmu-native-vmu-lite-paced-sci4-test` (new) | A test recipe: the SCI3 Standard test recipe with `-DKUI_SCI4=1`. |

The patch is a sketch for measuring and checking the design. It is not the
build: the build writes these changes as commits of their own (spec section
15).

## Files

| File | What it is | Tag |
|---|---|---|
| `sizes.py`, `sizes.txt` | Code, BSS and free room of the Standard reader's resident with today's driver, SCI3, the sketch, and the sketch without the question; the functions that differ. | [host] |
| `gates-sketch.json` | `tests/run_sci3_standard_gates.py` on the sketch's module: the capture audit, the resident and worker stack walks, the frame sums. Exit 0. | [host] |
| `host.sh`, `host.txt` | The delivered block reader, SCI3 and the sketch through the 39 scenarios of `tests/test_sci3_block.c` on one model, then their own checks. Exit 0. | [host] |
| `faults.py`, `faults.txt` | 19 deliberate faults in the sketch, each through `host.sh`. 19 of 19 caught. | [host] |
| `audit-faults.txt` | Two faults the host model cannot see (the cached address, the short credit bound), refused by the linked module's audit. One-off builds. | [host] |
| `sci3-unchanged.txt` | With the sketch in the tree: SCI3's module is byte-identical to the recorded one, `make test-sci3` and `make test-sci3-faults` (48 of 48) pass, the reader-inputs digest is unchanged. | [host] |
| `pace.c`, `pace.txt` | A host run of the reader's own pacing code (`src/core/retail_pace.c`, unchanged): what it grants at a given cost per sector. | [host] |
| `return-page-2026-12-20.md` | The owner's photograph of the Standard reader's return page after Dead or Alive 2, read field by field, with the earlier records of the same page; and the diagnostics file the owner saved after it (the image's size, the Virtual VMU setting, the K-UI build). | [console], today's reader |

## To reproduce [host]

With the SH-4 toolchain on `PATH` and `KOS_BASE` set, at `aa3649d` with the
patch applied:

    make -f Makefile.vmu-native-vmu-lite-paced-sci3-test KUI_SCI3=0 BUILD_ID=7bb47ec8a800
    make -f Makefile.vmu-native-vmu-lite-paced-sci3-test KUI_SCI3=1 BUILD_ID=7bb47ec8a800
    make -f Makefile.vmu-native-vmu-lite-paced-sci4-test KUI_SCI4=1 BUILD_ID=7bb47ec8a800
    python3 docs/evidence/sci4-spec/sizes.py "today=build/native-vmu-lite-paced-sci3-test/sci3-0" \
        "SCI3=build/native-vmu-lite-paced-sci3-test/sci3-1" \
        "SCI4=build/native-vmu-lite-paced-sci4-test/sci4-1"
    python3 tests/run_sci3_standard_gates.py build/native-vmu-lite-paced-sci4-test/sci4-1
    docs/evidence/sci4-spec/host.sh
    python3 docs/evidence/sci4-spec/faults.py
    cc -std=c11 -Iinclude docs/evidence/sci4-spec/pace.c src/core/retail_pace.c -o pace && ./pace
    make test-sci3 && make test-sci3-faults
    python3 tools/stage_distribution.py --print-reader-inputs

The sketch's module from the third command: 262,068 bytes, sha256
`cea97e8f4a82c8df5bb9e624af9ebb38fbfa7ab7291367d55ad6b4ed926270d7`. It is a
measuring build and was not delivered.

## What was tried once and is not a script

- **The sketch without the question** (`sizes.txt`, last row): `AS_SENT`
  fixed at 1, `ask` and the asking lines of `data` removed. The question
  costs 108 bytes of code and 96 bytes of free room.
- **The audit faults** (`audit-faults.txt`).
- **K-UI's binding generator** on a build of the sketch:
  `python3 tools/native_standard_manifest.py --build <build> --header <h> --report <json> --allow-dirty`
  answered `PASS` (payload 262,004 bytes, profile offset 123,296). It needs
  `--allow-dirty` here because the sketch is not committed. The delivery's
  run is from a clean commit (spec section 14).

- **SCI3 under the careful flag rule.** The block test built from the
  sketch's files with `m.strict_witness = true` for every build: SCI3
  (`KUI_SCI4` off) stops at the model's rule "a flag is cleared only by
  writing 0 after it was read as 1" in its first captured block; SCI4 passes
  all 39 scenarios. SCI3's capture clears TDRE on a read made before the
  transmitter was stopped (spec section 17).

- **The feed's instruction counts** (spec 6.7), read from
  `sh-elf-objdump -d` of the sketch's `resident-sci.elf`: `_feed_read` is
  168 bytes at 0x8c00480c. From the read of the count (0x8c004844) to the
  write that clocks the next byte (0x8c004874) the taken path has nine
  instructions and no register read. From that write to the first read of
  the count for the new byte it has 43, with one read through the uncached
  alias (0x8c004876) and one of SSR (in `_wait_flag`).
- **Which K-UI the console runs** (spec 1.1, 14): the diagnostics file's
  first line, GitHub's comparison of commit `8132389774cc` with each line of
  `docs/gui-lines.json` (Main is 178 commits behind it and has nothing it
  lacks; the regular-games line is 34 ahead of it), and that line's own
  `docs/gui-lines.json` and binding header, read through `gh api` on
  20 December.
- **The merge the test K-UI needs** (spec 14): in a scratch worktree at the
  regular-games line's head (`2236bae`), `git merge --no-commit --no-ff
  aa3649d` went automatically, and `tools/stage_distribution.py`'s reader
  digest was `8d89cc28…405c` before and after. The merge was aborted and the
  worktree removed. No K-UI was built.
- **The K-UI binding files are not reader inputs**:
  `stage_distribution.reader_input_paths()` holds neither
  `src/core/native_vmu_standard.c` nor
  `resources/updater-bindings/vga-standard.h` nor
  `tools/native_standard_manifest.py`. It does hold `tools/build_vga_sd.py`.

## Not done

- No console run of SCI4, of the sketch or of SCI3's Standard reader.
- The whole `check_native_vmu_only.py` audit, the VGA check, `check_gui_lines`
  and the K-UI build belong to the build and delivery steps. The test
  K-UI's recognizer entry (spec 14) was not written or compiled.
- The intermediate of the first source commit (spec 15.1) was not built.
- The sketch was measured in the Standard reader's recipe only
  (`Makefile.vmu-native-vmu-lite-paced`). SCI4 is not defined for any other
  reader.
