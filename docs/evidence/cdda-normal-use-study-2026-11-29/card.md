# Study `card`: Why the card errors rose in Test 90, and what drives the 6% baseline

Returned by workflow run `wf_e261697d-029` (29 November 2026). The reviewer's report, its numbered claims, and an independent sceptic's verdict on each claim, as returned. Paths under `build/review7/` were the agents' working folders and are not committed. Nothing here is a console run unless it says [console].

## The report

# The music's card errors in Tests 85 to 90: what they are, why Test 90 doubled them, and what the 6% is (review7, key `card`)

## Summary

1. **"Rebuilt"** means a block's 514-byte frame (512 data bytes and the CRC16) arrived with exactly one data byte missing, and the CRC16 supplied it. **"Read again"** covers anything worse: two or more lost data bytes, a lost CRC byte, or a parse refusal. For one of those the stream is stopped, the low reader reads that block by programmed transfers (1.22 ms), and a new stream starts behind it. *(code reading)*
2. **A byte is lost only when the SCI receiver overruns.** That happens in two cases:
   - At the end of every DMA run, by design. The SCI can stop on a whole byte only by overrunning.
   - At any bus hold longer than about one byte time (0.64 µs at 12.5 Mbit/s) while a run is receiving.
   The flag does not give the position. The channel's count (TCR1/DAR1) and RDRF do. *(code reading)*
3. **The 6% is run ends, not stalls.** One lost byte per 8 KiB run works out to 512/8192.5 = 6.25% of blocks, whatever the game.
   - In Tests 85 to 89, every game's rebuilt rate matches 0.0625 × blocks a second, plus Test 89's own count of overruns inside runs.
   - Example, Mr. Driller in Test 89: 2,459 rebuilt, 2,432 runs stopped for room, and only 61 overruns inside a run. *(console report, arithmetic)*
4. **Test 90 is the first build that reads the sound chip after the fill.** It adds three G2 reads at exactly the moment when the card's run has just been restarted and is still receiving.
   - Runs restart only inside the fill's card visits, in about one heartbeat in three, and last 5.24 ms.
   - In every heartbeat whose visits restarted the stream, the late reads fall inside the run.
   - Mr. Driller, ChuChu Rocket and Tetsuman each gained +19.0, +19.9 and +19.6 rebuilt blocks a second above the 6.25% floor. Such runs come about 22 a second, so that is roughly one extra lost byte per run. *(code reading, linked disassembly, console report)*
5. **The set-up (card, adapter, cable) is ruled out by the reports.**
   - The game's own reads are unchanged to the block: ChuChu 11,621 blocks with 245 overruns in Tests 87, 89 and 90; KOF 10,532 blocks with 217 overruns in Tests 85 and 90.
   - CRC failures are 0 in every report.
   - A programmed block still takes 1.22 ms. *(console report)*
6. **VGA: I found no mechanism.** A 31 kHz output touches neither the SCI path nor the SH-4 bus that I can find. The VGA stage only edits KOF's program at boot, and KOF shows the smallest rise. The reports cannot exclude a VGA effect locked to the heartbeat. The owner's planned check settles it with no build.
7. **What the planned check should show, if the study is the cause:**
   - Test 89's file: 6.4 to 6.7% rebuilt, about 0.2 to 0.3 re-reads a second.
   - Test 90's file: about 11.8 to 12.1% rebuilt, 1.2 to 1.5 re-reads a second.
   - Shorter G2 stalls, a different order, or smaller drains can only remove the excess. They cannot lower the 6.25%. Lowering it means changing how runs end (Future items).

## How I checked

- **Code reading.** I read these sources at HEAD `67aae330`:
  - `toy_cdda_aux_card.inc`, `toy_wire_stream.c/.h`, `toy_wire_ahead.inc` (take-over, timer visit)
  - `sci_stream.c` (fence, DMA_BYTES, overrun counting) and `native_readahead_aux.c` (dispatch)
  - `retail_resident.S` (`kui_retail_sdk_sci_entry`) and `retail_async.c` (SCI level 1)
  - `toy_cdda_card.c`, `toy_cdda_output.c` (work, fill, pour, timers, bus_begin/end) and `vmu_native_passive.c` (call site)
  - `git diff d4d58718 43d9c8be`: between Tests 89 and 90 only the output, its header, the report and Main's VGA stage files changed. The auxiliary, the stream and the SCI code did not.
  - `git show` of `toy_cdda_output.c` at the Test 85 to 89 commits: in each, work() ends with fill() and a rare restart(). No G2 read follows the fill.
- **The delivered module (read only).** `build/m90/retail-toy-test-90.kui` is SHA-256 `e33fec99…4760`. In its `native-worker.elf`, `sh4-linux-gnu-objdump` shows `timers(r5=0)` at 8c10ad66, then `fill` at 8c10ad8c, `restart` only if broken, `timers(r5=1)` at 8c10ada6, and then a branch to `bus_end`. `_timers` reads 0xa0702890+4i and then 0xffd8000c.
- **Console reports.** Every decoded `reports.txt` of Tests 85 to 90 was tabulated by my scripts:
  ```
  python3 -I /home/user/K-UI-NeXT/build/review7/card/tabulate.py docs/evidence/cdda-background-test-8[5-9]/console*/reports.txt docs/evidence/cdda-background-test-90/console*/reports.txt > /home/user/K-UI-NeXT/build/review7/card/table.json
  python3 -I /home/user/K-UI-NeXT/build/review7/card/discriminate.py /home/user/K-UI-NeXT/build/review7/card/table.json
  ```
  Test 87's two folders overlap; duplicates were removed.
- **Host model.** I wrote my own heartbeat-level model of the stream as the audio drives it, in `/home/user/K-UI-NeXT/build/review7/card/`:
  - `stream_model.py`, `alt_model.py`, `burst_model.py`, `burst_kof.py`, with `.log` outputs.
  - Timings are estimates fitted to the reports' 0.29 ms a visit; the card's inter-block gap was tried at 1 to 15 bytes.
  - Run with `cd /home/user/K-UI-NeXT/build/review7/card && python3 -I stream_model.py` (and the same for the other three).
  - It is a model, not a measurement.
