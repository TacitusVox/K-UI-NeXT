<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Run probe on Dead or Alive 2: result (20 December 2026, CST)

One launch of `KUI-RunProbe-DOA2-20DEC2026-2232CST-bfc0db8dabdd.zip` ([build record](run-probe-test.md)),
photographed by the owner at 11:00 PM CST. Return page `RET`, `BUILD BFC0DB8DABDD`. No stop page.
The photo is not in the repository.

## The rows [console]

| Row | Shown | Decoded |
|---|---|---|
| `RUN ARM IRQ FOR SKIP BYTES` | `00000178 0000002C 00000000 00000000 00037D50` | 376 probes; 44 ended by the SCI interrupt; 0 foreign; 0 skipped; 228,688 bytes in all |
| `CUT KB 0 1 2 4 8 16 32 FULL` | `00230001 00020003 00030000 00000000` | under 1 KiB 35; 1-2 KiB 1; 2-4 KiB 2; 4-8 KiB 3; 8-16 KiB 3; 16 KiB and up 0; full 0 (44) |
| `LIVE KB 0 1 2 4 8 16 32` | `01430000 00010000 00080000 00000000` | under 1 KiB 323; 2-4 KiB 1; 8-16 KiB 8; others 0 (332) |
| `SD DMA PIO CMD KEEP` | `00010275 00000026 00000376 00000061` | 66,165 blocks by DMA; 38 by PIO; 886 commands (376 of them the probes' restarts); 97 kept |
| `SD OVR CRC TOK FOR` | `0000018D 00000000 00000000 00000000` | 397 overruns (the probes' own taken out); no CRC, token or foreign |

The `SD FIX AHEAD DEFER` values fell below the bottom of the screen. The rows agree with each other:
44 cuts = 44 interrupt ends, and 44 + 332 = 376 = ARM, so no probe was open at the return.

## What it says

- Every cut was a lost byte, and no run reached 16 KiB. 35 of the 44 cuts came within the first KiB.
  Over all 228,688 bytes the probes took, the game cut a run once per 5.2 KB on average [console].
  If that rate held for a longer run, fewer than 1 in 20 would last 16 KiB [inference].
- 323 of the 376 runs (86%) were still going when the game's next GD call came, under 1 KiB in. DOA2
  calls very often, so most of a probe's life was short [console].
- The reader's ordinary 513-byte receptions lost a byte once per 85 KB in the same session (397 in
  66,165 blocks), 16 times less often. The probes run while the game runs between its calls; most
  ordinary blocks are taken inside a call. So the time between calls is the hostile time, and that is
  the time a background run needs [inference].

By the study's rule ("cut before 8 KB: do not build runs for DOA2") the answer for Dead or Alive 2 is
no: unattended long runs do not survive this game's bus traffic. Blocks taken one at a time, as SCI4
does, remain the way to read it.

## Unmeasured

Other games. Whether a cut happens at a fixed point after each GD call (the game's own DMA starting) or
anywhere, since the probes always began right after a call. The rate is one launch on one card.
