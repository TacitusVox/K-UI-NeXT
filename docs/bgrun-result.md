<!-- SPDX-License-Identifier: GPL-3.0-only -->
# The run reader on Dead or Alive 2: console result (21 December 2026)

Package `KUI-RunReader-DOA2-21DEC2026-0835CST-a3dd159b5f96.zip` ([record](bgrun-test.md)). The owner ran
one launch on each module and sent two videos and a photo of the run reader's return page.

## What ran [console]

| Launch | Video | Module | Return page |
|---|---|---|---|
| Run reader | `20261221_113816163.mp4` (103 s) | `BUILD A3DD159B5F96` | owner's photo |
| Control (SCI3 stage 1) | `20261221_114935129.mp4` (105 s) | `BUILD 2B6B9115BD54` | last seconds of the video |

The page at the end of the control's video is the ordinary return page (`RET`, `FN CMD 00000004
00000011`, as on 20 December), reached with A+B+X+Y+Start; it is not a stop page.

Each video holds the end of one fight, the move to the next stage and that stage's whole fight: one
comparable transition per launch, not three. The owner used the same pairing both times (the white
fighter wins in the red-lit stage, then the Kasumi stage).

## Times, by frame at 4 per second [console; video]

| Stretch | Control | Run reader |
|---|---|---|
| "K.O." to the win pose | 2.5 s | 2.75 s |
| Win pose with its line ("This is not the end of my battle"), until the screen goes black | 7.0 s, the last 3.5 s a still picture | 3.25 s, moving throughout |
| Black | 0.5 s | 0.5 s |
| Introduction (first close-up to "GET READY") | 7.75 s | 7.25 s |
| **"K.O." to "GET READY"** | **18.0 s** | **14.0 s** |

Each figure is good to about a quarter second. The stretch that runs faster is the win pose, where
the game loads the next stage while it shows the winner: on the control it freezes on one picture for
about 3.5 s; on the run reader it does not freeze and ends 3.75 s sooner. The introduction itself is a
scripted scene of about the same length on both.

## The return pages [console]

| Row | Control (2B6B9115BD54) | Run reader (A3DD159B5F96) |
|---|---|---|
| SD DMA PIO CMD KEEP | 100,587 / 129 / 1,146 / 170 | 109,235 / 77 / 2,934 / 210 |
| SD OVR CRC TOK FOR | 962 / 0 / 0 / 0 | 1,381 / 0 / 0 / 0 |
| SD FIX AHEAD DEFER | 0 / 0 / 0 | (replaced) |
| RUN ARM SHORT BLK SKIP | | 1,873 / 351 / 79,722 / 0 |
| RDR IRQ CALL WAIT | | 14,138 / 95,384 / 5,000 |

- Runs brought 79,722 of the 109,522 blocks delivered (73%), about 43 blocks per run.
- 351 of 1,873 runs (19%) ended with fewer than 4 blocks.
- No CRC, token or channel errors on either launch.
- No DOA2 read was refused a run (`SKIP` 0): its reads are plain reads into main memory.
- 2,934 `CMD18` starts: 1,873 runs plus about 1,060 single-block restarts. The OVR count includes runs cut by a lost byte.

## Against the pass rule (spec 11)

| Part | Result |
|---|---|
| The wait before the next fight clearly shorter | Yes: KO to GET READY 14.0 s against 18.0 s. The freeze before the stage loads is gone |
| Fights as solid as the control | No difference seen in the videos. The owner has not said otherwise |
| `RUN BLK` most of the blocks | 73% |
| `SD CRC` and `SD TOK` 0 | 0 and 0 |
| The new start-up placement | DOA2 launched and played: the launch-only code ran from the receive areas |

Unmeasured: only one transition per launch, so the three-fight comparison asked for was not filmed.
The introductions show no difference on the video, at 4 frames per second.