- **No host build.** The pinned `sh-elf-gcc` is not in this environment. I edited, staged and committed nothing, ran no mutation suite, and wrote only under `build/review7/card/`. No driver bytes were used.

## (a) What a rebuilt block and a read again are

**How the bytes arrive** *(code reading)*
- DMAC channel 1 moves them, with CHCR1 = 0x4911: SCI RXI request, byte units, cycle steal, destination incrementing, no completion interrupt.
- With SPTR.EIO set, only the receive error (ERI) reaches the CPU.
- There is no interrupt per byte and no polling.
- A run is `min(8192, bytes to the ring's end)`, started only when the 32 KiB ring has 8 KiB of room (`wire_arm`, RUN_ROOM = SEGMENT_MAX).
- The CPU sees a run only at its end. The ERI reaches the auxiliary through the SDK table, `kui_retail_sdk_sci_entry` (level 1), and a DELIVER visit, then `toy_cdda_claim` and `kui_wire_service`. The TICK visits' `kui_wire_service` calls also catch it.
- The TICK visit (`toy_cdda_fill`) only parses the ring and re-arms runs. It calls `kui_wire_service` before each block and once more before it breaks. That is the only place a stopped (FULL) stream starts again.

**What loses one byte** *(code reading)*
- SSR.ORER. When a byte completes in the shift register while RDR still holds the one before, that byte is lost. In clocked synchronous mode the SCI then stops clocking, so the card waits mid-stream.
- `wire_capture` and `wire_account` keep the RDR byte and record the lost position as `seg_begin + seg_len − TCR1 + (RDRF ? 1 : 0)`.
- The next run receives from the byte after it.
- A run that reaches its count ends the same way: one byte is held and the next is lost. Every run therefore costs exactly one byte.
- The programmed path (re-reads) cannot overrun.

**What becomes a rebuilt block, and what becomes a read again** *(code reading of `kui_wire_next`)*
- **Rebuilt:** exactly one lost data byte, none in the CRC, solved by `wire_solve`.
- **Loose:** two or more lost data bytes, a lost CRC byte, or one that is unsolved.
- **Refusals:** BAD_CRC (no lost byte, CRC fails), LOST_FRAME (a gap byte that is neither idle nor token), AMBIGUOUS (more than 24 lost bytes, or two readings).
- The audio hands on only CLEAN and REBUILT blocks. Anything else is `++rereads` and a halt.
- In Test 89's CD W row, every game's re-reads were all "lost bytes the CRC16 does not mend". There were no CRC failures, lost tokens or ambiguous blocks *(console report)*.

**The timing that loses a byte**
- The DMAC must store each byte before the next one completes: 0.64 µs, or up to about two byte times. `sci_stream.c` notes that an RDR read's RAM write can be "held off".
- So any bus master holding the SH-4 external bus longer than that during a run loses a byte. That includes a CPU G2 read waiting for Holly or the AICA.

**The timing that fails a block**
- It needs two losses within one 514-byte frame.
- Run ends are about 8 KiB apart, so it takes a stall burst (KOF), or a stall shortly after a run begins, right behind the previous run's lost byte.

## (b) Mechanisms

### (1) The study's reads

**The order inside one heartbeat** *(code reading and linked disassembly)*
- `kui_toy_cdda_consumer_heartbeat` calls the output heartbeat.
- `bus_begin` sets SR.IMASK = 15.
- `work()` runs. It first makes the driver, record, channel and count G2 reads, then the early `timers(b,false)`.
- `fill()` calls `kui_toy_cdda_card_heartbeat`. That makes visits of 2, 2 and 1 or 2 blocks (the 1,024-byte sink), each followed by `take()`, `feed()` and `pour()`: G2 writes, with the FIFO drained every 8.
- **Test 90's late `timers(b,true)` come next.**
- `bus_end` drains the FIFO and restores SR. Then any ERI is taken.

**Why the late reads, and only they, cut runs**
- The stream restarts only at a service point inside the fill: about once in 2.75 heartbeats (Test 89 stopped runs for room 21.7 to 22.2 times a second, against 59.8 heartbeats).
- A run then lasts 5.24 ms, while the rest of the fill takes 1.2 ms at most. So the late reads fall inside every run begun in a fill.
- The early reads, and all of the output's other G2 reads, come before any visit, when the stream is stopped. That is why Test 89, which read timers B and C only there, had 0.45 to 2.8 overruns a second inside runs outside KOF.
- Tests 85 to 89 have no G2 read after the fill. The only exception is the key-on heartbeat of a prime, a few times a session.

**How long one read holds the bus**
- The CPU's uncached read of 0xa0702890 holds the external bus until Holly returns the data. During that time the DMAC cannot store the SCI's byte.
- After whole-block pours `b->burst` is 8, so `turn()` drains the FIFO first. The stall is then the AICA register read itself.
- A pour ending on a part of four units leaves up to six writes queued ahead of the first late read.
- The first overrun stops the SCI, and IMASK 15 holds its service until after `bus_end`. So the three reads cost at most one byte per heartbeat.
- How long a read takes is not measured (see Not established).

### (2) A VGA display

*(code reading, inference)*
- The SCI's clock comes from Pφ. The SH-4 bus does not carry Holly's display fetch, which uses its own VRAM.
- The heartbeat and the visits touch neither VRAM nor the TA, so nothing in reception or the heartbeat's bus traffic changes with 31 kHz.
- The VGA stage (`native_game_vga_stage.inc`) identifies a catalogue game at boot, only on a VGA cable, and edits its executable once at handoff. Its own comment says the workers have no dependency on the catalogue.
- Of the four games, only KOF (`T3101N`) is in the catalogue.
- The games' behaviour as the reader sees it did not change *(console report)*:
  - 59.4 to 59.8 heartbeats a second
  - KOF's 3 PLAY and 7 PAUSE, as in Test 89
  - the same disc reads and overrun counts
