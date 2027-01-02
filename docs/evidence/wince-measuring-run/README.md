<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Windows CE measuring run: delivery (29 December 2026)

**Status: console-run on 29 December: [results](console-results.md).** What it records and how: [docs/wince-measuring-run.md](../../wince-measuring-run.md).

`KUI-WinCE-Measuring-Run-29DEC2026-0042-CST-053d44333548.zip`, 232,859 bytes, SHA-256
`2b65728dab38a0ff8ce0477fc628e420fe3d47882d2688848e0fb2f97c31284d`.

- `1-COPY/`: `ce-boot.kui` `053d44333548` (`KUI_WCE_PROBE=3`, 94,080 bytes, SHA-256 `725a5932f8fed9ee...`) and a blank `WCEDATA.BIN` of 8 slots.
- `2-BACK/`: the normal `ce-boot.kui` `3745ff510b53` of the ZIP of 28 December 20:29 (slow window 16 to 64).
- No K-UI. It needs `fd3df5a0f801`.

## Checks

- **Reading unchanged:** the module is the accepted recipe plus the probe. The record's code is only in builds with `KUI_WCE_PROBE=3`.
- **Room:** the reader ends at `0x8c00dd80`, 64 bytes below its limit; deepest stack 384 of 528 bytes with a margin of 64. Layout, call and instruction checks pass.
- **Host test, end to end:** the start only once Windows CE runs, the interrupt table's entry, 24,676 samples round the ring, 801 reads, lost bytes, the save,
  the wait for Start (another pad holding Start, no answer, a wrong reply) and the decoder, entry by entry.
- **Driver names:** the decoder reads them from Maximum Pool's own kernel. Sno-Cross's and Bust-A-Move 4's were not at hand.
- **K-UI admission:** the module's own bytes, 7 cases on FAT32 and exFAT.
- **Other readers unchanged:** 82 accepted readers built again (the 24 Windows CE recipes, 58 of the regular games), all the same bytes. They carry the version text of
  RC1, so they were built with it. The 49 CD music modules are the delivered bytes of `227448f3f7fa`, and the normal `ce-boot.kui` is `3745ff510b53` but for that
  text. Not rebuilt: the older files named in [the round before last](../wince-cd-music-report-save/README.md#checks).
- **`make -k test`:** all pass but the three known to fail the same way on Main: `test-ce-gd-completion-lifecycle`, `test-ce-virtual-vram-copy`, `test-toy-test-switches`.
- **One independent read.** Nothing that blocks. Three corrections to the numbers were taken: the graphics DMA state is read before the reader restarts the
  card; bytes lost while Windows CE starts are not booked as one loss; ages past 343 s. Also taken: the pool's address is checked first, and the tool warns when its assumptions fail.

## Not checked

- The watchdog's interrupt on a console, or in any emulator with a Windows CE game.
- What the samples cost: about 3 to 5 us each by counting instructions, 190 a second. The report measures it.

## The console round

Three games, one launch each: Maximum Pool and Sno-Cross, and Bust-A-Move 4 as the control, because it runs smoothly and its report shows what that looks like.
KISS (Europe) with CD music Off, if the owner likes: only whether it starts. [README of the ZIP](package-README.txt).

    python3 tools/wce_measure.py WCEDATA.BIN --json report.json
