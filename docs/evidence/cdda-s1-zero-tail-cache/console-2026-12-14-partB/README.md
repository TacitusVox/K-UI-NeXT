# S1 run, Part B: reader 84b6a23bde6c (14 December 2026, 20:41-20:46 CST)

Four phone videos from the owner, one launch per game, on the S1 CD music
reader `84b6a23bde6c` (every reader screen shows `BUILD 84B6A23BDE6C`), K-UI
`24e67e824a4c` (shown on the K-UI screen), CD music On, Background New (X).
Each video starts on K-UI's launch page with A pressed in its first second,
so the K-UI phase is in every video (frame 0 = M0, about +/-1 s). The videos
are not stored here (they show game screens); their SHA-256:

| Video | Game (from the K-UI path line) | SHA-256 |
|---|---|---|
| `20261214_204121721.mp4` (52.4 s) | Dave Mirra Freestyle BMX (Europe) | `6538ab02f1351b8c18e02fd6705a74882d995f82b7ba730c3822b9272f238880` |
| `20261214_204254473.mp4` (36.3 s) | Star Wars Demolition (Europe) | `f03c2619dfd4e9e59dbd4d0c40f088cf5543ffb95c52501bd6a5f8b0e4e012b9` |
| `20261214_204428074.mp4` (46.5 s) | Vigilante 8 Second Offense (Europe) | `0f5224c6e83dd0ef86814f19b7e8a89d0f640d83d553720f0258df78a0069876` |
| `20261214_204559117.mp4` (31.0 s) | F1 Racing Championship (Europe), control C1 | `594fc90743860e7cdbdea92fd794bab6d8b4637845537de13447720694ef4633` |

The owner: "Here's the results from S1. I will give you the stream as well
though it's not like I'm playing past the intro."

- `STREAM.TXT` (SHA-256 `33e13a1ceccc2cd8ba14c0b0bc634516001c9e6d609f49411a026021eab3383b`)
  and `decoded.txt` (`python3 -I tools/toy_cdda_report.py STREAM.TXT`).
- [console] Four launch rows, slots 000-003, each `SURVEY 83 BUILD 84b6a23bde6c`:
  Dave Mirra T8120D-50 (BOOTCRC 94735121), Star Wars T13010D-05,
  Vigilante 8 T13002D, F1 Racing Championship 17706D-50. So the S1 reader
  ran on all four. Part A's rows are not in this file.
- [console] No row has gameplay: Vigilante 8 took 1.9 s of music (1 play,
  0 rings run dry); the others 0. Music and play after the intros are not
  measured in this run.

## Times read from the videos (1 s frames, each mark +/-1 s)

| Mark | DM EU | SW EU | V8 EU | F1 RC EU |
|---|---:|---:|---:|---:|
| M0 A pressed (first frame) | 0 | 0 | 0 | 0 |
| M1 reader's first screen | 20 | 23 | 27 | 16 |
| COLD 03 | 26 | 28 | 32 | 19 |
| M2 COLD 05 | 27 | 29 | 33 | 20 |
| M3 VERIFIED ZERO TAIL | 28 | 30 | 34 | (no zero tail) |
| next line after M3 | 31 (COLD 40) | 32 (discovery complete) | 39 (COLD 06 ... COLD 20) | 21 (discovery complete) |
| COLD 40 first seen | 31 | not seen | not seen | 22 |
| black | 49 | 33 | 40 | 28 |
| M4 game picture | not reached (video ends 52) | 35 | 45 | 29 (MPEG Sofdec logo) |

## Against Part A (reader 75805fbde542, same K-UI and settings)

| Interval | DM EU A / B | SW EU A / B | V8 EU A / B |
|---|---:|---:|---:|
| zero-tail check, M3 - M2 | 3 / 1 | 3 / 1 | 3 / 1 |
| reader's first screen to black | 30 / 29 | 12 / 10 | 15 / 13 |
| reader's first screen to game | 33 / - | 15 / 12 | 19 / 18 |
| on COLD 40 | 18 / 18 | - / - | 1 / - |

- [console] S1's step: the zero-tail check takes about 1 s instead of about
  3 s on all three games, about 2 s saved each (+/-1 s per mark). The spec's
  estimate was of this order.
- [console] Dave Mirra still sits about 18 s on COLD 40, as predicted: S1
  does not touch it (docs/evidence/cdda-cold40-dave-mirra-diagnosis).
- [console] Vigilante 8 shows VERIFIED ZERO TAIL for about 5 s before its
  next lines (34 to 39); Part A showed the same gap (35 to 41). Reader-side,
  not S1's step; noted in the K-UI preparation diagnosis as unmeasured.
- [console] Control C1, F1 Racing Championship: reaches its MPEG Sofdec logo
  at 29 s; the moved stage runs. It sits about 5 s on COLD 40, then
  "SDK SCI ROUTE WAITS / LEVEL 0", COLD 41, COLD 42 READ AHEAD BIND BEGIN;
  the COLD 40 diagnosis predicted 4 to 8 s there with the caches off.
- [console] K-UI's phase (M1 - M0), now measured from A: Dave Mirra EU
  about 20 s, Star Wars about 23 s, Vigilante 8 about 27 s, F1 RC about
  16 s. The host estimate (docs/evidence/cdda-kui-launch-prep-diagnosis)
  gave 17.9, 21.1, about 24 and 12.7 s: each about 2-3 s under.
- Not measured: gameplay and music past the intros (the owner did not play
  past them); Dave Mirra's game picture (the video
  ends in the black).
