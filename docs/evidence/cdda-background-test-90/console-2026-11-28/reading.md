# Test 90: the reading of the owner's report file, and what it leaves

Five independent host-side readings, made on 28 November 2026 after the owner's
console round, each by its own agent; the timer reading and the two hot-plug
causes were each given to a further agent told to refute them. None of this is a
console result: they are code reading, host models and the owner's reports. Paths
under `build/review6/` were the agents' scratch files and are not kept. The
AUDIO64 reading had no second reader. Driver files are named by their SHA-256
only; no driver bytes are here.


## 1. The chip's timers (reading, then the sceptic)

# Test 90 timer study: what it shows (review6)

**How I checked.** I read `timers()`, `work()`, `once()`, `stable()` and `drain()` in `src/loader/toy_cdda_output.c`, the CD T row (`toy_suite_report_save.inc:180`), and Test 89's reads at `d4d58718`. Host runs: `tools/toy_cdda_report.py` on the evidence STREAM.TXT gives the same decoding as reports.txt. That file has the same SHA-256 as the owner's upload `482d0b39` (`d5e370b1…`). I also ran `manatee_read.py`'s ARM7 model over the 27 runnable MANATEE builds, using the scripts `/home/user/K-UI-NeXT/build/review6/timer_reads.py` and `monitor_writes.py`; their output is in the `.log` files beside them. I made no console runs. The source is unchanged since `efc33acd`: HEAD `8a364d4e` adds only evidence.

## What the code measures
- **Early read:** comes right after the driver count's paired G2 read and TCNT0. The FIFO is drained, then A, B and C are read back to back as 32-bit words, with TCNT0 read after each. Only the low 16 bits are kept.
- **Fill:** G2 writes, with the FIFO drained every 8.
- **Late read:** A, B and C again. It is drained only if the burst count is a multiple of 8.
- **Steps:** each timer's step is (late − early) & 255, counted only if the two reads are ≤4,000 ticks apart. The sums stop at the first pair that crosses 983,040 ticks. Changes between looks are never counted.

## What the data establishes
1. **Timer A does not read as its count from the SH-4.** A is certainly running. The driver's count, made from A's interrupts (reload D4 at prescale 0, 44 frames), advanced at 250 a second within TMU0's known 0.25% in all four games. A live read would add about 44 steps a millisecond (+212 at each reload) and hit the FFFF cap well within 1.26 s. Instead A shows 279, 192, 544 and 44 steps, and its first word is 0000 in every game, although its count is never below D4 except for an instant after overflow.
2. **B and C do not read as counts either.**
   - Every first word is 0000 and both late bytes are 00.
   - The sums (B 213–978, C 0–1543) differ between games of one family and match no 44,100/2^n.
   - C in Tetsuman did not step at all.
   - A free-running count has a single rate.
3. **"First read 00" is the normal read, not a first-read effect.** The registers read 0000 almost always. A step needs one of the occasional non-zero reads: at least ⌈sum/255⌉ of them, so 1 to 7 per timer, out of what I estimate (from about 1 ms fills) is roughly a thousand pairs.
4. **Test 89's "C reads back as a count" should be withdrawn.** Its changed-bit masks are just the OR of a few non-zero reads.

**Not established:** whether B and C run at all; where the non-zero values come from; what 8- or 16-bit reads or bits 16–31 would show.

## Alternative explanations against the numbers

| Hypothesis | Verdict |
|---|---|
| Live count, any prescale, prescale ignored | **Contradicted.** A would be at the cap and the first words random. |
| Register reads back its last written value | **Contradicted.** A would read 00D4, which MANATEE writes once per interrupt (3,528 of 3,528 on the model). |
| Stale data of the SH-4's previous G2 read (the count) | **Contradicted as a regular effect.** Early A would be the count's low 16 bits (non-zero seconds in) with random steps. Test 89's B, read right after the count, would have mask FF under MANATEE 1, not 1F, D4 or 2B. As a rare event it cannot be decided. |
| Stale FIFO or write data (late reads follow ADPCM writes) | **Contradicted.** The late bytes would be random and the sums large. |
| A register that follows the 250/s count | **Contradicted.** It would give about 315 steps in every case, with non-zero first words. |
| Count in bits 16–31, or in another register | **Cannot decide.** Those bits were never kept. No source names another count register. |
| 32-bit read width | **Contradicted as a general cause.** The same code's 32-bit reads of the mixers (0F08/0F17, as the games set them), channel registers (0 put back) and ARMRST work, and KOS says G2 wants 32-bit access. A timer-specific width effect cannot be decided. |
| Prescale bits not read back | **Cannot decide.** A is written at prescale 0, so 0 is the expected value anyway. |
| Read as zero, with rare values leaking from the ARM's register traffic | **Supported, source undecided.** D4 (A's reload) is Test 89 KOF's B mask, and Tetsuman's A sum of 44 is exactly 0x100−0xD4. ChuChu's B sum of exactly 256 is a value that appeared and went away. Sums are larger under MANATEE 2. Tetsuman's C is 0 in play here but FF on Test 89's menu. |

## What the repository and KOS say
- **KOS (ARM side):** it only writes timer A (`sound/arm/aica.c:47`, `crt0.s` `fiq_timer`) and never reads a timer. For a channel's position it writes MSLC (0x280D), waits 20 nops, reads CA at 0x2814 (`aica.c:238-251`) and posts the value to sound RAM.
- **KOS (SH-4 side):** it never reads a timer. It reads the ARM's posted position (`snd_stream.c:807`). `g2bus.c` says the bus "requires 32-bit access for most things".
- **Repository:** no SH-4 code reads 0x2810 or 0x2814. The output avoids the monitor select by design (`toy_cdda_output.c:50`). `cd-audio-corpus.md:133-134,152` says MANATEE owns MSLC and reads 0x2810/0x2814, and that AUDIO64's per-port poll owns MSLC.
- **Model run:**
  - In 3,528 timer interrupts, every build reads 0x2810 (MANATEE 2 also reads 0x2814) and writes 0x280D between 512 and 14,625 times.
  - No build reads 0x2890–0x2898.
  - The model returns the last written value for every register, so it says nothing about how the hardware reads back.

## Conclusion
- **The timers (high confidence, about 90%).** No AICA timer register can serve as a chip-side clock read from the SH-4. Test 90's own outcome table resolves to its second row: AUDIO64's clock is TMU0 corrected by the ratio.
- **The channel monitor.** CA is the chip's real play position, but reading it from the SH-4 means writing the monitor select, which the driver rewrites inside its timer interrupt. That races the driver and is not read-only.
- **The interrupt-pending bits (0x28A0/0x28B8).** Using them would need timer and clear writes, and AUDIO64's timer use has not been read.
- **The ratio.** Measured at 2,463–2,519 ppm (±82–116) here and 2,381–2,524 in Test 89, against a nominal 2,500. All of it comes from one console.
- **Another read-only console round is not worth it (medium-high confidence).** Its only remaining questions (16-bit reads, bits 16–31) are unlikely to change the answer. Better next steps:
  1. Read AUDIO64 on the host: the other fifteen builds' memory, and its timer and MSLC use.
  2. Then build a sounding module on TMU0 corrected.
- If TMU0 corrected ever drifts in practice, a 16-bit timer-read variant could go in as its own commit.


**Verdict: not refuted.** I found no way the study could have turned a working, readable count into these numbers, so the claim's main point stands. The address, width, mask, read order, pairing, summing, stop and report packing are all correct. That holds in the source and in the linked worker the delivered module carries. The same read helpers return correct values for other chip registers on the console. Two independent facts rule out a readable count.

1. In the four games' driver builds, timer A is reloaded by a 32-bit write of 0x000000D4, which is prescale 0. The console's own driver count agrees with TMU0 to 0.25%, so A was running with a 44-sample period at every look. A readable A would then read D4..FF, and 00 only within about one sample of overflow. All four first reads coming back 0000 by chance is about 2e-7. B and C also read 00 first in all 11 sessions of Tests 89 and 90.
2. A readable, reloaded A would give the study's modulo-256 sum roughly 10^4 to 10^5 steps a second. The only exception is if pair lengths were locked to within about 1 to 5 microseconds of whole multiples of A's 997.7 microsecond period. The variable SD-card fill rules that out.

Some details in the claim are wrong or go further than the evidence:
- B's and C's non-zero rates are 169 to 1,226 a second. The 35 a second is timer A's, in Tetsuman.
- Test 90 has one report per game, so "session to session" for the rates is not shown. Only Test 89's KOF bit patterns differ between sessions.
- "Every MANATEE build" is 27 of 28 images. One is a damaged copy and was not run.
- "More than 44,100 a second" is not a strict bound. It depends on pair length, because of the aliasing in point 2.
- "No chip timer can serve as AUDIO64's clock from this side" goes beyond what was measured. Only 32-bit reads of the count words were tested, and only under MANATEE drivers. The timers' overflow flags, 16-bit reads, and AUDIO64's own timer setup were not tested.
- The TMU0 ratio comes from one console.

For the claim to be wrong, one of these would have to be true:
(a) the count can be read from the SH-4 with a different kind of access than the uncached 32-bit loads used;
(b) all four of A's first reads fell in the one-sample window after overflow, AND pair lengths were locked to within a few microseconds of multiples of A's period;
(c) the reports came from a different module. The build ID and hashes say they did not.

<details><summary>Evidence</summary>

How I checked: by reading code, by host runs, and by reading the owner's console reports. I ran nothing on a console and changed nothing in the repository. HEAD is now 8a364d4e, which only adds the owner's report file.

**Code reading, source**
- timers() in /home/user/K-UI-NeXT/src/loader/toy_cdda_output.c (lines 1072-1100). TIMERS is 0xa0702890 + 4i.
- word &= 0xffff. The step is (late - early) & 255.
- A pair is summed only if at - tick <= 4000 ticks. TMU0 counts down, so that is the elapsed time. Sums stop at 0xF0000 ticks.
- first is written only on the first look that read all six words. Nothing else resets or writes O.first or O.timer (grep).
- In work() (around line 1375) the early reads come after the borne check, so the driver's count is already moving.
- The row packing is in /home/user/K-UI-NeXT/src/loader/toy_suite_report_save.inc (lines 168-182) and matches tools/toy_cdda_report.py.

**Code reading, linked worker**
- I disassembled /home/user/K-UI-NeXT/build/m90/native-worker.elf with sh-elf-objdump. The binary made from it equals native-worker.bin.
- That binary sits byte-for-byte at offset 148288 of build/m90/retail-toy-test-90.kui. That file has SHA-256 e33fec99..., the same as the delivered docs/evidence/cdda-background-test-90/retail-toy-test-90.kui (build 43d9c8be4c02, the build the reports name).
- In _timers (0x8c1096a4), the constants are a0702890, ffd8000c and a070289c. Each read is mov.l @r11 after jsr _turn, followed by extu.w.
- The pair test is cmp/hi against 0xfa0, then the ticks are checked against 0xeffff, then extu.b of the difference.
- first[0] = word[0] | word[1] << 16. first[1] |= word[2] low byte << 16 and word[1] << 24. Then timed = 2.
- Disassembly saved at /home/user/K-UI-NeXT/build/review6/worker.dis.

