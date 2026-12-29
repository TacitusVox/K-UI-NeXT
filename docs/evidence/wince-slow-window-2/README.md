<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Windows CE readers: a shorter slow window, and two European discs (28 December 2026)

**Status: built, not run on a console.** The step proposed in [the study of the games' reads](../../wince-loading-runs.md#proposed-step).

`KUI-WinCE-Shorter-Slowdown-28DEC2026-2254-CST-96caf34c4214.zip`, 9,372,032 bytes, SHA-256
`b5ef1e027d3d32a222321d1903c52a2a0b4a1224daf5a0a024aaa4ab00ab6712`.

## What it is

- **One behaviour change:** after a lost byte a reader stays at 6.25 MHz for 2 blocks, up to 16 when losses follow within 8
  (`KUI_CE_SLOW_WINDOW=2 KUI_CE_SLOW_ADAPT=3`), where it was 16 and up to 64. In the 49 CD music modules and in
  `ce-boot.kui`, all of `96caf34c4214`. The recipes' defaults stay 16 and 2 until a console run decides.
- **Two new CD music modules, with the defaults (16 and 2):** `ce-cdda-f75dcac5de8c.kui` for KISS Psycho Circus (Europe, T40506D 50) and
  `ce-cdda-1955aeed9d30.kui` for Nightmare Creatures II (Europe, T-9502D-50), source `96caf34c`. A first run then tests the
  disc support alone. KISS's kernel has every derived value of the US disc's; Nightmare Creatures II's has Urban Chaos's sound build.
- **No K-UI.** It needs `fd3df5a0f801`, on the card since the ZIP of 28 December 20:29 (its diagnostics log says so).
- **`2-BACK/`**: the 50 files of that ZIP.

## Checks

- **The change is two bytes.** Built at both windows from one source, each of the 50 files differs only in the constant 16 -> 2 and
  the doubling's bound 1 -> 2, beside the build label and checksums. No size, address or memory use changes.
- **At the default window** the 49 CD music modules are the delivered bytes of `227448f3f7fa`, and `ce-boot.kui` is `3745ff510b53`
  but for the version text (`rc.2` for `rc.1`). So the new kernel records change no other module.
- **The accepted readers** (the reader-inputs hash moved): 83 built again, all the same bytes: the 24 Windows CE recipes and 59 readers of
  the regular games. Not rebuilt: Standard `9209cc9e1e42` and the older files named in [the last round](../wince-cd-music-report-save/README.md#checks).
- **All linked checks** (layout, instructions, stack, pinned bodies) pass for the 52 files.
- **Launch preparation** by K-UI's own source: 51 of 51 CD music modules, raw and 2048-byte DATA. With the discs' own kernels for World
  Party, KISS (US and Europe) and Nightmare Creatures II (Europe: 90 tracks, 93 of 96 map slots, so its three data files may
  lie in at most 6 pieces); the test's stand-in for the rest. `ce-boot.kui` was not put through it: its two bytes are not in what K-UI reads.
- **Host suites at the new window:** the driver's and the reader's, SCI3's Windows CE suites with the music by runs, and 933 requests
  with card and port faults on both drivers with the same results. Two tests had to change, not their subject: one took its
  programmed reception at the tenth block of the window, one let a cancelled stream shift the next request's random numbers.
  At the default window the same suites pass.
- **The kernel records:** the tool agrees with the header from the five kernels at hand; 35 kernels pass the group's tests.
- **`make -k test`:** all pass but the three known to fail the same way on Main: `test-ce-gd-completion-lifecycle`,
  `test-ce-virtual-vram-copy`, `test-toy-test-switches`.
- **One independent read.** Nothing against the change. Its two points are taken: with music, a window of 2 can be used up by the
  music's blocks before the lost block is read again, which costs at most one retry more of 8 and never wrong data (the plan
  said otherwise); and the plan's text on the European discs was out of date.

## The console round

Four games and one control, one launch each ([README of the ZIP](package-README.txt)). **Maximum Pool** has no CD music: it runs on
`ce-boot.kui` with CD music Off and needs one photo of its end page. **Super Runabout** loses the most bytes. The control is
**Worms World Party**, because every Windows CE reader on the card is replaced.

- **Pass:** nothing slower, no gap in the music. Compare Super Runabout's report with slots 96 to 99 of
  [the last round](../wince-cd-music-report-save/README.md#console-results-28-december-2026-late-evening): 106 lost bytes per 1,000 blocks, 50% at 6.25 MHz.
  The share at 6.25 MHz should fall; more lost bytes are expected, and too many would undo the gain.
- **Not known:** the gain. The estimate is 9 to 35% per 64 KiB, and nothing below 16 blocks has been measured.

Packed by [package.py](package.py); [inventory](package-INVENTORY.json), [checksums](package-SHA256SUMS.txt).
