# Sega Smash Pack's Genesis games: K-UI's own start

Mike, 1 January 2027: "Can you try to revamp smash pack? The loading times are
horrendous", "we should do our own work", and, about the small virtual VMU,
"Could just implement that in with it". Mike authorized the study at any
effort; builds run on Opus at high effort.

Status: built, delivered 2 January 2027 (docs/evidence/smash-genesis-start/).
Checked on the PC only; not yet run on the console.

## Where the time goes today

From Mike's timing file (Sonic, docs/evidence/smash-genesis-start/): 11.4 s
from the emulator's start to its first instruction, and the emulator is read
5.8 s before that count ends its first part. The largest parts:

| Part | ms |
|---|---:|
| Emulator read by the disc's own loader through the menu's reader | 5829 |
| Check that the emulator's unused memory is as expected | 1701 |
| Check of the emulator's library and allocator | 1263 |
| Emulator's start-up run twice for its allocator | 903 |
| Our module from the card | 427 |
| Everything that the save card needs | about 750 |

The game's own file, read after that, is not in the count.

## The new start

1. **Menu's module (outer).** The disc's launcher reads the emulator with one
   call (`8c015e4c` names the read function). That call answers at once for
   the emulator's 903 sectors. The rest of the launcher and GINXFER run as
   they are; the 8 KB launch context is taken from GINXFER's header.
   The menu's reader at `8c004000` stays and keeps serving the emulator.
2. **New module for the ten games** (`retail-smash-native-menu.kui`): checks
   the card session's receipt, opens, recovers and checks the save card with
   the accepted code, reads the emulator straight to `8c010000` with its own
   card reader, checks it (CRC32), puts the context in, connects the companion
   and starts the emulator with GINXFER's registers.
3. **Companion**, 32 KB at `8cbf8000`, below the emulator's file buffer,
   reserved by the one word that
   tells the emulator where its heap ends (`8c01019c`): the small virtual VMU,
   a fast read for the game's file, and the way back to the menu.

No check is dropped that protects the save card or the disc data: every card
block keeps its CRC16, the emulator its CRC32, the save card its receipt,
journal and read-back. What goes is work that only served the old way of
finding memory.

## Words changed in the emulator (size and CRC32 pinned)

| Address | What it is | Now |
|---|---|---|
| `8c01019c` | end of the heap, `0d000000` | `0cff8000` |
| `8c1cc1bc` | function that turns the request list's address | companion: list before it goes out |
| `8c1bacf0` | function that hands the answers on | companion: answers, then the function |
| `8c0176e0` | file read for the game's file | companion: fast read |
| `8c0117f0` | application reset | companion: back to the menu |

## Saves

Same file, same format. The save that the old module wrote is read by the new
one. Smash Pack always uses its own save card, also with Virtual VMU Off.

## When it stops

The page shows `RET`, `4700` plus a step (both hex), and one value:

| Step | Meaning | Value |
|---|---|---|
| 1 | launch record not as expected | word |
| 2 | menu's runtime or video record | word |
| 3 | map of the disc | result |
| 4 | card port | state |
| 10, 11, 12 | save card: its record, opening the SD card, receipt and recovery | 0, 0, result or `10000` plus the CRC16 of the message |
| 20, 21 | emulator: read, CRC32 | sector, CRC32 found |
| 30, 31 | launch data: choice, context | 0, choice |
| 40 to 43 | companion: a word to change, its image, the card's protocol, the way back | address or value |

`4701` comes from the way back.

## K-UI's search

K-UI searches each module for its records and takes exactly one of each. A
second blank choice record in the module's own data made it refuse the whole
set; found before delivery. `tests/test_smash_collection_end_to_end.py FOLDER`
runs K-UI's preparation on the files that go onto the card.

## Order

Menu's module, new module, companion, way back; each with its own test. Then
Virtua Cop 2's music (docs/smash-vc2-music-spec.md) goes into the same ZIP.
Not in this step: a packed emulator prepared by K-UI, and the two Windows CE
games' own start.
