<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence for the unfinished run reader spec (Fable draft)

Saved 22 December 2026 (CST), when this thread stopped. The draft it belongs to,
[`../../run-reader-spec.md`](../../run-reader-spec.md), has sections 1 to 5 of a planned 18. Another thread
wrote the spec that was built and run, [`background-run-spec.md`](../../background-run-spec.md), with its
console result in [`bgrun-result.md`](../../bgrun-result.md). Nothing in this folder was built for or run on a
console [record].

## What is here

| File | What it is |
|---|---|
| `sketch.patch` | The design as source changes: 17 changed files and 2 new ones (`Makefile.native-standalone-run-test`, `src/loader/retail_resident_async_low_cold.ld`). It applies cleanly to `814d9fb7` and not to Main after it, where the other thread changed `sci3.c` and `retail_async.c` [host]. Its switches are `KUI_SCI3_RUN`, `KUI_SCI3_RUN_ROWS` and `KUI_COLD_INIT`, off unless the new make file sets them. sha256 `1c84e2b790e1b9332dca4366f26d054fc7490e9ea462a9d66dd36ac73b208625`. |
| `sizes.txt` | The five builds of the final sketch: bytes, free room below the hook stack, stack depth [count]. |
| `host/run_check.c`, `host/run_check.py` | The run reader's host check: 44 cases, run under undefined-behaviour and address sanitizers. `RUN_CHECK_ROOT=<tree with the patch> python3 host/run_check.py --output <dir>`. |
| `host/faults.py` | The 48 deliberate faults: `python3 host/faults.py <tree with the patch> <scratch dir> [name ...]`. |
| `host/run_demand.py` | The stand-alone reader's demand proof on SCI3, with runs off or on (`KUI_EXTRA_DEFS='KUI_SCI3=1 KUI_SCI3_RUN=1'`). |
| `host/final.sh` | The script that ran the last checks. Its paths are the session's scratch paths. |
| `estimate.py`, `estimate.txt`, `counts.txt` | The speed estimate from the records and the host model's counts [estimate]. |
| `results/` | The outputs listed below. |

## What was checked, and on which form of the sketch

The final sketch is `sketch.patch`. Its last change (21 December, 10:22 UTC) renamed the run's channel start
from `capture` to `launch` and moved the run guard in `kui_sci_stream_fetch` above the DMA test, so that
SCI3's own fault texts still apply.

On the final sketch [host]:
- The whole host check passed in both checking modes: 7,575 reads compared byte for byte, 225,782 run
  receptions, a lost byte at 6,495 positions (`results/run-check-final.txt`, `.json`).
- The counting mode ran (`results/counts-final.txt`; the same counts as `counts.txt`).
- 26 of the 48 deliberate faults had run, and all 26 were caught, when the session stopped
  (`results/faults-final-partial.txt`). The other 22 were not run on this form.
- The five builds in `sizes.txt`. With every new switch off the reader is stage 1 byte for byte
  (`results/off-equals-stage1.txt`).
- SCI3's own suite passed, including `stream-new-run = stream-old` (`results/test-sci3-final.log`), and
  78 of 78 SCI3 faults were caught (`results/test-sci3-faults-final.log`). Two of SCI3's faults are
  re-pointed by the patch and one has a twin, so the list has 78 faults where `814d9fb7` has 77.

On the sketch before that change [host]:
- All 48 deliberate faults were caught (`results/faults-before-reshape.txt`).
- The demand proofs passed with runs off and on (`results/demand-*-before-reshape.json`, `.log`).
- With the patch applied and its switches off, the stand-alone reader on today's driver, SCI3's stage 1
  reader and the Standard reader's three test modules of 20 December rebuilt to their recorded bytes. The
  reader-inputs digest moves with the patch (`results/unchanged-before-reshape.txt`). That file's last line
  is SCI3's fault suite failing on the first form; the change above is what fixed it.

Not run on the final sketch: the other 22 deliberate faults, the demand proofs and the rebuild of the other
readers.

## Known errors in the draft

- "In short", "Found on the way", item 2: of the three SCI3 faults, `revive-clears-foreign-fault` was left
  alone by moving the fetch guard, `foreign-channel-taken` was re-pointed, and `pin-not-latched` was
  re-pointed with the twin `pin-not-latched-run`. The draft says two were left alone and one re-pointed.
- Section 5.2 cites `sci3-spec.md` 8.5 for the reused state fields. That citation was not checked:
  `sci3-spec.md` says the base leaves those fields zero and section 11 says which option uses which.
- Section 5.10 credits `.native_dma_cold_init` to the Windows CE readers alone. The native DMA and PIO
  residents' linker scripts (`retail_resident_native_dma.ld`, `retail_resident_native_pio.ld`) have it too.
- `estimate.txt` prints "1 sectors".
