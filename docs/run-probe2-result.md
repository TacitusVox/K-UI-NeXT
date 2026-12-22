<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Second run probe for Dead or Alive 2: console result (21 December 2026, CST)

One launch of `KUI-RunProbe2-DOA2-21DEC2026-0017CST-c48f9cad460c.zip` (record
[run-probe2-test.md](run-probe2-test.md)) by the owner at about 12:23 AM CST: Background loading New,
Virtual VMU Off, through the first fight. The owner photographed the return page; the photo is not in
the repository. Its header reads `BUILD C48F9CAD460C` [console].

## The page [console]

| Row | Words as shown | Decoded |
|---|---|---|
| `RUN ARM IRQ REQ PASS BYTES` | `00BC0000 00890033 00000000 000CA5FC 007C32D4` | 188 probes, 0 skipped; 137 ended first seen by the interrupt, 51 by a passing call; 0 ended alive by a call, 0 other; 828,924 calls passed by; 8,139,476 bytes |
| `CUT KB 0 1 2 4 8 16 32 F LATE` | `00360002 00000000 000A0000 00010079 0079C2F3` | under 1 KiB 54, 1-2 KiB 2, 2-8 KiB 0, 8-16 KiB 10, 16-32 KiB 0, 32 KiB and up 1, the full 64 KiB 121; 7,979,763 bytes past the first KiB |
| `RDR IRQ CALL WAIT LVL INT` | `00003DE3 0000C544 00000AE4 00000000 00003F8F` | 15,843 blocks by the interrupt, 50,500 by calls, 2,788 waiting calls, 0 SCI levels put back, 16,271 interrupt entries |
| `SD DMA PIO CMD KEEP` | `0001027B 00000029 000002E9 00000083` | 66,171, 41, 745, 131 |
| `SD OVR CRC TOK FOR` | `000001B6 00000000 00000000 00000000` | 438 overruns, no CRC, token or foreign errors |

The last SD row's values are off the screen, as the record expected.

## Consistency [count]

- Every probe ended by itself: 137 + 51 = 188 = ARM, and the CUT row adds to 54 + 2 + 10 + 1 + 121 = 188.
  No probe was ended alive by a request (REQ 0) and none found a changed port or a taken channel (0).
- Bytes: 121 full runs are 7,929,856 bytes and 7,805,952 of LATE. The 13 cuts of 1 KiB and up hold the
  other 173,811 bytes of LATE; the 54 early cuts hold about 22,500 bytes, about 420 bytes each.

## What it says [count, estimate]

- The study's measure, LATE over the cuts of 1 KiB and up: 7,979,763 / 13, about 614 KB per lost byte
  once a run is going. Counting every lost byte over every byte, 8,139,476 / 67, it is about 121 KB.
  Either way it is far above the 6 KB line: per the study, **write the spec for a run reader on DOA2**.
- 121 of 188 probes (64%) took the whole 64 KiB without losing a byte.
- 54 of 188 (29%) lost a byte in their first KiB. A run reader pays one restart for each of those.
- With `run_estimate.py`'s model, 614 KB per cut and 29% early loss give about 48 blocks per frame of
  the wire's 50.5 [estimate]; at 121 KB per cut, about 47.

## What the probe could not see [inference]

- 828,924 calls passed by, about 4,400 a probe: the game called the drive's status about every 10 us
  while a probe ran. Probes arm only while the game reads, and DOA2 reads mostly at its loads, where it
  waits in such a loop; most probes saw the bus of a game waiting for its data, not of a fight. Lost
  bytes during play may be more frequent than these figures.
- The cause of the early cuts is not known: the arming itself, or traffic that follows a GD call.
- Whether the game played as usual with the probe was not reported with the photo.

## Unmeasured

A run reader's speed on the console, and DOA2's bus traffic during play when it reads.
