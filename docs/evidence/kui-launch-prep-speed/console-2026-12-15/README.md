<!-- SPDX-License-Identifier: GPL-3.0-only -->
# K-UI launch-preparation speed-up: console run (15 December 2026)

`launch-timing.txt` (SHA-256 `e29c10e8820244e795a670926dee6872b99f4691d0a407a00c68e785da80cb6a`), copied once by the owner at the end. Owner: "Seems to have helped a lot".
Eight blocks: one earlier Roadsters US launch (K-UI fdec3387be2a), Part A on CONTROL 4a668b1a8459, Part B on
58dc682931a2. All CD music reader, New (X), Virtual VMU Off, first launches.

| Game | A total ms | B total ms | Saved | A mde_proof | B mde_proof | A sdk_discovery | B sdk_discovery | B program_extent (A) | B index entries |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Vigilante 8 PAL | 23,071 | 11,211 | 11.9 s | 13,637 | 1,647 | 11,465 | 1,050 | 1,090 (373) | 132,111 |
| Star Wars Demolition PAL | 19,561 | 10,744 | 8.8 s | 10,203 | 1,126 | 8,024 | 508 | 1,093 (279) | 115,397 |
| Dave Mirra PAL | 16,825 | 11,324 | 5.5 s | 6,900 | 1,384 | 4,730 | 721 | 1,232 (420) | 197,156 |
| Suzuki Alstare PAL (C1) | not run | 4,640 | — | — | 536 | — | — | — | 0 (record hit) |

[console] [count]
- Saving per game beats the delivery's estimates for Dave Mirra (estimated about 1 s) and matches Vigilante 8
  (about 10 to 12 s) and Star Wars Demolition (7 to 8 s).
- `sdk_replay` also fell (about 2.17 s to 0.60-0.66 s). The index build shows in `program_extent` (+0.7 to
  +0.8 s), as predicted.
- K2 skipped 12 card lookups on each B discovery launch; C1 was a stored-record hit with index entries 0, as the
  independent read said.
- Part A ran with the Roadsters reader `75d195c74fd5` still on the card (Part A copied only CONTROL/KUI); its
  module load/verify times match Part B's within 0.2 s, so the comparison of K-UI preparation holds.
- Largest remaining phase: `mde_read_hash` about 5.8 to 6.3 s (read about 4.0 to 4.4 s, SHA about 1.6 to
  1.7 s) on the three large programs.
- Not reported: whether each game reached its title with music (the file records only "prepared before
  handoff").
