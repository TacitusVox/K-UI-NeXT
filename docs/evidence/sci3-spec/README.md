<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: SCI3 spec

For [sci3-spec.md](../../sci3-spec.md). Made 19 and 20 December 2026 (CST). The host check and the
deliberate faults ran against Main `fa29279`. The byte and stack counts were taken on the six readers
built from Main `187cea6`, whose reader sources and recipes are those of `fa29279` (spec 1.1). Host
checks and counts only. No console run. No game bytes: the card in the model holds generated blocks.

Tags as in the spec: [host] run on the host model in this folder; [count] counted from the compiler's
or the linker's output.

Everything here is prototype evidence, not repository code. Nothing in this folder is built by a
recipe, and no reader contains any of it.

## Files

| File | What |
|---|---|
| `sci3.c` | the reference sketch of the whole driver, as spec sections 4 to 9 and 11 describe it. The build writes `src/experimental/sci3/sci3.c` from the spec and may start from this file (spec 12.1). |
| `model.h` | the host model both drivers run on: the port's registers, PA7, DMA channel 1, the module's clock and reset, the interrupt mask, an SD card, and a record of the wire. It stops a run that breaks one of its rules (spec 15.1). |
| `stream_check.c` | the stream profile (Background readers): the scenarios compared with today's `sci_stream.c` and `sci_sd_bus.c`, and SCI3's own checks. |
| `block_check.c` | the block profile (Standard readers): the scenarios compared with today's `sd_reader.c`, `retail_sd.c` and `sci_sd_bus.c`, and SCI3's own checks. |
| `run.sh` | the host check. It builds today's files and the sketch on the model, with the flags the readers give them, runs the same scenarios through both and compares the transcripts. |
| `block.sh` | sourced by `run.sh`: the block profile's builds and comparisons. |
| `mutate.py` | the 48 deliberate faults. Each replaces one exact text in the sketch and refuses to run when that text does not occur exactly once. |
| `mutants.sh` | runs `run.sh` on every faulted copy. A fault counts as caught only when a check fails, not when the copy fails to compile. |
| `sketch_into.py` | links the sketch into a copy of a reader that the repository builds, with that reader's own compile and link commands. It writes nothing into the repository tree. |
| `sizes.sh` | the bytes of the six readers today and with the sketch, and the cost of each option. |
| `stack.sh` | the stack figures today and with the sketch, from the three scripts below. |
| `stack_gate.py` | the four Background readers: `tools/check_retail_stack.py`'s own loader and walker on both call graphs. |
| `stack_standard.py` | the two Standard readers: the measure each one's own gate uses. |
| `lent_depth.py` | the depth of the functions a lending reader lends to the save worker. It reports and does not judge. |

## Outputs

| File | What |
|---|---|
| `outputs/host-check.txt` | `run.sh`'s report: eight comparisons and the own checks of ten builds [host]. |
| `outputs/deliberate-faults.txt` | `mutants.sh`'s report: each fault, what it plants and how it was caught [host]. |
| `outputs/scenarios.txt` | the titles of the compared scenarios, taken from the transcripts' `==` lines: 37 for a stream reader that lends, 39 and 40 for the two block readers. |
| `outputs/sizes.txt` | `sizes.sh`'s report. For each reader, today and with the sketch: code and data bytes, bss bytes, and the bytes free below the stack [count]. |
| `outputs/stack.txt` | `stack.sh`'s report: each reader's worst path with the functions on it, and the lent functions' depths [count]. |

## Commands

From a clean checkout as `TREE` and a scratch directory as `WORK`:

    sh run.sh TREE sci3.c WORK/run > host-check.txt
    sh mutants.sh TREE sci3.c WORK/faults 4 > deliberate-faults.txt

`run.sh` needs a host C compiler with the address and undefined-behaviour sanitizers. It took about
17 seconds, and `mutants.sh` about three and a half minutes on four jobs.

From a checkout as `BUILT` in which the four reader recipes have been built, with the pinned sh-elf
toolchain on `PATH` (and `KOS_BASE` set when KallistiOS is not in `BUILT/.deps/kos`):

    sh sizes.sh BUILT sci3.c WORK/sizes > sizes.txt
    sh stack.sh BUILT WORK/sizes > stack.txt

The four recipes are `Makefile.vmu-native-background-compact`, `Makefile.native-standalone-general`,
`Makefile.vmu-native-vmu-lite-paced` and `Makefile.dc`. `stack.sh` reads the call graphs and stack
reports that `sizes.sh` leaves in its output directory, so it runs second.

## Key numbers

- Eight comparisons with today's driver give identical transcripts: 35 to 40 scenarios each, 1,252 to
  4,069 lines. Two or three lines in each are marked as different by design, and they differ as the
  spec's section 10 says [host].
- SCI3's own checks pass in all ten builds, 5 to 8 checks each [host].
- 48 of 48 deliberate faults are caught by a check [host].
- Each reader is 800 to 1,356 bytes smaller with the sketch. The bytes free below the stack go from
  0 to 96 today to 896 to 1,376 [count].
- The options cost: sliced waits 276 to 324 bytes, revival 320 to 324, both together 572, retry 56 to
  108 [count].
- No reader's own worst path is deeper. Background New goes from 224 to 192 bytes, Background Legacy
  from 252 to 212, the stand-alone New reader from 220 to 204, Plain Background from 220 to 208,
  Standard with Virtual VMU On from 768 to 664 of 1,232, and Standard with Virtual VMU Off from 1,108
  to 944 of 1,232 [count].
- Three lent functions are deeper on the save worker's stack with the sketch: the claim by 32 bytes in
  the Background readers and by 24 in Standard, the release by 8 in the Background readers, and the
  Standard reader's lent block read by 20. The deepest lent function goes from 24 to 32 bytes in the
  Background readers and from 64 to 84 in Standard [count].

## What this evidence is not

- None of it ran on a console. The model holds what today's driver and the records show of the
  hardware. It is not the hardware.
- The sketch readers were linked for their sizes and call graphs only. The steps a recipe runs after
  its link, the repository's gates and the save worker's stack gates were not run on them (spec 13
  and 18).
- The scheduler's host tests were not run with the sketch (spec 15.5).