**Console reports (owner's, read here)**
- /root/.claude/uploads/.../482d0b39-STREAM.TXT is identical (SHA-256 d5e370b1...) to docs/evidence/cdda-background-test-90/console-2026-11-28/STREAM.TXT.
- Raw CD T rows: F0 = 0 and F1 = 0 in all four reports.
- RA/RB/RC: Mr. Driller 0117/03D2/0607, KOF 00C0/00D5/01F8, ChuChu 0220/0100/0466, Tetsuman 002C/00F2/0000. Ticks are F005 to F045 ×16, which is about 1.258 s.
- That gives A 35-432 a second, B 169-777, and C 0 or 400-1226.
- The TMU0 ratio is -2463 to -2519 ppm.
- The same bus helpers read the channel registers back correctly ("0 registers put back"), and the mixer reads look sane.
- Test 89 (docs/evidence/cdda-background-test-89/console-2026-11-28/reports.txt): B and C read 00 first in all 7 games that read them.

**Host runs**
- /home/user/K-UI-NeXT/build/review6/scripts/tw_size.py runs tools/manatee_read.py's ARM model on the owner's drivers for the four games' builds: 416cbb4f5624 (2.02.02), 906e3b8a1336 (1.01.3b), 11c89eaa2b20 (2.00.09) and 64c38a8d253c (1.01.40). These match the reports' version words and date hashes.
- In each, start-up writes 0x2890 once with a 4-byte value of 0xd4, and every one of the 3,528 interrupts writes the same. No write goes to 0x2894, 0x2898 or 0x2891. 0x289c is set to 0x48 or 0x40.
- /home/user/K-UI-NeXT/build/review6/scripts/sim_a.py and sim_spread.py simulate a readable A with that reload. Short pairs give about 250,000 a second. Pairs spread uniformly over 0.8-1.3 ms give 103,760. Pairs around 1 ms with 20 µs spread give 67,591, and with 5 µs spread 13,447.
- Only near-locked pairs come close to what the console saw: 1 µs spread gives 696, and pairs locked to the period give 97.
- A random read of A is 00 with chance at most 0.022, so four in a row is about 2e-7.

**Not tested:** other access widths, the overflow flags (MCIPD/SCIPD) as a clock, and non-MANATEE drivers such as AUDIO64.

</details>


## 2. The VMU hot-plug crash, from the test module

I read the code, ran host tests and checked the console evidence on file. None of this is a console test. On the module side, one check fits "crashed the moment a VMU went in, fine with the VMU in from the start". The worker's fast completion for controller-only batches accepts only an exact, well-formed reply from the controller in port A. If that reply is missing (FFFFFFFF) or malformed (an error code, the SDK's other missing-reply marker 0000FF00, or a length other than 3 words), it calls fail(0x47) and stops for good (src/loader/vmu_native_passive.c:2328 and 2316-2317). Before the VMU is detected, every batch is controller-only, so the poll during which the VMU is pushed in goes through this path.

Two copies under build/review6/ ran the same hot-plug sequence through the production worker code. One used Test 90's switches as the repository's host model has them. The other used no Toy switches. Both gave the same results. The new sub-unit bit (reply 0x0321xx08) was accepted. All follow-up traffic to the new unit returned: DEVINFO, GET_MEDIA_INFO, BREAD, clock GETCOND, LCD BWRITE, error replies, no reply, and the 0x700 spacing words. A missing or garbled port-A reply in a controller-only batch went terminal: witness 0004xx09 for no reply, 0004xx06 for a bad header. The same missing reply in a mixed batch returned.

This check is shared code: the installed New reader with Virtual VMU Off runs the same capture and completion. The test module's own maple code cannot go terminal on an insertion; that covers the mixed-pad sample, the report gesture and the CD consumer call. Whether a real controller actually drops or garbles a reply while a VMU is pushed in is not established. The STREAM.TXT shows only "launched, no report saved" for slot 003, which fits any terminal other than 0x4f, a hang, or a power-off. A photo of the screen would settle it. If it was this check, the screen reads FAULT CODE 00000047, VALUE FFFFFFFF or the bad reply, RESULT 0004xx09 or 0004xx06. Repeating the same insertion with the installed New reader would show whether the CD music work is involved at all.

Scratch files: /home/user/K-UI-NeXT/build/review6/test_hotplug.c, /home/user/K-UI-NeXT/build/review6/build-hotplug.sh, /home/user/K-UI-NeXT/build/review6/build-hotplug-installed.sh, /home/user/K-UI-NeXT/build/review6/hotplug-toy.log, /home/user/K-UI-NeXT/build/review6/hotplug-installed.log, /home/user/K-UI-NeXT/build/review6/prod-passive-flags.txt, /home/user/K-UI-NeXT/build/review6/toy-passive-flags.txt. Nothing in the repository was edited.


### Fast controller completion: a missing or garbled port-A reply is terminal fail(0x47) (likely-cause)

`src/loader/vmu_native_passive.c:2328`

controller_complete() checks every frame of a controller-only batch that the split capture took (vmu_native_split_controller.inc:51-121). The checks: an FFFFFFFF reply on port 0 hits CONTROLLER_FAIL(9) at :2328. Port A error codes FC/FD/FE are tolerated only on ports B-D for non-GETCOND commands (:2310). Any port-A reply whose header masked with 0xffe0ffff is not exactly len 3/code 8 (GETCOND) or 28/5 (DEVINFO) or 48/6 (ALLINFO) from 0x20 hits CONTROLLER_FAIL(6) at :2316-2317. A function word that is not 0x01000000 hits CONTROLLER_FAIL(8) at :2320-2326. Each of these calls fail(0x47), which is terminal. The unstated assumption is that the controller in port A always answers a controller-only poll with a well-formed reply. This is the leading candidate on the module side. It is not shown that a real controller drops or garbles a reply while a VMU is pushed in.


Scenario: Before: each vblank a controller-only batch: A GETCOND (descriptor 0x00000001, header 0x01002009, function 0x01000000) plus B-D DEVINFO. Split capture takes it; A replies 0x03200008 + 0x01000000; it returns. At insertion, the batch in flight gets no reply or a corrupt reply from A (FFFFFFFF, 0000FF00, 002000FE...). controller_complete calls CONTROLLER_FAIL(9 or 6) then fail(0x47), and the worker terminal page follows. Had the poll survived, the next replies 0x03210008 (sub-unit A1) pass and the SDK's A1 DEVINFO goes to the full path.


How checked: Code reading. Host run of the production worker sources in a copy, /home/user/K-UI-NeXT/build/review6/test_hotplug.c, built with the card-alone flags of the Toy mixed-pad host test (log: /home/user/K-UI-NeXT/build/review6/hotplug-toy.log). H4 (FFFFFFFF) gave TERMINAL fail(0x47) witness 40009. H4b (0000FF00), H5 (FE/FC/FD) and H7 (a 2-word reply) gave witness 40006. H6, the SDK rediscovering A with a DEVINFO that gets no reply, gave 40009. The repository's own test asserts the same refusal: tests/test_vmu_native_controller.c:436 and 463 expect 0x40009. No console evidence of the screen.


### The same check is in the installed New reader with Virtual VMU Off (shared-with-installed-reader)

`src/loader/vmu_native_split_controller.inc:139`

The installed compact Background reader built with MAP160 compiles vmu_native_passive.c with the same flags as Test 90, apart from the build ID. That includes SPLIT_CONTROLLER_ISOLATION/GENERAL/LEAN, READAHEAD, PERSISTENT_PROBE and COOP_PUMP. The Toy build adds only TOY_* plus NATIVE_TOY_MOVIE/PLAYBACK_CAPTURE. Virtual VMU Off selects READER_ONLY (src/apps/games_vmu_card.inc:154, vmu_native_passive_stage.inc:343). Under these flags reader_only() returns config.diagnostics==READER_ONLY (vmu_native_passive.c:342). So the installed reader runs the same split capture, controller_complete and reader-only full path; only the Toy suite forces reader_only() true (:338-341). A hot-plug that trips finding 1 would trip it in the installed reader too. The terminal page differs: VMU / A2, SCI JOURNAL, PHASE 10, DETAIL 47, an AT VALUE EXPECT CHECK LEASE row, PHOTO / POWER OFF.


Scenario: Same frames as finding 1, with the production retail-native-dual.kui, Background loading On - New, Virtual VMU Off.


How checked: Dry-run make (make -n) of Makefile.vmu-native-background-compact and of the Test 90 recipe (Makefile.vmu-native-toy-suite with the switches in build/review6/t90-switches.txt). Diffed the -D flags of vmu_native_passive.o (build/review6/prod-passive-flags.txt vs toy-passive-flags.txt). Ran the same hot-plug test built without the Toy switches (build/review6/build-hotplug-installed.sh): its outcomes are identical to the Toy model's (hotplug-installed.log). The model keeps the repo fixture's RA TICK-off isolation, where the delivered builds use PREFETCH/STREAM_GUARD.


### The new sub-unit bit in the controller's reply is tolerated on both paths (ruled-out)

`src/loader/vmu_native_passive.c:2316`

Both the fast completion (:2316) and the mixed-pad sample (:2636) mask the reply with 0xffe0ffff, which clears the sender's sub-unit bits 0x01-0x10. Sender byte 0x21 (VMU in A1) or 0x22 (VMU in A2) therefore matches. The reader-only full path does not validate replies at all.


Scenario: A GETCOND reply 0x03200008 before insertion, 0x03210008 after.


How checked: Code reading. Host run H1: replies 0x03200008 then 0x03210008 then 0x03220008 in fast batches; all returned, with one consumer call each.


### The SDK's follow-up traffic to the new VMU goes to the full reader-only path and returns (ruled-out)

`src/loader/vmu_native_passive.c:1869`

Any frame to a sub-unit, or a second frame on port A, makes split capture refuse (inc:104-112) and makes controller_prepare refuse (:2232-2240, query requires port!=0). Both fall back without a terminal. The full path then runs live_boundary (fail 5), then chain(), then transfer_context_valid (0x40), then at completion live_boundary + chain compare (0x42) and persistent_context_guard (0x43). Replies are only read (0x44 only if an RX address is not RAM). chain() (:1869-1941) assumes the following, each failing to fail(6) at :2482: the header length byte equals the descriptor length; the destination's port bits equal the descriptor port; the sender is the host port; the unit is one of 0x20/01/02/04/08/16 with a nonzero RX slot in the bound layout; the RX is that slot and outside the lease; each RX is unique in the batch; there are at most 32 frames. A VMU in a slot the game's layout gives no RX would fail. With the VMU in from the start, slot 004 played 93 s, so the slot used then is admitted.


Scenario: After insertion: [A GETCOND][0x700 x5][A1 cmd 1/10/11/9/12][B DEVINFO last] with replies of any content.


