<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Deep Fighter: CD music in four versions, and South Park Rally (Europe)'s "cannot play"

27 December 2026 (UTC). The owner: "Build Deep Fighter". Before it: [the game with CD music Off](../../cdda-deep-fighter-run-reader.md), [its memory maps](../../cdda-deep-fighter-map-round.md).
While it was built the owner sent a photo of South Park Rally (Europe): "this is a first. Can't play south park rally PAL". Its fix is in the same ZIP.
**Checked on a PC, not run on a console.** The programs are the owner's and are not in this repository.
Tags: [program] read in the disc's own program, [count] a run on a PC, [console], [inference].

## Deep Fighter

It is TrickStyle's kind of game: the same graphics library and start-up, its own memory manager over all of the memory, and a main program that moves its stack into the first block of it [program]. So it
takes round B1's reader, with two things of its own.

**1. A place.** `8CF99000`-`8CFE0000`, the top of the game's memory, which it gives out from the low end. The owner's maps of the US and the Europe disc show `8CF00000`-`8CFE0000` unwritten [console].
Germany and France have the same start-up code, the same memory and no map of their own [inference].

| Version | Product | Size, CRC-32 | The call the reader borrows | Memory from | Stack in |
|---|---|---|---|---|---|
| Europe (En, It) | `T17704D 05` V1.002 | 1,855,868, `A0CB8AAD` | `8C13FF1E` | `8C4236A0` | `8C4236E0`-`8C42B6E0` |
| US | `T17705N` V1.002 | 1,856,380, `B30FAF5A` | `8C13FA9E` | `8C4238C0` | `8C423900`-`8C42B900` |
| Germany | `T17704D 18` V1.001 | 1,855,868, `2C76F727` | `8C13FF1E` | `8C4236A0` | `8C4236E0`-`8C42B6E0` |
| France | `T17704D 09` V1.002 | 1,856,700, `6244609A` | `8C14025E` | `8C423A00` | `8C423A40`-`8C42BA40` |

The borrowed call runs once in a session: the routine that holds it is called from one place, and its second caller is never reached after the first [program].

**2. The disc's header.** The game checks its disc by the 256 bytes the BIOS leaves at `8C008100`. [Fix A](../../cdda-deep-fighter-fix-a-spec.md) gave them to the stand-alone reader. `TOY_DISC_HEADER=1` now gives
them to this reader's part for the console's own card routine: 36 bytes, one object. The other low part has no room, keeps its bytes, and is not the one K-UI starts for Background New.

## South Park Rally (Europe)

The page is the game's own [console, photo]. At its start it asks one routine (`8C0AEBA0`) for the cable and the console's TV standard: 1 is VGA, 2 a US or Japanese console on a TV cable, 3 a European one.
For 2 it shows "cannot play" and stays there; for 3 it asks 50 or 60 Hz; for 1 it goes on [program]. This has nothing to do with the CD music: **any reader shows it on a US console with a TV cable** [inference].

The reader's 60 Hz table for European games ([its rules](../../pal-60hz-tv-catalog.md)) gets one row: `mov #2,r0` at `8C0AEBE0` becomes `mov #1,r0`. The game goes on as with VGA. Its display start-up asks for itself and
already takes 60 Hz for a US console (`8C0AEA40`) [program]. The row acts only on a TV cable and a US or Japanese console. **Only this CD music reader has it;** with CD music Off the game still says "cannot play".

## Source

| Commit | What |
|---|---|
| `fb214e2c` | The disc's header in the reader's SDK low part |
| `3c5ca56f` | Deep Fighter's four places, reader and K-UI |
| `9dab7e50` | South Park Rally's row |
| `1b6534f3`, `d94198d6` | The recipes, each the reader's build ID |
| `763bf7d6` | K-UI's route |
| `38f4a2f5` | The reader-inputs record; K-UI's build ID |

| File | Build | Payload, CRC-32 |
|---|---|---|
| `retail-native-cdda-df.kui`, 377,296 bytes | `1b6534f3ce23` | 377,232, `CEBAB0E8` |
| `retail-native-cdda-spe.kui`, 378,780 bytes | `d94198d6b3f1`, replaces `f3c4b9c57ef5` | 378,716, `7E8A413C` |

**K-UI `38f4a2f549a3`: 4,120,888 bytes, 640 more** than `512ec5825ea2`.

## Checks on a PC

- **The header answer, in the linked reader:** 256 bytes are copied only behind "SEGA", nothing else changes, the other functions are as before; every build it is not for is refused ([run](results/disc-header.txt)).
- **K-UI's launch check on the five real programs:** refused without the route, ready with it ([route](results/route.txt)). Deep Fighter's record is kept, so later launches are shorter.
- **The reader's own replay on the four:** the place, the call and 60 protected spans outside it ([replay](results/arena-route.txt)).
- **The game's own stack** lies in the window the reader accepts, in all four; South Park Rally's row on the real program, and refused for a European console, VGA and an unknown cable ([lines](results/tests.txt)).
- **Every other disc takes the file it took before** ([lines](results/trial-routes.txt)): four new lines, and South Park Rally (Europe)'s new build.
- **Every other reader keeps its bytes** ([list](results/other-readers.txt)), the [24 Windows CE readers](results/windows-ce.txt) too. Three lines say DIFFERENT: the first recipe of each Guilty Gear X disc and this morning's South Park Rally
  file, all replaced.
- `check_gui_lines.py --commit 38f4a2f549a3` ([K-UI](results/kui.txt)).

## The French version's odd read is probably a misread photo

[The diagnosis of 19 December](../../cdda-deep-fighter-gd-stop-diagnosis.md) says France asked for sector `AF0F`, which lies outside every track. The other versions read `AFDF` at that point, one sector, into the same place: on all four discs that is
the folder `ANIMS` [program, disc lists]. The two numbers differ in one character, `0` for `D`. A misread photo explains it best [inference]; the photo is no longer here. If France does stop at `AF0F`, the diagnosis stands.

## Not done

- No second reader of the change, and no run of a game on the PC beside the reader.
- Disc 2 was not looked at. If it starts the same program the reader takes it; if not, K-UI refuses it.
- `tests/test_native_game_stack.py --build` was tried and stops on this reader, as it does on the accepted ones with the newer card driver: its numbers are the older driver's.
- The everyday reader has neither the header answer nor South Park Rally's row.

`package.py OUT KUI_RUNTIME` makes the ZIP, `KUI-CD-Music-Deep-Fighter-27DEC2026-1141-CST-38f4a2f549a3.zip`, 12,539,941 bytes, SHA-256
`77561fa080eded97407d32ca82471021a6ccc17c9e9f18493dc013037e88df24`: [its README](package-README.txt), [inventory](package-INVENTORY.json), [sums](package-SHA256SUMS.txt).