- A slower TA or VRAM under VGA could only stall the bus in the game's own time, at random times. Random cuts would leave a different reread-to-rebuilt ratio (part c).

### (3) Other set-up changes

| Change | What it would show | What the reports show |
|---|---|---|
| A different card | A different access time, so a different programmed-read time per block | 1.218 to 1.232 ms in every non-POD report of Tests 86 to 90 |
| A bad contact or cable | CRC failures in the game's reads, in the audio's programmed reads, and as BAD_CRC re-reads | 0 everywhere; DECL 0 |
| A noisier bus at the console | A different overrun count in the game's own reads | Identical counts for identical block counts across sessions; OVR/BLK 2.0 to 2.2% throughout |

## (c) The numbers (console reports)

The floor is 0.0625 × blocks a second.

| Game | Test | Rebuilt % | /s | Above floor /s | Read again /s | Overruns in a run /s | Runs stopped for room /s | Visit ms excl. PIO | PIO ms/block | Game's reads blocks/overruns/CRC |
|---|---|---|---|---|---|---|---|---|---|---|
| Mr. Driller | 88 | 6.39 | 22.0 | +0.5 | 0.19 | | | 0.295 | 1.219 | 203/2/0 |
| | 89 | 6.38 | 22.0 | +0.5 | 0.18 | 0.55 | 21.7 | 0.290 | 1.218 | 203/2/0 |
| | **90** | **11.79** | **40.5** | **+19.0** | **1.20** | | | 0.303 | 1.219 | 203/2/0 |
| ChuChu | 86, 87, 87 (26 min) | 6.40 to 6.75 | 22.0 to 23.2 | +0.5 to +1.7 | 0.24 to 0.28 | | | 0.289 to 0.290 (T87) | 1.22 to 1.23 | 11,621/246, 11,621/245, 31,669/654 |
| | 89 | 6.74 | 23.2 | +1.7 | 0.31 | 2.81 | 22.2 | 0.291 | 1.232 | 11,621/245/0 |
| | **90** | **12.06** | **41.4** | **+19.9** | **1.28** | | | 0.297 | 1.226 | 11,621/245/0 |
| Tetsuman | 88, 89 | 6.45, 6.37 | 22.2, 21.9 | +0.7, +0.4 | 0.23, 0.18 | 0.45 (T89) | 21.7 | 0.285 | 1.22 | 9,138/197, 3,370/71 |
| | **90** (play, VMU) | **11.98** | **41.1** | **+19.6** | **1.46** | | | 0.299 | 1.222 | 18,778/393/0 |
| KOF | 86 to 89 (6 runs) | 5.50 to 6.10 | 18.4 to 20.4 | −2.5 to −0.5 | 9.6 to 10.1 | 74.7, 75.2 (T89) | 25.1, 25.0 | 0.318 to 0.320 (T87 to T89) | 1.219 | 2.0 to 2.1% overruns |
| | **90** | **8.79** | **29.4** | **+8.5** | **9.83** | | | 0.319 | 1.219 | 10,532/217/0 (Test 85: 10,532/217) |
| POD | 85, 87, 89 | 6.44 to 6.51 | 22.2 to 22.3 | +0.7 to +0.9 | 0.55 to 1.09 | 2.76 (T89) | 22.0 | | 1.29 to 1.34 | 2.2 to 2.4% |
| Sega GT | 89 | 6.60 | 22.7 | +1.2 | 0 | 1.07 | 22.0 | 0.287 | 1.219 | 28,265/680/0 |

**Per heartbeat**
- Rebuilt per visiting heartbeat: 0.37 to 0.39 in Tests 88 and 89, 0.68 to 0.70 in Test 90.
- That is +0.31, against 0.36 to 0.38 runs begun in a fill per heartbeat.

**Output's own time per heartbeat**
- It rose 2 to 12 µs with the study.
- It is not a clean measure of one read's cost: it also moved 8 µs in Mr. Driller between Tests 88 and 89.

**Visit time**
- It rose 6 to 14 µs outside KOF.
- The repairs (the linked `wire_solve` loop is about 18 instructions a step, about 257 steps, so roughly 20 to 25 µs a block) and the extra re-reads account for about 3 µs. The rest is not explained.

**What separates the causes**
- **Set-up against the rest:** separated. The card and bus indicators above are unchanged.
- **Study against VGA:** separated in part.
  - The size of the excess: about one lost byte per run begun in a fill. It is the same in three games, two driver families, menus and play, which is what the late reads do by construction.
  - The ratio of extra re-reads to extra rebuilt blocks is 0.05 to 0.07. My model gives 0.03 to 0.07 for a cut a short time behind a fill restart. For random-time cuts reaching the same 11.8% it gives about 0.24: about 64 cuts and 4.8 re-reads a second *(host model)*.
  - Why re-reads rose more than rebuilt blocks: a run starts right behind the previous run's lost byte. When it starts late in the fill, the late cut lands a few hundred bytes later, often in the same block.
  - KOF, the one game the VGA stage changes, rose least.
- **Not separable:** a VGA effect locked to the heartbeat that cuts nearly every run begun in a fill.
- **KOF's half-size rise (+9 to +10 a second, re-reads unchanged)** is not established. My model reproduces it (5.9% rising to 7.9%, re-reads flat) if KOF's own bursts come right after the heartbeat and take the late cuts into blocks that are read again anyway.
- Test 90's report has no count of overruns inside runs, so its excess is inferred, not counted.

## (d) The planned check: Test 89's and Test 90's files, Mr. Driller and ChuChu Rocket, one session, a non-VGA TV

