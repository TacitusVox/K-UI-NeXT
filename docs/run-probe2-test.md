<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Second run probe for Dead or Alive 2: build and delivery record (21 December 2026, CST)

Package `KUI-RunProbe2-DOA2-21DEC2026-0017CST-c48f9cad460c.zip`, 91,855 bytes, sha256
`8b599b916b7c05103f37e8fad11d0ceb0a22f03fb6e880e6b11942a1565818b4`. One console launch of Dead or Alive
2, asked for by the design study "SCI4 inside the Background reader" (section "Console tests") before
any spec is written. Console: not run yet.

- Source: `b48d47d6` (call rules, rows, checker, host test) and `c48f9cad` (one call in sixteen), on top
  of the first probe (`bfc0db8d`, record [run-probe-test.md](run-probe-test.md), result
  [run-probe-result.md](run-probe-result.md)).
- Package evidence: [evidence/run-probe2-test/](evidence/run-probe2-test/): the README in the ZIP, its
  inventory and sums, and `make_package.py`, which made the ZIP.

## What changed from the first probe [design]

The first probe ended every run at the game's next GD call, so 323 of its probes measured the gap to
that call, not the game's bus traffic. Here, while a probe runs, the game's EXEC, CHECK and drive status
calls (functions 2, 1 and 4) pass by: the reader does no work in them, as if the drive were seeking, and
the game runs on. A probe ends at a lost byte (a cut), at the full 64 KiB, at any other GD call (alive),
or at a passing call that finds the run already stopped. The first call that does not pass gives the port
back through SCI3's own end of a reception, as before. A GD call runs with interrupts masked [code], so
a game that masks the reader's interrupt cannot stall on a probe: its next call ends it. Probes arm on one
waiting call in sixteen (eight before), since each probe now holds the port longer.

## Checks [host]

`make -f Makefile.native-standalone-runprobe-test runprobe-gates` at `c48f9cad`, from a clean worktree
(and at `b48d47d6`, build `b48d47d6e534`, CRC `52aafd8c`, all PASS):

- Fit: `__retail_resident_bss_end` 0x8c007e94 against `__retail_hook_stack_bottom` 0x8c007ea0, 12 bytes
  to spare. The probe's state is one structure, so that one literal serves all its counters.
- Stack: `check_retail_stack.py` worst 212 of 304 with its 64-byte margin.
- Demand proof `tests/run_sci3_demand.py`: PASS (ubsan and asan-ubsan; the probe is not in them).
- Call rules `tests/run_probe_calls.py` (new): PASS, 14 cases, ubsan and asan-ubsan. `run_probe.c` built
  with `RUN_PROBE_HOST` against recording stubs for the reader and a model of SCI3's end of a reception:
  arming on exactly one candidate in sixteen (REQUEST, DRIVE and calls with nothing in flight are not
  candidates); EXEC, CHECK and DRIVE passing without reaching the reader; cuts found by a passing call
  and by the interrupt, in each length class and the full count; a request and an abort ending a live
  run; a reconfigured port; a channel the game took; four kinds of skip; a timer event going on to the
  reader; the overrun of each give-back taken back when the run was the probe's; and the three rows as
  printed. Seven deliberate mutations of the probe (sampling, who saw the cut, passing, the overrun
  taken back, row order, the early return, the late count) each fail its checks.
- Package: `runtime_package.py verify` PASS, build `c48f9cad460c`, payload 74,372 bytes, CRC `cd81b314`.
- Return page: `tools/check_runprobe.py` (schema v2) runs the linked report in the SH model (24 cases):
  the probe's three rows, then the reader's, no MMIO, no other call, no counter changed. The third row's
  five words are found by `offsetof` under the recipe's own flags (offset 728 in the region).
- Reader inputs: `tools/stage_distribution.py --print-reader-inputs` still gives `d26297d3…0634`, so no
  accepted reader needs rebuilding.
- K-UI: `check_gui_lines.py --installed-has 7423a8b` PASS. No K-UI in the package.
- ZIP: unpacked in a fresh directory, `sha256sum -c` OK, both modules verify, the probe module is the
  gate build byte for byte.

## Reading the return page

Three rows above the SD rows, in hex. A pair is two 16-bit counts in one word, the first in the upper
half.

| Row | Words |
|---|---|
| `RUN ARM IRQ REQ PASS BYTES` | probes armed / skipped; runs that stopped by themselves, seen first by the interrupt / by a passing call; live runs ended by a call that does not pass / by anything else (port reconfigured, channel taken); calls passed by; bytes of all probes |
| `CUT KB 0 1 2 4 8 16 32 F LATE` | runs that stopped by themselves, by length: under 1 KiB / 1-2, 2-4 / 4-8, 8-16 / 16-32, 32 and up / the full 64 KiB; then bytes past each probe's first KiB |
| `RDR IRQ CALL WAIT LVL INT` | the reader's own: blocks delivered by its interrupt, by GD calls, waiting calls, SCI levels put back after the game changed them, interrupt entries |

The last SD row may fall off the screen; it is not needed. Each probe adds one restart to the SD row's
CMD, and its overrun is taken back out of OVR.

## What the result decides [design]

The study's measure is the wire bytes per lost byte once a run is going: LATE divided by the cuts of
1 KiB and up (not counting the full count). Cuts under 1 KiB are the start of a run and are read apart.

- 6 KB or more per cut: write the spec for a run reader on DOA2.
- 2.5 to 6 KB: the owner's call.
- Under 2.5 KB: do not build runs for DOA2.

## Unmeasured

Everything on the console. The passing path runs on hardware for the first time on this launch. Loads
will be slower with the probe [inference]: the game waits while each count runs (up to 42 ms for 64 KiB
at 0.64 us a byte) and each count ends with one card restart; with about 190 probes that is seconds over
the first fight, not a speed result.