How checked: Code reading. Host run H2 (A1 DEVINFO with no reply and with a 28-word VMU reply fn 0E000000, GET_MEDIA_INFO with a 7-word reply, BREAD with a 130-word reply, clock GETCOND, 50-word LCD BWRITE with ack, FC error, the same with five 0x700 spacing words) and H3 (A GETCOND with no reply / FE inside a mixed batch): all returned in both models. Console: slot 004 report saved with the VMU in at boot.


### Mixed-pad sample cannot go terminal (test-module-only)

`src/loader/vmu_native_passive.c:2626`

Only under TOY_SURVEY_MIXED_PAD, in the reader-only full path. It looks only at a frame whose header is exactly 0x01002009 with payload 0x01000000. pad_sample is set by a masked reply 0x03200008, function 0x01000000 and controls; it ignores the VMU's own frames. A missed or bad A reply gives pad_sample=0, which breaks a hold. There is no fail() in it. It is not in the installed reader.


Scenario: Mixed batches during and after insertion, including A GETCOND with no reply (FFFFFFFF/FE/0000FF00).


How checked: Code reading. Host runs H2/H3 returned. The repo's mixed-pad card-alone test still passes (build/review6/baseline-card-alone.sh: 274 fast and 277 mixed completions each called the consumer once).


### Report gesture (controller hold) cannot be set off by an insertion (test-module-only)

`src/loader/vmu_native_passive.c:1029`

toy_suite_finish_gesture() calls fail(0x4f) only after 180 consecutive held samples: A,B,X,Y pressed (active-low bits 0x0606 clear) and both triggers at 200 or more (:786-788). It is fed from the fast path (:2393) and the mixed sample (:2647). fail(0x4f) is the path that saves a report and offers START to reboot; slot 003 saved none.


Scenario: No realistic insertion transient gives 180 held polls in a row.


How checked: Code reading. Console listing: slot 003 has a launch record and no report.


### CD consumer call sites run after the completion is validated and take no maple input (test-module-only)

`src/loader/vmu_native_passive.c:2593`

In the fast path, kui_toy_cdda_consumer_heartbeat() is called after controller_complete() returns true (:2588-2594, early-server rule). In the full path it is called when the batch held an A GETCOND frame (:2653-2656), after state.pending=0. In Test 90 the consumer is the output's heartbeat (toy_cdda_output.c:1451) with a 768-byte stack gate and no fail path; the card loop (toy_cdda_card.c:128-153) is bounded by room and window. A fast-path refusal happens inside controller_complete before this call. During full-path (VMU traffic) batches the consumer still runs, but the read-ahead TICK does not: reader_cooperative_service is called only on the fast path (:2571-2580). That is a scheduling difference, not a terminal.


Scenario: Every batch around the insertion.


How checked: Code reading. Host runs: one consumer call per returned completion, before and after insertion, on both paths (consumer stubbed).


### Other shared terminal checks a hot-plug would trip only if the game changed SDK state (possible-cause)

`src/loader/vmu_native_passive.c:2185`

Shared with the installed reader. controller_layout_valid (:2159-2199) needs: the main-unit RX table entries unchanged; the input arrays unchanged; the TMU1/TMU2 callback cells 0 or inside the executable; the gun flag 0. transfer_frame_valid/transfer_sdk_context_valid (:2042-2107) need IMASK 6 or 15 (non-early families), r12=1, r14 = manager cell, the lock byte 0x80 and fixed manager fields. live_check (vmu_native_live.c:54-108) needs all 48 RX table entries unchanged. A failure gives 0x47 (fast) or 5/0x40/0x42/0x43 (full). Nothing suggests the SDK changes these on an attach. The same game code ran with a VMU from boot.


Scenario: Only if the game registered a timer callback outside its image, or called the maple server from another IRQ level, when it saw the VMU.


How checked: Code reading only. No original Tetsuman executable was available, so its maple driver family, layout and attach code were not inspected.


### Installed reader with Virtual VMU On: a physical VMU in A2 is terminal by design (note)

`src/loader/vmu_native_passive.c:2333`

This is not the owner's setting. With NORMAL diagnostics, controller_complete fails with CONTROLLER_FAIL(10), witness 4000a, when the parent reply shows a device in the virtual slot A2. physical_response_valid (:1973-2020, fail 0x44) also validates every physical reply in the full path; for example a main unit with no reply fails at :1977. Neither is compiled into the Toy module's live path, since reader_only() is always true there.


Scenario: Virtual VMU On, VMU pushed into A2 during play.


How checked: Code reading; tests/test_vmu_native_controller.c:435/462 asserts 0x4000a.


### What "KUI crash" looks like on each path (note)

`src/loader/vmu_native_passive.c:1435`

(1) Any worker fail() other than 0x4f in the Toy module goes to report(). report() first calls kui_toy_cdda_output_terminal(), which quiets the two CD channels only if 768 bytes of stack remain; that room was not measured at the fail() depth. It then restores K-UI's video mode, fills the screen with 0x0864 and prints HYBRID / BUILD 43d9c8be4c02 / NATIVE. Then come the row FAULT CODE AT VALUE EXPECT RESULT (:1525), FRAME PR SR COPY PR SR, PHOTO / POWER OFF and IMAGE/JOURNAL ONLY, and it spins forever (:1613). Only 0x4f saves the report (:1466). For finding 1 the row would read 00000047, A's RX address, FFFFFFFF or the bad reply, and 0004xx09 or 0004xx06. (2) A game exit or a re-run of its heap initializer is hooked to the low return hook (vmu_maple_observe_boot.S:186). That enters the worker terminal (vmu_maple_observe_resident.c:220-229), which shows the same page with 00000100 (:1666). (3) The module returns to K-UI only through the boot-ROM jump on START from the saved 0x4f report (:1399-1416). The K-UI menu reappearing by itself is not a worker terminal. (4) A frozen picture with no page means a hang or exception outside these paths. The General build installs no worker fault vector (vmu_native_fault_capture.c:7-16). If the output was keyed and then no longer fed, the two channels would keep looping their last ring of about 277 ms.


Scenario: Which of these the owner saw is unknown. A photo, or whether the music stopped or looped, would identify the path.


How checked: Code reading (report, fail, the low return hook chain, retail_display_restore at retail_display.c:253-299). The worker's retail_display.o flags were checked by dry run: READER_DIAGNOSTIC and COOP_PUMP set, no KUI_RETAIL_ASYNC.


### Console evidence on file and limits of the host model (note)

`docs/evidence/cdda-background-test-90/console-2026-11-28/listing.txt`

Console evidence: slot 003 has only a launch record (Tetsuman, build 43d9c8be4c02, no report). That rules out only the deliberate 0x4f report; it fits a worker terminal page, a hang, a reboot or a power-off. Slot 004, with the VMU in from boot, played 93 s and saved. The uploaded STREAM.TXT is byte-identical to the committed evidence (SHA-256 d5e370b1...3683; committed in 8a364d4e, evidence files only). Limits of the host model: the repo fixture's driver family 1; an EXPLICIT48 layout with RX for main, A1 and A2 on each port; TICK-off isolation rather than the delivered PREFETCH/STREAM_GUARD; a stubbed consumer. What a real controller replies while a VMU is inserted was not observed.


Scenario: Confirming evidence: a photo of the crash screen; the same insertion with the installed New reader (Virtual VMU Off) to see whether this is shared reader behaviour; optionally with Background loading Off to see whether the game itself tolerates it.


How checked: Read listing.txt and reports.txt; compared sha256sum of the upload and the evidence copy; git diff --stat efc33acd 8a364d4e.


### What the sceptics said


#### Fast controller completion: a missing or garbled port-A reply is terminal fail(0x47)


**Verdict: not refuted.** I could not refute it. The path is real and it is in the delivered module. A VMU hot-plug can reach it through a controller-only poll that gets no reply from port A, and KOS's maple driver comment says plugging in a VMU causes exactly that. The code is the installed reader's shared worker code, not code added for the Toy test. The Toy module only exposes it because it forces reader_only(), which is the same mode the installed GUI picks for Virtual VMU Off. It is still unproven on the console: nobody has photographed the fault row. I also did not check Tetsuman's actual poll shape or IRQ level against its original executable, which is not available to me.

<details><summary>Evidence</summary>

Source state: HEAD is 8a364d4e. It is one commit after efc33acd and adds only four files under docs/evidence/cdda-background-test-90/console-2026-11-28, so the worker source is the same as at efc33acd.

1. The path is compiled into Test 90's module (code reading plus a preprocessor run).
- I dry-ran Test 89's recipe with Test 90's label (make -n, BUILD=build/review6/dry90; nothing was built). The vmu_native_passive.c line carries KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION=1, SPLIT_CONTROLLER_GENERAL=1, VMU_NATIVE_PERSISTENT_PROBE=1 and TOY_SUITE_MODE=66. KUI_NATIVE_VMU_ONLY_FULL_SUBMIT is not set. Flags: /home/user/K-UI-NeXT/build/review6/my-t90-passive-flags.txt.
- I preprocessed the source with sh-elf-gcc -E using exactly that command line, into /home/user/K-UI-NeXT/build/review6/mine/passive-t90.i. In that output:
  - reader_only() is 'return 1'.
  - The split submit calls 'if(!split_controller_capture(f)) kui_vmu_native_passive_submit(f)'. vmu_native_passive_hooks.S:179 makes kui_vmu_native_passive_split_submit the submit hook.
  - controller_complete keeps the three checks, each ending in fail(0x47): 'else if(!port) ... failure_witness(0x40000|(i<<8)|9 ...);fail(0x47u)', the 0xffe0ffff header check (reason 6) and the function-word check (reason 8).
- The cited lines are right: passive.c:2328 is reason 9, 2316-2317 reason 6, 2320-2326 reason 8. The FC/FD/FE exception is at :2308, not :2310, and needs port != 0. The capture is at split_controller.inc:51-121.
- split_controller_capture (:104) accepts a zero-word INFO/ALLINFO on any port including A. So both batch shapes are captured: 'A GETCOND + B-D INFO' and 'A DEVINFO + B-D INFO'.

2. Same input, opposite outcomes on the two paths (host run).
- I wrote my own harness, /home/user/K-UI-NeXT/build/review6/mine/hot_min.c, on the repository's split-controller fixture. It is built with the card-alone command of toy-survey-mixed-pad-host-test, which I took from make -n. It runs reader-only with the drive playing. Results are in /home/user/K-UI-NeXT/build/review6/mine/hot_min.log:
  - Controller-only batch, A replies 03200008: returned.
  - Controller-only batch, A replies 03210008 (VMU now seen in A1): returned.
  - Controller-only batch, A replies FFFFFFFF: TERMINAL fail(0x47), witness 00040009, value ffffffff.
  - Controller-only batch, A replies with 2 words (02200008): fail(0x47), witness 00040006.
  - Controller-only batch with A DEVINFO, A replies FFFFFFFF: fail(0x47), witness 00040009.
  - Mixed batch, A replies FFFFFFFF or 02200008: returned, one heartbeat.
