<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Windows CE card reading, step 1: the faster block check (29 December 2026)

**Status: host-checked, not console-run.** Spec: [section 3](../../wince-card-stream-spec.md#3-step-1-the-faster-check). Switch: `KUI_CE_FAST_CHECK`, default 0.

`KUI-WinCE-Faster-Check-Test-29DEC2026-1052-CST-b05740c75bb8.zip`, 232,591 bytes, SHA-256
`f9a5b88af9b3fccb830db349a6a60929ce131fd489b33674eb23e02c7210009d`.

- `1-COPY/`: the measuring `ce-boot.kui` `b05740c75bb8` with the switch on (93,832 bytes, SHA-256 `0deac67595a8cc2c...`) and a blank `WCEDATA.BIN` of 8 slots.
- `2-BACK/`: the normal `ce-boot.kui` `3745ff510b53`.
- No K-UI. It needs `fd3df5a0f801`.
- Not in the ZIP: the everyday module with the switch, also built (84,056 bytes, SHA-256 `ccf75488bde810af...`). It follows if this run is good.

## What changed

| | Before | Now |
|---|---|---|
| Order of a block's bytes in memory | as the port delivers them, each byte reversed | as the card sent them (`SCMR.SDIR`, for the block's reception only) |
| Check, instructions for four bytes | 87, and the block written back | 26, nothing written [count, linked] |
| Tables | 256 bytes | 1,024 bytes |
| Free in the everyday reader | 1,248 bytes | 480 |
| Free in the measuring reader | 64 bytes | 320; its tables lie in the first page of its record, once Windows CE runs |

The CRC16 is the same, and every block is still checked. The CD music build refuses the switch; it does not have it yet.

## Checks

- **The loop as linked,** in both modules, in the SH-4 interpreter: 302 blocks each against a bit-by-bit CRC16; the block unwritten, other registers unchanged.
  The tables' fill and the whole check also ran as compiled calls.
- **The driver:** 512 seeded lives, 328,644 lines, identical with the switch off and on, and with the measuring module's late tables. A byte lost at each of 514 places. 5,484
  single changed bits, all found. If the receiver ignored the asked order, no block would get through, and none wrongly.
- **The whole reader:** its suites (170,156 and 215,606 checks) and 300 lives with 13 kinds of fault: the same results.
- **The measuring session** end to end with the switch: the tables are given once, in free room, and the record leaves them alone.
- **K-UI admission** of the module's own bytes: 7 cases on FAT32 and exFAT. Layout, stack, call and instruction checks pass.
- **Accepted readers, switch off:** 82 built again (the 24 Windows CE recipes, 58 of the regular games), all the same bytes; built with RC1's version text, which they carry. The 49 CD music
  modules are the delivered bytes of `227448f3f7fa`, and the normal `ce-boot.kui` is `3745ff510b53` but for that text. They were built from `d7fbae93`, before the CD music
  build's refusal; that refusal leaves the build commands of 8 of its recipes unchanged. Not rebuilt: the older files named in [an earlier round](../wince-cd-music-report-save/README.md#checks).
- **`make -k test`:** all pass but the three known to fail the same way on Main: `test-ce-gd-completion-lifecycle`, `test-ce-virtual-vram-copy`, `test-toy-test-switches`.
- **One independent read.** No fault found in the code. Taken from it: the refusal in the CD music build, and the check as a compiled call.

## Limits

- **Until Windows CE runs, the measuring module checks a byte at a time,** slower than before. A start may take a little longer. The everyday module has its tables from the first block.
- A kernel without room for the record gives no tables either. The three games here all gave a record on 29 December.
- The interpreter knows no cache and no time. The gain is modelled until the run.

## The console round

One launch each of Maximum Pool, Sno-Cross and Bust-A-Move 4, the control: it was smooth and lost no byte. The file of 29 December is the baseline. [README of the ZIP](package-README.txt).

`tools/wce_measure.py` now gives the cost of a block in reads that lost nothing (`clean_block`). Baseline, in interrupts: **76.6, 77.2, 77.0 and 77.7 us** in the four sessions. **To pass: at most 55.**
