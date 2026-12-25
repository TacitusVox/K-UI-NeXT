# S1 run, Part A: baseline videos on reader 75805fbde542 (14 December 2026, evening CST)

Four phone videos from the owner, one launch per game, on the CONTROL reader
`75805fbde542` (every reader screen shows `BUILD 75805FBDE542`), K-UI
`24e67e824a4c`, CD music On, Background New (X). The videos are not stored
here (they show game screens); their SHA-256:

| Video | Game (from the K-UI path line) | SHA-256 |
|---|---|---|
| `20261214_195344358.mp4` (55.6 s) | Dave Mirra Freestyle BMX (USA) | `cb723a7725d495996ee0964158b2a8805af1c840346ae67f4e0e1bfc15d99b3b` |
| `20261214_195657516.mp4` (52.3 s) | Dave Mirra Freestyle BMX (Europe) | `11faa3e92cb53e4741a495c30d3ddaef3aaec0b1bad2c52747ec49da0f058b47` |
| `20261214_195906080.mp4` (36.8 s) | Star Wars Demolition (Europe) | `9364aea8f713b6be674e2cb926aec7e31392fd34b38052ddfc43fce5f3ddf766` |
| `20261214_200137694.mp4` (47.7 s) | Vigilante 8 Second Offense (Europe) | `017953a235d272eca3e4e9e9e7b7ac4a20882b2ab7112abd5f3e7351e2e734e2` |

The owner: "I'm only running one video of each. Asking me to do two takes
way too much time. I did two at first for controls but no longer. Here are
the controls." So no repeat launches; F1 Racing Championship (C1) is for
Part B.

Run order, from the owner: Dave Mirra US first (they ran the US pressing
because they had not seen that the plan named PAL), then Dave Mirra PAL,
Star Wars PAL, Vigilante 8 PAL. That matches the video timestamps and the
K-UI path lines above.

## Times read from the videos (1 s frames, so each mark is ±1 s)

Seconds from the start of each video. M0 is in the video only for Vigilante
8 (the game list with "A Launch" at 0 s); the other three start during K-UI's
"Preparing selected game launch..." page, so their K-UI time is a lower bound.

| Mark | DM USA | DM Europe | SW Demolition | V8 SO |
|---|---:|---:|---:|---:|
| M0 launch pressed | before 0 | before 0 | before 0 | about 0.5 |
| M1 reader's first screen ("LOADING OWNER IP AND EXECUTABLE") | 20 | 18 | 21 | 27 |
| M2 "COLD 05 NATIVE RESOLUTION BEGIN" | 26 | 24 | 27 | 32 |
| M3 "VERIFIED ZERO TAIL" | 30 | 27 | 30 | 35 |
| "COLD 40 SDK ROUTE BIND BEGIN" first seen | 33 | 30 | — (no late route) | 41 |
| black screen (reader done) | 51 | 48 | 33 | 42 |
| M4 game's first picture | 54 | 51 | 36 | 46 |

| Interval | DM USA | DM Europe | SW Demolition | V8 SO |
|---|---:|---:|---:|---:|
| K-UI to bootstrap (M1 − M0) | ≥ 20 | ≥ 18 | ≥ 21 | about 26 |
| Zero-tail check (M3 − M2), S1's phase | about 4 | about 3 | about 3 | about 3 |
| "VERIFIED ZERO TAIL" to COLD 40 | 3 | 3 | — | 6 |
| **COLD 40 shown until the screen goes black** | **18** | **18** | — | **1** |
| Bootstrap to game (M4 − M1) | 34 | 33 | 15 | 19 |

## Reading [console, inference]

- S1's phase (M3 − M2) measures about 3 to 4 s on all four, inside the spec's
  2.7 to 5.3 s estimate.
- K-UI's phase is about 26 s on Vigilante 8 and at least 18 to 21 s on the
  others: S2's and S3's phase, larger than the diagnosis's +6.5 to 11.5 s
  estimate for the zero-tail part alone (the rest of K-UI's preparation is
  in it too; not split by the video).
- **Dave Mirra stays on "COLD 40 SDK ROUTE BIND BEGIN" for about 18 s in both
  pressings**, with no further line, then black, then the game 3 s later.
  Vigilante 8 passes COLD 40 in about 1 s. The round 3 diagnosis estimated
  COLD 40 at 1.3 to 2.3 s for Dave Mirra and the S4 spec at 8 scans saving
  0.4 to 0.65 s; the console shows about 18 s. Not yet explained: whether the
  stage's work there runs uncached (as the zero-tail check did), or whether
  the screen stays on that line while the game itself loads before it first
  draws. Not measured: the same launch with CD music Off.
