<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Fire Pro Wrestling D (Japan): silent CD music

26 December 2026. The cause, the fix as built, [its first console run](#console-result-26-december-2026), and [the reader built for the gaps](#the-gaps-what-is-built-26-december-2026). Game: T18805M V1.002, `1ST_READ.BIN`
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

The owner, on the fix: "Firepro works now but audio clips occasionally", then: "It drops out for like a second". So the music
plays, with gaps. K-UI `a4a604100142`, reader `f4515fbd0d9d`
([report](evidence/cdda-b1-fire-pro/console-2026-12-26/STREAM-slot-61.txt)).

**The gaps are the music running out of data.** They are not loudness, and not the two channels the fix set aside: no channel
was taken back and no key was dropped. [console]

| In the report | Fire Pro | Heisei Mahjong (8 December) | The other games' launches in the same file |
|---|---|---|---|
| Music | 69 s | 71 s | |
| Times the music buffer ran dry | **61** | 37 | 0, but for the two named below |
| Card blocks read again a second of music | **13.9** | 10.1 | under 5; 18 in Disney's |
| Bytes lost while receiving, a second | 118 | 57 | |
| Blocks rebuilt from their checksum | 17.4% | 8.5% | 6 to 14%; 3% in Disney's |

- Two others in that file ran dry as well: Disney's Magical Racing Tour (156, no spare timer) and Star Wars Demolition (11).
- Each gap is about 0.14 s on average (heartbeats at 60 a second against the music given). Several close together would sound
  like one of about a second. The report does not say when each fell. [inference]
- No block was lost for good, no stream was ended for a read of the game's, and the timer was there for every stream. [console]

**Why.** This is Heisei Mahjong's fault ([H1 result, section 3](cdda-h1-result.md)), heavier, on the same sound driver family
(MANATEE 2) and the same small buffer (8,128 frames, 177 ms ahead).
- A read of the sound chip holds the bus. If the card is sending at that moment, a byte is lost. [record]
- One lost byte in a block is rebuilt. With two, the block is read again, and the reader also throws away every good block it
  had already received behind it. [code]
- Several such re-reads in a row outlast the 177 ms. [model]
- Fire Pro's sound library reads sound memory one word at a time, each read behind a wait for the bus (`8C1680E0`,
  `8C169D1C`). [program] How often it does so in play was not measured. The fit below points to several hundred reads
  a second, spread out, not one burst a frame. [model]

## The gaps: what is built, 26 December 2026

**Reader `9f98ffd68fd3`, `retail-native-cdda-fp.kui`, for this game alone. Run on 26 December 2026: the gaps are gone.** The owner: "That's a fix for Firepro."
The switch is `TOY_CDDA_AT_ONCE` (`070cac7a`), on top of the B1 reader.

- **Before:** a bad block ended the stream. The next heartbeat asked the card for it and looked for its start only
  briefly. The card often needed longer, so a second heartbeat went by. Each bad block cost about two video frames. [code]
- **Now:** the heartbeat that finds the bad block asks for it, waits up to 1.15 ms for the card, and starts the stream again,
  if at least 1.97 ms of its 3 ms are left. If not, the next heartbeat does it, with the longer wait. [code]
- Every block's checksum is still checked, and nothing is skipped.

The dry-ring model, with Fire Pro's five nearest fits ([output](evidence/cdda-fire-pro-at-once/results/model.txt)). [model]

| Reader's rule | Gaps a minute |
|---|---|
| As delivered (the console: 53) | 48 to 64 |
| Only the longer wait | 2 to 3 |
| **As built** | **0** |

**Correction.** This page first recommended something else: keep the good blocks behind a bad one, 2 to 4 gaps a minute. That
was wrong. The model then let the stream go on after the bad block at no cost. With the card's own start-up time counted, that
rule gives about 86 gaps a minute, worse than as delivered.

Limits:
- The model is a fit to one run of 69 seconds. It loses 17 to 23% more bytes than the console did.
- A heartbeat that finds a bad block now works longer: up to 1.15 ms of waiting for the card, then music blocks as in any
  other heartbeat. It stays inside the 3 ms that a heartbeat already has. Whether the game shows it is for the console to say.
- If it works, it is the candidate for Heisei Mahjong and Disney's too. Neither has it now.

### Console result: fixed

K-UI `51b1fc82c79d`, reader `9f98ffd68fd3` ([report](evidence/cdda-fire-pro-at-once/console-2026-12-26/STREAM-slot-063-fire-pro.txt)). [console]

| | Before (`f4515fbd0d9d`) | Now |
|---|---|---|
| Music played | 69 s | **162 s** |
| Times the music buffer ran dry | 61 | **0** |
| Card blocks read again a second | 13.9 | 11.3 |

The card still has to send as many blocks again; that no longer costs a gap.

The checks are in [the record](evidence/cdda-fire-pro-at-once/README.md).