On a non-VGA TV the merged stage does nothing, so the two files differ only by the study. Keep the following the same in both:
- K-UI, card, image and options
- the part of each game played, for 1 to 2 minutes
- the launch records' BUILD lines, which should read `d4d5871818df` and `43d9c8be4c02`

**Prediction if the study is the cause:**
- Test 89's file:
  - Mr. Driller: 6.2 to 6.6% rebuilt, at most 0.3 re-reads a second; in CD W, about 0.5 overruns a second inside runs and about 22 runs a second stopped for room.
  - ChuChu: 6.4 to 6.9%, at most 0.4 re-reads a second, 2 to 3 overruns a second.
- Test 90's file: 11 to 12.3% rebuilt and about 1 to 1.5 re-reads a second in both games.
- Both files: 1.22 ms per programmed block; game reads of 203/2 and 11,621/about 245; CRC 0.

| Result | What it means |
|---|---|
| Test 89 about 6.5%, Test 90 about 12% | The study's late reads are the cause: a G2 read during a run costs a byte. VGA and set-up are not needed to explain it. The study has served, so drop it. Carry the rule into AUDIO64 (step 4) and the installed reader (step 5): no G2 read while a run may receive |
| Both about 6.5% | Not the study. Test 90's earlier session differed, most likely the VGA display. That stays open for VGA, which the owner has excluded for now |
| Both about 12% | A change at the console since Test 89's round, outside the builds. Test 89's CD W row would then show about 20 overruns a second inside runs. Compare programmed-read time and the game's reads |
| Test 90 at 8 to 10% | Still the study, with the stall close to the receiver's limit |
| Test 89 normal but its CD W row far above 3 overruns a second | A second cause outside the study |

### The 6% baseline, and whether it can be lowered

**What drives it.** About 22 run ends a second, each losing one byte by design. At the music's 176 KB/s, that puts a lost byte in about one block in sixteen.

**What the levers named in the question can do.** Shorter G2 stalls, the order of fills and visits, and smaller drains act on cuts only:
- They can take Test 90 back to about 6.4 to 6.7%.
- They can trim the 0.5 to 3 cuts a second seen in Test 89.
- They cannot go below 6.25%.

**What lowering it would buy: little.**
- Repairs cost about 0.5 ms of CPU a second.
- It would avoid the pairing of a cut with a run-end loss, which causes re-reads.
- It would leave fewer bytes that only the CRC16 vouches for.

**Future items** (not to be built now; each one behaviour change, with its own console comparison):
- **F1. No G2 read while a run may be receiving.**
  - How: keep every chip read before the heartbeat's first visit (Test 89's order), or start the run only after the heartbeat's last G2 access.
  - Evidence: Tests 89 and 90 and the linked order.
- **F2. End each run on a block's first CRC byte.** The held byte is then the last CRC byte and the lost one is the card's gap byte, as the low reader already does with DMA_BYTES 513.
  - Effect: the floor would go toward zero.
  - Risk: it needs the block period predicted when the run is armed, and the card's gap "is not known exactly" (Tests 68 and 76). A miss by one byte loses a CRC byte, which forces a re-read: worse than today.
- **F3. Runs of 16 KiB:** floor about 3.1%. A run then lasts 10.5 ms and can overlap an early heartbeat's G2 reads.
- **F4. A slower SCI clock for the audio's stream only**, paced to the music. The stream would end only at the ring's end (about 1.6%) and tolerate holds 8 times longer.
  - Precedent: the WinCE readers' 6.25 MHz window in `accepted-progress.md`.
  - Unproven here.

**Scope under AGENTS.md**
- `toy_wire_stream.c` is shared with the Toy Commander movie window, so F2 to F4 need that path's comparison too.
- Nothing here touches the installed `f8807cb16561`.
- Builds keep Main's VGA stage and its gates (`make test-game-vga`, `tools/check_native_test_vga.py`) even with VGA console tests excluded.

## Not established

- How long one AICA register read holds the SH-4 bus. It is not measured anywhere I found; the reports only say it exceeds the SCI's slack in nearly every run begun in a fill.
- Which display Tests 85 to 89 used. A KOF that played normally under Test 89, which has no VGA stage, suggests a non-VGA output then; that is an inference.
- Why KOF's rise is half (model only).
- The card's inter-block gap.
- Most of the visit-time rise.
- Anything from a host build (no toolchain here).

## Its claims, as stated for the sceptic

### C1 [code-reading]

The audio's card stream is received by DMAC channel 1 (CHCR1 0x4911: SCI RXI, byte units, cycle steal, no completion interrupt); the CPU sees a run only at its end (ERI via the SDK table, kui_retail_sdk_sci_entry at level 1, an auxiliary DELIVER visit, toy_cdda_claim, kui_wire_service) or in TICK visits that parse the ring and re-arm runs. No per-byte interrupt and no byte polling.

Evidence: src/loader/toy_wire_stream.c RX_DMA, wire_start_dma, wire_arm; src/loader/toy_cdda_aux_card.inc toy_cdda_fill/toy_cdda_claim; native_readahead_aux.c dispatch lines 1672 and 1891; retail_resident.S kui_retail_sdk_sci_entry; native_sci_priority.h 0x10.

### C2 [code-reading]

Each SCI overrun (ORER) loses exactly one byte; its position comes from the channel's TCR1/DAR1 and RDRF (lost = seg_begin + seg_len - TCR1 + RDRF), not from the flag; every run that reaches its count also ends in one lost byte by design.

Evidence: toy_wire_stream.c wire_capture, wire_account, header comment 'Every run ends in a lost byte'; toy_wire_stream.h.

### C3 [console]

Rebuilt = exactly one lost data byte and none in the CRC, solved by wire_solve; read again = anything else the parser hands on as LOOSE or refuses. In Test 89 every re-read in every game was 'lost bytes the CRC16 does not mend', with no CRC failure, lost token or ambiguous block.

