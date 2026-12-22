<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Frame-cost row on Dead or Alive 2: console result (21 December 2026, CST)

Build and rules: [bgframe-test.md](bgframe-test.md). Owner's two return-page photos (builds `3140E3A8583F`
and `8D26082D18B4`) and one 60 fps phone clip of the wide build (`20261221_174142722.mp4`, in project
files; not in this repository). No clip of the baseline.

## Pages [console]

| | Baseline `3140e3a8583f` | Wide `8d26082d18b4` |
|---|---|---|
| `SECT` | 0x584F = 22,607 | 0x5A22 = 23,074 |
| `WAIT` | 0x01DACDA8 = 31,116,712 | 0x01BE9ED7 = 29,269,719 |
| `CALL` | 0x012200BA = 19,005,626 | 0x016B61B4 = 23,814,580 |
| `TCR` | 2 | 2 |
| `SD CRC` / `TOK` | 1 / 0 | 0 / 0 |
| `RD N` | 0x2F2 = 754 | 0x303 = 771 |
| `TOTAL` | 0x01DCB24B = 31,240,779 | 0x01C07752 = 29,390,674 |
| `DMA` / `FETCH` | 28,052,432 / 1,077,737 | 28,292,530 / 796,924 |
| `VBX` | 0x716 = 1,814 | 0x7B1 = 1,969 |
| `OVER4` | 0xD60 = 3,424 | 0x1087 = 4,231 |
| `OVER8` | 0 | 0x19C = 412 |
| `MAXC` | 0x1851 = 6,225 (7.97 ms) | 0x1F3A = 7,994 (10.23 ms) |
| `START` / `OK` / `OVR` / `END` | 12,424 / 430,619 / 1,950 / 1,665,617 | 12,378 / 156,567 / 985 / 131,290 |

Validity: both pages pass every check. The six states sum to `TOTAL` exactly on both; `TOTAL` / `WAIT` is
1.004 on both; `OVER8` ≤ `OVER4`; `MAXC` agrees with `OVER4` and `OVER8`; `OVER4` × 3,126 ≤ `CALL`.

Noted: baseline `WAIT` / `SECT` 1,376.4 ticks (1,761.8 µs), 1.6% under the END split run's 1,399.5 and
just under the earlier 1,765.0–1,791.4 µs range. Wide `END` / `RD N` 170 ticks (176 before); wait per
sector 1,623.7 µs (1,620.6 before). Both builds repeat their earlier read results.

## Rule [console]

Per 1,000 sectors:

| | Baseline | Wide | Wide ÷ baseline |
|---|---|---|---|
| `VBX` | 80.2 | 85.3 | 1.06 |
| `OVER4` | 151.5 | 183.4 | 1.21 |
| `OVER8` | 0 | 17.86 | — |
| `CALL` / `SECT` (ticks) | 840.7 | 1,032.1 | 1.23 |

`OVER8`: 0 to 412, at least twice and 412 more (≥ 20). **ROW SEES IT.** `VBX` alone would not (1.06, under
1.25).

So the wide rule makes 412 calls longer than 8 ms where the baseline has none, and its longest call is
10.23 ms against 7.97 ms. The game spends 30.5 s inside GD calls against 24.3 s (+25%), for 2.4 s less
waiting for reads.

## The clip [host, on the owner's video]

35.2 s, 1280×720, 2,051 frames at 16.7 ms (52 gaps of 33.4 ms are the phone's own skipped frames, not
held frames). Each frame against the one before, grey at 320×180, mean absolute difference. Threshold 0.7
(the valley between camera noise, about 0.2, and motion), set from this clip because there is no baseline
clip. Content by time: dark (0–2 s), loading screen (2–6 s), the opponent's intro (about 8–10.7 s), fight
(11–30 s), K.O. (30.6 s), dark (34 s on).

Held runs of 5 frames or more, with motion on both sides:
- intro: 8.81 s, 29 frames (484 ms); 9.51 s, 14 (234 ms); 9.88 s, 9 (150 ms); 10.43 s, 17 (284 ms). The
  stills show the intro's camera stopping and restarting.
- K.O.: 30.67 s, 5 (83 ms); 30.91 s, 16 (267 ms). The game may hold the K.O. on purpose; not judged.
- fight (11–30 s): no run over 2 frames; 5 single held frames in 19 s.

Not scored against the rule: it needs a baseline clip. What the clip does show:
- The stalls are in the fight intro, where the owner reported lag.
- They last 150 to 484 ms: 15 to 47 times the longest call (10.23 ms). No single GD call explains them. A
  stall that long is the game waiting, most likely for data, or the intro's own design. Only a baseline clip
  of the same stretch tells those apart.

## The baseline clip [host, on the owner's video]

`20261221_180616040.mp4` (project files), sent after the first record: 43.0 s, 1280×720, 2,479 frames at
16.7 ms (88 phone-skipped gaps of 33.4 ms). Same method and threshold (0.7). Content: loading screen
(0–5.8 s), intro (about 6–12 s: Bass, then Kasumi), fight (12–33 s), K.O. (33.3 s), replay (40 s on).
The wide clip's opponent was Leon on the same stage, so the intros are not the same animation.

Looking again at the wide clip's intro (it starts at about 6.7 s): the 43-frame run at 7.81 s, which the
first record put with the still scenes, is the intro frozen mid-move (stills at 7.9, 8.2 and 8.5 s are the
same picture, subtitle and all).

| Intro | Baseline (5.5–12.5 s) | Wide (6.6–11.0 s) |
|---|---|---|
| frames | 419 | 264 |
| held frames | 42 (10%) | 127 (48%) |
| longest held run | 7 frames (117 ms) | 43 frames (717 ms) |
| runs of 5 frames or more | 1 | 5 (43, 29, 14, 9, 17 frames: 1.87 s in all) |

Fight: both clips have no held run over 4 frames (baseline 32 s: 2 and 4 frames, just before the K.O.;
wide: none over 2).

The rule as written (runs of 1 to 30 frames, whole clip, wide ≥ 1.5 × baseline and ≥ 5 more): wide 73
hitches (184 frames), baseline 62 (96 frames). 73 is under 1.5 × 62, so **by the written rule the clips do
not agree.** The rule was badly made: most of its counts are single held frames in dark and loading
scenes, and it set aside runs over 30 frames as still scenes, which put the wide intro's worst freeze in
the wrong pile. The intro table above is what the clips show; it is not a rule written before the run.

## Outcome

- The row tells the two builds apart, as its rule asked: the wide rule adds 412 calls over 8 ms (none on
  the baseline) and lengthens the longest call from 7.97 to 10.23 ms.
- The clips show what the owner saw: the wide build freezes the fight intro, for up to 717 ms at a time
  and 1.87 s in all; the baseline's intro is smooth (longest hold 117 ms). The fights themselves are smooth
  on both. The written clip rule missed it (above). Caveat: different opponents' intros, one launch each.
- The freezes are 15 to 70 times the longest call, so no one call explains them; why the wide rule stalls
  the intro is not measured.
- Gate for any later reader change, adopted by the owner on 21 December 2026 (18:10 CST): `OVER8` stays 0,
  and an intro clip shows no held run longer than the baseline's (117 ms here) on the same opponent. It
  applies on every Background game a change is confirmed on.
