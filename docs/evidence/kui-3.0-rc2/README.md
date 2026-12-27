<!-- SPDX-License-Identifier: GPL-3.0-only -->
# K-UI 3.0 RC2 draft on a console, 27 December 2026

K-UI `a41ab75b56b9` from the draft's SD ZIP. The owner: "Everything worked fine! Aside from stragglers, CDDA is DONE." From the owner's
`launch-timing.txt` and `STREAM.TXT` (kept out of the repository; the two music reports are in [console-2026-12-27](console-2026-12-27)):

| Game | Reader | Virtual VMU |
|---|---|---|
| 4 Wheel Thunder (E, T-9706D-50, `3AD7C449`; the list asked for the US disc) | `1897440c59f4`, CD music, no underrun counted | Off |
| Razor Freestyle Scooter (US, T40219N, `E3BBD1F1`) | us `81bc89e6b7a3`, CD music, no underrun counted | Off |
| 4x4 Evolution (US, T41903N) | `ce-cdda-76e49e9f4cb7` `1c71ba3afa17`, CD music | Off |
| Power Stone 2 (US, T1211N) | `retail-native-standalone` `8ba142e721b5` | **Off** |
| Dead or Alive 2 (US, T3601N) | `retail-native-standalone` `8ba142e721b5` | **Off** |

**Not covered: the virtual VMU.** Power Stone 2 was the control for the tested-games list, and it ran with the setting Off. The list accepts both products
(checked on a PC with the header itself), so the list did not turn it off. No launch of `d245d546e405` or of RC2 ran with the setting On, which is
the default of a card without a saved setting. Installing the full KUP is not reported either.
