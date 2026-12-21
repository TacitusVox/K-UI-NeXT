<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: the run reader, fast Background reading on Dead or Alive 2

Status: draft, being written (21 December 2026, CST). Sections marked *to come* are not written yet.

Tags as in the SCI3 and SCI4 specs: [console] measured on the owner's Dreamcast, [code] read in this
tree, [count] counted from records or builds, [estimate] arithmetic on stated inputs, [design] what this
spec decides, [inference] reasoned but not measured.

## In short

- **The target.** On the stand-alone New reader with Background loading, DOA2 lags for about five
  seconds before each fight, while the fighters introduce themselves; the fight itself plays solidly
  [owner, 21 Dec]. That stretch is where the game reads from the card while it draws. The run reader
  must make it smooth and must not move any reading into the fight.
- **Why it lags today.** The Background reader takes one card block per DMA. After each block the wire
  stands still until the processor comes back. In DOA2 the processor comes back almost only inside
  the game's own EXEC and CHECK calls, and each such call waits, with interrupts masked, until 20 blocks
  have arrived since the last one: about 7 ms of a 16.7 ms frame [console, 3 Oct; study].
- **What changes.** A *run*: one DMA takes many blocks without a stop, into the part of the game's
  own buffer the read has not reached yet, while the game draws. A call then sorts blocks that are
  already there, about 42 µs each, instead of waiting 378 µs for each. No memory is taken from the game.
- **Is the wire quiet enough in DOA2?** Yes. The second run probe lost one byte per about 614 KB once
  a run was going, and 121 of 188 probes ran a full 64 KiB with no loss [console, 21 Dec,
  run-probe2-result.md]. The study's line for writing this spec was one per 6 KB.
- **What it should give** [estimate, `run_estimate.py`]: about 48 blocks per frame of the wire's 50,
  against about 20 today, and about 1 to 2 ms masked per call instead of about 7. On the wire's own
  terms that is about 98% of its limit against 87% for today's stream.
- **What stays.** Today's block check (CRC16 of every block, in the wire's bit order), today's
  single-block stream for everything a run cannot do, the floor of 20 blocks per call, and the
  scheduler's retry rules. With its switch off the reader is today's, byte for byte.
- **The console test** (section 11): DOA2, Arcade, through three fights, against today's reader as
  the control, with a stopwatch on the introductions and the return page's run counts.

## 1. Base and scope *to come*

## 2. What the console has measured [console; count]

| Measure | Value | Source |
|---|---|---|
| The wire's limit per block (516 bytes at 0.64 µs) | 330.2 µs | study |
| Today's stream, block to block, attended | 377.9 µs (87%) | console, 2 Oct |
| SCI2's run reader, attended | 336.7 µs (98%) | console, 15 Dec |
| DOA2 today, floor 20: masked per waiting call | about 6.8 ms for 18 blocks | console, 3 Oct |
| DOA2 today: blocks the interrupt brought | 7.5 to 12% | console, 3 Oct |
| Run probe 2: bytes per lost byte past the first KiB | about 614 KB | console, 21 Dec |
| Run probe 2: probes that lost a byte in their first KiB | 54 of 188 (29%) | console, 21 Dec |
| Run probe 2: probes that ran the full 64 KiB | 121 of 188 (64%) | console, 21 Dec |

The probes ran mostly while the game waited at its loads, calling the drive's status about every
10 µs; a fight may cost more bytes. The run reader's own counters (section 10) answer that on the
first launch.

## 3. The design [design]

### 3.1 Where a run lives

A run's raw wire bytes are written by channel 1 into the game's own destination buffer, above the
part the read has already delivered:

```
 dest                 dest+out        base                                 end    dest_end
  |---- delivered ----|--- 1 block+ ---|======== raw wire bytes of the run ======|..|
                                  (margin, line aligned)
```

- `base` = the first 32-byte line at or above `dest + out + 512`, where `out` is the output the
  cursor has delivered. `end` = `dest_end` rounded down to a line. The channel's count is
  `end - base`, at most 64 KiB, and at least `RUN_MIN` (4 KiB); below that no run is armed.
- The cursor writes each block's output below the raw bytes of that same block. A block's output is
  at most 512 bytes and a block takes at least 515 wire bytes, so with the 512-byte margin the output
  of block *k* always ends at or below the start of block *k*'s data on the wire: no output byte is
  ever written over a raw byte that has not been read. This does not depend on the direction in
  which `memcpy` copies.
