Study: why the PAL Toy Commander's ring ran dry 15 times (Test 93, slot 001) and Mr. Driller's never (slot 004). This was a read-only study and the repository is unchanged (still at bef2517a, clean). What I did:
- **Code and reports:** read the code at HEAD and the decoded reports of Tests 91, 92 and 93.
- **Room measurement:** built Test 93's worker in my own scratch worktree. The baseline matched Test 93's record: text 49,236, 96 bytes free. I then built study-only counter prototypes to measure what each one costs.
- **Host model:** drove the repository's own model (a copy of tests/test_toy_cdda_output.c compiled with way-1111 flags) at 60.1 heartbeats a second, with a card that hands on at most 14 blocks a heartbeat. Raising or lowering that cap (12 or 16) moves the thresholds by about one heartbeat.
- **Not touched:** no owner driver file was used. The sibling worktree at t94study/wt was left alone. My worktree has been removed.

Below, [console] means a number from a report, [code] means read in the source, [model] means a host-model result, and [inference] means my reasoning.

## 1. What "a ring run dry" is

**The test** [code]
- At a look in RUN, ahead = written − played, or 0 once the chip has passed the writer (toy_cdda_output.c:1465).
- While the play is not finished, ahead < margin is a dry ring (:1473). The margin is MARGIN = COUNT_FRAMES + EDGE = 177 + 64 = 241 frames, 5.5 ms (:241, :412).
- Under AUDIO64, played = chip_frames(key_tick − TCNT0): TMU0 × 882/15,625 / (1 − 2,483e-6) (:430-433, :1437-1438).
- LD and L2 record the least ahead at a look, the dry look included (:1466-1467). L2 counts only looks with O.played ≥ RUN_FRAMES = 44,100 frames, one second into the ring.

**Where it is counted**
- ++O.underruns is UND (:1474). restart() then adds ++O.restarts, which is RST (:1103-1106).
- Both are in the row "CD O KEY RST UND CLK DRP TK" (toy_suite_report_save.inc:295-298), decoded at tools/toy_cdda_report.py:62-68.
- RST 15 = UND 15 [console]. So no restart came from bytes lost in a fill (the F1 path :1346-1349 or :1308-1311), a clock fault, a drop, a moved register or a lost ring.

**What a restart costs in audio**
- [code] stop(OFF) releases the drive's hold and keys our channels off (:1092-1101).
- [inference] Up to one look interval of stale ring codes may sound before the look that finds the ring dry. Looks were at most 16.9 ms apart, so this is at most about 11-17 ms, likely a click (Test 87, known limit 6).
- [code] The next heartbeat restarts from where the drive stands, and the drive is held there (:1263-1293).
- [code] The new segment halts the stream. Its first block is a programmed read: one visit is left waiting, the next brings the block and the stream takes over (toy_cdda_aux_card.inc:176-216).
- [code] The prime needs 4,410 frames (:221). A heartbeat's fill is capped at 2,048 frames (:1111); the 3 ms window binds first, at about 14 blocks.
- [code] Under AUDIO64 the key-on waits one more heartbeat (F1, :1301-1306).
- [inference] Total: about 6 heartbeats (~100 ms) of silence (5 under MANATEE), and about 17-34 ms of the track skipped. The drive runs on between the dry look and the hold.
- [inference] The music returns with only 100 ms of lead, which fills toward 224 ms over about 5 heartbeats. The 15 restarts cost about 1.5-2 s of broken music in 483 s.