- The repository's own tests assert both behaviours. tests/test_vmu_native_controller.c case 6 expects 0x40009. tests/test_toy_survey_mixed_pad.c:223-225 expects mixed_poll(UINT32_MAX,...) and mixed_poll(0x02200008,...) to return.

3. A hot-plug can produce the missing reply (external documentation, not a console test).
- .deps/kos kernel/arch/dreamcast/hardware/maple/maple_irq.c:131-137 says: "A vmu being plugged in, or a puru doing certain sorts of rumbles cause the controller they're in to be unresponsive for a little bit". KOS tolerates up to MAPLE_DEV_VALID_TIMEOUT = 30 missed probes (dc/maple.h:278) before treating the device as gone.
- While A is silent, the SDK has no sub-unit bit to act on, so its batch stays controller-only and is captured. That holds whether it sends GETCOND or re-queries A with DEVINFO. Port A's FFFFFFFF then hits reason 9, so one missed reply is enough.
- With the VMU already in place before launch there is no such transient, and A1 traffic goes through the tolerant mixed path. That matches the owner's report that the game ran.

4. Whose code it is.
- I dry-ran the installed New reader's recipe (make -f Makefile.vmu-native-background-compact BUILD_ID=f8807cb16561), preprocessed it the same way, and diffed against Test 90 (/home/user/K-UI-NeXT/build/review6/mine/inst-flags.txt, passive-inst.i). Apart from the build ID, the worker's flags differ only by TOY_* and TOY_MOVIE/PLAYBACK_CAPTURE.
- split_controller_capture and split_controller_prepare_complete preprocess byte-identical. In controller_complete, every response check is identical. The only differences are the held-gesture lines: reader_only() in the gesture condition, the HELD_REPORT/fail(0x4f) block, and toy_suite_finish_gesture.
- The installed GUI selects READER_ONLY when Virtual VMU is Off (src/apps/games_vmu_card.inc:154), and the stage maps that mode to DIAGNOSTICS_READER_ONLY (src/loader/vmu_native_passive_stage.inc:343).
- So this is shared installed-reader behaviour that the Toy module exercises, not a defect in toy_cdda_*.

5. Limits.
- There is no console witness. The prediction is that the terminal page's 'FAULT CODE AT VALUE EXPECT RESULT' row reads 47 / port A's RX address / FFFFFFFF / 0 / 00040009, or 40006 or 40008 for a garbled reply.
- Slot 003's '(no report saved)' fits any terminal code other than 0x4f, since only 0x4f takes the save path. It does not single out this cause.
- I did not check Tetsuman's real poll layout, or that its submit IRQ mask passes the capture's 6/15 test, against the original executable; it is not available to me.

</details>


#### Other shared terminal checks a hot-plug would trip only if the game changed SDK state


**Verdict: refuted.** The checks are real, they are in code shared with the installed reader, and the recipe runs them at every Maple boundary. But nothing shows a hot-plug changing any value they compare. The SDK's own response to an attach (setting the subunit bit, sending A1 DEVINFO, then card traffic) touches none of these fields. The same build passed all of these checks with the VMU in from boot. The IMASK branch cannot be reached through the SDK's wrapped entry points. That leaves the timer-callback branch, which needs a game action that happens only on an attach and has no evidence at all. The path is not shown to be real and reachable by a hot-plug, and the claim itself only says "only if the game changed state".

<details><summary>Evidence</summary>

Everything here is from reading code plus one host decode of the owner's report. I ran nothing on a console, and no Tetsuman executable was available.

1. Where the code is and who owns it. The checks are in src/loader/vmu_native_passive.c: transfer_frame_valid and transfer_sdk_context_valid at :2042-2107, controller_layout_valid at :2159-2199 (the timer check is at :2185), and the slow-path calls at :2484-2490 and :2611-2617. The live check is in src/core/vmu_native_live.c:54-108; the claim puts it under src/loader, which is wrong. Both files are shared: Makefile.vmu-native-passive builds them (NATIVE_SRC), and Makefile.vmu-native-toy-suite adds -DKUI_TOY_SUITE_MODE=66. In that mode reader_only() is forced true (:337-347). The installed New reader gets the same path under Virtual VMU Off (READER_ONLY). The Toy module's only additions here are its heartbeat calls, which run after validation. So these checks are the installed reader's code, not the test module's. Two small corrections: a fast-path failure in prepare gives 0x46 (:2250), not 0x47; 0x47 comes from completion (:2350).

2. What the checks read, and whether an attach writes it. They read:
- the RX pointer table at manager+0xfe8;
- the SDK initializer's input and index arrays (static values in the executable);
- the TMU1/TMU2 callback cells, found from the SDK's timer dispatcher (layout.c:102-146);
- the gun flag;
- manager fields 0xfc0, 0x10b0, 0x10b4, 0x10b8, 0x10c4 and 0x10f4;
- the lock byte.
The only original-backed SDK reading in the repo is docs/vmu-toy-completion-analysis.md, on Toy Commander, not Tetsuman. It finds:
- only the two initialization paths write the 0xfe8 tables, and response consumers only read them;
- 0xfc0 is the ready state, and 0x10b0, 0x10b4 and 0x10b8 are bank selectors that toggle with every transfer, whatever devices are attached;
- 0x10c4 is the endian mode;
- the gun flag is set only by a separate gun DMA producer;
- attach state lives in a separate subunit mask, which the consumer at 0x8c0bfebe updates and none of these checks reads.

3. Console evidence. I decoded the owner's uploaded STREAM.TXT with python3 -I tools/toy_cdda_report.py (output in /home/user/K-UI-NeXT/build/review6/upload-stream.txt). Slot 004 is Tetsuman T18701M on build 43d9c8be4c02 with the VMU inserted before the launch. Its report was saved after 23,273 counts of the driver's clock (93.1 s), 5 PLAY. With the VMU present from boot, the SDK's attach handling, the A1 frames and the game's card traffic all passed these same checks at every boundary. In the slow path, chain() at :1869 accepts any port/unit whose RX slot is non-zero. Slot 003 is a Tetsuman launch marked "(no report saved)", which fits the crash run but records no fault code.

4. The IMASK branch. f->sr is the SR captured at the patched site inside the server (vmu_native_passive_hooks.S:20-26). The discovery code requires the server's wrappers to mask SR (the gun witness, layout.c:147-170), and Toy Commander's completion wrapper installs IMASK15 before its gate. Early families are exempt from the IMASK test (:2064; live.c:63-65). So calling the server from another level through the SDK's own APIs does not show up here.

5. The timer branch. It would trip only if a game registered a TMU1/TMU2 callback outside its 382 KiB 1ST_READ image on a mid-run attach, but not when the VMU was present at boot. There is no evidence of that. It cannot be strictly excluded without the executable.

6. A more likely shared path, which I have not verified. controller_complete (:2295-2324) treats a port-A GETCOND reply of 0xFFFFFFFF (reason 9), or any code other than 08 (reason 6), as terminal 0x47. A controller that misses or garbles one reply while the VMU goes in would reach that path. The fault screen in report() (:1531-1532, "FAULT CODE AT VALUE EXPECT RESULT") would settle which check fired:
- RESULT 0x2xxxx means the transfer context;
- 0x40020-0x400026 means the pair or layout checks this claim names;
- 0x4iirr with rr below 0x20 means the response checks;
- error 5 or 0x42 with a small RESULT means the live check.

</details>


## 3. The VMU hot-plug crash, from the installed reader

This is a review from the installed reader's side and the project's side. I read code and docs and ran host models. Nothing here is console evidence, and nothing in the repository was edited (git status is clean). HEAD is 8a364d4e, one commit past efc33acd; that commit adds the owner's STREAM.TXT. The uploaded file is byte-identical to the committed copy (SHA-256 d5e370b1...3683). Slot 003, the hot-plug launch, holds a launch record and no report. Under the Toy build only the 0x4f gesture saves a report, so that fits any refusal other than the gesture, and it also fits a crash in the game itself.

(1) Docs: I found no earlier report or test of a VMU hot-plug, a controller re-enumeration or any device inserted during play, under any reader. Several test sheets told the owner not to do it, for example vmu-silver-observer-test.md:36, vmu-bounded-write-prototype.md:107 and release-v2.0-rc15-test-plan.md:31-33. The only related design statement covers Virtual VMU On, where a real device in the virtual slot stops the game (native-virtual-a1.md:44-51; passive.c:2332). So nothing was ever concluded about hot-plug. This is the first observation.

(2) With Virtual VMU Off, K-UI writes mode READER_ONLY (games_vmu_card.inc:154). The worker then runs reader_only() (passive.c:338-345). The Toy suite forces the same path, and its launch-time survey (the Toy stage's start-up check of the route) runs only in that mode (toy_survey_stage.inc:103). Every hook is still installed: the SDK's DMA-start site, the completion slot, the heap release and initializer hooks, the exits and the coherence word (passive.c:964-985).

Each DMA start goes one of two ways:
- **Fast path.** It takes a batch made only of port A's GETCOND plus main-unit DEVINFO/ALLINFO frames (at most 4, one per port, A present, each receive buffer the SDK's own slot), together with an exact context check of the Maple registers and the SDK manager (split_controller.inc:55-130).
- **Full path.** Any other batch is parsed by chain() (passive.c:1869-1940). Each frame's control word may carry only length, port and last bits. The header's word count must equal that length, the recipient port must match and the sender must be the host. The unit must be 0x20, 01, 02, 04, 08 or 10, the receive buffer must be that unit's nonzero SDK slot, unique, and clear of the lease. A batch may hold at most 32 frames and 4 KiB. All 48 receive-slot pointers and the manager state must match the copy taken at the first transfer (vmu_native_live.c:54-110).

On completion:
- **Reader-only full path.** Nothing in the replies is checked; each reply's first word is only read (passive.c:2611-2650).
- **Fast path.** Every reply is checked strictly (passive.c:2305-2328):
  - Port A must answer; no answer is reason 9.
  - The header must be the exact words, code, recipient and sender. Sub-unit bits are masked by 0xffe0ffff, so a VMU's bit in the sender is accepted. A wrong header is reason 6.
  - A GETCOND reply's function word must be exactly 01000000 (reason 8).
  - Only ports B to D may be silent or give a zero-word FC/FD/FE reply.

Any failure calls fail(0x47) and report(). That shows a terminal screen and then loops forever (passive.c:1525, 1613). Neither build compiles KUI_NATIVE_SESSION_CONTROLS, so a refusal never returns to K-UI. In the Toy build the music is cut first (passive.c:1439).

(3) I ran a scratch host model of the production split submit and completion code, built twice: once with the Test 90 Toy switches and once as the installed Background worker, both with Virtual VMU Off. These all completed in both builds: the sub-unit bit appearing in A's GETCOND reply (0x21, and 0x3F); A1 DEVINFO with A1 silent, AGAIN or answering; A1 GETMINFO, BLOCK_READ and a 50-word LCD write in mixed batches; and a mixed batch with A itself silent. So the bit change, the new unit's commands and their replies are not refused by this reader. Receive slots are fixed by the SDK's initializer at 1 KiB, which holds a 524-byte block-read reply; the firmware study is vmu-toy-completion-analysis.md:60-100.

