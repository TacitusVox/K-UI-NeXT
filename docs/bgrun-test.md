<!-- SPDX-License-Identifier: GPL-3.0-only -->
# The run reader on Dead or Alive 2: build and delivery record (21 December 2026, CST)

Package `KUI-RunReader-DOA2-21DEC2026-0835CST-a3dd159b5f96.zip`, 137,537 bytes, sha256
`1b56d6bb3d99915b6ac129f6321325e315f732e1888eace6109e2ae29165ba52`. Two console launches of Dead or Alive 2:
SCI3 stage 1 (the control) and the run reader. Spec: [background-run-spec.md](background-run-spec.md).
Console: not run yet.

- Source: `a3dd159b` on `claude/project-thread-8rz2bd` (Main already merged), built with
  `make -f Makefile.native-standalone-bgrun-test KUI_BG_RUN=1 BUILD_ID=a3dd159b5f96` from a clean tree.
  Later commits on the branch change tools and records only.
- Package evidence: [evidence/bgrun-test/](evidence/bgrun-test/): the README in the ZIP, its inventory and
  sums, and `make_package.py`, which made the ZIP.

## The modules

| Folder | Build | Payload | CRC32 | What |
|---|---|---|---|---|
| `1-CONTROL` | `2b6b9115bd54` | 73,492 | `f5a42ddf` | SCI3 stage 1 as delivered on 20 December (its `2-SCI3`), byte for byte |
| `2-RUNS` | `a3dd159b5f96` | 76,104 | `37cf5d3f` | the run reader |
| `RELEASE-COPY` | `5032d31d211d` | 72,784 | `c3e5a00e` | the release's file, for putting back |

The control is the code under test with its switch off: `KUI_BG_RUN=0 BUILD_ID=2b6b9115bd54` at `a3dd159b`
rebuilds the delivered SCI3 stage 1 module byte for byte [host].

## How it fits [code; host]

The sketch was 664 bytes over (spec 5). The launch-only adoption code, `kui_retail_resident_init`, now runs
from the region's two receive areas, which nothing touches before the first SCI reception: its first
half (360 bytes) in `area0`, the rest (412 bytes, `resident_init_rest`) in `area1`
(`src/loader/retail_resident_bgrun.ld`). The image ends inside `area1`; the BSS begins there. The stage,
built with the same switch, accepts an image that ends in the region (`native_standalone_reader_stage.inc`)
and, after the bootstrap, compares the reader's bytes below the region only (`retail_stage.c`): the region
is live state from adoption on. The init's last purge starts at the region. Only `_start` calls the
cold code; it calls nothing in the cold areas but its own second half. The linker warns "symbol in
unexpected section" for the cold code's calls (SH relaxation left them as `jsr`); harmless.

## Checks [host]

- Fit: `__retail_resident_bss_end` `0x8c007e4c` against the stack at `0x8c007ea0`: 84 bytes to spare.
- Stack: `check_retail_stack.py` worst 228 of 304 with its margin; `test_retail_stack_graph.py` OK.
- Package: `runtime_package.py verify` PASS for all three modules; the ZIP unpacked fresh, `sha256sum -c`
  OK, `2-RUNS` is the gate build byte for byte.
- Off build: `KUI_BG_RUN=0` rebuilds SCI3 stage 1 (above), so neither delivered recipe nor the control
  changed.
- Driver half: `tests/run_bgrun.sh` (14 scenarios, 0 failures; SCI3's stream unchanged with runs compiled
  in) and `tests/bgrun_faults.py` (33 of 33 caught), at `a955fa2f`; `sci3.c` has not changed since.
- Scheduler half (new, spec 6.4): `tests/run_bgrun_demand.py`, the stand-alone demand proof with runs on.
  Every check passes, UBSan and ASan+UBSan: 17 and 15 byte-exact requests, CRC retry, a foreign channel,
  five route losses, three cancellations. Runs served 4,245 blocks in 105 runs (UBSan) and 3,737 in 92
  (ASan+UBSan). The demand proof without runs (`tests/run_sci3_demand.py`) still passes.
- Return page: `tools/check_bgrun_report.py` runs the linked report in the SH model (24 cases): the two SD
  rows, then `RUN ARM SHORT BLK SKIP` and `RDR IRQ CALL WAIT`, no MMIO, no other call, counters unchanged.
  SCI3's own report check refuses this module by design: its third row is replaced.
- K-UI: `check_gui_lines.py --installed-has 63b5e1f4` (the stand-alone admission) PASS on the installed
  `90dc5a7618f5`; `8132389774cc` ran SCI3 stage 1 and the probes. No K-UI in the package.

## Not checked

- The cold adoption code has not run anywhere but in the compiler's and linker's output; the first
  launch is its first run. The README tells the owner what to photograph if the game does not start.
- No host model runs the game's own DMA or bus traffic; how far runs get in the introductions is the
  console test's question.
