<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Resident Evil 2's reader with the screen wait (1 January 2027)

**Status: PASS on the console in Resident Evil 2 (US, disc 1, 1 January 2027).** One launch.

`KUI-WinCE-RE2-Movies-01JAN2027-1717-CST-6cbe941db366.zip`, 185264 bytes, SHA-256
`1cc9e4aedffeab15b667c60bcfb0c20e46a884420688c17020601dfc8c40d0ab`.

One reader, `ce-cdda-65807058c3fb.kui`, from `6cbe941db366` with `KUI_CE_SCREEN_WAIT=1 KUI_CE_REPORT_TICK=1`, all else as in
`96caf34c4214` (window 2 and 16, the music through the game's own sound driver). Without `KUI_CE_SOFDEC_CLOCK`, which failed. The older
file is in the ZIP to go back to. What changes and why: `docs/wince-screen-wait.md`.

## Checks

- With both switches off, the three readers build byte for byte as `96caf34c4214`. The delivered file built twice is the same.
- All linked checks pass (layout, instructions, stack, pinned bodies). Host suites of the reader, driver and report pass. Two tests fail
  the same way at the parent commit: `test-ce-gd-completion-lifecycle`, `test-ce-virtual-vram-copy`.
- The change in the emulator with the game's own movies, in play and in the menus ([real-films](../emulator/real-films/README.md)), and on
  the four discs' real files ([disc-change](../emulator/disc-change/README.md)).
- One independent read: no fault.
- K-UI: the reader takes what K-UI gives `96caf34c4214`; `check_gui_lines.py --installed-has 7923f3dd` passes, and Mike's launch reports
  of the day name K-UI `14a69ce948c1`, which holds it.
- Known, left as it is: a build with `KUI_CE_REPORT_TICK=1` alone is refused by `check_armada_ce_excerpt.py`, which takes a data word for
  an instruction. This build is not.

## What the report will say

`BUILD 6cbe941db366`. `M 1 1 0 1 653`: one place known, one block changed, none refused, one file, 1,619 KiB searched, as in the failed
build's report. `I`, the last eight places the processor was at: with the loop gone they should no longer lie in the program's loop
(11ECA to 11ED8) or the Windows CE calls it made.

## Console result, 1 January 2027

"RE2 seems to work now. No problems to report" [owner]. [The report](console-2027-01-01/slot-034.txt), slot 34, and
[K-UI's launch record](console-2027-01-01/last-launch.txt).

- **The corrected reader ran.** K-UI `14a69ce948c1` names module `6cbe941db366`, payload CRC-32 `DC1F76F9`, the delivered file's; the
  report says the same build.
- **The change was made:** `M 1 A 0 1 653`: one place, changed 10 times, refused 0. Each time the program's block came off the card it
  was changed. The failed build's report had one.
- **The loop is gone:** of the last eight places the processor was at, a quarter of a second apart, none is in the program's waiting
  loop. Before, seven of eight were in it or in the calls it made.
- **No drive error**, 1,830 free pages at the end, 1,333 at the least.

| | Failed build | This build |
|---|---|---|
| Running time at the end | 93 s | 317 s |
| Card blocks | 39,780 | 221,783 |
| Lost bytes per 1,000 blocks | 44.6 | 36.7 |
| Share of blocks at half speed | 9.5% | 5.3% |

**Limits.** One launch, and this game's hangs varied from launch to launch before (`docs/wince-slow-window-test.md`). The owner's words
do not say how far the movies were watched. The game read 48,683 sectors in 317 s; the title movie and both intros together are 44,571
sectors and 268 s, so all three most likely ran to the end [computed]. Disc 2 and the European
discs have not run. The reader has one CRC error more than the last report (1 in 221,783 blocks, read again).
