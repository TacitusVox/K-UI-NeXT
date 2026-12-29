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

## Power Stone 2 with the virtual VMU On, the same day

The owner: "With Virtual VMU on, Power Stone 2 doesn't launch", then "it works if I turn the background loader off". So the virtual VMU has now
run on RC2 in Power Stone 2, with Background loading Off (console-run; a save was not reported).

- **The refusal is K-UI's pool rule of 27 November (`6a3aecb1`), not new in RC2** (read from the code and the records, no log of that launch). The
  combined reader takes a 284 KiB lease (`0x47000` in the shipped module) from the game's SDK pool. Power Stone 2's pool is 512 KiB
  ([sweep](../native-library-sweep-2026-10-28.json)), and K-UI allows a quarter of it.
- **The message is incomplete:** it offers "Set Virtual VMU Off". Background loading Off also starts the game and keeps the virtual card.
- **Dead or Alive 2, from the code only, not run:** with both settings On, K-UI probably starts it on the standalone reader, without the virtual card,
  and says so only in the log.
- **The owner's decision:** publish RC2 as it is. "Until I get virtual VMU working on the whole library, this would just be a band aid."