What is refused, identically in both builds, is a controller-only batch in which port A's reply is anything but a 3-word GETCOND DATA reply:
- no reply: fail 47, result 00040009
- AGAIN, RESEND, UNKNOWN COMMAND or 0000FF00: fail 47, result 00040006
- a garbled function word: fail 47, result 00040008
- an A DEVINFO re-query with no answer: fail 47, result 00040009

The most likely path is a momentary loss of a correct port-A reply while the VMU goes in: the cable or controller is jostled, or the controller is busy or resetting. That leads to passive.c:2328 or 2317, then the CONTROLLER_FAIL macro at 2141-2142, then terminal. This check is the installed reader's own. The preprocessed passive.c (installed switches) of the installed candidate's source e79da8ce and of HEAD differ only in map capacity, exit families and an unused helper declaration. git diff shows no change to the split, shutdown, live or runtime sources. Whether real hardware produces such a reply during insertion is unverified: nothing in the repository records it.

The Toy additions to the Maple path are the mixed-batch pad sampling, the music heartbeats and the gesture. On the console they already ran with a VMU present from boot (slot 004). They are not modelled in my run.

(4) Yes, a console test can separate them, cheaply.
- **Main test.** Put the owner's own New reader back, then cold-boot. Check the Diagnostics line: aaaba0ea3640 or 53a33ec708ab. Run Tetsuman with Background loading On - New (X), CD music Off and Virtual VMU Off, and no VMU at launch. At the startup screen, insert a spare or backed-up VMU into the same controller slot as before. Photograph whatever appears. Repeat three times.
- **Control.** The same with Background loading Off. Per vmu-import-wizard-test.md that is the Standard reader with no VMU worker.
- **Optional.** One repeat with the Test 90 module, with a photo.

How to read the photo:
- The Test 90 screen shows "FAULT CODE AT VALUE EXPECT RESULT".
- The installed screen shows "VMU / A2", "SCI JOURNAL", PHASE 10, DETAIL 47 and "AT VALUE EXPECT CHECK LEASE".
- A result of 0004..09, 06 or 08 identifies the port-A reply check.
- A black or frozen picture without these rows is not this reader's refusal.

A crash under Background Off as well points to the game or the hardware. Because the cause may be a transient reply, a pass under the installed reader is weaker evidence than a failure.

This does not block the CD music work. The workaround is to insert the VMU before launch.


### No earlier hot-plug report or test, under any reader (note)

`docs/native-virtual-a1.md:44`

I found no record of a VMU inserted or removed during play, a controller re-enumeration or a device insertion mid-game in docs/ or docs/evidence. accepted-progress.md and shared-loader-vmu-regressions.md say nothing about it. The project's test sheets told the owner not to hot-plug: vmu-silver-observer-test.md:36 (do not insert a VMU), vmu-bounded-write-prototype.md:107, and release-v2.0-rc15-test-plan.md:31-33 (do not unplug a VMU). K-UI's own VMU tools stop on a device change without retrying (vmu-read-probe-test.md:38-40, black-vmu-import-test.md:26). The only design statement on the subject covers Virtual VMU On: a real device in the virtual slot stops the game (native-virtual-a1.md:44-51). So nothing was ever concluded; the owner's report is the first observation.


