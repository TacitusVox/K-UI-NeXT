<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: the RAM-map round for the B2 games and Virtual-On

Delivered 26 December 2026 (CST): `KUI-CD-Music-B2-RAM-Map-26DEC2026-1501-CST-51494846b661.zip`, 48114 bytes, SHA-256
`4b4cdedd0215907c7cb2d4fad42fd0b2704e9f917a126a85ea39075f9902c64a` ([evidence](evidence/cdda-b2-map-round/)). Not run yet.

It answers one question for each game: which memory does it never write, so that the CD music reader can live there? The
builds that follow are specced: [the seven games](cdda-b2-seven-games-study.md) (section 10) and
[Virtual-On](cdda-virtual-on-study.md) (section 8).

## What it is

- One file, `KUI/apps/games/retail-native-standalone.kui`: the map build `51494846b661`, 74,192 bytes, unchanged since
  7 December. Nothing was compiled and K-UI does not change.
- The owner backs up their own file and puts it back. The ZIP holds no copy of it. Expected: `8ba142e721b5`, 76,232 bytes.
- CD music, virtual VMU and RAM patches Off; Background loading New (X). One launch per game, no control.

| Order | Disc | CRC-32 | Tracks | Data pieces allowed |
|---|---|---|---:|---:|
| 1 | Mortal Kombat Gold (U, V1.006) | `8FFA4F89` | 53 | 11 |
| 2 | Reel Fishing Wild (U) | `E83BBCDA` | 21 | 43 |
| 3 | South Park Rally (U) | `0DE05EEF` | 13 | 51 |
| 4 | Virtual-On (J, HDR-0040) | `BB79F8CE` | 58 | 6 |
| Later | Mortal Kombat Gold (U V1.001, E), Fisheyes Wild (J), South Park Rally (E) | `556A02EF`, `5E5E3C93`, `84C1BC63`, `5577BBF5` | | |

## Checks [PC]

- K-UI `a4a604100142` and `8a5fbcc53b51` admit the map build on the standalone route, with the same answers as the
  everyday file ([results](evidence/cdda-b2-map-round/results/admission.txt)).
- **The route of these eight was not repeated on their own programs:** those files are no longer on the machine that builds.
  It rests on the runs of [the study](evidence/cdda-b2-seven-games-study/outputs/route.tsv) and of
  [the B1 round](evidence/cdda-b1-map-round/outputs/route.tsv), on the 25 December sweep (CD music On: none of the eight
  changed its answer), and on a reading of what changed in K-UI since: every new step belongs to a CD music reader. Fire Pro
  Wrestling D, whose program is here, still takes this route ([result](evidence/cdda-b2-map-round/results/route.txt)).

## Reading the result

`tools/decode_native_ram_map.py` on each RAM row; free runs of 128 KiB pages outside `8CE00000`-`8CF00000` that end at or below
`8CFE0000`. Four pages or more: a place with a guard page. Three: the owner decides. Fewer: no place. For Virtual-On (J) the
question is whether `8CF77000`-`8CFBE000` stays unwritten in a match.
