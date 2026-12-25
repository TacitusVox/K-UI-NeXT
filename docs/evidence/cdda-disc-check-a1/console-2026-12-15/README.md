# A1 console result (15 December 2026)

Reader `75805fbde542` (CD music, A1) with K-UI `24e67e824a4c`. CD music On,
Background loading New, Virtual VMU Off.

- `STREAM.TXT`: the owner's report file as sent, SHA-256
  `3ab21fafc06a6e0f8e554a908d2a5e4d5ead901d8c4069e1e171a22b9bd382a0`,
  ID `4606CFD5F90053B2A8DFAC650C352A6D`.
- `decoded.txt`: `python3 -I tools/toy_cdda_report.py STREAM.TXT`.

## Owner's words

"Here's the results. Did you do something with the input lag? Seems a bit
better now. Still noticeable but games are playable now. Also, Dave Mirra
loading was slow to get to bootstrap and out of bootstrap into the game,
like the other games. Seemed like you sped up the boot sequence for the
other games this round but forgot Dave Mirra (to be fair we had to see if
the fix worked.)"

## The four slots (all BUILD `75805fbde542`, one part each, no stop page)

| Slot | Game | BOOTCRC | Music | Dry | Heartbeat visits each / ms a visit / longest |
|---|---|---|---|---|---|
| 000 | Dave Mirra Freestyle BMX PAL (T8120D 50) | `94735121` | 92.1 s | 0 | 3.04 / 0.31 / 2.95 ms |
| 001 | Dave Mirra Freestyle BMX US (T-8120N) | `77D187B2` | 115.4 s | 0 | 3.06 / 0.30 / 2.97 ms |
| 002 | Suzuki Alstare Extreme Racing US (T17703N), control C1 | `3F0D3574` | 32.0 s | 0 | 3.20 / 0.29 / 2.88 ms |
| 003 | F1 Racing Championship PAL (17706D-50), control C2 | `69A8D955` | 58.9 s | 0 | 3.91 / 0.31 / 2.97 ms |

- Both Dave Mirra programs went past their start with no page, with
  `CD RL ST 1` (late route bound) and music.
- Control C1 ran on the US Suzuki disc, not the PAL disc the README named.
  The US program has the same exit form, so it exercises the same change.
- The controls' reader costs equal round 3's for the same programs
  (Suzuki US 3.18 / 0.29 / 2.88 ms; F1 RC 3.92 / 0.31 / 3.00 ms).

## The two questions

- **Input lag.** Nothing in A1 aims at it. A1 removes only two exit
  patches and their byte checks. The report shows the reader's own audio
  work per heartbeat unchanged from round 3, so the report does not show
  where the improvement came from (not measured).
- **Start-up speed.** No start-up change was made for any game this round.
  Dave Mirra's slow start is the zero-tail cost in the round 3 diagnosis
  (fixes S1–S4, not built). Suzuki and F1 Racing Championship do not use
  the zero tail (round 3 spec section 0), so they never paid that cost;
  their start-ups were not timed.
