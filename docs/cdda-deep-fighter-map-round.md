<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Deep Fighter: a memory map for the CD music reader's place

27 December 2026 (UTC). The owner: "Oh yeah build Deep Fighter's ram map". One small ZIP, one reader file, for the test only.
Tags: [code]; [count] a run on a PC; [console]; [record] an earlier document; [inference].

## Why

- Deep Fighter plays with CD music Off on [its own reader](cdda-deep-fighter-run-reader.md) [console, owner's word]. With CD music On, K-UI refuses it: no
  place for the CD music reader is known.
- Its memory manager owns everything from `8C4236A0` (`8C423A00` France, `8C4238C0` US) to `8CFFFFE0`, and hands it out from the low end up [record:
  [the study](cdda-b1-lease-home-study.md), section 3]. So the top may stay unused, but only a map shows it.
- The map of 19 December showed nothing: that build lacked the game's disc check fix, and the game left at its start
  ([record](cdda-b1-map-round.md)).

## What it is

| | |
|---|---|
| File | `KUI/apps/games/retail-native-standalone.kui`, build `115dd4e965e9` |
| Size | 76,300 bytes; payload CRC-32 `9A0C234E` |
| SHA-256 | `20b5c1371ff99b794cbfcb8e2aaddae2a8f4f566f53ea7053f842cfd5af06bb5` |
| Recipe | `Makefile.native-standalone-ram-map-run-test`: Deep Fighter's reader (runs and the disc check fix) with the RAM map |
| Replaces for the test | the everyday reader `8ba142e721b5`, 76,232 bytes; it is in `RESTORE/` |
| K-UI | none in the ZIP; the installed `4608641b5551` |

- **No reader source changed** [code]. The recipe is new and is not a reader input.
- **Not the map build of the last rounds** (`51494846b661`): that one has the old card driver, on which three versions stopped while loading on 19 December, and
  no disc check fix.
- **Its page** has the RAM row in place of the STEP word and the card stream's totals. The source does not allow them together.
- **Room:** 112 bytes free below the stack [count].

## Checks on a PC

[build.txt](evidence/cdda-deep-fighter-map-round/outputs/build.txt), [admission.txt](evidence/cdda-deep-fighter-map-round/outputs/admission.txt) [count]:

- Two builds from a clean checkout give the same bytes. The stack check passes with its margin.
- The linked marking and the linked report, run on a model of the memory and the cache: every page that was written loses its mark, no other does, for six
  program sizes.
- The disc check fix as linked: function 2 copies the header, the other functions are as before.
- K-UI `4608641b5551` admits the file on the same route and with the same answers as the everyday reader. So does `c720c8237f47`, the K-UI after it.
- The everyday reader still rebuilds to its delivered bytes. The reader-inputs hash is unchanged. `test-game-vga` passes.

**Not checked:** the game itself on this file (no Deep Fighter program is in this container), and anything on a console. No independent read was made: no source
changed.

## The console round

CD music, virtual VMU and RAM patches Off; Background loading New (X). One launch for each version, no control.

| Order | Disc 1 of | CRC-32 |
|---|---|---|
| 1 | Europe (T17704D 05 V1.002) | `A0CB8AAD` |
| 2 | US (T17705N V1.002) | `B30FAF5A` |
| Only if the owner likes | Germany (T17704D 18 V1.001), France (T17704D 09 V1.002) | `2C76F727`, `6244609A` |

Germany and France are near copies of the first. Without maps of their own they rest on it [inference].

## Reading the result

`tools/decode_native_ram_map.py` on the RAM row; free runs of 128 KiB pages outside `8CE00000`-`8CF00000` that end at or below `8CFE0000`. Four pages or more: a
place with a guard page. Three: the owner decides. Fewer: no place. The two to look at first are `8CF99000`-`8CFE0000` and `8CDB9000`-`8CE00000`.

## Results, 27 December 2026

**Run 1: there is a place** [console, one photo; the photo is not kept here]. Page: `BUILD 115DD4E965E9`, GD STOP, FN `0`, CMD `11`, LBA `AFDF`, COUNT 1, DEST `0C4936E0`,
RAM `00000000 00000008 00000000 7F800000`.

- **Free in this run** [count]: `8CEE0000`-`8CFE0000`. Outside `8CE00000`-`8CF00000` that leaves `8CF00000`-`8CFE0000`, **seven pages in a row**; the rule wants four. It holds
  the first place looked for, `8CF99000`-`8CFE0000`, with 612 KiB of untouched memory below it down to `8CF00000`.
- **The second place is out:** the pages of `8CDB9000`-`8CE00000` were written. One page low down, `8C460000`, was not; it is too small.
- **How far up the game got is not known exactly:** somewhere from `8CDE0000` to below `8CEE0000`. The map does not mark most of the pages between, where the reader's own start-up part lies [code].
- **Which version: Europe (English, Italian), disc 1** [console, `launch-timing.txt`, which arrived later on 27 December]: K-UI `4608641b5551`, map reader `115dd4e965e9`. The owner had said "I played about 15 mins on the
  NTSC version". The page's destination had pointed to Europe or Germany too: it lies `70040` above their memory manager's start (`8C4236A0`), as France's `0C493A40` did on 19 December. **The US version has no map yet.**
- **The stop** fits the card being taken out: LBA `AFDF` is 45,023, a sector the disc has, near the start of its third track [inference].
- **Played:** about 15 minutes [console, owner's word]; which parts was not said. A part that was not played may use more.

**Run 2, the US version: the same place** [console, one photo; the photo is not kept here]. The owner: "I played NTSC deep fighter for half an hour." Page: `BUILD 115DD4E965E9`, GD STOP, FN `0`, CMD `11`, LBA `AFDF`,
COUNT 1, DEST `0C493900`, RAM `00000000 00000008 00000000 7F800000`.

- **The RAM row is run 1's, word for word:** free are `8CEE0000`-`8CFE0000` and `8C460000`-`8C480000`. So `8CF00000`-`8CFE0000` stayed unwritten in both versions, in about 15 and 30 minutes of play.
- **It is the US version:** the destination lies `70040` above the US memory manager's start, `8C4238C0`, as run 1's does above Europe's [count]. Its `launch-timing.txt` was not sent.
- **The stop** is the same as run 1's: one sector, `AFDF`. That fits the card being taken out [inference]; what the owner did at that moment was not said.
- Which parts of the game were played was not said. A part that was not played may use more.

**There is a place in both, so the maps are done.** Germany and France are near copies of the Europe version and rest on it [inference]; no map of them is needed.

**The build is made:** [record](evidence/cdda-deep-fighter-build/README.md), 27 December.

## Next, by result

| Result | Next |
|---|---|
| A place in both | Deep Fighter's CD music reader: its place, its controllers, the disc check fix in that reader, K-UI's route. A spec and a build, high effort |
| No place | Whether the memory manager's end can be moved down, as in Guilty Gear X and Mortal Kombat Gold. A study |
| GD STOP before the card is out | The page's RAM row still counts, but only for what was played |

## Delivery

`KUI-Deep-Fighter-RAM-Map-27DEC2026-0032-CST-115dd4e965e9.zip`, 94,613 bytes, SHA-256
`881061bc95790d5622108da219cdbd35d47f22e1ccc941310e3e2c0062e0e542`. The archive is not in the repository; its README, inventory and hashes are
[here](evidence/cdda-deep-fighter-map-round/). Run 1 and run 2 are above; Germany and France were not run.