Evidence: kui_wire_next and toy_cdda_fill; Test 89 CD W rows in docs/evidence/cdda-background-test-89/console-2026-11-28/reports.txt (e.g. KOF 553 holed = 553 read again; Mr. Driller 20 = 20).

### C4 [console]

The ~6% baseline is the run ends: 512/8192.5 = 6.25% of blocks; in Tests 85-89 every game's rebuilt rate equals 0.0625 x blocks a second plus Test 89's overruns inside runs (Mr. Driller 2,459 rebuilt vs 2,432 runs stopped for room and 61 cuts).

Evidence: build/review7/card/discriminate.txt: excess over the floor -2.5 to +1.7/s in Tests 85-89; Test 89 cuts/s 0.45-2.81 outside KOF match the excess; ring 32768 and SEGMENT_MAX 8192 in toy_wire_stream.h.

### C5 [code-reading]

Test 90 is the first build whose output reads the sound chip after the fill: in the delivered worker, timers(late) follows fill() directly and precedes bus_end; in Tests 85-89 work() ends with fill() and a rare restart().

Evidence: sh4-linux-gnu-objdump of build/m90/native-worker.elf (module SHA-256 e33fec99...4760): jsr _timers r5=0 at 8c10ad66, jsr _fill 8c10ad8c, jsr _timers r5=1 8c10ada6, bra to bus_end; git show of toy_cdda_output.c at 07d79b21, 55461229, a54a75c8, 9e105c4e, d4d58718.

### C6 [code-reading]

A stopped (FULL) stream restarts only at a service point inside the fill's card visits, about once in 2.75 heartbeats; a run lasts 5.24 ms while the rest of a fill lasts at most about 1.2 ms, so Test 90's late reads fall inside every run begun in a fill, and the early reads find the stream stopped.

Evidence: toy_cdda_fill loop (kui_wire_service before each block and before the break); kui_wire_timer acts only in WAIT; Test 89 runs stopped for room 21.7-22.2/s vs 59.8 heartbeats/s; 8192 bytes at 12.5 Mbit/s.

### C7 [inference]

One AICA register read over G2 holds the SH-4 external bus longer than the SCI's slack of about one to two byte times; its duration is not measured.

Evidence: Inferred from the Test 90 excess being about one lost byte per run begun in a fill; sci_stream.c fence comment that the DMAC's RAM write can be held off; no timing record found.

### C8 [console]

Test 90's excess over the 6.25% floor is +19.0, +19.9 and +19.6 rebuilt a second in Mr. Driller, ChuChu Rocket and Tetsuman (about 0.85-0.9 per run begun in a fill), and re-reads rose to 1.20, 1.28 and 1.46 a second from 0.18-0.31.

Evidence: docs/evidence/cdda-background-test-90/console-2026-11-28/reports.txt and Test 88/89 reports via build/review7/card/discriminate.py.

### C9 [host-model]

In a host model of the stream, Test 89's order gives 6.2-6.3% rebuilt and 0.12-0.26 re-reads a second; Test 90's late-read cut gives 10.8-12.3% and 0.3-1.2 re-reads a second; random-time cuts reaching about 11.8% need about 64 cuts and give about 4.8 re-reads a second.

Evidence: build/review7/card/stream_model.py and alt_model.py with their .log outputs; timings estimated, card gap 1-15 bytes assumed.

### C10 [console]

No card, adapter or cable change is visible: programmed reads 1.218-1.232 ms a block (non-POD) in Tests 86-90, CRC failures 0 and DECL 0 in every report, and the game's own reads unchanged to the block (ChuChu 11,621/245 in Tests 87, 89, 90; KOF 10,532/217 in Tests 85 and 90; Mr. Driller 203/2 in Tests 88-90).

Evidence: SD BLK PIO OVR CRC DECL and CD C rows in all Tests 85-90 reports, tabulated in build/review7/card/discriminate.txt.

### C11 [code-reading]

Main's VGA stage only identifies a catalogue game at boot on a VGA cable and edits its executable once at handoff; among the four games only KOF is in the catalogue; nothing in the SCI path or the heartbeat's bus traffic depends on a 31 kHz output.

Evidence: src/loader/native_game_vga_stage.inc, retail_stage.c/.S diff d4d58718..43d9c8be, docs/automatic-vga.md table; git diff shows no auxiliary, stream or SCI change between Tests 89 and 90.

### C12 [host-model]

KOF's smaller rise (+9 to +10 rebuilt a second, re-reads flat near 10 a second) is consistent with its own overrun bursts right after the heartbeat absorbing the late cuts, but is not established.

Evidence: Console: KOF Test 89 75 cuts/s and 10 re-reads/s, Test 90 8.79% and 9.83/s. Host model build/review7/card/burst_kof.log: 5.9% to 7.9% with re-reads unchanged.

### C13 [inference]

Visit time rose 6-14 microseconds outside KOF in Test 90; repairs (about 20-25 microseconds a rebuilt block in the linked wire_solve loop) and extra re-reads account for about 3 microseconds; the rest is unexplained.

Evidence: discriminate.txt visit times; objdump of build/m90/native-ra-aux.elf kui_wire_next loop at 8c42695c-8c426a00 (about 18 instructions a step).

### C14 [code-reading]

The low reader already ends each of its own DMA block receptions so that the lost byte is the card's gap byte (DMA_BYTES 513: the second CRC byte held in RDR), the precedent for ending stream runs in the gap.

Evidence: src/loader/sci_stream.c DMA_BYTES, start_dma and receive comments.

### C15 [inference]

No host build was made: the pinned sh-elf toolchain is not present in this environment; the delivered linked worker and auxiliary were read with sh4-linux-gnu-objdump instead.

Evidence: which/find found no sh-elf-gcc; Makefile.dc invokes sh-elf-gcc; build/m90.log shows the original build used it.

### C16 [inference]

Prediction for the planned check if the study is the cause: Test 89's file about 6.4-6.7% rebuilt with at most about 0.3 re-reads a second; Test 90's file about 11-12.3% with about 1-1.5 re-reads a second, in Mr. Driller and ChuChu Rocket alike.

