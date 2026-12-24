# CD music: C–L batch 2 port (kits C, J, L)

Delivered 18 December 2026, 22:40 CST:
`KUI-CD-Music-CL-batch2-18DEC2026-2240-CST-0bc8f83d42a4.zip`
([evidence](evidence/cdda-cl-batch2-port/README.md)). Host checks only.

## What it is

ChatGPT's C–L kits C, J and L (16 December), reviewed in
[cdda-cl-batch2-review.md](cdda-cl-batch2-review.md) and rebased onto the
batch 1 port ([cdda-cl-batch1-port.md](cdda-cl-batch1-port.md)). The
owner asked to rebase batch 2, then to package it. Each kit keeps its own
trial reader file; K-UI routes the listed pressings to it after the
whole-program and reader checks, with no fallback.

| Kit | Reader | Payload CRC | Word | Games |
|---|---|---|---|---|
| C | `03257f9f6577` | F5F03156 | FFA043FF | Lake Masters Pro (J) T42401M C3C62BFC |
| J | `f9f17ea86b5e` | 8F2F8357 | FFA003FF, KUIXRL02 = 1 | Airforce Delta (J) T9502M 29AC1786, (US) T9501N AE3D4807; Deadly Skies (EU) T9501N-50 59A75104 |
| L | `273f0f6037af` | D8E7B67E | FFA00BFF | Redline Racer (J) T15002M 48F9DCCB |

K-UI `0bc8f83d42a4` (merge `0bc8f83d` of `cl-batch2-rebased` at
`b83e285f`): 4,034,708 bytes, SHA-256 `ccd5deab…8320`, payload CRC
3FB25AAE. It replaces `91be66b004e8`. Batch 1's five kit files stay on
the card and are bound unchanged.

## Host checks [count]

- Rebase (at `b83e285f`): no value collisions with batch 1; the pins pass
  unchanged; all 11 readers (standard, Expendable, CART and the eight
  kits) rebuild byte-identical; the 4B cross-check matches all eight kit
  readers; step 0 over the 426 moves only the five targets on the
  standard reader, 421 of 421 non-targets identical, and K-UI routes 214
  READY; the five targets match the kit matrix on their kit reader;
  verify-gui, test-shared-game-launch and test-game-vga pass.
- `check_gui_lines.py` at `0bc8f83d42a4`: PASS.
- The merge brought docs only; the built K-UI differs from `b83e285f15e4`
  only in the build ID and header checksum.
- Not done: a second review pass, and a 4B run against batch 1's kits
  in this tree beyond the rebase's. The owner did not ask for them.

## The console round asked for

One launch each, Background New, RAM patches Off, Virtual VMU Off.
CD music On: Lake Masters Pro (J), Airforce Delta (J, US), Deadly Skies
(EU), Redline Racer (J), and the control Re-Volt (US) on the standard
reader (the K-UI changed; host checks cover every other program). CD
music Off: Yamazaki (J) and Rogue Spear (EU), to test the kit D
diagnosis ([cdda-kit-d-diagnosis.md](cdda-kit-d-diagnosis.md)): with the
lease gone, Yamazaki's picture should be right and Rogue Spear should
start.

## Console result, 19 December 2026

**Batch 2 did not run.** The card's `launch-timing.txt`
([evidence](evidence/cdda-cl-batch2-port/console-2026-12-19/README.md))
names K-UI `91be66b004e8` on all seven attempts of this round [console].
Batch 1's K-UI has no route for the five batch 2 programs, so each
ended "preparation failed"; the report file sent back was batch 1's
packaged blank. Yamazaki and Rogue Spear (CD music Off, Background New)
failed at the 64-slot New map, as the host check found
([cdda-yamazaki-roguespear-off-refusal.md](cdda-yamazaki-roguespear-off-refusal.md)).
Kits C, J and L remain untested on a console. The host diagnosis is
[cdda-cl-batch2-failure.md](cdda-cl-batch2-failure.md).

## Rerun asked, 19 December 2026

The owner chose to rerun batch 2 with the same ZIP. The chat list
replaces the README's runs 6 and 7 (Yamazaki and Rogue Spear with CD
music Off): the New map refuses those discs, so they are dropped. The
runs are 1-5 and the control Re-Volt (US), CD music On. Bring back
`launch-timing.txt` first, then `STREAM.TXT` (ID `B93C476D…`).

## Console result of the rerun, 19 December 2026 [console]

K-UI `0bc8f83d42a4` ran ([evidence](evidence/cdda-cl-batch2-port/console-2026-12-19b/README.md)).
- Kit C, Lake Masters Pro (J): runs.
- Kit J, Airforce Delta (J, US): run. Deadly Skies (EU): runs; the picture sits a third low, the
  known 50 Hz picture on the owner's TV ([pal-50hz-on-tv.md](pal-50hz-on-tv.md)), not a reader fault [inference].
- Kit L, Redline Racer (J): stops at kit L's allocator probe (phase 0A,
  detail 0D; probe refused, detail 0A). Not yet diagnosed.
- Control Re-Volt (US): runs.

**Accepted 19 December 2026** (the owner: "Accept C and J"): kit C
`03257f9f6577` for Lake Masters Pro (J); kit J `f9f17ea86b5e` for Airforce
Delta (J, US) and Deadly Skies (EU); with K-UI `0bc8f83d42a4`. Not
accepted: kit L `273f0f6037af` (Redline Racer), not yet diagnosed.
