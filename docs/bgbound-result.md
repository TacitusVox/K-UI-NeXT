<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Read-boundary timeline on Dead or Alive 2: console result (21 December 2026)

Package `KUI-ReadBounds-DOA2-21DEC2026-1349CST-a5d7b9047a5d.zip` ([record and rules](bgbound-test.md)).
The owner ran one launch (three Arcade fights) and sent a photo of the return page at 13:56 CST.

## The page [console]

`BUILD A5D7B9047A5D`, label `RET`.

| Row | Words |
|---|---|
| SD DMA PIO CMD KEEP | `000189DF 0000008F 0000042D 000000B4` |
| SD OVR CRC TOK FOR | `00000374 00000001 00000000 00000000` |
| TM SECT WAIT CALL TCR | `000055CC 01CE2313 0118940B 00000002` |
| RD N TOTAL DMA FETCH | `000002E0 01CFEECC 019F563C 00069C3D` |
| RS N TICK OVRN LOST | `0000042D 00097333 00000374 00053D8D` |
| ID START OK OVR END | `00003044 00062064 00000826 001A3052` |

In decimal (ticks are 1.28 µs): DMA blocks 100,831, PIO 143, CMD18 starts 1,069, overruns 884, CRC 1,
TOK 0; `SECT` 21,964, `WAIT` 30,286,611 (38.77 s), `CALL` 18,387,979 (23.54 s), `TCR` 2; reads followed
736, `TOTAL` 30,404,300 (38.92 s), `DMA` 27,219,516, `FETCH` 433,213; restarts 1,069, their ticks
619,315, lost blocks 884, their DMA ticks 343,437; `START` 12,356, `OK` 401,508, `OVR` 2,086, `END`
1,716,306.

## Against the rules [console; arithmetic]

**Validity:** every check holds. `TCR` 2; `SECT` 21,964 ≥ 5,000; CRC + TOK = 1 ≤ 2 (one CRC retry,
recovered); the seven states sum to 30,404,300 = `TOTAL` exactly; `TOTAL` / `WAIT` = 1.004; `RD N` 736 ≥
100. Wait per sector is 1,765.0 µs, within 1% of the two earlier runs (1,765.9 and 1,781.5).

**Overhead:** O = `TOTAL` − 257 × `SD DMA` = 30,404,300 − 25,913,567 = 4,490,733 ticks (5.75 s, 57.0 µs a
block). The parts sum to O exactly. A part is a target at a quarter of O (1,122,684 ticks):

| Part | Ticks | Seconds | Share of O | Per unit | Target? |
|---|---|---|---|---|---|
| **END** | **1,716,306** | **2.20** | **38.2%** | **2,985 µs a read** | **yes** |
| LOSS (`LOST` + `OVR` + `TICK`) | 964,838 | 1.24 | 21.5% | 1,397 µs a lost block (restart 742, lost wire time 497) | no |
| NOTICE (`DMA` − `LOST` − 257 × `SD DMA`) | 962,512 | 1.23 | 21.4% | 12.2 µs a block | no |
| FETCH | 433,213 | 0.55 | 9.6% | 5.5 µs a block | no |
| OK | 401,508 | 0.51 | 8.9% | 5.1 µs a block | no |
| START | 12,356 | 0.02 | 0.3% | 21 µs a read | no |

**END is the one target.** A read averages 137 blocks (29.8 sectors), and about 3 ms passes between its
last block ending and the read being reported done.

## Why END is so long [code, host-checked; the cause is inference]

The rules said END is "that block's check and copy", and pointed the faster block check at it. The code
says otherwise:

- In this build (no Windows CE), a block that ends in the SCI interrupt is checked and copied there
  (`kui_retail_async_irq` → `deliver(0)`), but the interrupt never reports the read done: `report()`, which
  calls `kui_retail_gd_progress`, runs only in GD calls (`kui_retail_async_call`, `kui_retail_async_after`).
  The CE build alone reports from the interrupt.
- A GD call (EXEC or CHECK) waits for at most 20 blocks since the previous call (`TARGET_X`), then returns.
  The rest of the read arrives by interrupt.
- So when a read's last block arrives in the interrupt, the read stays pending until the game's next GD
  call. The game sees "done" only then.

The check and copy of the last block is about 83 µs (phase result), 0.06 s over 736 reads. The other
~2.1 s of END is, by inference, the game's gap between GD calls after the interrupt has already finished
the read. The page does not split END between reads that ended in a call and reads that ended in the
interrupt, so that share is not measured.

Correction to the rules' table: the faster block check would shorten END by only about 0.06 s. It still
frees processor time (72 µs a block, 7.7 s over the phase run) for the game in every Background game.

## What a general fix for END could be [inference]

The game only learns a read is done through a GD call, so reporting from the interrupt alone would not
help a game that polls. What would: when a call finds the read close to its end, wait for the rest in that
call so the read finishes before the call returns, instead of leaving the tail to the interrupt and the
game's next call. This is shared code (`retail_async.c`), so it applies to every Background game. Its
cost is a longer call, which matters for a game that streams during play; the bound on "close to its end"
has to keep that call short. It is one behaviour change and has not been built.

## Not checked

- One launch: the spread between launches is unknown.
- Whether END comes from many short gaps or a few long ones (frame-paced polling) is not shown.
- LOSS and NOTICE (about 21% each) are below the target line. They are not ruled out as later work.

Next step: the owner's call. Nothing further was started.
