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

Amended later on 20 December 2026 (CST); what the first version said is at the end.

- **Three kinds of probes.** A probe ended at a lost byte, or at the game's next GD call of any kind
  (`src/experimental/runprobe/run_probe.c`) [code]. 323 of the 376 ended because another GD call came
  within 1 KiB of wire time, which is 0.66 ms: DOA2 called again at once, and those probes say nothing
  about cuts. 35 lost a byte within the first KiB. 18 lasted past 1 KiB [console].
- **The 18 long probes.** 9 were alive at the next call: 1 after 2 to 4 KiB and 8 after 8 to 16 KiB.
  9 lost a byte: 1, 2, 3 and 3 in the four classes from 1 KiB to 16 KiB [console]. The rows give
  classes, not lengths, so these probes hold between 110 and 219 KB, of which 91 to 201 KB lie past
  their first KiB. Past the first KiB a run lost a byte once per 10 to 22 KB [arithmetic].
- **The first KiB after a call.** 35 of the 44 cuts sit there. The 44 cuts over all 228,688 bytes make
  one per 5.2 KB, but that average is not the rate a longer run would meet [arithmetic].
- **The reader's ordinary blocks fit that.** 397 of 66,165 lost a byte (0.60%, once per 85 KB), and about
  3,010 blocks were left in flight after an EXEC or CHECK (376 probes at one candidate in eight)
  [arithmetic]. The moment after a call returns is when DOA2 takes the bus [inference].
- **The interrupt saw every cut.** `IRQ` 44 equals the 44 cuts: the reader's SCI interrupt was served
  before the game's next GD call each time [console].

This launch gives no verdict on runs for Dead or Alive 2. By the table of the study "Background reading
at wire speed", 9 of the 18 long probes read "write the spec", 3 "the owner's call" and 6 "do not
build" [arithmetic]. The study "SCI4 inside the Background reader" (20 December 2026) estimates from
these counts what a run reader would bring, and describes a second probe that can decide it.

## What the probe could not see

- Gaps after GD calls other than EXEC and CHECK: it began only after those two [code]. DOA2 also calls
  function 4, the drive's status: `FN CMD 00000004 00000011` is on this page and on stage 1's [console].
- Anything longer than the spacing of DOA2's GD calls: every GD call ended a probe, where a real run
  would go on through it [code].
- Which calls came from the game's vertical-blank handler and which from a waiting loop.

## Unmeasured

Other games. The rate of lost bytes while the game runs freely for whole frames. Whether an early cut
follows every kind of call or only some. One launch on one card.

## Amended 20 December 2026: the reading

The first version of this record ended: "By the study's rule ("cut before 8 KB: do not build runs for
DOA2") the answer for Dead or Alive 2 is no: unattended long runs do not survive this game's bus
traffic." It took the average of one cut per 5.2 KB over all probes as the rate a long run would meet,
and counted the 323 probes that a GD call ended as short runs. Neither holds: those 323 were ended by
the probe's own rule, and 35 of the 44 cuts lie in the first KiB after a call. It also wrote "fewer
than 1 in 20 would last 16 KiB" [inference], which rested on the same average. The rows and their
decoding are unchanged.
