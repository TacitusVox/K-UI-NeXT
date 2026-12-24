<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Call rule on Dead or Alive 2: console result (21 December 2026, CST)

Package `KUI-CallRule-DOA2-21DEC2026-2047CST-8ba142e721b5.zip` ([bgcall-test.md](bgcall-test.md)). The owner sent,
at 21:18 CST: the return page of launch 2 (`BUILD 8BA142E721B5`), two clips, and "Run two was a LOT better! Wide had
the same lag at parts as before".

What came back, against what the test asked:
- Launch 2 (the call rule): the page, and a clip. **Received.**
- Launch 3 (wide with the recorder): a clip of the intro, the fight and the replay. It does not reach the return
  pages, so **the ring was not recorded on camera** and no page photo came.
- Launch 1 (baseline with the recorder): no clip or page came.

Which clip is which [inference from the owner's words and the order]: `20261221_210834549.mp4` (filmed 21:08 CST,
Kasumi against Bass) is launch 2; `20261221_211751826.mp4` (21:17 CST, Kasumi against Lei Fang) is launch 3. Bass on
this stage is the opponent of the 21 December baseline clip (`20261221_180616040.mp4`), so launch 2's intro is scored
against that clip, which is the clip the owner's gate named (117 ms).

## Launch 2's page [console]

| Row | Page | Decimal |
|---|---|---|
| SD DMA PIO CMD KEEP | `00019DF4 000000AD 00000E87 000000C7` | 105,972 / 173 / 3,719 / 199 |
| SD OVR CRC TOK FOR | `0000094E 00000001 00000001 00000000` | 2,382 / **1 / 1** / 0 |
| RUN ARM SHORT BLK SKIP | `000008F5 00000332 00010972 00000000` | 2,293 / 818 / 67,954 / 0 |
| TM SECT WAIT CALL TCR MAXC | `00005A31 020249D8 00B9B887 00000002 00001507` | 23,089 / 33,704,408 / 12,171,399 / 2 / 5,383 |

## Against the rule written before the run

| Part | Rule | Launch 2 | |
|---|---|---|---|
| Gate, calls | `MAXC` ≤ 6,250 | 5,383 ticks (6.89 ms) | holds |
| Gate, intro | longest held run ≤ the baseline's (7 frames, 117 ms) | 1 frame (17 ms) | holds, with the caveats below |
| Validity | `SD CRC` and `SD TOK` 0 | **1 and 1** | **does not hold** |
| Validity | `TCR` 2 | 2 | holds |
| Validity | `SECT` ≥ 5,000 | 23,089 | holds |
| Validity | `RUN BLK` ≥ 60% of `SD DMA` | 64.1% | holds |
| Read line | `WAIT` / `SECT` ≤ 1,540 ticks | 1,459.8 ticks (1,868.5 µs) | inside the line |

**By the rule as written, launch 2 does not count**: one block failed its CRC and one its start token. Both checks
are the kept SD block checks; each caught its block and it was read again, which costs a few milliseconds against
43 s of waiting. Everything else the rule asks holds. Whether to count the launch is the owner's call; the rule is
not rewritten here. (The frame row's rule allowed `CRC` + `TOK` ≤ 2; the call spec asked for 0.)

**Owner's decision (21 December, 21:26 CST): "Count it as a pass."** Launch 2 is recorded as a **PASS** of the
owner's gate, reads inside the line, with the two retries as a stated departure from the written validity rule.

## Against earlier pages [console; arithmetic]

Per sector, three Arcade fights each. The control and the run reader without the rule are the timer pages of
21 December ([bgtime-result.md](bgtime-result.md)).

| | Control (single block) | Run reader | Run reader + call rule |
|---|---|---|---|
| Wait per sector | 1,757.9 µs | 1,712.5 µs | 1,868.5 µs |
| Time inside calls per sector | 1,073.1 µs | 1,161.2 µs | **674.8 µs** |
| Time inside calls, whole session | 23.46 s | 25.30 s | **15.58 s** |
| Longest call | 7.97 ms (frame row baseline) | not measured | **6.89 ms** |
| Runs: blocks share of SD DMA, blocks a run | | 76%, 45 | 64%, 30 |
| CMD18 starts | 1,042 | 2,529 | 3,719 |
| Overruns | 860 | 1,064 | 2,382 |

- The game spends 42% less time inside reader calls per sector than on the run reader without the rule, and 37% less
  than on the control. This is what the rule was for.
- Reads are slower: 9.1% more wait per sector than the run reader without the rule and 6.3% more than the control.
  Inside the 1,540-tick line, so the result is not "READS SLOWER", but the reads did not get faster.
- Shorter runs (30 blocks against 45), more CMD18 starts and more overruns: with no call waiting, a run that ends
  waits for the next call or the interrupt to start the next one. Without the `IRQ` word (left out, 20 bytes over)
  the page cannot say which.

## The clips [host, on the owner's video]

`docs/evidence/bgcall-result/clip_holds.py`, the method of [bgframe-result.md](bgframe-result.md): grey 320×180,
each frame against the one before, mean absolute difference, held below 0.7. On the baseline clip it gives back the
recorded figures exactly (5.5–12.5 s: 419 frames, 42 held, longest run 7 frames, 117 ms).

| Intro | Baseline, Bass (21 Dec) | Launch 2, Bass | Launch 3 (wide), Lei Fang |
|---|---|---|---|
| window | 5.5–12.5 s (whole intro) | 0.0–4.95 s (to GET READY) | 0.3–5.4 s (to GET READY) |
| frames | 419 | 296 | 306 |
| held frames | 42 (10%) | 5 (2%) | 72 (24%) |
| longest held run | 7 frames (117 ms) | 1 frame (17 ms) | 10 frames (167 ms) |
| runs of 5 frames or more | 1 | 0 | 5 |

Caveats on launch 2's clip:
- It starts during Bass's line, so it holds the last 5 s of the intro, not all 7. The baseline's 117 ms hold is in
  the part both clips cover (about 2 s before GET READY).
- The phone moved in the first two seconds (up to 56 pixels between frames). Shifting each frame onto the one
  before it first (`clip_holds_aligned.py`) gives the same answer: 3 held frames, no run of 2 or more. The baseline
  gives 117 ms that way too.
- Its quietest frame pair differs by 0.6, against 0.2 on the baseline clip, so a hold would read closer to the
  threshold. No run of held frames shows at all, and the owner's account agrees.

Launch 3's intro holds up to 167 ms and 24% of its frames, on a different opponent from the 21 December wide clip
(Leon: 717 ms, 48%). The owner saw the same lag as before.

## Outcome

**PASS** (counted by the owner despite one CRC and one token retry). By spec 9.5 the rule stays in the run reader
(`KUI_BG_RUN`, test recipes only; no delivered recipe changes), and the owner picks the next step of spec
section 10.

## What this does not settle

- The recorder's rings (launches 1 and 3) were not captured, so why the wide build freezes stays the spec's
  inference (section 3). The call rule's result does not depend on it.
- One launch; one opponent for the intro gate.
- Interrupt time inside runs (no `IRQ` word).
- From the clips, load time before the fight: neither clip starts at the loading screen.