- Runs are used only for a plain `DMAREAD` or `PIOREAD` whose destination is main memory (P1, after
  the reader's own rebasing), for the request's own blocks. Never for sound memory, video memory,
  the CE paths or byte streams. The run never extends past the destination's end, so it never reads
  ahead of the request: the blocks past the run's room are read by today's single-block stream.
- A cooked 2048-byte track gives 512 output bytes per block, so a run covers about 99% of what is
  left of the request. A 2352-byte track gives about 446, so a run covers about 86% of it, and the
  remainder falls to the next run or to single blocks.

### 3.2 The cache rules

The SH-4's DMA does not see the operand cache. Three rules keep the two apart:

1. **Purge before arming.** Every line of `[base, end)` is purged (`ocbp`: written back if dirty,
   then dropped) before the channel starts. No dirty line of the game's can later be written over
   the run's bytes.
2. **Never read a byte before the channel has stored it.** While the channel runs, the driver reads
   only whole lines below `DAR`, less one line of margin. A line read too early would be cached with
   stale contents. After the channel has stopped, everything below `DAR` may be read.
3. **Purge again on every new arming** over a region that an earlier run's harvest has read.

A dirty line that the game itself writes inside the raw region during a run (a game should not; it
owns the buffer only when the read completes) can only spoil raw bytes, and every block is checked
by its CRC16 before it is used: a spoiled block is read again by today's path.

### 3.3 How a run starts

From the token search of a block already in progress there is nothing new: a run begins after
`CMD18` at the cursor's next block. The commands are sent by programmed bytes, as today. Then,
instead of waiting for the card's token with the processor (up to about 2 ms on the owner's card),
the channel is armed at once: **the run takes the card's wait and its token itself**. The harvest
skips the `0xff` bytes before each token. So a restart costs the processor about 0.15 ms of commands
and no masked wait; the card's access time passes while the game runs.

### 3.4 Taking blocks out of a run (the harvest)

`harvest(limit)`: from the last byte sorted, skip `0xff`; the next byte must be the token (`0xfe` in
wire order, read as `0x7f` by the SCI); then 512 data bytes and two CRC bytes must lie wholly in the
readable part (rule 2). The block is checked exactly as today: bit order reversed in place, CRC16
compared. Then it is fed to the cursor from where it lies. The harvest stops at `limit` blocks, at the
readable end, at a CRC error, at any byte other than `0xff` or the token where a token is due, and at
the end of the request.

### 3.5 How a run ends

A run ends in one of four ways: its count is reached (the region is full); a byte is lost (the
receiver overruns because channel 1 was held off the bus by the game's own DMA); the game takes
channel 1; or the reader stops it (below). In each case `finish`: receiver stopped, channel stopped
and checked to be still ours, the game's channel-1 registers put back (saved at arming, as today),
the module reset after an overrun, the fast setting restored, the card deselected. Then a last
harvest with everything below `DAR` readable. The card is still sending: `CMD12` stops it.

A run is stopped by the reader:
- before any GD call other than `EXEC`, `CHECK` and the drive status returns to the game (a new
  request, an abort, a seek): the destination is the game's again from then on;
- before the request is reported complete: the raw region lies inside the destination;
- when a harvest finds a bad block (CRC, token): the run's later bytes are not trusted.

### 3.6 Who serves a run

- **The game's EXEC and CHECK calls** (masked): harvest what has arrived. The floor stays: if fewer
  than 20 blocks were delivered since the previous call, the call waits, as today, but now for a run
  that keeps arriving at wire speed. In the introductions a frame's worth of blocks is already there,
  so the call only sorts.
- **The reader's interrupt** (level 1, when the game lets it in): a run's end raises the receive
  error interrupt (`ORER`). The interrupt finishes the run, harvests at most 8 blocks, as today's
  interrupt brings at most 8, stops the card and starts the next run. Between two of the game's calls
  the card keeps sending without the processor.
- **Fallback, a rate rule.** A run that ends with fewer than 4 blocks counts as a short run. Two short
  runs in a row put the request back on today's single-block stream for 64 blocks; then runs are tried
  again. A request whose remainder is below `RUN_MIN` is finished by single blocks.

### 3.7 What a call costs, worst case [design; estimate]

| Step | Time |
|---|---|
| Harvest, per block | about 42 µs (November's measure for a sort and a copy) |
| Restart: `CMD12`, its busy bytes, `CMD18` | about 0.15 ms of commands |
| Purge of a 64 KiB region before arming | 2,048 `ocbp`, about 0.05 ms [estimate] |
| Interrupt entry, its 8-block limit | at most about 0.5 ms |

## 4. State and memory *to come*

## 5. The sketch, its room and its stack *to come*

## 6. Host checks *to come*

## 7. Risks *to come*

## 8. The speed estimate *to come*

## 9. Switches and build *to come*

## 10. The return page *to come*

## 11. The console test: five seconds of introductions *to come*
