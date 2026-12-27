<!-- SPDX-License-Identifier: GPL-3.0-only -->
# South Park Rally (Europe): CD music

27 December 2026 (UTC). The owner: "Build South Park Rally". The US disc: [its lock and its accepted run](../../cdda-south-park-lock.md), [its place and rules](../../cdda-b2-build.md).
**IN PROGRESS, not delivered:** the rebuild of the other readers and of the 24 Windows CE readers, the routes of the other discs and the last exit-rule tests are still running; the lines about them below, their result files and the ZIP are not there yet.
**Checked on a PC, not run on a console.** Product `T-8112D-50` V1.001, `1ST_READ.BIN` 1,184,772 bytes, CRC-32 `5577BBF5`. The program is the owner's and is not in this repository.
Tags: [program] read in the disc's own program, [count] a run on a PC, [console].

## It is the US program, moved a little

The console library lies at the same addresses. The game's own part lies `780` higher, its heap starts `860` higher, and its sound driver file is an AUDIO64 [program].

| | US | Europe |
|---|---|---|
| The library's lock pointer | `8C012124` | the same |
| The start-up changes it at; the reader's borrowed call | `8C0B528C`; `8C0B5298` | `8C0B5A0C`; `8C0B5A18` |
| The controller start-up's call | `8C0ABC96` | `8C0AC416` |
| The two cells with the controller buffers | `8C0DDCAC`, `8C0DDCB0` | `8C0DE4AC`, `8C0DE4B0` |
| The buffers | `AC19D6C0`, `AC1A9700` | `AC19DF00`, `AC1A9F40` |
| The start-up's one load of the boot entry | `8C0B526A` | `8C0B59EA` |
| The heap | from `8C110BA0` | from `8C111400` |
| The reader's place | `8CF99000`-`8CFE0000` | the same |

**The place rests on the US disc's memory map** [inference]: there nothing above `8C860000` was written, and the heap fills from the low end. [Why no map of its own was asked for](../../cdda-b2-map-round.md#the-european-south-park-rally-27-december-2026).

## Source

| Commit | What |
|---|---|
| `3f77b12b` | The rows for the reader and K-UI, under a switch of their own (`TOY_RALLY_EUROPE`), so that the accepted file for the US disc keeps its bytes |
| `f3c4b9c5` | The recipe: the US disc's reader (`dfd2c53fd015`) with that switch; the reader's build ID |
| `6200fa45` | K-UI's route |
| `512ec582` | The reader-inputs record; K-UI's build ID |

Reader `f3c4b9c57ef5`: 378,716 bytes, payload 378,652, CRC-32 `E08BCCB2`, `KUI/apps/games/retail-native-cdda-spe.kui`. **K-UI `512ec5825ea2`: 4,120,248 bytes, 412 more** than `280b03a9201e`.

## Checks on a PC

- **The parts that stay beside the game are the accepted US reader's,** byte for byte but for the build ID [count]: the four files that the reader holds as they are. The new rows sit in the start-up part.
- **The lock, on the real program:** K-UI makes the record, the reader's own code takes it, and its gate goes into the program; 425 changes, each alone, are refused ([run](results/lock.txt)).
- **The controller buffers** (`bind.py`): the right addresses are accepted, eight wrong states refused ([run](results/bind.txt)).
- **K-UI's launch check on the real program:** refused without the route, ready with it ([route](results/route.txt)). As with the US disc no record is kept, so every launch runs the whole check.
- **The reader's own replay:** the place, the call at `8C0B5A18` and 60 protected spans outside it ([replay](results/arena-route.txt)).
- **The rules ask for their own program:** each version's size or SHA-256 with the other's is refused; the exit and layout rule tests pass in all 25 build states ([lines](results/exit-rules.txt)).
- **Every disc with a reader of its own takes the file it took before** ([lines](results/trial-routes.txt)); only this disc's line is new.
- **Every other reader keeps its bytes:** (still running) CD music and stand-alone readers ([list](results/other-readers.txt)) and the [24 Windows CE readers](results/windows-ce.txt). The two lines that say DIFFERENT are the first recipe of each
  Guilty Gear X disc, which its fix replaced.
- The linked reader, memory-fit, TV, VGA, native-witness, refusal-text, arena, game-stack and switch tests ([lines](results/tests.txt)); `check_gui_lines.py --commit 512ec5825ea2` ([K-UI](results/kui.txt)).

## The console round

One launch, two races, a report while music plays. No control: no other disc's reader changes. The US run took the music's channels 12 times for about 0.7 s each and the owner heard nothing wrong; the same is
to be expected here.

## Not done

- No second reader of the change: the values were found by laying the program beside the accepted one.
- No run of the game on the PC beside the reader, and no memory map of this disc.
- The two buffer addresses come from [the study's model](../cdda-b2-seven-games-study/outputs/spr-layout-model.txt). The model's US values were confirmed on the console; the European ones are not. If they are wrong the
  reader stops with a page and writes nowhere.
- The picture: the game's own; whether it is 50 Hz on a TV cable was not looked up, and no 60 Hz row was made.
- Quitting from the game's own menu may show a page with code 46 or 47, as on the US disc.

`package.py OUT KUI_RUNTIME` makes the ZIP: [its README](package-README.txt), [inventory](package-INVENTORY.json), [sums](package-SHA256SUMS.txt).
