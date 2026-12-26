<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Fire Pro Wrestling D (Japan): silent CD music

26 December 2026. The cause, the fix as built, and [its first console run](#console-result-26-december-2026). Game: T18805M V1.002, `1ST_READ.BIN`
1,653,248 bytes, CRC-32 `BA71A856`. The program was read in place; none of it is in the repository.

## In short

- **The game ran, and its CD music was silent.** The reader's report of 25 December: 2 plays asked, 0 seconds heard. Its sound
  output found the driver but no two stream channels free (why 4, detail 1).
- **Why:** the game divides the sound chip's 64 channels itself: 40 music voices, 24 effect channels, 0 streams. Two channels
  must be marked as streams before the reader may use them.
- **The fix:** the game now asks for 38, 24 and 2. Two halfwords of the program change in memory; the disc does not.

## The change

| Address | Instruction | From | To |
|---|---|---|---|
| `8C041BBC` | streams (`mov #n,r6`) | 0 | 2 |
| `8C041BC2` | music voices (`mov #n,r4`) | 40 | 38 |

- It is the program's only call of the sound library's split routine (`8C159454`), at `8C041BC0` [program].
- The game links nothing that opens a stream [program], so channels 62 and 63 stay free for the CD music.
- The effect channels stay at 24; the game opens 20 and 4 of them [program].
- **The price:** two fewer voices for the game's own sequenced music. If a tune needs more than 38 at once, notes drop out
  early. Whether any does is not established.
- It uses the port-split list that already serves ten other programs (`include/kui/game_port_split_catalog.inc`),
  behind `TOY_FIRE_PRO=1`. The edit is made at the last step before the game starts, after the reader has recognised the
  program by its hash.

## Checks [PC]

- The disc's own sound driver file (2.02.05) in a model of the sound CPU: 40/24/0 gives the console's failure, 38/24/2 gives
  the pair 62 and 63 ([results](evidence/cdda-b1-fire-pro/results/driver-split.txt)). **The console runs driver 2.02.07**,
  which is not on this machine. The same 2.02.07 played music in 14 other launches.
- The rest is in [the record](evidence/cdda-b1-fire-pro/README.md).

## Known limit

A+B+X+Y+Start restarts the game's memory pool, which this reader cannot follow; it stops. That is not new
([spec](cdda-b1-build-spec.md)).

## Console result, 26 December 2026

The owner, on the fix: "Firepro works now but audio clips occasionally". So the music plays. What clips, and why, is open; the
report files are to come.
