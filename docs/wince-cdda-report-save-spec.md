<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Windows CE CD music: save the report to the card (spec, 29 December 2026)

**Status: built behind `KUI_CE_REPORT_SAVE`, host-checked, not run on the console.** The owner's request: hold both triggers with A, B, X and Y for three seconds, as with the
regular games' CD music readers, and find the report in `KUI/SURVEY/STREAM.TXT` instead of photographing the page.

## What the owner sees

- Both triggers with A, B, X and Y, without Start, for three seconds: the game ends, the report is saved and the report
  page says REPORT SAVED TO SD - POWER OFF. The page stays until power-off, as it does now.
- A+B+X+Y+Start saves too. It is the way out if a game's controller cannot be followed.
- No blank slot, no `STREAM.TXT`, or a card error: the page appears as today and says why nothing was saved.
- At launch the screen says REPORT SAVES TO SLOT nnn, or NO REPORT FILE FOR THIS LAUNCH and why.

## Where it goes

Measured on the 49 modules of `3745ff510b53`:

| Part | Free | Use |
|---|---|---|
| Low resident, limit `8C00D800` | 448 bytes (25 modules), 480 (23), 64 (Nightmare Creatures II) | None added, or a few bytes for one call |
| Upper block, limit `start+18000`h | about 43 KB of its reservation | The button hold, the report text and the card write |
| Cold stage | far from its limit | The slot search and the launch record |

The upper block's reservation is already taken from the game, so **no game gets less memory**.

## The parts

1. **Stage.** The regular readers' code as it is: `toy_survey.c`, `toy_survey_fat.c` and the claim of
   `toy_survey_stage.inc`. It writes the launch record and puts the seed (two sectors, their blank CRC-32, the card's
   size and partition) before Windows CE starts into 64 unused bytes of the pool, just below the upper block
   (`include/kui/armada_ce_stream_report.h`). The seed names no card: the two blank sectors carry the file's ID and slot,
   and the save compares them. The same `STREAM.TXT`, the same three sectors a launch.
2. **The hold.** The player's worker reads the Maple command list that MDSTAR names, through P2 and with the bounds of
   `probe_maple` (`wce_probe_reader.inc`, console-run on 19 November), finds port A's condition request and reads the
   answer at its receive address. The test is `held_report_gesture`'s: bits 1, 2, 9 and 10 clear and both triggers at
   200 or more. Time by Windows CE's millisecond count, 3,000 ms unbroken. Reads only.
3. **The end.** The worker waits up to one second for a read in progress, then enters the installed menu hook as
   `armada_ce_maple_traffic.c` does: only if the live vector still holds it.
4. **The save**, on the terminal path only, interrupts masked: check the seed, reset the serial port
   by its module standby, stop the card's stream, check that both sectors still read back blank, write them, read them
   back. After a failure once more, from the card's own reset and, if the port
   itself had stopped, with the port taken anew. It is tried once; the page then redraws without the card.
5. **The text**, at most 1,024 bytes: the page's rows (binding, fault, stream, buffer or driver, cursor, trace, last
   underrun) and the reader's own counters. `tools/toy_cdda_report.py` gets the names of the new rows.

The save hangs on the page's last call (`kui_armada_ce_stream_underrun_snapshot`), so none of the bodies that
`tools/check_armada_ce_excerpt.py` pins changes. A switch, `KUI_CE_REPORT_SAVE`, off by default: with it off, every module must build to today's bytes.

## Not covered

- **The hold** needs the music worker. It runs from the game's first CD music command, and no longer once the music has
  stopped on a fault. A+B+X+Y+Start saves in both cases.
- **The reader's own fault page** (IMAGE READ FAILED, REQ REFUSED and the like) saves nothing, as before. It needs a photo.
- **CD music Off (`ce-boot.kui`).** It has no upper block and 1,248 free bytes. Its page stays a photograph.
- **Star Trek: Armada with the virtual VMU** (`ce-armada-all-on.kui`): unchanged.

## What is not known

- Whether a game that stops asking its controller leaves an answer with all six held. The hold cannot tell an old answer
  from a new one, so after three seconds the game would end. It takes that exact press in the last answer.
- Whether each game keeps its condition request in the list between polls. The probe saw lists only during disc calls.

## Checks

- Switch off: all 50 files and the 24 accepted recipes, same bytes.
- Switch on: the layout and stack checkers for every module; the survey's stage tests on the Windows CE stage; host tests of
  the hold (short, broken, wrong port, a list out of bounds), of the save (no file, full file, changed sector, card
  error, a stream still running) and of the text's length in its worst case; launch preparation for 49 modules.
- One independent read of the change.
- Console: the round of [28 December](evidence/wince-cd-music-rc2/README.md) on these files, with no extra launch.
