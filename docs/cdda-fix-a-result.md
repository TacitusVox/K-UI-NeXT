<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Fix A: the console result (Spec Ops US and Toy Commander PAL, 8 December 2026)

Status: **run on the console, 8 December 2026. Fix A works as predicted.**
Reader `1d54e56020a9`, K-UI `945f4e0a836c` (both report slots name the
reader; the owner checks the Diagnostics line before every run). Spec:
[cdda-fix-a-spec.md](cdda-fix-a-spec.md). Delivery:
[cdda-fix-a-delivery.md](cdda-fix-a-delivery.md). Evidence:
`docs/evidence/cdda-fix-a/console-2026-12-08/` (the report file, its
decoding, the owner's words).

The owner [console]: "Seems like the music was clean. I think that was a
fix? You tell me. Toy Commander was fine."

## Against the spec's prediction (section 6)

| What | Predicted | Spec Ops US, slot 007 | Toy Commander PAL, slot 008 |
|---|---|---|---|
| The ring | 0xD040, 12,160 frames (276 ms) | 0xD040, 12,160 (276 ms) | 0xD040, 12,160 (276 ms) |
| Reason at the save | not RING with GUARD | none (the drive idle, the output off) | none (playing) |
| Rings lost to a guard | 1 to 3 (one per movie) | **1** in 294.8 s of music | 0 |
| Rings begun again | 0 or 1 | 1 | 0 |
| Rings run dry | — / 0 | 0 | 0 |
| By ear | continuous; effects no longer cut it | "clean" | "fine" |

Every row is as predicted.

## Spec Ops against H1's run (slot 006, the same game, settings and K-UI)

| Row | H1 (`c542d3eebd59`) | Fix A (`1d54e56020a9`) |
|---|---:|---:|
| Music | 238.3 s | 294.8 s |
| Rings lost to a guard | 61 | 1 |
| Rings begun again | 56 | 1 |
| Keys dropped in the play | 9 | 0 |
| Heartbeats with no card visit (a silent play) | 7,292 of 21,170, about 122 s | 15 of 17,645, about 0 s |
| Blocks read again a second | 0.86 | 0.79 |
| Overruns a second | 10.4 | 12.6 |
| Rebuilt from their CRC | 7.7% | 8.3% |
| Rings run dry | 0 | 0 |

The silent time went from about half the session to none. The card's rates
are of the same size. The one guard lost fits the spec's account of one
history record over the movie's fill when the driver starts again
[inference; which word was lost is not in the report].

## Toy Commander against its earlier sessions

| Session | Music | Read again /s | Overruns /s | Rebuilt |
|---|---:|---:|---:|---:|
| Test 102 (4 December) | 555.2 s | 3.07 | 23.54 | — |
| Unreal round 3 (7 December) | 206.5 s | 2.32 | 14.72 | 8.05% |
| Fix A | 29.2 s | 2.71 | 17.1 | 7.9% |

Within its earlier sessions. Its own table still holds slots 62 and 63
reserved. The session is short (29 s of music, against the spec's about
five minutes), so it shows the new place plays at the right pitch, not a
long run.

## What this settles, and what it does not

- **Settled [console]:** AUDIO64's command history was what cut Spec Ops'
  music; with the ring past it, the music plays through. Fix A stays in the
  CD music reader for every AUDIO64 game. `1d54e56020a9` is the baseline.
- **The music missing at a mission start (H1 result, section 7): answered
  by the owner, 9 December 2026** [console]: "It appears the music was
  playing the entire time, it just sets super low by default. I think Spec
  Ops is okay". The music was there, at the game's own low default Music
  Volume; raising it in the pause menu made it heard. Not a reader fault,
  so the read-only reading of the game's volume path is not needed. Spec
  Ops US is covered.
- **Not measured:** the other AUDIO64 games that link the movie library's
  fill (the sweep is not run); MANATEE 1's own history (not read); a long
  Toy Commander session on this build.

## Related

- [cdda-h1-result.md](cdda-h1-result.md): the diagnosis.
- [cdda-coverage-plan.md](cdda-coverage-plan.md): where this leaves the plan.