How checked: grep over docs/*.md and docs/evidence for hot-plug, hotplug, unplug, insert, re-enumerate, subunit and device change, then read each hit in context.


### Virtual VMU Off is reader-only mode; every Maple hook stays installed (note)

`src/loader/vmu_native_passive.c:964`

Virtual VMU Off makes K-UI write mode READER_ONLY into the module (games_vmu_card.inc:154). The stage passes it to the worker as diagnostics READER_ONLY (vmu_native_passive_stage.inc:343), and the worker's reader_only() becomes true (passive.c:338-345). The Toy suite forces reader_only() true at compile time, and its launch-time survey runs only in READER_ONLY mode (toy_survey_stage.inc:103). Whatever the setting, the stage and worker install and witness the same hooks: the SDK's DMA-start site to the submit hook, the completion slot to the complete hook, the heap release and initializer entries, the initializer slot, the exit entries and the SDK coherence word. Reader-only mode only skips building and publishing a virtual card.


How checked: Read the code. I compared passive.c compile flags from the Test 90 build log (build/m90.log) with a make -n dry run of Makefile.vmu-native-background-compact: same base flags, Toy flags only in Test 90, and no KUI_NATIVE_SESSION_CONTROLS in either.


### Per-transfer checks on the full path (note)

`src/loader/vmu_native_passive.c:1898`

At each submit, chain() parses the whole batch. Each frame's control word may set only length, port and last bits (mask 0x800300ff). The header's word count must equal that length, the recipient port must match the frame's port and the sender must be exactly the host (port*64). The unit must be one of 20, 01, 02, 04, 08 or 10. The receive buffer must be that bank, port and unit's nonzero SDK slot, unique within the batch and clear of the lease. A batch may hold at most 32 frames and 1,024 words. Before that, live_check requires all 48 receive-slot pointers, the input literals, the gun flag, the timer callbacks, the manager fields, the lock byte and the Maple registers to equal their first-proof values. A failure is fail(5), fail(6) or fail(0x40). At completion in reader-only mode, chain(compare) and the context guards must hold (0x42, 0x43); after that each reply's first word is only read, never checked.


How checked: Read chain() (passive.c:1869-1940), live_check (src/core/vmu_native_live.c:54-110), the submit path (passive.c:2440-2490) and the reader-only completion (passive.c:2611-2650).


### Fast path: port A must give a 3-word GETCOND DATA reply, or the reader stops (fail 0x47) (likely-cause)

`src/loader/vmu_native_passive.c:2328`

Controller-only batches (port A's GETCOND plus main-unit DEVINFO/ALLINFO frames) are captured at submit (split_controller.inc:55-130) and checked strictly in controller_complete. Port A must answer; no answer (FFFFFFFF) is reason 9 (passive.c:2328). The reply header must be (words<<24) plus sender port|0x20 plus recipient port plus code, with 8/3 for GETCOND, 5/28 for DEVINFO and 6/48 for ALLINFO. The mask 0xffe0ffff ignores sub-unit bits; anything else is reason 6 (passive.c:2315-2317). The function word must be exactly 01000000 for GETCOND, and must include the controller bit for A's DEVINFO (reason 8, line 2326). Only ports B to D may be silent or give a zero-word FC/FD/FE reply (line 2308). Every CONTROLLER_FAIL calls fail(0x47) (line 2142). That leads to report(): a terminal screen and an endless loop (line 1613), no return to K-UI and no STREAM.TXT report. The most likely failure path for a VMU pushed into the controller mid-game is a momentary missing or busy reply from port A during insertion. This is a hypothesis: nothing in the repository records how a real controller answers while a VMU is being inserted.


Scenario: A VMU is pushed into controller A's slot at Tetsuman's startup screen, and one GETCOND batch completes with no reply (or AGAIN) from the controller. The reader then stops on its fault screen with DETAIL or FAULT CODE 47 and CHECK or RESULT 0004xx09 or 0004xx06.


How checked: Read the code. I built a scratch host model, build/review6/hotplug.c, that runs the production split submit and completion over the persistent fixture with diagnostics READER_ONLY. In a controller-only batch, port A replying FFFFFFFF gives fail 0x47 with result 00040009. FC, FE, FD or 0000FF00 give 00040006. Function 0 gives 00040008. An A DEVINFO re-query with no answer gives 00040009. Logs: build/review6/hotplug-toy.log and build/review6/hotplug-installed.log.


### The suspected check is the installed reader's own, unchanged since the installed candidate (shared-with-installed-reader)

`src/loader/vmu_native_split_controller.inc:104`

The fast-path checks are compiled the same way in the installed Background worker and in Test 90's worker. git diff e79da8ce..HEAD (e79da8ce is the installed candidate f8807cb16561's recorded source) is empty for vmu_native_split_controller.inc, vmu_native_controller_shutdown.inc, vmu_native_live.c and vmu_native_runtime.c. For passive.c, preprocessed with the installed recipe's flags at both commits, the only differences are the 160-slot map arithmetic and assertions, the exit-family list and an unused deferred-Maple-startup declaration; none of it is Maple completion code. The host model gives identical outcomes in every scenario for the Toy build and the installed build.


How checked: git diff --stat; git archive e79da8ce into build/review6/e79, then cc -E -P with the dry-run installed flags on both trees and a diff (build/review6/passive-installed.diff). Both hotplug model binaries were run and their outputs diffed (identical).


### In the model, the VMU's own traffic is not refused (ruled-out)

`src/loader/vmu_native_passive.c:2611`

In both builds, with Virtual VMU Off, these all completed: port A's GETCOND reply with sender 0x21 (and 0x3F); port A's GETCOND plus A1 DEVINFO with A1 silent, AGAIN or answering (28 words, 0E000000); A1 GET_MEMORY_INFO; A1 BLOCK_READ (130-word reply); a 50-word LCD BLOCK_WRITE; and a mixed batch in which A itself is silent. Receive buffers do not grow: the firmware study finds the SDK's 48 receive slots (1 KiB each) written only by its two initializers (vmu-toy-completion-analysis.md:60-100), and live_check would refuse any change. So the sub-unit bit, enumeration of the new unit and its replies are ruled out as refusal causes, in the model and on the fixture's layout. Tetsuman's actual frames and SDK layout were not available to run.


How checked: Host model (build/review6/hotplug.c), scenario 1, in both builds. The existing host tests also pass: toy-survey-mixed-pad-host-test with Test 90's recipe (three variants) and split-controller-general-host-tests (976,036 checks).


### What the Toy module adds to the Maple path (test-module-only)

`src/loader/vmu_native_passive.c:2618`

Toy-only parts of the Maple path: reader_only() forced (line 339); mixed-batch sampling of port A's pad with a heartbeat behind it (lines 2618-2650); toy_suite_finish_gesture; the music heartbeats after controller_complete (lines 2580-2593); and the music output stopped in report() (line 1439). The 284 KiB lease (0x47000) is the same size in both builds. With a VMU present from boot, these ran on the console in slot 004 (4,323 heartbeats, report saved), so nothing in them is specific to hot-plug in the code. The heartbeat and output bodies are not exercised in my host model: the Toy variant was built without them, and the existing tests stub the consumer.


How checked: Read the code and the compile flags. Console: Test 90 reports.txt slot 004.


### Alternative: the game itself fails on hot-plug (possible-cause)

`src/loader/vmu_native_fault_capture.c:7`

Not ruled out: Tetsuman's own hot-plug handling, or a pool allocation made smaller by the Background lease (the same size in both modules), could crash the game with no reader screen. General builds elide the worker's fault capture (vmu_native_fault_capture.c:7-16), so a game exception would show no K-UI text. Only the screen's appearance and a Background loading Off control (no VMU worker, per vmu-import-wizard-test.md:8-10) separate this from the reader's refusal.


How checked: Read the code and docs. No game executable was available or run.


### Slot 003 is consistent with a stop at the reader, or with a game crash (note)

`docs/evidence/cdda-background-test-90/console-2026-11-28/listing.txt:5`

The uploaded STREAM.TXT is byte-identical to the committed copy (SHA-256 d5e370b15039...3683). Slot 003 (the hot-plug launch, build 43d9c8be4c02) holds the stage's launch record and no report. report() saves only on the 0x4f gesture (passive.c:1466-1476), so a 0x47 refusal leaves exactly this. A game crash would leave the same, so the file cannot tell them apart.


How checked: sha256sum of both files; tools/toy_survey.py --help for the slot states; reading report().


### Console test that separates the cases, and what to ask the owner (note)

`src/loader/vmu_native_passive.c:1525`

The installed reader shares the suspected check, so an installed-reader run says whether it is the reader's own. Ask the owner to:
1. Put back their own retail-native-dual.kui (the one kept on the computer) and cold boot the K-UI CD.
2. Confirm the first line of Diagnostics reads aaaba0ea3640 or 53a33ec708ab.
3. Launch Tetsuman with Background loading On - New (X), CD music Off and Virtual VMU Off, with no VMU in the controller.
4. At the startup screen, insert a spare or backed-up VMU into the same controller slot as before.
5. Photograph any text screen in full, or report a black or frozen picture and whether the sound stopped. Repeat three times, cold booting each time.
6. Control: the same with Background loading Off.
7. Optional: one repeat with the Test 90 module, with a photo.
How to read the results:
- Installed screen: VMU / A2, SCI JOURNAL, PHASE 10, DETAIL 47, AT VALUE EXPECT CHECK LEASE. Toy screen: FAULT CODE AT VALUE EXPECT RESULT.
- A result of 0004..09, 0004..06 or 0004..08 names the port-A reply check.
- A stop under the installed reader means the cause is the shared reader. Passes there with stops under Toy point to the Toy additions, or to chance, since the cause may be a transient reply.
- A crash with Background Off points to the game or the hardware.
This does not block the CD music work. Workaround: insert the VMU before launch.


How checked: Derived from the code paths above and the screen text in report() (passive.c:1524-1580); the reader-only mode labels come from vmu_native_passive_stage.inc:706.


### Virtual VMU On would refuse a VMU in the virtual slot by design (note)

`src/loader/vmu_native_passive.c:2332`

In normal mode (Virtual VMU On), the parent reply's occupied bit for the virtual slot (A2 by default) is refused by design: CONTROLLER_FAIL reason 10, line 2332. On the full path, physical_response_valid also requires exact sub-unit reply shapes (passive.c:1973-2022). Inserting a VMU into the virtual slot mid-game would therefore stop the game there too. This is a policy decision for the later VMU work, not part of this report.


How checked: Read the code. Not modelled in the host run.


### What the sceptics said


#### Fast path: port A must give a 3-word GETCOND DATA reply, or the reader stops (fail 0x47)


**Verdict: refuted.** The failure path in the code is real, but nothing shows a hot-plug can reach it. Its only trigger is a premise about the hardware: that a real controller drops or garbles its own GETCOND reply while a VMU is pushed in. Neither the repository, the console reports nor my one web search records that happening. Every predictable effect of an insertion completes in the code.

What holds, from reading the code:
- In a controller-only batch, port A replying FFFFFFFF is reason 9 (vmu_native_passive.c:2328). An FC/FD/FE reply or a bad header is reason 6 (2315-2317), and function 0 is reason 8 (2326).
- Every CONTROLLER_FAIL calls fail(0x47) (2142). report() then shows the fault row, saves no report and loops forever (1613).
- This path is reachable under Test 90's recipe. A dry run of the recipe shows vmu_native_passive.c compiled with SPLIT_CONTROLLER_ISOLATION/GENERAL/PREFETCH, TOY_SUITE_MODE=66 and MIXED_PAD. In a Toy build reader_only() always returns true. Virtual VMU Off maps to diagnostics READER_ONLY (vmu_native_passive_stage.inc:343).
- The check is shared production code, not Toy code: controller_complete and split_controller.inc are also in the installed New reader. Toy only fixes reader_only() to true and changes the fault screen.

Why the hot-plug trigger is not established:
- The VMU's sub-unit bits in A's reply are masked by 0xffe0ffff, and with reader_only on, reason 10 never fires.
- Any A1 frame stops the split capture and the prepare step (its header is not a main-unit header), so the batch takes the reader-only full path. That path only reads the replies and reaches no CONTROLLER_FAIL, even when A itself is silent.
- In the host model, every modelled insertion batch completed. Only replies made up to be abnormal went terminal.
- Console: Test 90 slot 004 shows this module playing Tetsuman with a real VMU, so mixed VMU traffic completes on hardware.
- Slot 003 ("launched, no report saved") fits any terminal fault, a hang, or the owner switching off. It says nothing about the fault code.

So I cannot rule the hypothesis out, but it is not shown. The deciding evidence is a photo of the crash screen. FAULT CODE 47 with RESULT 00040009, 00040006 or 00040008 would confirm it. Any other screen rules it out.

<details><summary>Evidence</summary>

Reading the code (HEAD 8a364d4e; src/ is unchanged since efc33acd):
- src/loader/vmu_native_passive.c:
  - 2142: CONTROLLER_FAIL calls fail(0x47).
  - 2308: the zero-word FC/FD/FE reply is allowed for ports B-D only.
  - 2315-2317: reason 6, header masked with 0xffe0ffff.
  - 2326: reason 8, the function word.
  - 2328: reason 9, port A FFFFFFFF.
  - 2332: reason 10, skipped when reader_only().
  - 337-345: reader_only() always returns true when KUI_TOY_SUITE_MODE is set.
  - 1522-1524 and 1613: for an error other than 0x4F, report() shows the FAULT CODE/AT/VALUE/EXPECT/RESULT row (RESULT is runtime_result = 0x40000|index<<8|reason, set by failure_witness at 530) and then loops forever.
  - 1029-1047 and 1475: only error 0x4F saves the report.
  - 2484-2491 and 2607-2652: the reader-only full submit and completion read the replies but never validate them (mixed pad: pad_sample only).
- src/loader/vmu_native_split_controller.inc:55-130 (capture) and 140-191: a frame is accepted only with a main-unit header (endpoint 0x20|port<<6) and one frame per port, so any A1 frame falls back to the full submit.
- src/core/vmu_native_live.c: the full path's checks cover the SDK state and the 48 RX slots, not reply contents.
- vmu_native_passive_stage.inc:343: Virtual VMU Off maps to diagnostics READER_ONLY.

Host runs:
- `make -n -B` of Test 90's recipe (docs/cdda-background-test-90.md, Rebuild) with BUILD=build/review6/refute47/t90. Output in build/review6/refute47/dry.txt. The compile line for vmu_native_passive.o has SPLIT_CONTROLLER_ISOLATION=1, GENERAL=1, PREFETCH=1, STREAM_GUARD=1, TOY_SUITE_MODE=66, TOY_SURVEY_MIXED_PAD=1, and no SESSION_CONTROLS.
- I rebuilt the other reviewer's model, build/review6/hotplug.c, into build/review6/refute47/bin, with link stubs in build/review6/refute47/hp_toy_wrap.c. I built a Toy variant and an installed-reader variant. Both runs (hp-toy.log, hp-installed.log) match build/review6/hotplug-toy.log and hotplug-installed.log line for line after the header.
  - Completed: A's sender 0x21 or 0x3F; A1 DEVINFO with no reply, FC, or an answer; A1 GETMINFO, BREAD and LCD write; a mixed batch with A silent; A DEVINFO answered.
  - Terminal 0x47 only on made-up A replies in a controller-only batch: FFFFFFFF gives 00040009; FC/FE/FD/0000FF00 give 00040006; function 0 gives 00040008.

Console evidence (owner, docs/evidence/cdda-background-test-90/console-2026-11-28; the uploaded STREAM.TXT has the same SHA-256 as the evidence copy, d5e370b1...3683):
- Slot 003 Tetsuman: launched, no report saved. It does not say which fault occurred.
- Slot 004 Tetsuman: report saved, with a VMU inserted before launch.

Searches:
- docs/ has no hot-plug or VMU-insertion console record, and no 0x47/00040009 record.
- One web search (dreamcast.wiki Maple bus, NetBSD maple(4), dreamcast-talk "Controller-VMU bus") found nothing on how a controller answers while a VMU is being inserted.

Nothing in the repository was edited.

</details>


#### Alternative: the game itself fails on hot-plug


**Verdict: refuted.** The alternative is not shown to be real. Nothing I read makes a game-side failure reachable from a hot-plug. Its one K-UI-specific ingredient, the Background lease taken from the game's heap, was identical in the launch with the VMU inserted beforehand, and that launch played and saved its report (slot 004). Its main premise, that fault capture is elided in General builds, is true but makes no difference here. In this Toy mode the capture would never be installed even outside General.

Two of its sub-claims do hold. A Tetsuman exception or allocation failure would show no K-UI text. The lease is carved from the heap tail. But no game executable was available, and there is no evidence that Tetsuman allocates memory when a VMU is detected.

The reader, by contrast, has a real terminal path that a hot-plug can reach. It is in the installed reader's shared code, not the Toy additions. It prints a full K-UI text screen and saves nothing, which matches "K-UI crashed" and slot 003's "launched, no report saved".

This is not an absolute disproof. If the owner saw the game's frozen picture with no K-UI text, the alternative comes back. A photo of the screen settles it, because a reader refusal is a full page of K-UI text and a game failure shows none.

<details><summary>Evidence</summary>

How checked: I read the code. I ran `make -n` (a dry run, nothing compiled) of the Test 89/90 recipe into /home/user/K-UI-NeXT/build/review6/t90; the output is in /home/user/K-UI-NeXT/build/review6/dryrun.txt. I ran sha256sum and sh-elf-nm on an existing build. Nothing was run on a console, and no game executable was available.

1. **The build is the delivered one.** /home/user/K-UI-NeXT/build/m90/retail-toy-test-90.kui has SHA-256 e33fec99…4760, the delivered module. Its native-worker.elf carries the absolute symbol `__kui_native_general_fault_capture_elided_worker`. The dry run shows `vmu_native_passive.c` compiled with SPLIT_CONTROLLER_GENERAL=1, SPLIT_CONTROLLER_ISOLATION=1, SDK_SCI_ROUTE=1, SDK_SCI_STRUCTURAL=1, PERSISTENT_PROBE=1, TOY_SUITE_MODE=66 and TOY_SURVEY_MIXED_PAD=1.

2. **The fault-capture premise does not decide anything here.**
   - In `vmu_native_passive.c` (around lines 1794-1799) the install call is compiled out under GENERAL.
   - Even outside General, it is enabled only for PROFILE diagnostics and never with SPLIT_CONTROLLER_ISOLATION.
   - Toy arm refuses any diagnostics other than READER_ONLY (around line 1712), and `reader_only()` is always true in Toy mode (line 337).
   - So no build of this mode would install the capture.

3. **The no-K-UI-text sub-claim is correct.** `retail_async.c:1223` says the SDK_SCI_STRUCTURAL profile never installs the raw-vector VBR, so no K-UI exception handler is in place. The malloc-failure hook in `vmu_native_evolution_fault_stage.inc` applies only to Evolution's exact image hash, not to Tetsuman. A Tetsuman exception or allocation failure would therefore go to the game's own handler with no K-UI text.

4. **The lease is real but the same in both launches.** In `vmu_native_stage_placement.c` the lease header sits at the heap arena's end minus (0x47000+32), so the game's heap is smaller by that amount. That is equally true of the pre-inserted launch that ran (slot 004). No mechanism ties an allocation to a hot-plug.

5. **The reader's own path is real and hot-plug-reachable.**
   - `report()` (around lines 1435-1610) shows "FAULT CODE AT VALUE EXPECT RESULT" and the phase/detail rows, then "PHOTO / POWER OFF", and loops forever.
   - It stops the CD output, and saves to SD only for error 0x4f.
   - The route a hot-plug can take is `controller_complete` (around lines 2290-2330), the fast path for controller-only batches.
   - A reply from the port A controller to its condition request that is a timeout (CONTROLLER_FAIL 9), any error or non-standard reply (6), or the wrong function (8) leads to fail(0x47).
   - A clean insertion passes: the sub-unit attach bits are masked by 0xffe0ffff, and the occupied-slot check (FAIL 10) is skipped in reader-only mode.
   - So only a reply disturbed at the moment of insertion trips it. Whether insertion actually disturbs that reply is unproven.
   - This code is the installed reader's shared code, not the Toy additions.

6. **Steady-state VMU traffic is already covered.**
   - With a VMU present, batches take the slow path: `chain()`, `live_boundary`, and in reader-only mode no validation of the replies (around lines 2611-2655).
   - The pre-inserted run exercised exactly this path and passed.
   - The Toy-only mixed-pad heartbeat also ran in that launch.

7. **Discriminating controls.** The screen alone separates the two causes. The Background Off control the claim cites comes from an older wizard-test README (`vmu-import-wizard-test.md:8-10`); I did not verify that it is the current routing.

</details>


## 4. AUDIO64 on the host (no second reader)

# AUDIO64 (roadmap step 4): what the 24 driver images show

**How I checked.** All of this was done on the host; there is no new console result.
- **[code]** I disassembled build 1.90b.1: its reset, FIQ handler, command dispatcher, idle loop and port poll. I also scanned all 24 images statically for chip-register literals, base-relative stores, header words and the addresses they name.
- **[model]** I ran each image on `tools/manatee_read.py`'s `Run`:
  - its start-up;
  - 3,000,000 idle-loop instructions;
  - 3,528 FIQs at the level its own SCILV writes give timer A;
  - one port-poll case with authored state.
  No game command or INIT packet was sent.
- **[console]** Console facts are quoted from existing reports only.

Scripts and logs are in `/home/user/K-UI-NeXT/build/review6/audio64/` (`audio64_read2.py`, `audio64_read2.log`). They hold addresses and values only. `build/review6` already held another process's files, so I used only the `audio64/` subfolder. Nothing in the repository was edited, staged or committed.

## Inventory

All 24 files are in the drivers folder, and each SHA-256 recomputes to the name. The image offset is 0 for every file except ARMCOM, which is at 12 (Windows CE discs).

| Build | SHA-256 | Games corpus/worker | E0/E8 | SCIEB | Count 0x18C (hybrids 0x13418) |
|---|---|---|---|---|---|
| 1.80a.3 | 32d8c69ce13cc20daa25a396fc324b4d6468222ba5df8f9ca310e166e7b3b4dd | 2/0 | 1454/14DC | 48 | runs |
| 1.80b.1 | 51269efc2d6b3ad2dbb2734503ba271eeb10eb23e4fc740457ebfd3de17e9599 | 1/0 | 1454/14DC | 48 | runs |
| 1.80b.2 | 6596544102985d53994fa1c86c4d2cbf92b2ca07d0c56401dca39410e36d1df4 | 13/4 | 1454/14DC | 48 | runs |
| 1.80c.1 | cd0dc73499310b8906be0589261dad4ed320b3cbef4dfc5db20503e6429bda0d | 1/0 | 1454/14DC | 48 | runs |
| 1.80c.2 | 2c19fe6f8e2d11cd5e2c4561529e5af0e04e67ab0fa0d43811a9277d1b7f7f4d | 6/1 | 1468/14F0 | 40 | runs |
| 1.80d.2 | 477ede3766c27fa58e4c14d5218c583b7806a29c328a6e0d4965293375b704e5 | 7/7 | 1468/14F0 | 40 | runs |
| 1.80e.1 | 5ea0bf6de4b765925b0f97e86149d547c95e6ac5e9fae0f8d12439ec75be197e | 7/0 | 1468/14F0 | 40 | runs |
| 1.80g.3 | 91979d045fb7e164ee4a993e143b54d8a70522c41a315fa468717a255d5a53f5 | 21/7 | 1468/1530 | 0 | still |
| 1.90b.1 | af8f90440edceacf33a90d094c9b570d8d40c2774a5f6067953277859a6ba413 | 37/4 | 1468/1530 | 0 | still |
| 1.90c.3 | 4d91176e7bca434f351e2ce617696e7249c4c0dc45d67b45f657d7f60aae3709 | 1/0 | 1468/1530 | 0 | still |
| 1.90d.2 | 066e9c4ef8cbcf08c519dad117cd8960d27306242fe1e27fe338c7046b6e0af1 | 7/0 | 9A8/A30 | 0 | still |
| 1.90d.3 | 6e1b2d601630ad38eb5c4da53d8fcc674edda4cf2a94bc20ab72fe7167ec4997 | 1/0 | 9A8/A30 | 0 | still |
| 1.90e.1 | e784603c9656d190f07440f7b1f0b918a42a89b82ea28eac276dab93281a5202 | 2/0 | 9A8/A30 | 0 | still |
| 1.90e.3 | fe0fe456a1bf698ed86bb07ae670da4c668e7f9444915510a7619b9cfd2f425d | 14/0 | AAC/B34 | 0 | still |
| 1.90f.1 | c1100593c84ea6a0b16dd7553bb8b82f7aa2c6b897251efc8c78bd9740427717 | 4/1 | AAC/B34 | 0 | still |
| 1.90f.2 | 9fcdbb82d761157f917a3a0568d2ce5efb185c12a1f5005c11a16c204dc7f947 | 50/2 | AAC/B34 | 0 | still |
| 1.90g.1 | 45906bf0bdd150368bfcb9b2c6ae261af5ad54e406e97599088e2bde427c3f03 | 3/0 | AAC/B34 | 0 | still |
| 1.90h.2 | 5f99adacb1af9c0648d9b64fdf48a4a6dc17d566bbafa105577da48ce891cb51 | 11/3 | BAC/C34 | 0 | still |
| ARMCOM 1.69 | 5f8e777ef5072aa932f317575ed5e0cb812c7c31ef39210f2f50395f30839cc2 | 2/1 | 3EFC/3F38 | 48 | +880 |
| hybrid 1.90e.3 | 45182de7385686ab8f25ae131e38df11d571636a4298e396d2c6f5706c3f6753 | 1/0 | 3FCC/4028 | 40 | +882 |
| hybrid 1.90f.1 | 1063ed11b9ae1155b51da7432d1f016b0affa598f21fc74f23c057f1fb4c127d | 4/0 | 3FCC/4028 | 40 | +882 |
| hybrid 1.90f.2 | e31f3e2f3cadfe21dc4d7008c662f7ba4f91017071b6141e83ed109e8641998d | 5/1 | 3FCC/4028 | 40 | +882 |
| hybrid 1.90g.1 | 10c1e706b17bab582545702e88d06695d4b01d5076cd2cffdb6e49c97346437b | 3/0 | 3FCC/4028 | 40 | +882 |
| hybrid 1.90h.2 | 9e6739ad6f15559e46d56605e88b63d244f309ff325bea986249c92c71d46d91 | 1/0 | 40D0/412C | 40 | +882 |

How to read the columns:
- **Corpus** is the file's `games` count in `sound-files.json`.
- **Worker** counts the `games.json` entries in `gates.json` class `vmu_and_new` that carry the build. There are 26 such entries, and some carry two builds.
- **E0/E8** are the header words that point to the playing bytes and the cursors.
- **SCIEB** is the interrupt enable as the start-up leaves it: 40 is timer A, 08 is MIDI in.
- **Count** is what happened to the count word over 3,528 FIQs on the model.

**What the repository already had.**
- **Test 84's survey:** families 5 and 6 by version minor 50/5A, and the playing bytes of 62/63 at header word E0, proved by the base word 00800000 or 00801800. Its WIN row is the window 0x1F4000–0x1FFFFF.
- **`cd-audio-corpus.md`:** the game picks its own ports; a group stop rewrites register 0 of all 64 channels; the per-port poll owns the monitor select.
- **The two adapters:** their profiles are in `include/kui/cdda_audio64_profile.h`. They are console-proven: the driver plays the ring through its own packets, and the adapter reads the driver's cursor words back.
- **Omikron:** it ships 1.90b.1 and makes no CD call.
- **The roadmap's "0xD000 to 0xFFFF, 12 KiB, read in three builds":** no recorded reading lies behind it. It came in with commit `3ed0ac4a` without evidence.

## What the model shows

**The 18 standalone builds:**
- **Start-up needs cleared memory.** It reaches the idle loop (SVC mode, FIQ open, polling the notify byte 0xB400) only when sound memory is zeroed. With the model's A5 fill, every start-up faults on a pointer at 0xC200 that it reads before writing. It also reads 0xB014, 0xB400, 0xBF00–0xBF94 and 0xC280–0xC288 before writing them. What the game's SDK leaves at those addresses is not seen.
- **What start-up writes to the chip:**
  - the CD mixers' level 0 (pans F/1F from 1.90e.3 on);
  - every channel's DSP send (offset 0x20), with no key-off;
  - SCILV 18/50/08, which puts timer A at level 2;
  - timer A = D4, i.e. one overflow per 44 frames;
  - the DSP ring, 0x6020 (128 KiB at 0x10000);
  - the ports' base word, which is 0 in the image. So the base Test 84 had to author is in fact written by the driver's own start-up.
- **What it never writes:** timer B, timer C, or the monitor select (0x280C).
- **SCIEB:** each image writes it at exactly one place, with the value in the table. No base-relative store reaches SCIEB or any timer.
- **The FIQ handler:** it adds 1 to word 0x18C on every FIQ, and at level 2 it reloads D4 and clears the interrupt. Over 3,528 FIQs, 0x18C grew by 3,528. Nothing else changed except its stack word, and it wrote no channel or monitor register.
- **So AUDIO64 does keep a count.**
  - In the 7 builds up to 1.80e.1, 0x18C should advance once per 44 frames (1,002.3 a second), if nothing else interrupts.
  - In the 11 later builds it stands still unless the game's SH-4 code enables an interrupt.
  - The docs' "keeps no count" (`cdda-background-test-89.md:37`, `cdda-background-test-90.md:39`) holds, on the model, only for those 11.
- **The monitor (MSLC) is the driver's.** In the authored poll case, I set port 62's playing byte to FF, keyed channel 62 as looping, and kept the position register (CA) moving.
  - The driver wrote MSLC 2,562 times in 3,000,000 instructions.
  - It published CA at header word E8 + 4×62.
  - With the channel set to one-shot and CA still, it cleared register 0 and the playing byte.
  - So the driver writes the monitor select whenever any port plays.
- **Memory:**
  - Start-up writes nothing above 0xC28F, and the idle loop and FIQs touch only 0xB400.
  - The highest area the code names is the command history at 0xC800 (mask 7FF).
  - Inside 0xD000–0xFFFF the images name only masks and two header words of the built-in DSP bank. I read their use in 1.90b.1; all 18 carry the same set, and the builds up to 1.90b.1 also carry a data word F0FF.
  - Below 0xB000 sit the stack and 45–49 named addresses, so that gap is not spare.
  - **Result: 0xD000–0xFFFF, 12 KiB, is unused in every standalone build.**

**The 6 hybrids** follow a MANATEE 1 layout:
- Start-up clears 0xB000–0x17FFF.
- The count is at 0x13418, one per four FIQs (1.69 leaves every 441st FIQ out).
- Their timer interrupt drives the monitor select through slots 0–47.
- The DSP ring is at 0x18000 and the command history at 0x14800.
- 0x15000–0x17FFF is unnamed and untouched after start-up.
- Their DA ports are channels 48–63.

## What an AUDIO64 sound output would need

1. **Ring at 0xD000–0xFFFF.**
   - Size: two 6 KiB ADPCM planes of 12,224 frames each, the same depth KOF plays from under MANATEE 1.
   - Placement: it can be derived from the driver's header (word D4 + 2 KiB, up to the DSP ring base), with no per-build constant.
   - Host next: run the output over each image's start-up memory, as `test_toy_cdda_output_drivers.py` does for MANATEE.
   - Console: whether the game or its SDK writes there during play, caught by guard words.
2. **Channels 62/63**, used only when their playing bytes are 0. The output must notice a group stop and key them again. This is per game and console only. Toy Commander had both free in 196 surveys; MDK2 hands out every channel and keeps its adapter.
3. **Clock, in order of preference:**
   - **TMU0 corrected by the measured ratio.**
     - Measurements: −2,483 ±5 ppm over 1,595 s in Test 87. The other runs of Tests 86–90 (39–134 s) gave −2,381 to −2,558, each within its own bound of that figure.
     - It serves every image and touches nothing of the driver's.
     - Console: the ratio on a second console. At 100 ppm off it drifts 265 frames a minute, against KOF's least lead of 2,668 frames.
   - **The driver's count at 0x18C, in the 7 early builds.** These cover 11 worker entries: Toy Commander, Fighting Force 2, Dreamon 4, Dreamcast Generator and NFL Blitz 2000. Console: does it move at one count per 44 frames against corrected TMU0, and does it stand still in a later build?
   - **The driver's own cursor for the output's ports.** This means setting the output's playing bytes as in the authored case. It is race-free and is the same word the adapters read, but it puts driver state where the game's commands may meet it. Console only.
   - **Ruled out:** the monitor, on the host (the driver owns it). Timers B and C, by Test 90: first reads of 00, no rate matching 44,100/2ⁿ, and Tetsuman's C never stepped.
4. **Proposed next build and rounds.**
   - **Build:** the output clocked by corrected TMU0, with 0x18C, SCIEB and the cursor words read alongside, read only.
   - **First round:** Toy Commander (1.80d.2), Shadowman or Toy Ranger (1.80g.3), and one game carrying both drivers to see which runs.
   - **Second round:** the driver's count as the clock, in the builds where it moves.

**Limits.** This is a model, not a console. No game command or SDK INIT ran, and the start-up depends on memory the host prepares.

## 5. How far CD music is from done

## CD music in regular games: how far from done (28 Nov 2026)

**How checked.** I read the roadmap, accepted-progress, cd-audio-corpus, the Test 88, 89 and 90 write-ups and gui-lines.json. On the host I checked two things. The uploaded STREAM.TXT is byte-identical to the committed `docs/evidence/cdda-background-test-90/console-2026-11-28/STREAM.TXT`. Running `tools/toy_cdda_report.py` on it reproduces `reports.txt` exactly (`/home/user/K-UI-NeXT/build/review6/t90-reports-rerun.txt`). I built nothing and ran nothing on a console. The Test 90 write-up has no Console result section yet; commit `8a364d4e` added only the owner's file. So the Test 90 reading below is mine, not the write-up's.

**Test 90** (`43d9c8be4c02`, the owner's runs of 28 Nov):
- **Timers:** timer C stepped 1,226 times a second in Mr. Driller, 400 in KOF, 895 in ChuChu Rocket and not at all in Tetsuman. Timer B varied the same way. None of these rates is 44,100/2^n, and the first words all read 0000 again. In the write-up's own outcome table, that is the row that says AUDIO64's clock is TMU0 corrected by the ratio.
- **The ratio:** TMU0 ran 2,463 to 2,519 parts per million slow, as in Tests 87 to 89. That is one console only.
- **Otherwise as in Test 89:**
  - No ring began again in Driller, KOF or Tetsuman. Tetsuman was now in gameplay, with a VMU inserted before launch.
  - ChuChu Rocket's ring ran dry once.
  - KOF's stream still breaks about ten times a second without running dry.

### (1) The seven steps
| Step | State | Evidence |
|---|---|---|
| 1 | Done | Test 87 `a54a75c8645b`, 27 Nov: ChuChu 26 min, KOF, POD |
| 2 | Partly done | Tests 89 `d4d5871818df` and 90, both 28 Nov. Still open: keeping a stream through a key-on (not built), why KOF loses bytes inside a run, the pans not yet judged by ear, and the hold not yet seen (no report has a play that ended). The roadmap's step-2 line still says "Not yet run", which is out of date |
| 3 | Partly done | Test 88 `9e105c4e8d25` (27 Nov) and Test 89: 5 of 27 builds played. Never run: MANATEE 1 before 1.01.37, NAMIHEI, 2.00.0b, 2.02.04, 2.02.05. Nasubi no Heya's slowness and Pro Yakyu's missing launch record are open |
| 4 AUDIO64 | Not started | Only its clock studied; 15 of 18 builds not yet read |
| 5 Installed reader | Not started | Worker room by test: 352 bytes, then 192, 256, now 64 (Test 90). The roadmap still says 352 |
| 6 Reach | Not started | No host study found in the docs |
| 7 | Not started | |

### (2) What "done" means
Done is step 5:
- the player inside the shipped Background module, beside the virtual VMU and read-ahead, under section 2's memory contract;
- the menu's CD music setting choosing it, with the reason shown where it can't;
- a Diagnostics line in place of STREAM.TXT;
- accepted after launch, music through loading, a save, a power cycle and the reload;
- a K-UI built under the gui-lines rule. The installed K-UI, `aaaba0ea3640`, has not yet appeared in any owner's log.

Everything so far is a test module. Tests 85 to 90 each replaced `retail-native-dual.kui`, with Virtual VMU off and the menu's CD music off. None is accepted. The installed reader plays no CD music in regular games. Only the Toy Commander and MDK2 adapters on the Standard reader do.

### (3) How many games
On the console, 6 games played music by their reports: POD, ChuChu, KOF, Mr. Driller, Tetsuman and Sega GT (only 5.6 s). They used 5 driver builds.

The corpus counts over the 426 games are host readings and upper bounds:

| When | Games |
|---|---:|
| Today | up to 56 of 82, plus 16 that carry both drivers where MANATEE is the one that runs. Bangai-O and Jet Coaster Dream 2 are known to be silent, and Quake III PAL restarts the console |
| After step 4 | up to 82; MDK2 keeps its adapter |
| After step 5 | the same, but in normal use with saves |
| After step 6 | up to 215 (142 MANATEE, 29 AUDIO64, 39 both, 5 AICADRV). Passing these checks is necessary, not sufficient |
| After step 7 | plus AICADRV (21) and Visual Concepts (3). The 211 games outside a music-only lease need section 3's shared reader work |

### (4) Console rounds left
Tests 85 to 90 took one console round each, six rounds in two days. But steps planned as one round still left loose ends.

The roadmap estimates two rounds for step 4 and two to three for step 5, plus a K-UI. For step 6 it plans a host study first and gives no estimate after that. My estimate:
- Step 2's loose ends: 0 to 1 rounds.
- Step 3's older families: probably only after step 6.
- Step 4: 2 to 3 rounds.
- Step 5: 3 to 4 rounds (room in the worker, VMU on, saves, the hot-plug).
- Step 6: several. Tests 84 to 87 took four builds to get from a silent drive to steady music.

So steps 4 and 5 together are about 5 to 8 rounds. Step 6 is the largest part left and is only outlined.

### (5) Owner's decisions
- **The order of steps 3 to 6:**
  - drivers first: more games, still as a test module;
  - the installed reader first: normal use with saves;
  - reach first: the most games, the longest way.
- ADPCM everywhere, or 16-bit samples where a game leaves room.
- Music prepared ahead on the PC or by K-UI (not proposed now).

The roadmap proposed: steps 1 and 2, then 3 with step 6's study beside it (the study decides how step 5 is built), then 5, then 4. What was done: step 3 before step 2 at the owner's word, then step 2, then Test 90. Step 6's study has not been done.

New decision: does Test 90 settle AUDIO64's clock, and does KOF's byte loss get its own round?

### (6) Where the VMU work meets this
At step 5, which is next in the proposed order, not after all the CD music work:
- The player's heartbeat runs from the worker's controller completion (`src/loader/vmu_native_passive.c`, about lines 2580 to 2655), on the VMU-off path every test ran.
- The worker has 64 bytes of room left.
- Step 5's acceptance includes a save, a power cycle and the reload.
- No test has run with Virtual VMU on.

**The hot-plug crash** (slot 003, launched with no report) is not diagnosed. From reading the code, that path checks each controller batch and stops in `fail()` when a check fails. Plugging in a VMU changes that traffic, so this is one place it could stop. It is a guess from the code, not evidence. A check that needs no build: repeat the hot-plug with the package's `IF-NEEDED/no-sound` module, and again with the installed New reader. The results would show whether the music, the test suite or the reader itself is the cause.

**Next, with no build needed:** write up Test 90, do step 6's host study and run the hot-plug check. Then step 5.
