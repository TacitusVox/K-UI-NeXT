<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: the RAM-map round for the B2 games and Virtual-On

Delivered 26 December 2026 (CST): `KUI-CD-Music-B2-RAM-Map-26DEC2026-1501-CST-51494846b661.zip`, 48114 bytes, SHA-256
`4b4cdedd0215907c7cb2d4fad42fd0b2704e9f917a126a85ea39075f9902c64a` ([evidence](evidence/cdda-b2-map-round/)).
**Run the same day: three of the four games have a place for the reader. Mortal Kombat Gold gave no map** ([results](#results-26-december-2026)).
The three, and Virtual-On (U), [are built](cdda-b2-build.md).

It answers one question for each game: which memory does it never write, so that the CD music reader can live there? The
builds that follow are specced: [the seven games](cdda-b2-seven-games-study.md) (section 10) and
[Virtual-On](cdda-virtual-on-study.md) (section 8).

## Results, 26 December 2026

[The four maps, decoded](evidence/cdda-b2-map-round/console-2026-12-26/maps.txt). In Virtual-On the owner "played a few matches and
tried different modes"; what they played in the others was not said. A map only shows what one session touched.

| Game | Never written | Verdict |
|---|---|---|
| Reel Fishing Wild (U) | `8CF60000`-`8CFE0000`, 512 KiB, the top of the game's heap; and 1,920 KiB from `8C2C0000` | **A place with a guard page.** The top is the better one: the heap fills from the low end [the study, code] |
| South Park Rally (U) | `8CF00000`-`8CFE0000`, 896 KiB, the top of the heap; and 5,760 KiB from `8C860000` | **A place with room to spare** |
| Virtual-On (J) | `8CF40000`-`8CFC0000`, 512 KiB; and 1,792 KiB from `8C720000`, 512 KiB from `8CC40000` | **The planned place, `8CF77000`-`8CFBE000`, was never written,** in a few matches and different modes |
| Mortal Kombat Gold (U) | Nearly everything | **No map.** The page came by itself right after the second bootstrap |

**Mortal Kombat Gold.** GD STOP means that the reader refused a disc request or could not serve it. This page does not say
which: the LOW row took the place of that line. Apart from the program's own memory the game had written one page, `8CC80000`,
where its last region starts (the stream buffer). So it stopped at one of its first reads.

- **The answer, the same evening:** with CD music Off and Background loading Off the Standard reader `9209cc9e1e42` stops it too, on
  V1.006 ("Rev 1"): GD REQUEST REJECTED, command `11`, reason `7`, PR `8C04C58E` [console]. That is a disc read by DMA to a place
  the reader does not allow. The place is not in main memory [program]; most likely it is sound memory, as in Roadsters
  [inference: the page does not print it].
- **So the map test was not the cause,** and Mortal Kombat Gold plays with no reader of ours today. [Its study](cdda-mk-gold-study.md) has the cause and the answer. The
  start files of V1.006 and V1.001 are on the machine that builds.

**What comes next.** Reel Fishing Wild (U), South Park Rally (U) and Virtual-On (U, J; the US disc has its map from
[the B1 round](cdda-b1-map-round.md)) [are built](cdda-b2-build.md). Fisheyes Wild (J) [has its map](#fisheyes-wild-27-december-2026); South Park Rally (E) [needed none](#the-european-south-park-rally-27-december-2026) and [is built](evidence/cdda-south-park-europe-build/README.md).

## The European South Park Rally, 27 December 2026

Its files came (T-8112D-50 V1.001, `5577BBF5`). **It needs no map of its own** [inference from the US map and the study]:

- Both programs keep the same kind of heap, filled from the low end up to `8CFFFFE0`. The European one starts 2,144 bytes higher (`8C111400`, US `8C110BA0`) [the study, code].
- On the US disc nothing from `8C860000` to `8CE00000` was written, nor `8CF00000`-`8CFE0000` [console]. The European game would have to use about 5.6 MiB more to come near the reader's place.
- Not checked: the European disc itself on a console. The US result was one session.

## Fisheyes Wild, 27 December 2026

T9105M V1.003, `84C1BC63`, on the map reader `115dd4e965e9` [console, the owner's photo]. [The map, decoded](evidence/cdda-b2-map-round/console-2026-12-27/maps.txt); what was played was not said.
The owner expects it to be "the same as that other fishing game", Reel Fishing Wild (US).

- **The memory agrees:** never written are `8CF40000`-`8CFE0000`, 640 KiB, the top of the heap, and 1,920 KiB from `8C2C0000`. The US game's map had 512 KiB at the top.
- **The place of the US game's reader, `8CF99000`-`8CFE0000`, is free here,** with 356 KiB below it (US 228 KiB).
- **The start-up code is the same at other addresses;** [the build](evidence/cdda-fisheyes-wild-build/README.md) is made. Before it: The two programs differ (1,816,900 and 1,819,524 bytes).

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
