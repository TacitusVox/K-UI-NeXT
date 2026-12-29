<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Roadsters: the drawing buffer inside the reader's memory (26 December 2026)

For [the reboot page](../../cdda-roadsters-reboot.md). The checks here ran on a PC. **The fix ran on the console the same day, and
both versions play** ([the owner's two reports and K-UI's times](console-2026-12-26/); the first of the three launches in the
times is Mortal Kombat Gold's, [the map round](../../cdda-b2-map-round.md)).

`run_all.sh` does all three checks in about a minute ([results](results.txt)). It needs both games' start files and the reader's
linked `native-ra-aux.elf` (build `1f7932f2ca10`). None of them is in this repository, and neither are the game's lists that the
run makes.

1. **Both programs' own start-up,** as it is and with the buffer trimmed (`cut.py`): who writes into the reader's memory, where the
   lists lie, how many frames are drawn. 900 million instructions, about 10 seconds of the game.
2. **The same with a spoiled list:** every list that starts in the reader's memory arrives as other data.
3. **The reader's own linked routines** with the game's drawing data over their state (`over.py`, `stub.s`), in 40 placements each.

The model is [the one of 11 December](../cdda-looney-tunes-l1-build/h8-rerun/model/emu.c) with real floating-point arithmetic
(`make_emu_rd.py`) and a small console around it (`rd_hw.inc`): screen interrupts, list transfers, the end of drawing, a clock,
controllers that do not answer, blank settings, and a disc.

## The fix, built

Reader `e3ad7bb55cfe` ([recipe](recipes/rd3), `build.sh rd3 OUT`), 381,612 bytes, SHA-256 `d751a0bd529144e2def4c3dcaa1a38ba18055627b3fb6194b71cb7f285520013`,
and K-UI `8e4523f98fcf`, 4,113,720 bytes, the same as before. Delivered on 26 December 2026 (CST) as
`KUI-Roadsters-Fix-26DEC2026-1721-CST-8e4523f98fcf.zip`, 12,519,773 bytes, SHA-256
`17ad416740cabe55a051bcc73775d025f942457951aca84737d96652424d03fc`.
Reader `e4f2d9876aca`, the same without the crash page, takes its place ([record](../cdda-b2-build/README.md)). Checks, all on a PC:

- **The reader:** in its start-up part only the two Roadsters tables grew, by three and four halfwords. The parts that stay
  beside the game are byte for byte those of `1f7932f2ca10` when both carry one label ([linked checks](results/linked.txt)).
- **Both games' own files,** changed by the table read out of the finished reader (`rows_of_reader.py`, `run_fix.sh`): nothing
  writes into the reader's memory in the first ten seconds ([run](results/with-the-reader.txt)). The run stops before the menu.
- **Every other reader:** the 44 CD music readers from this recipe file rebuild to their bytes ([list](results/other-readers.txt)).
- **K-UI:** ready on both real programs, first and repeat launch ([answers](results/launch-answers.txt)). It gives all 46 discs
  with a reader of their own the right file and refuses a wrong one, the last Roadsters file among them
  ([routes](results/trial-routes.txt)). It contains every active line ([K-UI](results/kui.txt)).
- **The Python tests:** 1,842 ran, none failed, 142 were skipped. `make test-game-vga` passes.
- No independent read was made of this change, and no scene was measured that fills the smaller buffer.

`package.py OUT KUI_RUNTIME` makes the ZIP; [its README](package-README.txt), [inventory](package-INVENTORY.json) and
[sums](package-SHA256SUMS.txt).

## Limits

- Files that are not on hand read as zeros, `ROADSTER.PAK` among them. So the run shows the first screens only, not the menu.
- The reader does not run beside the game here. Its memory is known by address: 290,816 bytes from `8CBC8640` (US) and `8CBD0040`
  (Europe).
- Time is counted in instructions. The frame rates compare runs with each other; they are not a console's.
- Check 3 uses the list of a start-up screen in place of the menu's.