**What the card terms mean** [code]
- **Read again (RR, m->rereads, toy_cdda_aux_card.inc:295):** a stream block that is neither CLEAN nor REBUILT. The stream is halted and its 32 KiB ring discarded (:89-97). The block is then read by programmed transfers.
- **Lost bytes the CRC16 does not mend (holed, toy_wire_stream.c:1244):** two or more lost data bytes in a block, or a lost CRC byte, or one byte that cannot be solved. In slot 001, RR 2,751 = 2,743 holed + 3 CRC failures + 5 lost tokens, exactly.
- **Overruns inside a run (cuts, toy_wire_stream.c:405):** the SCI overran before the DMA run reached its count. One byte is lost. The run restarts at once after a run of at least 128 bytes, otherwise after a timer wait of 82 µs to 1.3 ms.
- **Runs not started again for want of room (fulls, :312):** the 32 KiB stream ring had less than 8 KiB free. This is normal, about 22-25 a second in every game.
- **Visits left one waiting (WAIT, toy_cdda_aux_card.inc:198):** a programmed read left waiting for the card's token. It continues in the next heartbeat's visit, because only one programmed read is allowed per heartbeat (toy_cdda_card.c:125).
- **Programmed reads (SEEK):** TMU0 time inside those reads. Slot 001: 3,372.98 ms / 2,766 = 1.219 ms a block, the same as every game.
- **Cost per re-read:** WAIT 2,769 ≈ PIO 2,766 ≈ RR 2,751 [console]. So each re-read costs about two heartbeats: the waiting visit delivers nothing, the next delivers one block (toy_cdda_card.c:145). The bad block's own heartbeat also ends early.

## 2. Candidate causes, ranked, with predictions against the counters

**Console numbers**

| | Toy Commander, slot 001 | Mr. Driller, slot 004 | KOF, Tests 91/92 |
|---|---|---|---|
| Re-reads | 5.69 a second | 0.18 a second | 9.9 a second |
| Cuts | 41.0 a second (12.1% of blocks) | 0.55 a second (0.16%) | 73 a second (21.8%) |
| Lost bytes not mended | 1.68% of blocks | 0.05% | 3.0% |
| Rebuilt | 7.16% | 6.39% | 6.0% |
| Card heartbeats per second of music | 60.0 | 59.7 | 59.3 |
| Least lead, 1 s+ into a ring | 0 | 4,960 frames | 7,026-7,067 frames |
| Dry rings | 15 | 0 | 0 |

Slot 002 (Toy Commander again): 18.2 s of music at 5.3 re-reads a second, and the least lead was already 1,631 frames (37 ms).

**Model thresholds**

