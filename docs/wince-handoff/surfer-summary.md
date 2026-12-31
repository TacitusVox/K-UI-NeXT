# Championship Surfer US — console handoff, 31 December 2026

**Pause here. Surfer 4 remains experimental.** Retain Surfer 3 as a comparison and rollback point. Neither candidate cleared the movie playback problem. The console tester found Mattel worse on Surfer 3 than on Surfer 2, with smoother subsequent clips and a few glitches that subsided by the end. They heard or saw no clear overall improvement with Surfer 4.

## Two physical Dreamcast runs

Surfer 3 (`a743badcc034`, slot 019) optimized stereo ADX and added shortfall counters. Surfer 4 (`e99469d31003`, slot 020) retained those edits, doubled startup buffering to about 200 ms, allowed one extra low-queue service call after input feed, revised the SH-4 YUV copy loop and expanded the saved report. The counters concern Sofdec movie audio. The CD music path is separate.

| Clip | Reader | Valid samples | SHORT | Min ready pairs | Min ready ms | Min cached DS pairs | LATE samples |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Mattel | 3 | 100 | 42 | 576 | 13.06 | 1,520 | 49 |
| Mattel | 4 | 99 | 43 | 0 | 0 | 1,680 | 41 |
| Krome | 3 | 71 | 5 | 640 | 14.51 | 1,552 | 45 |
| Krome | 4 | 71 | 7 | 1,440 | 32.65 | 1,552 | 47 |
| Live intro | 3 | 845 | 83 | 128 | 5.80 | 784 | 439 |
| Live intro | 4 | 845 | 212 | 0 | 0 | 816 | 448 |

Total shortfalls rose from **130 to 262**. The live intro accounted for 129 of the 132 additional visits, with 845 valid observations on both runs. Surfer 4 first detected an intro increase 3.300 seconds after the first movie request and last detected one at 88.025 seconds. The last sampled intro count was 210 and the final count was 212. This places increases well into playback, though individual fault times and durations remain unknown.

`SHORT` counts negative queue balances when the playback cursor advances beyond available PCM. A single audible break may span several visits. Closing a clip can also trigger the counter. Each clip saturates at 255 and neither run reached that limit. `LATE` counts sampled nonzero flags and cannot measure dropped frames. All cached DirectSound `LOW10` values were zero. Sparse cached samples can miss brief dips. The logos use 44.1 kHz and the intro uses 22.05 kHz.

## Transport context

| Whole session | Surfer 3 | Surfer 4 |
| --- | ---: | ---: |
| Successful DMA blocks | 159,572 | 166,004 |
| Incomplete receptions | 5,661 | 6,818 |
| Incomplete receptions per 1,000 completed DMA blocks | 35.48 | 41.07 |
| Polled blocks | 1,998 | 2,694 |
| Slower DMA completions | 69,714 | 73,673 |
| CRC errors | 2 | 0 |
| Final drive error / pending | 0 / 0 | 0 / 0 |

Surfer 4 counted 1,024, 507 and 5,172 incomplete receptions between the first and last requests for Mattel, Krome and the intro respectively. Surfer 3 lacks comparable per-clip transport data. The runs covered different total work. Aggregate counters cannot establish whether delayed input, CPU scheduling or an individual edit caused the difference.

## Evidence and resumption

The Surfer 3 return-screen photo matches the saved report by build, 40,936 steps and 35,156 sectors. Its clip counters and player readings come from that photo. The two saved reports supply transport data and Surfer 4 also saved its player and clip rows. All valid observations matched the selector and budget (1,016/1,016 and 1,015/1,015). Both runs reported launch and exit ordinal 3. Clip attribution assumes the normal three-launch order. The Surfer 4 kit contains `checks/stream.py` and the prior console transport summary.

The normal Flycast runs showed no active-window shortfalls and covered only about 40 seconds of the live intro. Delayed emulated reads induced shortfalls on both builds. These trials did not reproduce physical SCI behavior. If work resumes, use identical diagnostics on the Surfer 3 baseline and one change at a time. Compare repeated full-intro runs and correlate queue losses with input availability and elapsed time between audio service calls before choosing a fix.
