# The Standard reader's return page, 20 December 2026: SCI4's control

A reading of the owner's photograph of the game-return page after Dead or
Alive 2 on the delivered Standard reader. It is the control for SCI4's console
run (`docs/sci4-spec.md` section 13). The photograph stays outside the
repository; only its identity and its figures are recorded here.

## The photograph [console-run]

- Upload `5e266f23-636b-49d5-9618-3e4431bf853d`, 1,872,315 bytes, SHA-256
  `402c5c0e3ce44e56f473d5cc68e1dfa33b36e01ad8a5e6bed915be06567a53c6`, received
  20 December 2026, 8:44 AM CST. Read from a local copy with its metadata
  removed.
- Header lines: `K-UI V2.0.0 LAUNCH`, `BUILD F8807CB16561`, `NATIVE GD IMAGE`,
  `GAME RETURN`.
- Game and reader, as the owner ran it: Dead or Alive 2, Standard reader.
  The Virtual VMU setting of the run is not on record (the diagnostics file
  below suggests Off). The delivered Standard module serves both settings
  with the same paced capture.
  **Amended 20 December**: the last sentence is wrong. With Virtual VMU Off
  K-UI loads `retail-physical.kui`, whose capture is unpaced, and
  `BUILD F8807CB16561` is that module's label (the delivered
  `retail-boot.kui` says `9e3295bcfaec`). The owner has since confirmed
  that Virtual VMU was off and no VMU was inserted. So this page is the
  reference for the stage of `docs/sci4-off-spec.md` section 11, not for
  the Virtual VMU On test.

| Field | Hexadecimal | Decimal | Source in `src/loader/retail_resident.c` |
|---|---|---:|---|
| GUARD | `00000000` | 0 | `kui_retail_hook_fault` |
| STEP | `00001178` | 4,472 | `service.diag.read_steps` |
| SECT | `00003E5C` | 15,964 | `service.diag.sectors_read` |
| PACE | `00000E4E` | 3,662 | `pacing.paced`: steps that read and whose budget was above 2 sectors |
| SPIN | `00000000` | 0 | `pacing.spun` |
| PERIOD | `0000020D` | 525 | `pace.period` |
| VBI | `00000104` | 260 | `pace.vbi` |
| COST16 | `00000450` | 1,104 | `pace.per`: scanline ticks per sector, times 16 |
| STILL | `00000001` | 1 | `pace.still`: scanline wraps since the picture last changed |

## What the figures say [arithmetic on the above]

- 15,964 / 4,472 = 3.57 sectors per reading step. 3,662 of 4,472 steps
  (81.9%) had a budget above the floor of 2 sectors; 810 had not.
- `PACE` counts budgets, not sectors read: a request's last step can read
  fewer sectors than its budget. The three counters cannot say how many
  steps read 3, 4 or 8 sectors. One mix that gives these totals is about
  2,990 steps of 3 sectors, 670 of 8 and 810 of 2; others fit too.
- COST16 1,104 is 69 ticks per sector. A tick is one scanline, 31.78
  microseconds at 59.94 Hz and 525 lines, so 2.19 ms per sector.
- COST16 is not an average. `kui_retail_pace_measure` takes a slower step's
  cost at once and moves an eighth of the way towards a faster one, in whole
  numbers: it stops moving once it is within 7 of the recent steps' cost. A
  3-sector step of 207 ticks (6.58 ms) gives exactly 1,104; so do a 2-sector
  step of 138 ticks and an 8-sector step of 552.
- STILL 1 means the picture had changed one frame earlier: a moving screen.

## What the reader's pacing grants at this cost [host run of the reader's code]

`pace.txt` in this folder is a host run of `src/core/retail_pace.c`,
unchanged, at period 525 and vblank-in 260:

- Moving screen (fewer than 12 unchanged frames): 3 sectors per step while
  COST16 is at most 1,397, 4 while it is at most 1,048. At 1,104 the grant
  is 3 sectors.
- Still screen: up to 8 sectors. A step of 8 sectors lasts COST16 / 2 ticks:
  552 ticks (17.54 ms) at 1,104, against a frame of 525 ticks (16.68 ms).

So at the moment of this return the reader was granting 3 sectors per step
on a moving screen, and a cost at or below 1,048 (5.1% lower) would have
granted 4.

## The same page on earlier builds [console-run, earlier records]

`docs/evidence/sci-inline-crc-result-2026-10-01.md` reads an earlier
photograph of the same page and quotes the one before it. Its game
observations are of Dead or Alive 2:

| Build | STEP | SECT | PACE | COST16 |
|---|---:|---:|---:|---:|
| `ce7006087f20` | | | | 1,084 |
| `93794E47DF59` (1 October 2026) | 3,611 | 13,816 | 3,287 | 1,104 |
| `F8807CB16561` (this record) | 4,472 | 15,964 | 3,662 | 1,104 |

Between sessions the figure has moved by 20. That record already made the
calculation above ("three sectors fit, four do not"; "a retained cost at or
below 1048, 5.072464% lower, would admit four") and called it a policy
calculation, not a speed prediction. It also reports that inlining the
check's calls in the resident brought no change the owner could see
("Gameplay was largely unchanged"), with the cost at 1,104 afterwards.

## The diagnostics file saved after it [console-run, the owner's file]

The owner uploaded a `diagnostics.txt` five minutes after the photograph
(upload `0962c2ad-a116-47f4-9b70-f27566a3432b`, 11,992 bytes, SHA-256
`1a9bf71b5b2cfc747047aef11e50a9581a59cd91c908196d4049a1fd8b81f170`, received
20 December 2026, 8:49 AM CST). It is K-UI's log of the next launch attempt
of the same game, on the Background reader, which K-UI refused for the
64-slot map (`docs/sci3-stage1-result.md`). It stays outside the repository.
Three of its lines are used by the spec:

| Line | What it gives |
|---|---|
| `K-UI 3.0 RC1 SD runtime 8132389774cc` | The K-UI the console runs. `docs/gui-lines.json` on Main names `67db511b7a9d`; the regular-games line's copy names `8132389774cc`, delivered 19 December. |
| `Games tracks=3 data=2 audio=1 bytes=1221297168` | The image's size: exactly 519,259 sectors of 2,352 bytes. Every sector is stored raw. |
| `Native VMU emulation: Off; background reader selection is unchanged` | The Virtual VMU setting at that attempt. It was not the Standard run itself, so it suggests Off for that run and does not settle it. |

## What this control can and cannot show

- It can show whether SCI4 lowers the cost per sector, and whether the cost
  ends under the reader's threshold for a fourth sector.
- It cannot show a time to the first fight or the length of the slow start
  of a match: no video of this run on the Standard reader is on record.
- Totals (STEP, SECT, PACE) depend on how long the owner played and are not
  matched between sessions. Only COST16 and the ratios are comparable.
