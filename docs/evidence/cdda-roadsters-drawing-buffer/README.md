<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Roadsters: the drawing buffer inside the reader's memory (PC checks, 26 December 2026)

For [the reboot page](../../cdda-roadsters-reboot.md). All of this ran on a PC. Nothing here ran on a console.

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

## Limits

- Files that are not on hand read as zeros, `ROADSTER.PAK` among them. So the run shows the first screens only, not the menu.
- The reader does not run beside the game here. Its memory is known by address: 290,816 bytes from `8CBC8640` (US) and `8CBD0040`
  (Europe).
- Time is counted in instructions. The frame rates compare runs with each other; they are not a console's.
- Check 3 uses the list of a start-up screen in place of the menu's.
