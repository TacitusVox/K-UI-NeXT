<!-- SPDX-License-Identifier: GPL-3.0-only -->
# SCI3 in the Windows CE CD music reader (step 1 of the new reader)

24 December 2026 (CST). Step 1 of [the review's order](wince-reader-review.md#6-recommended-design-design), approved by
the owner the same day. **Passed on the console: Armada (US) and Worms World Party, 24 December 2026.**

`KUI_CE_SCI3=1` ([Makefile.armada-stream](../Makefile.armada-stream), 0 by default) links
[`sci3.c`](../src/experimental/sci3/sci3.c) in place of `sci_stream.c` and `sci_sd_bus.c` in the background reader of a
CD music module. The controller, the stage and the synchronous fallback are the same source.

## What the Windows CE form is

- The delivered CE engine's token wait: 256-byte slices through `token_budget`, `token_used` and `token_limit`.
- Its slow window: after an overrun the next 16 to 64 receptions run at 6.25 MHz, by the same rules and fields.
- Its fast block check (`sci_stream_check.h`) and all 21 counters.
- It needs `KUI_CE_READER_FIXES=1`. Any other setting stops the compile. It carries no revival, runs, loan or read-ahead.

**One difference, on purpose.** When a byte is lost before the block's CRC, the old engine receives the rest of the block
and then always refuses it. SCI3 ends the reception there. The interrupt refetches the block at 6.25 MHz at once, where the
old engine left the damaged block for the next call. In the counters REPAIRED and DEFERRED stay 0 and OVERRUNS counts them.

**A second difference since `aa40ef99`.** Both engines had the same fault, older than SCI3. After a CRC error the reader
still took the failed block for one that lies ready, and asked for the block after it before the failed one's reread.
When the card then answers later than one visit waits, both commands of every visit are spent that way and the read never
ends: a loading screen that stays. SCI3's Windows CE form now forgets the failed block at once. The native forms of SCI3
and the old driver still have the fault, since their bytes are accepted. `tests/test_ce_loader_drivers.c` plays the pair of
faults (a CRC error with late answers); without the change its first life does not end. No console run is known to have
hit it.

## Counts

| Background reader, Armada | Old driver | SCI3 |
|---|---|---|
| Bytes | 16,674 | 15,578 |
| Room below the hook stack | under 32 bytes | 1,120 bytes |
| Worst stack, of 2,000 | 512 | 488 |

World Party: 16,674 to 15,610. Worms Armageddon and Bust-A-Move 4: 15,578 with SCI3.

## Host checks

- `tests/run_sci3_ce.sh`: 512 seeded readers' lives, call by call, on both engines. 328,644 transcript lines are
  identical: results, state, counters, registers and every byte on the wire. 33 lives end where the old engine resumes a
  damaged block. A byte lost at each of 514 positions, three ways: never published, port and channel handed back, the next
  reception right.
- The same script runs the CE reader's suites on SCI3: 170,160 checks, 218,737 with video memory pieces, 50,293 for the
  bootstrap.
- The older SCI3 suites (native readers) and the CE suites on the old driver still pass.
- With the switch on, Armada, World Party, Worms Armageddon, Bust-A-Move 4 and Virtua Cop 2 build and pass the linked checks.
- With the switch off, 24 of 24 shipped Windows CE modules rebuild to their shipped payloads (at `a94f0d0e`).
- K-UI's launch preparation takes both test modules: World Party with its real kernel, Armada with an authored one.

Two checkers needed a correction. The call check read the stream bus entry word, a pointer, as a `BSR`; it now takes
exactly that word out. The bootstrap proof looked up the reader's `purge()` by the name it has beside the old driver's own.

## Test build `a94f0d0e26c7`

`KUI-WinCE-SCI3-Reader-24DEC2026-1550-CST-a94f0d0e26c7.zip`
(SHA-256 `40417bd330342187c68e657d77080ea8e3900a7470ef4cacb5f199db9d037934`), with the shipped `1ba2fa7e7040` files in
`IF-NEEDED/`.

| Module | Bytes | Payload CRC | SHA-256 |
|---|---|---|---|
| `ce-cdda-armada.kui` | 134,332 | `B0A4925F` | `96a7bc433b0ef040...` |
| `ce-cdda-wwp.kui` | 134,988 | `1A798EE6` | `073496cf9ceaea8e...` |

One launch of each. **Pass:** boots, music without a gap or repeat, no new lag, and on the report no reserve below the 566 ms
of 21 November and no CRC or port fault that ends a read.

## Console result: passed (24 December 2026)

The owner, one launch of each game on `a94f0d0e26c7`: "I heard no audio cuts and I played longer with this zip".

| Report page 1 | Armada (US) | World Party |
|---|---|---|
| Music read (SOURCE) | `180F900`, 143 s | `1441C00`, 120 s |
| GAPS | 0 | 0 |
| ATTEMPT / PLAY / REFUSED / HR | 9 / 7 / 2 / 0 | 6 / 2 / 0 / 0 |

Armada's 2 refusals did not stop the music: a refusal that is a fault ends the worker, and it was playing (STREAM 2). What
is left is a sound command the player declined, no free voice for one step, or a dispatch it repeated; none of them reads
the card. Page 1 does not say which. Armada's earlier recorded run had 0, with 7 commands. The timing rows were not measured.

## Not known

- Interrupt time and the lowest reserve on the console (not measured in this run).
- What Armada's 2 refusals were.
- Whether refetching inside the interrupt, instead of at the next call, changes the interrupt's longest time. It adds a
  stop, a start and at most one token slice there, as an overrun at a block's CRC already does today.
