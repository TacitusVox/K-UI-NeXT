# Build record: SCI4 in the distributed Standard reader without the virtual VMU (20 December 2026)

The build of [`docs/sci4-off-delivered-spec.md`](../../sci4-off-delivered-spec.md) section 12, commits 1
and 2, recorded as its commit 3. **Not run on a console.** Every output here is a host run.

## What was built [host]

| Commit | What |
|---|---|
| `b2ea1f9d` | `Makefile.retail-physical-sci4-test`: `KUI_SCI_BUILD_ID` (spec 8) |
| `9209cc9e` | `tools/build_sci4_physical.py`, `tests/test_sci4_physical_account.py`, `Makefile`'s `test-sci4-physical` (spec 7 and 9.2). The tool and the test are the sketch's files unchanged. |

Main was `fa292790` when the build started, and the branch contained it: no merge was needed.

The outputs below are what [`collect.sh`](../sci4-off-delivered-spec/collect.sh) of the spec's folder
wrote when it ran with `faults` in a clean worktree at `9209cc9e1e4215e6e676af4252df06f6bbc022c2`: exit
0 after 143 seconds at four jobs. The tool ran three times at that commit: twice inside `collect.sh`, and
once more (`--revision 9209cc9e1e42…`) for the module that is delivered. All three gave the same module,
and the third gave the same `qualification.json`.

## The module

| | |
|---|---|
| File | `retail-physical.kui`, 100,284 bytes |
| sha256 | `3110e06f0b1ea7f6993bec50a52c8bf7126d52b1a49cbd1840a2421b94c7fc18` |
| Envelope | build `9209cc9e1e42`, payload 100,220 bytes, CRC32 `08A51045` |
| Parent | `fa0ef2183584baba718a3910cb1a712fae907be8adc19dd7963f70a6e21d76f6`, the distributed file, reproduced by the tool before the exchange |
| SCI resident | 10,352 bytes, sha256 `9beda780…1815`, names `BUILD 9209cc9e1e42` once; the parent's was 11,140 bytes |
| SCIF, IDE, SCIA residents | the parent's bytes: `f0e778a0…`, `8f6a542f…`, `fe758a9f…` |
| K-UI's log line | `Package 9209cc9e1e42 (100220 bytes)` |
| Return page of a Standard launch from the SD card on the SCI port | `K-UI V2.0.0 LAUNCH`, `BUILD 9209CC9E1E42` |

The stage and the three other residents keep `BUILD f8807cb16561`: five label texts in the module, one
of them new, in the SCI resident.

## The stop rules of spec 12.3

| Rule | Result | Where |
|---|---|---|
| The tool stops at no step; two runs give one module | Three runs, exit 0, one module. The second run's other differences are build-log order, debug sections of ten `.elf` and LTO names in four `.map` | [`tool.txt`](tool.txt) |
| The figures are the sketch's but for the label | Module 100,284 bytes, payload 100,220, 56,504 in front of the residents, SCI resident 10,352, the three retained residents' sha256, 2 size and 105 address words, stack 976 of 1,232, `_capture` 552 bytes and a leaf. `account.txt` is the sketch's line for line | [`qualification.json`](qualification.json), [`account.txt`](account.txt) |
| The comparison with the tested module shows only text and moved addresses | 0 runs of any other kind in the four residents. In the SCI resident 25 runs differ, 5 text and 20 addresses; the sketch had 26 and 6, because how the label's twelve characters split into runs against `ed076f3bb0fb` depends on the label | [`tested.txt`](tested.txt) |
| Both K-UI builds admit the module as the parent | `8132389774cc` and `90dc5a7618f5`: every answer as the parent's | [`admission.txt`](admission.txt) |
| Each planted fault is caught by its own check | 9 of 9 | [`tool-faults.txt`](tool-faults.txt) |
| What must not move | Reader-inputs digest `e3d7cf57…f273`; `sci3.c` is the file of `ed076f3b`; the three test modules of 20 December rebuilt by the changed recipe to their recorded bytes; the seven distributed SD readers rebuilt to the distribution's bytes | [`unchanged.txt`](unchanged.txt) |
| A merge of Main touching the driver, recipe, gate or tools | No merge | |

The account's own test passed on made-up words and again on the first run's output
([`account-test.txt`](account-test.txt)). `make test-sci4-physical` passes.

## Before the package (spec 12.4)

- Main `fa292790` is contained in the branch.
- VGA: `make test-game-vga` passes at `9209cc9e` ([`test-game-vga.txt`](test-game-vga.txt)). It tests
  today's source. For this module's own stage the account stands: the catalog and the handoff's
  instructions are among the unchanged words, the seven moved addresses of VGA data moved with it, and the
  tool requires `_kui_native_vga_handoff` and `_native_vga_profile` in the linked stage.
- The stage's objects: [`stage-objects.txt`](stage-objects.txt), the same result as the spec's.
- Sizes: [`sizes.txt`](sizes.txt), the same as the spec's.

## Not done

- No console run.
- The package audit `tools/check_retail_physical.py` was not run (spec 9.5).
- No independent read of the tool or of this record.
