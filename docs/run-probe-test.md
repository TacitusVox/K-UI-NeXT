<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Run probe for Dead or Alive 2: build and delivery record (20 December 2026, CST)

Package `KUI-RunProbe-DOA2-20DEC2026-2232CST-bfc0db8dabdd.zip`, 91,619 bytes, sha256
`4c31827f94dc3616f3721c925fa32410374471207029556c089f33cdfc9ff3bc`. One console launch of Dead or Alive
2, asked for by the design study "Background reading at wire speed" before any spec is written. Console:
not run yet.

- Source: `bfc0db8d` (`src/experimental/runprobe/run_probe.c`, `Makefile.native-standalone-runprobe-test`,
  `tools/check_runprobe.py`).
- Package evidence: [evidence/run-probe-test/](evidence/run-probe-test/): the README in the ZIP, its
  inventory and sums, and `make_package.py`, which made the ZIP.

## What it measures [design]

How long the card can keep sending, unattended, inside the game, before the game's own bus traffic cuts
the run (the receiver loses a byte) or the game's next GD call comes. After one EXEC or CHECK in eight
that leaves a block in flight, the probe waits for that block (it stays ready for the game), then
clocks the card on with channel 1 taking RDR into one fixed word for up to 64 KiB. Its end is a lost
byte (cut), the full count, or the next GD call (alive). Bytes the channel took are the run's length.
The probe continues the open stream, so no length includes the card's first wait. The next GD call
gives the port back through SCI3's own `finish()` (channel restore, drain, module reset, fast setting);
the driver then stops and restarts the card at the block the game needs, as after any overrun.

## How it is linked [host]

A test recipe on stage 1's SCI3 stand-alone reader (`Makefile.native-standalone-sci3-test`, 128-slot
map). `-D` renames four public functions in the one object that defines each
(`kui_retail_async_call`, `kui_retail_async_after`, `kui_retail_sdk_sci_dispatch` in `retail_async.c`;
`kui_sci_stream_stats` in `sci3.c`), and `run_probe.c` defines those names in front of them. A rename
that did not land would be a second definition, so the link proves them. No delivered source or recipe
changes: `tools/stage_distribution.py --print-reader-inputs` still gives `d26297d3…0634`, the digest in
`config/distribution.json`, so no accepted reader needs rebuilding.

## Checks [host]

`make -f Makefile.native-standalone-runprobe-test runprobe-gates` at `bfc0db8d`, from a clean worktree:

- Fit: `__retail_resident_bss_end` 0x8c007e80 against `__retail_hook_stack_bottom` 0x8c007ea0, 32 bytes
  to spare. The probe's state and counters are 54 bytes of BSS; its code is mostly inlined into
  `kui_retail_resident_dispatch`.
- Stack: `check_retail_stack.py` worst 216 of 304 with its 64-byte margin (the same terminal-report path
  as stage 1). The SDK SCI route reaches the probe's interrupt front (a 4-byte frame) before the reader's
  dispatch (12) and `kui_retail_async_irq`; 16 + 4 + 12 is inside the 44 the walk adds for the entry.
- Demand proof `tests/run_sci3_demand.py`: PASS (ubsan and asan-ubsan models; the probe is not in them).
- Package: `runtime_package.py verify` PASS, build `bfc0db8dabdd`, payload 74,344 bytes, CRC `4a046386`.
- Return page: `tools/check_runprobe.py` runs the linked report in the SH model (24 cases): the probe's
  three rows, then the reader's three, the right words and counts, no MMIO, no other call, writes to the
  caller's stack only, and neither the reader's nor the probe's counters changed. The stage 1 audit
  `check_native_stream_report.py` refuses this build by design: it expects the reader's rows alone.
- K-UI: `check_gui_lines.py --installed-has 7423a8b` PASS (the stand-alone reader's admission, as stage 1);
  the owner's K-UI `8132389774cc` also contains it. No K-UI in the package.

## Reading the return page

Three rows above the SD rows, in hex:

| Row | Words |
|---|---|
| `RUN ARM IRQ FOR SKIP BYTES` | probes armed; ended by the SCI interrupt; channel found reprogrammed by the game (no length); skipped (block not ready, port or channel busy); total bytes of all measured runs |
| `CUT KB 0 1 2 4 8 16 32 FULL` | runs ended by a lost byte, by length class; FULL is the runs that took all 64 KiB |
| `LIVE KB 0 1 2 4 8 16 32` | runs still going at the next GD call, by length class |

Each histogram word holds two 16-bit counts, the first in the upper half: word 1 is under 1 KiB and
1-2 KiB, word 2 is 2-4 and 4-8 KiB, word 3 is 8-16 and 16-32 KiB, word 4 is 32 KiB and up and (CUT only)
FULL. A probe still open at the return page is in ARM and in no length row: ARM = FOR + all CUT + all
LIVE + at most one. Each probe adds one to the SD row's CMD (one restart), and its overrun is taken back
out of OVR.

## What the result decides [design]

Per the study:

- Runs mostly alive at the next call, or cut at 16 KiB or more: write the spec for Background at wire
  speed on DOA2.
- Cut between 8 and 16 KiB: the owner's call.
- Cut before 8 KiB: do not build runs for DOA2.

## Unmeasured

Everything on the console. The probe's hardware path (arming, the stop, the give-back through
`finish()`) runs for the first time on the launch; no host model covers it. Loads may be a little
slower with the probe (one restart per probe, and a pending request waits for the next GD call while a
probe runs) [inference]; the launch is not a speed test.
