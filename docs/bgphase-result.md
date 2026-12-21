<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Reader phase breakdown on Dead or Alive 2: console result (21 December 2026)

Package `KUI-ReaderPhases-DOA2-21DEC2026-1333CST-2f81c5abe7ef.zip` ([record and rules](bgphase-test.md)). The
owner ran one launch (three Arcade fights) and sent a photo of the return page at 13:39 CST.

## The page [console]

`BUILD 2F81C5ABE7EF`, label `RET`.

| Row | Words |
|---|---|
| SD DMA PIO CMD KEEP | `00019F68 000000B3 000004C3 000000D0` |
| SD OVR CRC TOK FOR | `000003F8 00000000 00000000 00000000` |
| TM SECT WAIT CALL TCR | `00005A83 01EC138A 012A37D5 00000002` |
| BK CONT CYCLE BETW FETCH | `00019C4F 01B518A4 00010A11 0005DDF9` |
| END FINN FIN IRQEND IRQLAT | `00008790 0003B256 0000860F 008F15B8` |
| RST N TICK WAIT IRQN | `000004C3 000ACEE5 00D7E3B5 0000860C` |
| CPU TAKE FEED IRQOTH IRQT | `005BF6C9 000D9518 0002F4EB 0033A1F2` |

In decimal (ticks are 1.28 µs): DMA blocks 106,344, PIO 179, CMD18 starts 1,219, overruns 1,016, CRC/TOK
0/0; `SECT` 23,171, `WAIT` 32,248,714 (41.28 s), `CALL` 19,544,021 (25.02 s), `TCR` 2; `CONT` 105,551,
`CYCLE` 28,645,540, `BETW` 68,113, `FETCH` 384,505; `FINN` 34,704, `FIN` 242,262, `IRQEND` 34,319,
`IRQLAT` 9,377,208; restarts 1,219, their ticks 708,325, call waits 14,148,533 (18.11 s), `IRQN` 34,316;
`TAKE` 6,026,953 (7.71 s), `FEED` 890,136 (1.14 s), `IRQOTH` 193,771, `IRQT` 3,383,794 (4.33 s).

## Against the rules [console; arithmetic]

**Validity:** every check holds (`TCR` 2, `SECT` ≥ 5,000, CRC + TOK 0, `CONT` 99% of DMA blocks, `CYCLE`
≥ 257 × `CONT`, `FETCH` + `BETW` < `CYCLE`, `IRQLAT` ≥ 257 × `IRQEND`, `IRQEND` ≤ `FINN`, `IRQOTH` ≤
`IRQT`). Wait per sector is 1,781.5 µs, 0.5% above the read-pattern run.

**Target 1: the time that is not data.** O = `WAIT` − 1,176 × `SECT` = 4,999,618 ticks (6.40 s, 60.1 µs
a block). A part is a target at a quarter of O:

| Part | Ticks | Seconds | Share of O | Per block | Target? |
|---|---|---|---|---|---|
| END (block end noticed and finished) | 1,066,315 | 1.37 | 21.3% | 12.9 µs | no (under 25%) |
| RST (stream restarts) | 708,325 | 0.91 | 14.2% | 744 µs a restart | no |
| FETCH (token search, arming) | 384,505 | 0.49 | 7.7% | 4.7 µs | no |
| BETW | 68,113 | 0.09 | 1.4% | 0.8 µs | no |
| **Sum** | 2,227,258 | 2.85 | **44.5%** | | under O / 2 |

**No single part is a target, and the four together are under half of O.** By the rule, most of the
overhead, 2,772,360 ticks (3.55 s, 55%), lies outside the blocks of a read.

Inside a read the blocks are tight. A block takes 347.4 µs from one DMA start to the next, against 329
µs on the wire: 18.4 µs over. Of that, the interrupt notices a block's end 20.8 µs after the wire finishes
(`IRQLAT` / `IRQEND` − 257 ticks), a finish takes 8.9 µs, and a fetch takes 4.7 µs. Two thirds of blocks
end in a GD call's wait rather than the interrupt (`CONT` − `FINN`).

**Target 2: the interrupt.** 186.9 µs a sector, 126.2 µs an interrupt. `IRQOTH` is 5.7% of `IRQT`, under
30%, so the target is the largest per-block step:

| Step | Per block |
|---|---|
| **`TAKE` (bit order and CRC16)** | **72.4 µs** |
| `FEED` (copy) | 10.7 µs |
| `FIN` (finish) | 8.9 µs |
| `FETCH` | 4.7 µs |

**The target is the block check.** It takes 7.71 s of processor time over the run, in the interrupt and
in calls.

## What the numbers say [inference]

- The check and copy run while the next block is on the wire. Together they take 83 µs a block against
  329 µs of wire time, so a faster check would give the game processor time back, not shorten its wait.
  That is about 72 µs of the 126 µs each interrupt takes.
- The 3.55 s outside the blocks of a read works out to about 4.4 ms per GD read (801 reads in the
  read-pattern run). This page does not show where it goes. Candidates are the time from a read's
  REQUEST to its first DMA start, and the blocks lost to overruns (each lost block's wire time before its
  restart is not in any part).
- The restarts are 1,016 overruns and about 200 new positions, at 744 µs each.

Next step: the owner's call. Nothing further was started.
