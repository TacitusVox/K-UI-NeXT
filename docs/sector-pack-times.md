<!-- SPDX-License-Identifier: GPL-3.0-only -->
# How fast the console unpacks a game sector

Written 2 January 2027 (CST). The owner asked for the fastest way to keep game images compressed and chose "Speed test
plus ripper fixes". This is the speed test. **Not yet run on a console.**

- **What it is:** a special build of Card tools, one file, `KUI/tools.kui`. Started from the card, it runs by itself,
  saves its log and ends on one page. About 20 seconds [estimate].
- **What it changes:** nothing but its own report folder under `KUI/probes`. The card is opened without a writer until
  the log is saved. The log holds sizes and times, no names and no data of the games.
- **What it decides:** which format a compressed image should use. Nothing that reads or writes such images exists yet.

## What it does

1. Looks for games in `/Games`, two folders deep, and takes the largest data track of up to three of them: the first,
   and the ones a third and two thirds down the list. Without a game it uses `KUI/runtime.kui`.
2. Reads 200 sectors from each, evenly spaced. Sectors of one repeated byte are padding and are left out.
3. Packs each sector in RAM as LZ4, LZO1X-1 and a ZX0 type block. One that does not shrink counts at full size and
   needs no unpacking, as it would in a reader.
4. Unpacks each six times and compares every result with the original. The first time only brings the code into the
   cache. Before each round the input and output leave the cache, as in a reader.
5. Gives every checked unpacker damaged blocks: half a block has to be refused, and no block may touch the memory
   round the output.

| Part | Where it comes from |
|---|---|
| LZ4 | own packer and unpacker for the published block format, `lz4_sector.c` |
| LZO | `third_party/minilzo`, the checked unpacker and the one that trusts its input |
| ZX0 type | own packer, `zx_sector.c`, and SH-4 unpacker, `zx_sector_sh4.S`, in the manner of ZX0 by Einar Saukas |

## How to read the page

- **unpack**: average of all rounds, interrupts on. The log also has each sector's quickest round.
- **slowest**: the slowest sector, by its quickest round. **peak** in the log holds interrupts too.
- **size .700**: 70 % of the original. The packers are the quick ones a ripper would use. A PC packs LZ4 and LZO
  about 5 points smaller.
- **Work per sector**: 86 × (4 × size + 0.06) + unpack + 18 µs, against 445 µs for a raw 2,352-byte sector today
  [console, SCI]. Less is better. It is an estimate until a reader exists.

The choice: ZX0 type if its work is below 445 µs and below the others, otherwise LZO.

## Build and checks

`make -f config/sci2-bootstrap.mk pack-times`. `KUI_PACK_TIMES` exists only in this variant. It starts and saves the
way the [boot disc measuring program](boot-disc-measure.md) does.

`tests/test_pack_times.py` runs the codecs on the PC and the console's own unpackers under an SH-4 emulator; both must
give the same answer to the same 17,976 damaged blocks. Then it runs the whole job on cards made there: raw, cooked and
mode 2 tracks, a music track, no game, an empty card, a read fault, B at 30 moments. Only the console's times are
unproven.

## The package

`KUI-Sector-Pack-Times-02JAN2027-0222-CST-2915a9fe3786.zip`, 1,830,813 bytes, SHA-256
`0e1e6578933fd0b790b4486ee2738f04ff07702ef04bf824b0d2ab9bfc8948b7`. It holds the program, 1,052,632 bytes, and the usual
Card tools `f846ecf18e03` to go back. [README](evidence/sector-pack-times/package-README.txt),
[inventory](evidence/sector-pack-times/package-INVENTORY.json),
[hashes](evidence/sector-pack-times/package-SHA256SUMS.txt),
[what the PC expects](evidence/sector-pack-times/prediction.txt).