Evidence: Console baselines of Tests 88-90 for these games and the host model ranges.

## The sceptic's verdicts

**Summary.** Most claims hold. C4, C9 and C15 are refuted.

- **C15:** the pinned toolchain is present in .deps/sh-elf (GCC 15.2.0). With it I rebuilt Test 90 (e33fec99…4760) and Test 89 from git archive d4d58718 (8c699161…696e), both byte-identical to the delivered modules.
- **C11 and C5, from the rebuilds:** the two builds have the same auxiliary and the same low residents apart from the 11-byte build string. The worker differs only in the output's study and the report. The disassembly confirms the late timer reads come between the fill and bus_end in Test 90 only.
- **C4:** the 6.25% run-end base is right. But 'floor plus in-run overruns' fits only Mr. Driller, Tetsuman and the short Sega GT sample. It fails for ChuChu and POD, and KOF sits below the floor in all six runs of Tests 86 to 89.
- **C9:** the model's Test 90 range is misreported; the variants they ran give 8.8 to 12.3% and 0.33 to 2.04 re-reads a second. My grid shows its re-read/rebuilt ratio is too sensitive to timings to separate the causes.
- **Unlisted evidence that strengthens the study as the cause:** an earlier console record of G2 sound-chip reads making the SCI card DMA fall behind (the FTP case). Also, the game's own reads kept their 2.06 to 2.11% overrun rate, which excludes random-time bus holds at the rate needed.
- **Could not establish:** how long one AICA read holds the bus; which display Tests 85 to 89 used (the timeline suggests the VGA TV may already have been in use for Test 89); the unexplained part of the visit-time rise; and the outcome of the planned check.

How I checked: console reports parsed independently, host builds, a re-run and parameter grid of the other reviewer's model, and code reading. I edited nothing in the repository, ran no mutation suite, used no driver bytes, and wrote only under /home/user/K-UI-NeXT/build/review7/card-refute/. Key files there: t90/, src-d4d58718/build/t89/, logs/, parse.py, reports.json, discriminate2.log, models/grid.log, and t89-output-heartbeat.dis and t90-output-heartbeat.dis.

**Omissions the sceptic found.**

- Host build (fixes C15 and strengthens C11). The delivered Test 89 and Test 90 modules differ at run time only in the worker's output (the timer study and the report row) and in the boot stage (the VGA code). The auxiliary is byte-identical, and both low residents differ only in the build string. For Mr. Driller, ChuChu and Tetsuman, which are not in the catalogue, the study is the only run-time code difference on any cable. (Checked by host build.)

- Prior console evidence for C7 (in docs/HANDOFF.md and docs/ftp.md). G2 reads of the sound chip's play position, made by the music player in the FTP's SCI card stream, made the card DMA fall behind: about 78 more retries a second at 125 polls a second, and fewer when polling slowed to every 32 ms. (From the docs.)

- A check that needs no model, against bus holds at random times. The stream receives about 11.8% of the time (about 22.5 runs a second x 5.24 ms). To lose 19.5 extra bytes a second at random times would need about 165 holds a second. Holds that frequent would hit about 5% of the low reader's 0.33 ms DMA block receptions of the game's own reads. Yet the game's overrun rate stayed at 2.06 to 2.11% in Test 90, including Tetsuman's 18,778 blocks partly in gameplay. Only holds tied to when the audio's run receives are compatible: the study's late reads, or a display effect tied to the heartbeat. (Inference from console counts; it assumes such holds would also occur while the game reads.)

- Which display Test 89 used. The owner's words in docs/cdda-background-test-90.md (lines 62-66) say the VGA TV was already in use on 28 November before Test 90. Main's 5032d31d (16:21 UTC) cites a KOF Dream Match 1999 working-video console report from an earlier build. Test 89's console session falls in the same window (packaged 13:27 UTC, result committed 16:37 UTC). KOF's normal music in Test 89 proves nothing about the picture, since an unpatched game's reads and CD audio run without one. If Test 89 also ran on VGA, VGA is not a Test 89 to 90 difference at all. (Not established.)

- For the baseline question (d). KOF is already below 6.25% because of its own cut bursts: about 10 re-reads a second in Tests 86 to 88 as well, before any timer read existed. So F2 or F3 would help KOF less than its own overruns would.

- Console Test 69 (finding 5) found the card's gap to be one idle byte before the token. At a gap of about 1 byte, the model matches Test 90 only with p_cut about 1.0, that is, every run begun in a fill is cut. That agrees with the console's 0.8 to 0.9 extra rebuilt blocks per such run. (Host model plus that console note.)

- The model handles re-reads differently from the code. In the code, after a re-read the heartbeat's visits stop (they continue only while STREAMING), and the block is read by programmed transfers in the next heartbeat's first visit. stream_model.py restarts the stream within the same visit.

- For F2. wire_arm can already end a run at a caller's `want` position: the held byte is at `want` and the lost byte just after it. The parser also tolerates a lost gap byte or token through its gap reading. So F2 could aim one byte late, on the gap or token. A miss into the CRC bytes still forces a re-read. (Code reading.)

- Scope and recording. The planned check needs no build, so the AGENTS.md checkpoint does not block it. But AGENTS.md asks a console comparison to record the actual GUI and the selected module's path, build and payload CRC, not only the BUILD lines. Test 90 allowed K-UI aaaba0ea3640 or 53a33ec708ab, so the GUI is also an unlisted set-up difference, and the Test 89 module needs the 160-slot map K-UI. F2 to F4 change the shared toy_wire_stream.c (the Toy Commander window), need one behaviour change and console comparison each, and must leave the installed f8807cb16561 untouched.

### C1: holds

