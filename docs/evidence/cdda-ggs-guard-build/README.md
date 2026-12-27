# Guilty Gear X, sample disc (Japan, Taikenban): the reader one page higher

27 December 2026 (UTC). The first build ([record](../cdda-ggs-build/README.md), reader `c7ca9d80b2e7`, K-UI `a23c432a6c46`) stopped on the console. This is its fix.
Tags: [program] read in the disc's own program, [code] the reader's source, [count] a run on a PC, [console].

**Run on the console on 27 December: it plays with music, with [nine short gaps](#the-console-round-27-december-2026).** Product `6107937` V1.001, `1ST_READ.BIN` CRC-32 `3D6E0E02`.

## What the console showed

The owner: "Guilty gear X demo threw this error after bootstrap 2", two photos of the reader's page, which are not kept here. `BUILD C7CA9D80B2E7`, `FAULT CODE 00000100`, SP `8C007F2C`, HEAP
RESTARTS 0. The row under GAME PR R14 R13 R12 R11: `00000000 00000000 00000000 0006C299 00000011`.

- **The code means a refused disc call**; an SP that starts with `8C007F` is the reader's own small stack [code]. The names over the row do not fit this stop: they are for another depth of that
  stack. The words are what lay there.
- **`0006C299` is sector 443,033 and `11` the call "read by DMA".** Less the usual 150 sectors it is 442,883, where `BGM24.BIN` starts on this disc [count, the disc's own file list]. That tune is the
  second file the game loads, 627 sectors to `0CE3D800`-`0CF77000` [program, count].
- **Why it was refused:** the reader keeps its own memory **and the 32 bytes under it** free of disc reads (`native_resident_lease` in `src/loader/vmu_native_background_resident.c`) [code]. Its memory began
  at `0CF77000`, exactly where the tune ends.

**The mistake was in the first build's plan and in its checks.** They asked whether a file reaches into the reader's place, not whether it touches the 32 bytes before it. The full game's highest file ends 2 KiB
below its reader, so it never met this.

## The fix

| | First build | Now |
|---|---|---|
| The reader's place | `8CF77000`-`8CFBE000` | **`8CF78000`-`8CFBF000`** |
| Picture buffer, same size | `0CFBE000`-`0CFFE000` | **`0CFBF000`-`0CFFF000`** |

One of the 54 values changes with it (`8C010310`); the other 53 stay as the first build's record has them.

| Commit | What |
|---|---|
| `c2c47031` | The place and the value |
| `ed9fb52c` | The recipe; the reader's build ID |
| `93710aa2` | K-UI takes the new file |
| `48694556` | The reader-inputs record; K-UI's build ID |

Reader `ed9fb52cc180`: 377,744 bytes, payload 377,680, CRC-32 `A2E4B499`, `KUI/apps/games/retail-native-cdda-ggs.kui`. **K-UI `486945561b22`: 4,118,384 bytes,** as large as `a23c432a6c46`.

## Checks on a PC

- **The console's stop, found again:** the start-up model now holds every file load against the reader's rule. With the first build's place all ten runs show `BGM24.BIN` refused, and nothing else
  ([run](results/first-build-refused.txt)). **With the new place no load is refused** in the start-up and the seven scenes, and nothing reads or writes the reader's place
  ([run](results/startup-model.txt), `startup_model.sh`).
- **The files that load high up** end at least 4 KiB below the reader ([values](results/values.txt), `ggs_edits.py`, which has the 32 bytes now); the game's changed functions behave as before.
- **An old launch record cannot bring the old place back:** its name on the card is made with the reader's CRC-32, and the reader takes a saved place only if it is the one in its own table [code].
- The launch record on the real program ([record](results/record.txt)), [K-UI's and the reader's own replay](results/arena-route.txt), [K-UI's launch check](results/route.txt).
- **Every other disc takes the file it took before** ([60 lines](results/trial-routes.txt)); only this disc's line changed.
- **Every other reader keeps its bytes**: 49 CD music and stand-alone readers ([list](results/other-readers.txt)) and the [24 Windows CE readers](results/windows-ce.txt). The two lines that say DIFFERENT are the first recipe of each Guilty
  Gear X disc, which its fix replaced.
- VGA, memory-fit, TV, native-witness, refusal-text, arena and game-stack tests, and `check_gui_lines.py --commit 486945561b22` ([lines](results/tests.txt)).

## The console round, 27 December 2026

The owner: "Taikenban worked, but music definitely ran dry during the second fight" [console, owner's word]. K-UI `486945561b22`, this reader (payload CRC-32 `A2E4B499` in `launch-timing.txt`).
The start that stopped before is past, so the place is right. The report ([slot 78](console-2026-12-27/STREAM-slot-078-taikenban.txt)) beside the full game's accepted run [console, report]:

| | Sample | Full game (`264290f1b7ce`) |
|---|---:|---:|
| Music taken from the card | 204.7 s | 230.7 s |
| **Times the music buffer ran dry** | **9** | **0** |
| Blocks read again | 1,025 (5.0 a second) | 1,141 (4.9 a second) |
| Lost bytes inside a run | 5,804 (28 a second) | 6,709 (29 a second) |
| The game's own reads while music played; channels taken; keys dropped | 0 | 0 |
| Plays asked for, tracks repeated | 3, 1 | 5, 0 |

- **On average the card did as well as in the full game.** So something starves the buffer for about 0.3 s and more at some moments only. **Which moments is not known:** the report keeps
  sums, no times. The gaps are not one long silence: the music was playing again when the report was saved, on track 17.
- **Ruled out:** the timer that silenced the full game's fights (the sample has the same two callers and no more; *reason corrected 27 December:* a jump of it would show dozens of false laps, and there is 1); a data read of the game's; the filler tracks (track 17
  is 92 s of real music, and three plays with one repeat do not fit ten-second tracks). A repeat alone does not do it: Speed Devils repeated 51 times with no gap [console].
- **The cure for Fire Pro Wrestling D's gaps is already in this reader** (`TOY_CDDA_AT_ONCE=1`).
- **Studied since:** [why the gaps come](../cdda-ggs-gap-study/README.md). The likely cause is that the reader has no spare timer here, although two are free. [The fix is built](../cdda-ggs-timer-build/README.md), not run on a console yet.
- **To find the moment,** a run has to say it: which stage, what was on the screen, and a report saved right after a gap. Whether the full game has it in the same stage is not known either.

## Not done

- No second reader of this change.
- A fight in the model: its files are not here. By their sizes and the program's constants none ends higher than the files checked.

`package.py OUT KUI_RUNTIME` makes the ZIP: [its README](package-README.txt), [inventory](package-INVENTORY.json), [sums](package-SHA256SUMS.txt).