Steady lead at the look before the fill:
- AUDIO64: 9,008 frames (204 ms).
- MANATEE 2 (Mr. Driller's ring): 6,814 frames.
- MANATEE 1 (KOF's ring): 10,910 frames.

What runs each ring dry from steady state:

| | AUDIO64 | MANATEE 2 | MANATEE 1 |
|---|---|---|---|
| A card that hands on nothing | 12 heartbeats (200 ms) | 10 | 15 |
| Re-reads in a row (each: a part, nothing, one block) | 7 | 5-6 | 9 |

Right after a key-on, any of the three runs dry after 5-8 heartbeats of nothing, or 3-4 re-reads in a row.

**Calibration**
- In the model, one re-read whose bad block comes first takes MANATEE 2's ring from 6,821 to 4,904 frames.
- Mr. Driller's console L2 over eight sessions of Tests 89-93 was 4,824-4,960. The model's cost per re-read matches the console.

**Ranked causes**

1. **Clustered re-reads during play: most likely.**
   - For [model]:
     - Random arrivals at Toy Commander's rate never run the AUDIO64 ring dry: 5.06-7.48 a second over 480 s gave no dry ring and a least lead of 1,431-1,841 frames. It takes 9.8 a second to get 3 dry rings.
     - Slot 002's 1,631 frames in 18 s happens in only 2-3 of 400 random 18 s windows.
     - Storms reproduce slot 001: 1-2% of the music in storms of 0.33-1.5 s, each restarted stream failing at its first chance, gives 5-34 dry rings at 4.3-5.3 re-reads a second.
     - KOF's re-reads are the opposite, more regular than random. Its worst dip, about 3.9k frames, is two or three re-reads together. Random arrivals at its rate would dip to about 1k frames.
   - Against: no counter ties re-reads to the dips. The clustering is inferred from the model.
   - The cuts probably come from the game's own bus activity in play [inference]. The game's own reads outside plays overran on 1.9% of blocks (SD OVR 80 of BLK 4,165), against 12.1% for the audio stream in play. Test 87 (finding 12) and card.md found the same for KOF.
   - Not excluded: AUDIO64's sound-chip load lengthening our G2 writes.

2. **DRIFT_FRAMES: an amplifier, not the cause** (see section 3).

3. **Slower stream refill after each restart than the model assumes: possible.** Cut back-off waits, or level-1 restarts held off while the game masks interrupts, would raise each re-read's cost.
   - For: 41 cuts a second, and +3.1 rebuilt blocks a second above the 6.25% floor.
   - Against: Mr. Driller's dips match the model's cost.
   - It cannot be separated with the current counters.

4. **A card stall without re-reads: no evidence.** No counter shows one.
   - Every known way the audio loses the card left zero counts in slot 001.
   - The visit gate (toy_cdda_aux_card.inc:248-269) has no counter, and a blocked visit still counts as a visit.

**Ruled out**
- **The game's reads during mission loads.** RD 0: no PIOREAD or DMAREAD was accepted while the drive played (toy_cdda_player.c:307). HD 0: no stream was ended for a game read (toy_cdda_aux_card.inc:318). YLD 0. The game pauses the CD for its loads (19 PAUSE). ChuChu's and POD's dry rings, by contrast, were their own reads.
- **The re-reads' CPU time.** Programmed reads took 3.4 s in 1,030 s. What costs is the lead lost per re-read, not the time.
- **Fill limits.** The window binds at about 14 blocks, below FILL_FRAMES' 16. WATER (frames/3 = 4,074) only sets the low flag, and YLD 0 shows it never gave a window up. PIECE only affects the due test, and every 60 Hz maple heartbeat is due anyway.
- **F1's deferrals.** No broken-ring restart happened (RST = UND). The key-on deferral adds one heartbeat of silence with the drive held, so it loses no lead.
- **The heartbeat rate.** Toy Commander's 94.1 a second counts silent heartbeats after the seven takes (:1192-1205, at most 60 a second, about 0.01 ms each, as the control slot 000 shows). Card heartbeats were 60.0 against 59.7, and the longest gap between looks was 16.9 ms.
- **The drive's pauses.** A pause stops the output cleanly and is not counted as UND. 24 key-ons = 8 PLAY + 1 RELEASE + 15 restarts, so every restart keyed on again.
- **The clock.** Measured TMU0 −2,469 ± 2 ppm against the fixed −2,483 leaves 14 ppm: played runs ahead of the chip by about 0.62 frames per second. That understates the lead by about a dozen frames in a 20 s ring, and declares a dry ring early, never late. CLK 0.

## 3. Is any cause specific to AUDIO64's design?

- **DRIFT_FRAMES (:439-443) is the only AUDIO64-specific factor that matters.**
  - The most lead is 9,871 frames (224 ms) where the same ring without it would give 11,919 (270 ms).
  - Model: 7 re-reads in a row instead of 9, and 200 ms of a silent card instead of 250. After a key-on there is no difference (3-4).
  - AUDIO64's ring still holds more than Mr. Driller's (most lead 7,823). Under Toy Commander's random re-read rate, Mr. Driller's ring would come within 516 frames of dry [model].
- **F1** costs about 17 ms of silence per restart and nothing else.
- **The clock** is negligible.
- **The rest is shared code.** The dry-ring path (fill, prime, margin, card) is the same for MANATEE. The trigger is the game's in-play bus activity and its clustering, not its disc load.

## 4. Cheapest read-only measurements for Test 94's round

**Common to every option**
- Each counts only values the worker already has: the shared block's re-read count in main RAM, and the output's own state. None adds an access to the sound chip or the card, so the bus pattern and what plays do not change.
- Each would sit under the new switch only. Test 93's recipe stays byte-identical, and MANATEE and NAMIHEI behaviour does not change.
- Room is used in 32-byte steps. Text and rodata end 8 bytes short of the 32-byte boundary that places .data and .bss. kui_toy_cdda_output (380 bytes) is the last bss object, 4 bytes short of the bss end's 32-byte step.

**Recommended: LOWRR plus EARLY, packed into the top halves of RR and UND.** 68 bytes of code, state in existing padding, 64 bytes of room in Test 93's layout.

- **LOWRR, re-reads found in heartbeats whose fill said the ring runs low.**
  - Low means ahead < frames/3, or priming.
  - At the end of kui_toy_cdda_card_heartbeat: `if(M.yield_ok) low += M.rereads - B.rereads`, where B.rereads is taken before the loop.
  - Cost: 28 bytes of card code and 12 of report code. Room 64 alone.
  - Model prediction per dry ring: storms about 3-5; a silent stall about 0; a diffuse high rate or slow refill about 13.
- **EARLY, dry rings with O.played < RUN_FRAMES at the dry look.**
  - Cost: 16 bytes of output code and 12 of report code. Room 32 alone.
  - Model prediction: short storms about 0; storms of about 1.5 s, half to three quarters of the dry rings (cascades of restarted rings).
- **Report width:** no new row, label or value. Two existing fields can grow to 8 digits. In the host test's widest case that is about +12 characters: 989 + 12 = 1,001 of 1,012, before Test 94's own fields. Check it on the combined source.

**Alternative: DIP, re-reads since the ring was last half full or keyed on, summed at each dry ring.**
- Cost: 60 bytes of output code and 12 of report code, 4 bytes of state. That is 96 bytes of room, all of it. With 32-bit state or a sixth value it would take 128-160, which does not fit.
- Model prediction: about 4-5 per dry ring for storms, 0 for stalls. It is less informative than LOWRR plus EARLY.

**Decision for you:** Test 94's own change needs room too, and I could not measure the two together. If it leaves at least 64 bytes, carry LOWRR plus EARLY. If it leaves 32-63, only EARLY fits, and EARLY alone does not separate storms from stalls. Otherwise the measurement needs its own commit or round.

**Expect more dry rings in Test 94's round [inference].** Its change keeps the music playing through the missions, where the takes happened. If the clusters come from in-mission activity, UND per session should rise.

## 5. What a later fix could be, per cause (not designed)

- **Re-read storms:**
  - Hand a holed block's audio on with its few known lost bytes patched, instead of halting and re-reading. This is an auxiliary change, the auxiliary has 0 bytes free, and it is a question of sound quality.
  - Or halve each re-read's cost by letting later visits in the same heartbeat continue the waiting programmed read. That changes the one-programmed-read-a-heartbeat rule (toy_cdda_card.c:125, toy_cdda_aux_card.inc:181-182).
- **DRIFT_FRAMES:** for builds that count interrupts (1.80a-e, Toy Commander's 1.80d), close the clock on 0x18C and shrink DRIFT_FRAMES. That gives up to 46 ms more lead: 9 re-reads in a row instead of 7.
- **Cascades after restarts:** after a dry ring, prime to the full lead rather than 4,410 frames, with the drive held. Each restart gets about 50 ms more silence and keys on with a full ring.
- **Slow refill:** re-arm a just-restarted stream from the TICK visits until its ring is full, or restart cut runs in the visit. This is a shared toy_wire_stream.c change.
- **An unmeasured stall:** count which gate at toy_cdda_aux_card.inc:248-269 returned before designing anything.

Files are in <scratchpad>/t94study/dryfiles:
- study.c, study2.c, study3.c, study4.c, study5.c — the model studies
- study4.log, study5.log — their outputs
- model.inc — the copied host test
- proto-counters.diff — the counter prototypes
- room-results.txt — the room measurements
- measure.sh — the room measurement script