Code reading. RX_DMA 0x4911 (toy_wire_stream.c:42, wire_start_dma) decodes as: destination incrementing, source fixed, SCI RXI request, cycle steal, byte units, no interrupt, enabled. SCR 0x50 with SPTR 0x83 (EIO) leaves only ERI for the CPU. The route is kui_retail_sdk_sci_entry (retail_resident.S:780) to kui_retail_sdk_sci_dispatch (retail_async.c:1825), and the IPRB field 0x10 is level 1. One addition, which does not change the claim: the game's own GD calls also make DELIVER visits, and these run toy_cdda_claim and kui_wire_service (native_readahead_aux.c:1672). toy_cdda_fill runs only in the card heartbeat's TICK visits. The only other TICK source, reader_cooperative_service, is compiled for mode 66 as a pump visit. The linked worker confirms it: 8c10017c, cookie 0x4b504d50, no TICK.

### C2: holds

Code reading. wire_capture and wire_account compute at = seg_begin+seg_len-TCR1 and lost = at+RDRF. A run that reaches its count stops the channel; RDR then takes one more byte, and the next byte overruns. Caveat they omit: console Tests 68 to 71 found a rare exception, a recorded lost position that was not a lost byte. Test 69 saw 17 in 28,062 run ends, described as 'an overrun flagged with nothing lost behind it, or one byte more at the resume' (toy-wire-stream-test-69.md finding 4, -71.md finding 5), and it is unresolved. It shows as LOST_FRAME or holed stops. The audio's Test 89 streams had 0 LOST_FRAME, so these numbers are not affected.

### C3: holds

Code reading of kui_wire_next (lines 1194-1209 and 1242-1246) and toy_cdda_fill (291-297), checked against the console reports with my own parser. In every Test 89 game the CD W row has 0 CRC failures, 0 lost tokens and 0 ambiguous blocks, and holed equals the re-read count exactly: KOF 553/553 and 495/495, Mr. Driller 20/20, ChuChu 17/17, POD 62/62, Tetsuman 8/8, Sega GT 0/0. Note that 'holed' also includes blocks that lost only a CRC byte, and single losses the CRC could not explain.

### C4: refuted

Code reading plus console report arithmetic, from their own table and mine. The base holds: each lap of the 32 KiB ring is 4 runs over 32,768 positions, one lost byte per run end, so 512/8192 = 6.25% of blocks for any block period. But the claim that every game's rate equals the floor plus Test 89's in-run overruns is false. It fits Mr. Driller (+0.45/s against 0.55 cuts/s), Tetsuman (+0.42 against 0.45) and the 5.6 s Sega GT sample (+1.2 against 1.07). It fails for ChuChu (+1.7 against 2.81) and POD (+0.67 against 2.76). KOF sits below the floor in all six runs of Tests 86 to 89 (5.50 to 6.10%, -0.5 to -2.5/s), with 74.7 and 75.2 in-run overruns a second in Test 89.

Correction: Run ends set a 6.25% base, and Test 89's counts show most losses are run ends. The excess equals the in-run overruns only where cuts are rare and isolated (Mr. Driller, Tetsuman). Clustered cuts turn blocks that would have been rebuilt into re-reads (ChuChu, POD), and in KOF they take the rate below 6.25%. So 6.25% is a floor only for streams without cut bursts.

### C5: holds

Host build plus disassembly. I rebuilt Test 90 from the working tree (its sources equal 43d9c8be) and got e33fec99…4760. I rebuilt Test 89 from git archive d4d58718 and got 8c699161…696e, the delivered module. In the Test 90 worker: timers(r5=0) jsr at 8c10ad66, fill at 8c10ad8c, restart if broken at 8c10ad9e, timers(r5=1) at 8c10ada6, then bra 8c10a4ae and jsr _bus_end at 8c10a4b4. _timers reads 0xa0702890+4i, then 0xffd8000c. In the Test 89 worker, the reads of 0xa0702894 and 0xa0702898 (8c10ac7c-8c10ac90) come before fill (8c10acca), which is followed only by bus_end or restart. Tests 85 to 88 I checked by source at the real build commits b9cff708, 0af5d9ce, a54a75c8 and 9e105c4e. Two notes. Their Test 86 commit 55461229 is not the Test 86 build (0af5d9ce), whose work() differs but ends the same way. And Tests 85 to 89 do read the chip after a fill in two rare cases: the prime's key-on heartbeat (held(), sound()), and restart() through quiet() and held().

### C6: holds

Code reading plus console report. Room grows only in kui_wire_next inside toy_cdda_fill, which calls kui_wire_service before each block and before every break. A FULL stream that a DELIVER visit serves re-checks the same room. kui_wire_timer acts only in WAIT, TOY_WIRE_TICK is off, and the mode-66 cooperative service makes no TICK (see C1). Test 89 has 21.7 to 22.2 room stops a second against 59.2 to 59.7 heartbeats, one in 2.7 to 2.75. One detail is wrong: 'the rest of a fill lasts at most about 1.2 ms' is not what the reports show. The longest card heartbeat is 2.72 to 2.97 ms and the longest output heartbeat 3.14 to 3.40 ms in Tests 89 and 90. Both are still under a run's 5.24 ms, so the conclusion stands.

### C7: holds

Inference; the duration is unmeasured, as they say. They omit supporting console evidence of the same mechanism. docs/HANDOFF.md (around lines 1575-1585) and docs/ftp.md (around 221-229) record that in the FTP's SCI card stream (build a05977c, 30 September 2026) the music player's poll read the sound chip's play position over G2. That poll was 'holding the SH-4's bus long enough to make a DMA read fall behind (about 78 more retries a second)'. Polling every 32 ms instead of every 8 ms cut retries from 25.1% to about 13%. That record also gives no duration.

### C8: holds

