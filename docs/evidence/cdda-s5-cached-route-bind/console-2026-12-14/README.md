# S5 console run, 14 December 2026 (CST)

The owner's run of fix S5 (the cached route bind): K-UI `5e555cf70a86` (on
every K-UI screen) with the CD music reader `713ffc33dbcf` (on every reader
screen and in every STREAM row). CD music On, Background New (X), Virtual
VMU Off, one launch per game. Baseline: the S2 run of 14 December
(`../../cdda-s2-prefix-sha/console-2026-12-14/README.md`), the same K-UI
with S1's reader `84b6a23bde6c`. The independent read was not run before
this console run.

## Inputs

| File | SHA-256 |
|---|---|
| `STREAM.TXT` (committed) | `2c5d1e82e36123bea5f58683557ebb3763083322f1543df521281a143bfed959` |
| `20261214_223023698.mp4` Dave Mirra PAL (not committed) | `cff1b8e7d5a21ad8746b2095f44927877344e7b35a0a98094139270d0b999ead` |
| `20261214_223145177.mp4` F1 RC PAL (not committed) | `326a22a8a375865d4232ed0dfbd6e9baa3f8c6a03323fdb3c7f14eea7b64ce36` |
| `20261214_223249383.mp4` Suzuki Alstare PAL (not committed) | `93f3385ec63e501d2c163beee7942f8bf39126b2102fe14b934f6a3657a19e6f` |
| `20261214_223352713.mp4` Vigilante 8 PAL, control (not committed) | `d87133306c955eaa1a32029086b36f3ae31823c099cf7f925bff2f68a8124280` |

`decoded.txt` is `python3 -I tools/toy_cdda_report.py STREAM.TXT`. Four
LAUNCH slots, all reader `713ffc33dbcf`: Dave Mirra (`94735121`), F1 RC
(`69A8D955`), Suzuki Alstare PAL (`5EF8662C`), Vigilante 8 (`8B124A00`).
Each saved a report.

## Timings (seconds into the video, 1-fps frames, +/-1 s; S2 run in brackets)

M1 is the reader's first screen. C40 is "COLD 40 SDK ROUTE BIND BEGIN".

| Game | A press | M1 | COLD 40 CCR | C40 to black | Black | Game picture |
|---|---|---:|---|---:|---:|---:|
| Dave Mirra PAL | before frame 0 | 18 [18] | `00000000` | about 2 [about 18] | 30 [46] | 33 [49] |
| F1 RC PAL | about 0.5 | 16 [about 10] | `00000000` | about 1 [about 5] | 23 [21] | 25, Sofdec logo [23] |
| Suzuki Alstare PAL | before frame 0 | 8 | `00000000` | about 1 | 14 | 21 (the game's memory-card notice at 22) |
| Vigilante 8 PAL (control) | before frame 0 | 24 [24] | `00000121` | about 1 [about 1] | 38 [37] | 42 [41] |

[console] Dave Mirra's COLD 40 wait fell from about 18 s to about 2 s; it
reached its game 16 s sooner. F1 RC's fell from about 5 s to about 1 s
(M1 to black 7 s against 11 s). Suzuki's (never timed before) was about
1 s. Each of the three read `COLD 40 CCR 00000000` and entered the scope.

[console] The control read `00000121`, as the spec requires, and timed as
in the S2 run (within the marks' +/-1 s).

[inference] F1 RC's K-UI phase was 16 s again (S1 Part B: 16 s; S2 run:
about 8.5 s). The reader build changed, so its stored repeat record no
longer matched. This supports the S2 record's inference that F1 RC's
shorter K-UI phase there came from its stored record.

## Not measured

- Music and play past the intros; the STREAM shows 0 plays for every game.
- `launch-timing.txt`; the independent read of `713ffc33`.
