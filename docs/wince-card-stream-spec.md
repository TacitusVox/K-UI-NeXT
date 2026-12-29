<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Lighter card reading for the Windows CE reader: spec

29 December 2026. **Step 1 is built and host-checked ([record](evidence/wince-fast-check-run/README.md)). It passed on the console, 77 to 48 us a block, and the owner saw no difference ([results](evidence/wince-fast-check-run/README.md#console-results)). Step 2 is paper only and on hold: first the original discs must be compared.** It covers design A of [the study](wince-performance-study.md) and starts from the
[console results](evidence/wince-measuring-run/console-results.md). Module: the generic `ce-boot.kui`, CD music Off, on SCI3.

Tags: [console] measured on the owner's console; [code] read in the source; [count] counted on linked code; [modelled] by the cycle model in
`docs/evidence/wince-card-stream-spec/`; [estimate].

## 1. In short

- **Build it in two steps, each with its own switch and its own console run.** Step 1 is new. It came out of asking where the time goes.
- **Step 1: a faster check of each card block.** The check is about 45 of the 77 us a block costs [modelled; console]. Today's loop runs 87
  instructions for four bytes [count]. The regular games' loop does the same work in 34. One that only checks needs 26 and about 14 us
  [count; modelled]. It needs no memory from the game, no timer and no new way of reading.
- **Step 2: the regular games' card stream.** On a block without a loss it would cost about what step 1 leaves. Its gain is the **lost bytes**: today 0.9 ms
  of processor and at least 1 ms of card time each [console].
- **In Maximum Pool's intro each step gives back about 4 of the 16% the reader takes** [estimate]. That is time for the decoder. Whether it is enough is not known.
- **Neither step helps** Maximum Pool's menus, and Sno-Cross's movie can gain at most about 5%.

## 2. Where the time goes

A 64 KiB read of these discs is 32 sectors of 2,352 bytes, or 147 card blocks. (The first record of the results divided by 128 and
said 97 us a block. It is corrected.)

| A read of 147 blocks with 5 lost bytes, as in Maximum Pool's intro | Today [console] | After step 1 [estimate] | After step 2 [estimate] |
|---|---|---|---|
| The blocks | 11.3 ms (77 us each) | 6.8 (about 46) | 6.6 to 8.1 (45 to 55) |
| Start and end, in the game's calls | 1.1 | 1.1 | 1.1 |
| The lost bytes | 4.5 (0.9 each) | 4.5 | about 1 (0.2 each) |
| **Processor time a read** | **16.9** | **12.4** | **8.7 to 10.2** |
| Share of the processor at 9.5 reads a second | 16% | 12% | 8 to 10% |
| Card time a read | about 74 ms | the same | about 54 |

- **The card itself is already fast.** Without losses a block takes 352 us [console]. The wire allows 330. So **only step 2 shortens loading, and only where bytes are lost.**
- **The rest of the 77 us**, about 32: taking the interrupt, stopping and starting the receiver, the next block's token, the sector's bookkeeping, the copy to the game.
- **How sure the model is.** It counts pairs of instructions by the processor's rules and assumes every table entry is in the cache. The regular games'
  ring loop measured 33 us a block [console, Test 76]. The model gives 19 to 26 for its inner part.
- **Step 2's 45 to 55 us** comes from the regular games' 65.5 [console, Test 76], less 9.6 for beginning streams again, which is counted under losses here.
  The check-only loop cannot be used there, because the ring's bytes must be copied out.

## 3. Step 1: the faster check

**Switch:** `KUI_CE_FAST_CHECK`, default 0. It needs `KUI_CE_SCI3=1`.

1. **Receive the bytes in the order the card sent them.** `receive()` arms the receiver with `SDIR`, as `kui_sci_stream_run()` already does. That bit order ran on the
   console in the regular games' stream and in the runs [console]. Only the block's own reception uses it: `configure()` puts the register back, so commands and tokens stay as they are.
2. **Check with the loop of `check.S`.** Two tables of 256 entries of 16 bits: one byte's step and two bytes' step, built as in `wire_tables()`. It reads 128 words and
   writes nothing, so the block's cache lines stay clean. Every block's CRC16 is still checked.
3. **The two CRC bytes** (the 513th in memory, the 514th in the receiver) are compared as received, without the reversal.
4. **Blocks read by program** arrive in the other order. They are turned round once, word by word, after reception, so `take()` finds one order only.
5. **The tables.** 1,024 bytes in the reader's own memory, filled at `init`. The old table (256 bytes) and loop go. The everyday module has 1,248 bytes free [count];
   480 stay free as built [count]. The measuring module has 64 bytes free, so there the tables go into its pool. As built: into the unused end of its record's first page, so the record does not move.

**Not in this step:** the copy to the game, which writes past the cache. It may be worth a change of its own later. The CD music readers follow after the console run.

**Checks**

| Check | Pass |
|---|---|
| The linked loop in the interpreter, against a bit-by-bit CRC16 | equal on random, zero and damaged blocks; nothing written |
| `tests/test_ce_loader_drivers.c` and the SCI3 Windows CE suites, switch off and on | the same bytes delivered, the same results, faults included |
| The wire model with the bit order | refuses a block read in the wrong order; command and token bytes unchanged |
| Layout, stack, instruction and delay-slot checks | pass; the room is recorded |
| The 24 Windows CE recipes and all accepted readers, switch off | byte-identical |
| Admission on the packaged module, FAT32 and exFAT | pass |

**Console run:** the measuring module with the switch on, one launch each. The run of 29 December is the baseline, so it is not repeated.

| Game | Look for | The file says |
|---|---|---|
| Maximum Pool (US), intro | sound clipping, smoothness | processor time a clean block: 77 us before, **at most 55 to pass** |
| Sno-Cross (US), movie | the same | the same |
| Bust-A-Move 4 (US), the control: it was smooth and lost no byte | nothing worse | the same, and still 0 lost |

If the time falls and the intro still clips, the reader's share really is smaller and step 2 gives the rest it can. If the time does not fall, the model is wrong, and step 2's figures must be
looked at again before anything is built.

## 4. Step 2: the card stream

**Switch:** `KUI_CE_WIRE`, default 0. It needs step 1's switch. Build it only after step 1's console run.

**Reused as it is:** `toy_wire_stream.c`, its block loop, the repair from a sector's parity (`mode1_erasure.c`) and their test models: 8.4 KB of code [count, study].

### How it reads

1. The low reader starts every request as today, up to the first block. A plain read with at least 16 blocks left is then taken over; shorter ones stay with it.
2. **One reception after another goes into a ring.** Each is at most **4 KiB**, so that one interrupt has at most 8 blocks to work through: about 0.4 ms. The regular games use 8 KiB.
3. **A lost byte ends the reception. The next one starts at the byte after it**, at once after a long run, and after a wait of 82 us to 1.31 ms when losses come close together.
4. **`deliver()` keeps its job.** It asks the stream for the next block instead of the receiver. Pieces, virtual addresses, the spill, cancels and wake-ups do not change.
5. **The last reception ends with the request's last block.** Then the card stands still at a known byte. A request that follows on goes on from there; any other one stops the stream first.
6. **No request is reported finished inside the game's own call that started it**, and nothing is read between requests. The read-ahead of 21 November did both, and 4x4 Evolution crashed.

### Repair

| Lost in a sector | What happens |
|---|---|
| Nothing | the block's CRC16, as today |
| One byte of a block | rebuilt from the CRC16, then the sector's own checksum must hold |
| More | the sector's parity fills them, then the checksum must hold |
| Not repairable, the checksum fails, or the image has 2,048-byte sectors | the stream stops and the low reader reads those blocks again |

- **A damaged sector is held back** in a buffer of its own until it has been checked. The game never gets a byte that was not.
- **Expect several lost bytes in one sector to be common.** The sound driver reads twice, 60 empty instructions apart, so it can hit the resumed reception at once. Today's reader is
  stopped for 1 ms after each loss, so the recording cannot show this. 77 to 85% of the losses had no other within 4 ms [console].

### Memory

`ce-boot.kui` takes 64 KiB at the top of RAM (`KUI_CE_POOL_KIB=64`), which seven kernels did not mind [console]:

| Part | Bytes |
|---|---|
| Ring | 32,768 |
| Code | at most 12,288 |
| State, tables, block buffers, the held sector | at most 8,192 |
| Spare | at least 12,288 |

- The stage puts the code there. The relay today checks that this memory is still zero; it checks the code's CRC and the rest for zero instead. If that fails, the game runs with today's reader.
- The [9 of 94 kernels](wince-universal-scope.md) with another end of RAM, KISS's among them, keep step 1's reader.
- The code runs on the reader's stack of 2,000 bytes. The stack check must show at least half as much again as the deepest path. The regular games' deepest is 1,088.

### Timer

The waits use the processor's **watchdog**, through Windows CE's own handler table. That worked in three games' kernels on 29 December [console]. It is started only over a handler of Windows CE's, and
stopped with the stream. **If it cannot be had, the wait ends at the next interrupt or call.** The measuring module samples with the same watchdog, so with step 2 it records calls, interrupts, reads and losses, but no idle time.

### Checks and console run

- Step 1's list again, and the stream's own suites with the Windows CE layer on top: lost bytes at every place of a sector, two to eight close together, at a reception's end, in a token and in both CRC bytes; cancel, disconnect and
  a wrong address at every state; a ring that runs full; a missing watchdog; a pool the relay refuses.
- Every interrupt and call: the longest in the model below 0.5 ms, except a restart of the card.
- Console: the three games of step 1, one launch each, step 1's file as the baseline. **Pass:** at least 85% of the lost bytes repaired without a restart, processor time for a lost byte at most 0.3 ms, nothing worse in Bust-A-Move 4.

## 5. Not known

- Whether 4 or 8% of the processor is enough for Maximum Pool's intro. The original disc's behaviour is not on record either.
- Step 1's real gain. The model assumes the tables stay in the cache, which the game shares.
- How many bytes one visit of the sound driver costs a stream that goes on at once.
- Whether Windows CE's own code minds the watchdog's interrupt at other times than the three sessions covered.

This spec had no second reader. The independent read belongs to each build.

## 6. Order

| Step | Model and effort | Console |
|---|---|---|
| 1. Faster check: build, checks, one independent read, ZIP | Opus, high; ultracode off | one run, three games |
| 2. Card stream: build, checks, one independent read, ZIP | Opus, high; ultracode off | one run, three games |
| 3. The same two in the CD music readers, then reading on between requests | own specs | later |