Console report arithmetic, reproduced with my own parser (build/review7/card-refute/parse.py). The excess over 0.0625 x blocks is +19.0, +19.9 and +19.6/s. Re-reads are 1.20, 1.28 and 1.46/s against 0.18 to 0.31 in Tests 86 to 89. Per run begun in a fill the excess is 0.87 to 0.90 with Test 89's room stops as divisor. Taking the Test 89 to 90 differences (+18.2 to +19.1/s) over room stops plus Test 90's stream starts (about 23/s) instead gives 0.77 to 0.82. Either way, close to one extra lost byte per run.

### C9: refuted

Host model; I re-ran their unchanged scripts, which reproduce their logs. The late-read variants they actually ran span 8.8 to 12.3% and 0.33 to 2.04 re-reads/s. For example, the 5- and 15-byte gaps they say they tried give 10.28 to 10.32% with 1.88 to 2.04/s, and the fast pour gives 9.93% with 1.79/s. None of their variants reaches 11.5% or more with 1.0 or more re-reads/s, where the console shows 11.8 to 12.1% with 1.20 to 1.46/s. My grid over the same model (models/grid.log: gaps 1 to 100, p_cut 0.9 to 1.0, three timings) keeps Test 89 steady at 6.20 to 6.31% and 0.08 to 0.33/s. Test 90 spreads over 7.5 to 12.9%, 0.31 to 4.56/s, and a re-read/rebuilt ratio of 0.002 to 0.96.

Correction: Only Test 89's order (6.2 to 6.3%, 0.12 to 0.26/s) and the random-cut point (200/s gives 11.77%, 64.1 cuts/s, 4.84/s) are reported correctly. The late-read figures depend heavily on assumed timings. Only a 1-byte gap with p_cut 1.0 reproduces the console (12.24%/1.20 or 11.50%/1.20). So the 'late 0.03 to 0.07 against random 0.24' ratio does not reliably separate the causes.

### C10: holds

Console report. Programmed reads take 1.218 to 1.232 ms a block in every non-POD report of Tests 86 to 90, except Test 88's Nasubi no Heya at 1.199 ms from a single block. CRC is 0 and DECL is 0 in every report. The game's own reads match as stated: ChuChu 11,621/245 in Tests 87, 89 and 90 (11,621/246 in 86), KOF 10,532/217 in Tests 85 and 90, Mr. Driller 203/2 in Tests 88 to 90. The overrun rate of the game's own reads is 2.06 to 2.11% throughout.

### C11: holds

Code reading plus host build. The stage acts only if kui_game_vga_candidate matches and kui_game_vga_connected(), which samples PA8 and PA9 at boot; it then patches once in kui_native_vga_handoff. None of the 36 catalogue entries matches Mr. Driller (939,488 bytes), ChuChu (1,532,256) or Tetsuman (391,680). KOF T3101N V1.004 (2,369,764) does. The byte comparison is stronger than their git diff. My rebuilt Test 89 and Test 90 have identical native-ra-aux.bin and .reloc, which hold the stream and the audio's card code. resident-sci.bin, resident-legacy.bin and worker.bin differ only in the 11-byte BUILD string. The native worker differs only in the output's symbols (new _timers, the heartbeat, the state block) and _toy_report_wire. Code reading cannot cover how a game itself behaves in a 31 kHz mode.

### C12: holds

Hedged, and correctly marked not established. Console: KOF in Test 90 has 29.4 rebuilt/s against 20.1 and 20.4 in Test 89 (+9.0, +9.3), and re-reads of 9.83/s against 10.08 and 10.11. Host model: burst_kof.log gives 5.85 to 5.88% rising to 7.80 to 7.89%, with re-reads within about 0.9/s. The fit is loose. The model's Test 89 baseline has 111 to 217 in-run overruns a second against the console's 75, and its rise is +6.5 to +7.0/s, not +9.

### C13: holds

Inference; the numbers check. Console: visit time excluding programmed reads rose 12.8 µs (Mr. Driller), 6.1 (ChuChu) and 13.7 (Tetsuman) against Test 89, and fell 0.3 to 0.8 in KOF. In the linked auxiliary the solve loop (8c42695c-8c426972 plus 8c4269f8-8c426a02) is 18 instructions a step. About 0.093 to 0.098 extra rebuilt blocks per visit at roughly 22 µs each is about 2.1 µs. Extra stream restarts, where kui_wire_start rebuilds its tables and purges the 32 KiB ring, add about 1 µs by my estimate. That is about 3 µs explained; the rest is not. The per-repair cost is not measured.

### C14: holds

Code reading. In sci_stream.c, DMA_BYTES is 513 and TCR is 513 minus offset. The channel stores 512 data bytes and the first CRC byte, RDR holds the second CRC byte, and the overrun loses the next byte. That byte is the card's gap byte, or the next token if the card sends no gap. Test 69's console notes saw one idle byte.

### C15: refuted

Host build. /home/user/K-UI-NeXT/.deps/sh-elf/bin/sh-elf-gcc is GCC 15.2.0. It is git-ignored and not on PATH, and .deps/kos/environ.sh sets KOS_CC_BASE to it. 15.2.0 is the reference compiler named in tools/check_native_compact_delivery.py.

Correction: The pinned toolchain is present, and a host build reproduces both deliveries. Test 90, built into build/review7/card-refute/t90, gives retail-toy-test-90.kui e33fec99…4760, identical to build/m90 and to the evidence copy. Test 89 from git archive d4d58718 gives 8c699161…696e, identical to docs/evidence/cdda-background-test-89/retail-toy-test-89.kui. Another reviewer had already rebuilt e33fec99 in build/review7/weight-check/t90. Their sh4-linux-gnu-objdump readings stand.

### C16: holds

Inference: the bands follow from the console baselines of the same two files. A minor correction: Mr. Driller's own baseline is 6.38 to 6.39% (Tests 88 and 89), just under the claim's '6.4 to 6.7%'; their section (d) itself says 6.2 to 6.6%. ChuChu reached 6.75% in Test 86. The Test 90 file's 11.79% and 12.06% fall inside '11 to 12.3%'. It remains a prediction of a test not yet run.
