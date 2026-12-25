# S2 console run, 14 December 2026 (CST)

The owner's run of S2's K-UI. One launch per game, PAL discs (Dave Mirra EU).

## What ran

- K-UI `5e555cf70a86` (S2), shown on every video's K-UI screen.
- Reader `84b6a23bde6c` (S1, accepted), shown on the reader screens and in
  every STREAM row (`SURVEY 83 BUILD 84b6a23bde6c`). The owner kept S1's
  reader on the card. S2 changes only K-UI, so this pairing is valid.
- Baseline: S1 Part B (`../../cdda-s1-zero-tail-cache/console-2026-12-14-partB/`),
  K-UI `24e67e824a4c` with the same reader `84b6a23bde6c`. The only
  difference between the two runs is S2's K-UI.

## Inputs

| File | SHA-256 |
|---|---|
| `STREAM.TXT` (committed, 154,112 bytes) | `dc03fe44368363d5b23915b42d6cbc6dd4ea41190ddd37099fd135fc22db9cf4` |
| `20261214_214200399.mp4` Dave Mirra EU (not committed) | `c2e71374658517d23128182689a3f85847b69720112d5f00f83fe7dc022eabd6` |
| `20261214_214359942.mp4` Star Wars PAL (not committed) | `7939331c843692f0aa7b7e5047fe898455442143a68c6df6c62e633fc84e4de3` |
| `20261214_214540767.mp4` Vigilante 8 PAL (not committed) | `adf53e605f931f21c644cad5b408ca9c4373463837807e52697d74bbf286106b` |
| `20261214_214729119.mp4` F1 Racing Championship PAL (not committed) | `dccc9a2ee9d0833e3584a7f4b536e1bd82574ae920390e136f2e4e46d39943c2` |

`decoded.txt` is `python3 -I tools/toy_cdda_report.py STREAM.TXT`. It has
four LAUNCH slots (Dave Mirra, Star Wars, Vigilante 8, F1 RC), all reader
`84b6a23bde6c`. The STREAM rows carry the reader build only; the K-UI build
comes from the videos.

## Timings (seconds from the A press, read from 1-fps frames, ±1 s)

M1 is the reader's first screen (end of K-UI's phase). Part B values in
brackets.

| Game | A press | M1 (K-UI phase) | Zero tail | COLD 40 | Black | Game |
|---|---|---:|---:|---:|---:|---:|
| Dave Mirra EU | before frame 0 | 18 [20] | 25 | 28 to 46 | 46 | 49 [49] |
| Star Wars PAL | about 0 | 21 [23] | 28 | — | 31 [33] | 33 [35] |
| Vigilante 8 PAL | before frame 0 | 24 [27] | 31–35 | 36 | 37 [40] | 41 [45] |
| F1 RC PAL | about 1.5 | about 8.5 [16] | — | 16 to 21 | 21 [28] | 23 (Sofdec logo) [29] |

[console] K-UI's phase was 2–3 s shorter on the three zero-tail games. The
prediction was 1.6 s. For Dave Mirra and Vigilante 8 the A press is before the
first frame, so their K-UI phase may be slightly longer than shown.

[console] Dave Mirra still sits about 18 s on COLD 40, as in Part B. S2 does
not touch it; S5 is the fix.

[inference] F1 RC's K-UI phase fell about 7.5 s. S2 does not change F1 RC's
route. F1 RC was launched on the same reader in Part B, and a non-zero-tail
program's stored record is keyed by the reader build and CRC
(`src/apps/games_native_repeat.inc`), so this launch probably replayed that
record. Not confirmed: the STREAM has no K-UI phase rows, and
`launch-timing.txt` was not collected.

## Not measured

- No `launch-timing.txt`, so the per-part K-UI times are not split.
- No repeat or gameplay checks beyond the intro (one launch per game).
