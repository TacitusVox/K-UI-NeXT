# Guilty Gear X, sample disc (Japan, Taikenban): CD music

27 December 2026 (UTC). The owner: "Guilty Gear X worked. If you could build the fix for the Demo too that'd be cool". The full game: [its accepted build](../cdda-ggx-clock-build/README.md).
Tags: [program] read in the disc's own program, [count] a run on a PC, [console].

**Run on 27 December and stopped after the second bootstrap: the reader refused the start-up tune, which ends right at its place. [The fix](../cdda-ggs-guard-build/README.md) replaces this build.** Product `6107937` V1.001, `1ST_READ.BIN` 1,419,392 bytes, CRC-32 `3D6E0E02`.

## What is the same and what is not

- **The same as the full game** [program]: the sound driver file, byte for byte; six controller lists in the same slots; the game's own memory manager on Sega's pool; the frame's timer
  routine; the fight music's request. All at other addresses.
- **Not the same: the menu tunes.** The sample keeps 24 (start-up, profile) and 27 (versus) at `0CE3D800`, and both reach above `0CF72000`, the full game's place for the reader.
  - Sending both through the game's empty heap, as in the full game, would lose the profile's tune: the sample loads it while that scene holds a heap block.
  - Loading both at `0CD0D000`, beside tune 23, would be one value. **It would break pictures:** the profile waits until the next stage is loaded there, and loads the tune right after.
  - **So:** tune 24 stays. The reader's place and the picture buffer lie `5000` higher than in the full game, right behind that tune. Only 27 takes the heap, and only while it is empty.

## The values: 54 halfwords in this disc's own reader

| What | Where | Change |
|---|---|---|
| Picture buffer | `8C010310` | `0CF9C000` to `0CFBE000`; it ends at `0CFFE000` |
| Tune loader ([source](tune27.s)) | `8C06CE0A`-`8C06CE54`, `8C06CEE4` | tune 27 to `0C190020`, then the heap's own start again; 23 and 24 as before |
| End of the sound start | `8C06D402`-`8C06D418` | channels 62 and 63 stay out of the driver's list, with the reader's mark |
| Timer routine | `8C07AA0A`, `8C07AA1E` | timer 0 is not stopped and its count not set back |

The reader's place is `8CF77000`-`8CFBE000`.

## Source

| Commit | What |
|---|---|
| `8ba31a19` | The sample's six controller lists; `TOY_GGX=2`. One address is tested as a distance: the number itself lies where the worker is linked, and the relocation check refused it |
| `dca47857` | The reader's place |
| `2b5192b7` | The 54 values |
| `c7ca9d80` | The recipe; the reader's build ID |
| `2cd1049b` | K-UI's route |
| `a23c432a` | The reader-inputs record; K-UI's build ID |

Reader `c7ca9d80b2e7`: 377,744 bytes, payload 377,680, CRC-32 `E4F50E35`, `KUI/apps/games/retail-native-cdda-ggs.kui`. **K-UI `a23c432a6c46`: 4,118,384 bytes, 488 more** than `c720c8237f47`.

## Checks on a PC

- **The game's own functions, before and after** ([values](results/values.txt), `ggs_edits.py`): the three tunes go where the table says and their files fit; with a block in the heap, 27 loads nothing;
  the sound start makes its one store; two frames of the timer routine neither stop the timer nor set the count back. Nothing else in the program branches into the changed code or reads it.
- **Start-up and seven scenes in the model** ([run](results/startup-model.txt), `startup_model.sh`): the program as it is writes into the reader's place; with the values nothing reads or writes there. The
  picture buffer works at its new address, and nothing is written above `0CFF6008`.
  The game's two check words at `0CFF6000` now lie 229 KB inside the buffer (250 KB in the full game). They are written at the start-up only, and what a wrong word leads to is an empty function (`8C024A4C`) [program].
- **Every use of the timer** ([list](results/timer.txt), `timer_readers.py`): 44 in the full game, the same 44 here. There each reader of the count was found to measure differences.
- **The launch record on the real program** ([record](results/record.txt), [K-UI and the reader's stage](results/arena-route.txt)): six lists, the place, and the reader's bind on the memory the start-up left.
- **K-UI's launch check** ([route](results/route.txt)): refused without the route; with it ready, and replayed at the next launch.
- **All 54 discs with a reader of their own, and the others of last round's table** ([60 lines](results/trial-routes.txt)): each takes the file it took before. Only this disc's line is new.
- **The full game's accepted reader builds to its bytes**, `264290f1b7ce`, and so does every other CD music
  and stand-alone reader ([50 lines "same"](results/other-readers.txt)) and the [24 Windows CE readers](results/windows-ce.txt). The one line that says DIFFERENT is the first Guilty Gear X recipe, which its fix replaced.
- VGA, memory-fit, TV, native-witness, refusal-text and stage tests ([lines](results/tests.txt)), and `check_gui_lines.py --commit a23c432a6c46`.

`tests/test_stage_hook_putback.py --build` fails on this reader, with "variables at 8c0077e0, the host cases use 8c007e00". It says the same of the accepted full-game reader: its host cases are for another recipe.

## Not done

- No console run and no second reader of this change.
- A fight in the model: its files are not here. That no fight writes into the reader's place rests on every constant that names an address up there and on the files' sizes, as for the full game.
- The versus screen reached from a real fight or profile. If the heap were in use there, the tune would be missing; nothing would be overwritten.
- `tests/test_game_memory_fit.py --ggs` ran on made-up programs only: with real ones it wants every earlier row's program too. The row was checked on the real program by `ggs_edits.py`.

Of the disc's 19 fight tracks five are real music; the others are the same ten seconds. A stage without proper music need not be a fault.

`package.py OUT KUI_RUNTIME` makes the ZIP: [its README](package-README.txt), [inventory](package-INVENTORY.json), [sums](package-SHA256SUMS.txt).
