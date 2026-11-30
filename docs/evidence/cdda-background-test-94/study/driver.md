# Test 94 study: what the AUDIO64 driver does when the game takes a channel and when its sound ends (host model, all 18 standalone builds)

**How I worked.** I ran the drivers and read them; I built nothing and changed no tracked file. I created no worktree: `t94study/wt` belongs to another step. All of it is on the host model, not a console.
- **Model:** `tools/manatee_read.py`'s `Run` class (lines 97-161), extended in my `scripts/aica.py` with a chip model. It keeps every register byte and, for each channel, whether its voice is keyed, its position (CA), its loop state and its release.
  - A write with bit 15 (KYONEX) applies all 64 key bits. Bit 15 reads back as 0, as MAME and flycast keep it; one variant reads it back as written.
  - The speed of the sound CPU is an assumption, 16, 64 or 256 instructions per sample. The console's figure is not known.
- **Images:** read in place, 1.80d.2 (477ede37…) first. The logs hold only addresses, values and counts. Disassembly went to the terminal only (1.80d.2, 1.80a.3, 1.80g.3, 1.90h.2).
- **Scripts:** `<scratchpad>/t94study/scripts/` (`exp_*.py`, `static_*.py`, `lits.py`).
- **Logs:** `play-oneshot.log`, `play-loop.log`, `end-all.log`, `stop-all.log`, `cmds-all.log`, `after-all.log`, `latency-all.log` and `retake-all.log`, in `<scratchpad>/t94study/`.

**Builds that differ** (static scan, confirmed by runs):

| Builds | E0 / E8 | Template / default template | Poll entry | End check tests the loop bit | Stop clears | Level command 0x96 writes | Extra commands that write a channel | Timer interrupt |
|---|---|---|---|---|---|---|---|---|
| 1.80a.3 | 1454/14DC | 1B24/1ADC | 49FC | **no** | key bit only | +0x24 (direct level) | none | yes |
| 1.80b.1, 1.80b.2 | 1454/14DC | 1B24/1ADC | 4A68 | **no** | key bit only | +0x24 | none | yes |
| 1.80c.1 | 1454/14DC | 1B24/1ADC | 4A94 | **no** | key bit only | +0x24 | none | yes |
| 1.80c.2 | 1468/14F0 | 1B38/1AF0 | 4AA8 | **no** | key bit only | +0x24 | none | yes |
| 1.80d.2, 1.80e.1 | 1468/14F0 | 1B38/1AF0 | 4AA8 | yes | key and loop bits | +0x24 | none | yes |
| 1.80g.3, 1.90b.1 | 1468/1530 | 1B78/1B30 | 4AF4 | yes | key and loop bits | +0x24 | none | no |
| 1.90c.3 | 1468/1530 | 1B78/1B30 | 4B14 | yes | key and loop bits | +0x28 (total level) | 0x95 also writes +0x24 | no |
| 1.90d.2 / 1.90d.3 | 9A8/A30 | 1078/1030 | 41E4 / 41E8 | yes | key and loop bits | +0x28 | 0x31 (+0x10/+0x14 envelope), 0x32 (+0x1C), 0xAE (+0x28..+0x44) | no |
| 1.90e.1 | 9A8/A30 | 1078/1030 | 4218 | yes | key and loop bits | +0x28 | as 1.90d.2 | no |
| 1.90e.3, 1.90f.1 | AAC/B34 | 117C/1134 | 4378 | yes | key and loop bits | +0x28 | as 1.90d.2 | no |
| 1.90f.2 / 1.90g.1 | AAC/B34 | 117C/1134 | 43BC / 43CC | yes | key and loop bits, and the port's watch bit | +0x28 | as 1.90d.2 | no |
| 1.90h.2 | BAC/C34 | 127C/1234 | 45EC | yes | key and loop bits, and the watch bit | +0x28 | as 1.90d.2 | no |

The play command 0x90 sets the loop end to the sample count minus 1 in every build but 1.90d.2, which sets it to the count itself.

## 1. How the game plays a sound on a port

**The queue (all 18 builds, `static_queue.py`).**
- **Where:** header word D0 points to the queue at 0xB200: 32 entries of 16 bytes. Header word C8 points to the notify word at 0xB400.
- **Main loop:** at 0x16C. If the notify byte is set, the command processor runs. It records each entry in the history at 0xC800, then dispatches codes 0x00-0x3F and 0x80-0xAF. After that the poll runs.
- **Clearing:** an entry's code byte and marker are cleared only after its handler returns.
- **Entry layout:**
  - byte 0: the code;
  - byte 1: a marker, 0xFF from the SDK, as the Toy adapter writes it (`src/loader/toy_pilot_worker.c:785-793`);
  - byte 2: the port, 0-63;
  - byte 3: a small value;
  - words at +4, +8 and +0xC.

**A sound is a set-up followed by a play.**
- **0x91** resets the port's template from the default. The template is 18 words, an image of registers +0x00..+0x44.
- **0x90** sets the sample:
  - word +4 is the sample address. Bits 22-16 are OR-ed into template word 0; the low 16 bits go to +0x04.
  - word +8 is the length in bytes. It sets the loop end (+0x0C): samples − 1 (samples in 1.90d.2), and the loop start is 0.
  - byte +0xC is the format, OR-ed into bits 8-7.
  - bytes +0xD/+0xE are the pitch, high and low (+0x18).
- **Live parameters,** written to the template and to the channel:
  - level 0x96 (byte 3): direct level in +0x24 bits 11-8 up to 1.90b.1; total level in +0x28 bits 15-8 from 1.90c.3;
  - pan 0x97: +0x24 bits 4-0;
  - send 0x95: +0x20;
  - pitch 0xAC (set) and 0x98 (relative): +0x18.
- **0x93 plays.** Word +8 bit 0 is the loop flag. Word +0xC, if non-zero, holds the loop points (start in the low half, end in the high half). Word +4 is not used.
- **Other plays:**
  - 0xAD is 0x93 with level, pan, send, a watch position, loop points and pitch in one packet.
  - 0x9C is a group play. Byte 2 bit 0 is the loop flag; the mask words are +4 for ports 63..32 from bit 31 and +8 for ports 31..0.

**What 0x93 writes, in this order** (identical in all 18 builds, `exp_play.py`; port 62 set up at 0x40000, 16-bit):
1. Playing byte E0+62 := 0xFF. This comes first.
2. Template word 0 := 0xC004, or 0xC204 for a loop. The default word 0 carries KYONEX and the key bit.
3. Register 0 := 0x8004 or 0x8204: KYONEX with the key bit clear, which is a key-off strobe.
4. Registers +0x04..+0x44 from the template. The default template has attack and release (RR) at their fastest (31).
5. Register 0 := 0xC004 or 0xC204: the key-on strobe.
6. The previous cursor E8+0x100+4×62 := 0xFFFFFFFF, and the cursor E8+4×62 := 0.

From the byte write to the key-on takes 56-60 instructions. The entry is cleared 16-20 instructions later.

**The monitor select (MSLC).** 0x93 does not write it. The poll writes it on every pass, for each port whose byte is exactly 0xFF, from port 0 up:
- MSLC := (MSLC & 0xC0FF) | port << 8;
- a delay loop, then a read of CA (0x2814);
- previous cursor := cursor; cursor := CA if it moved.

With only 62 playing, MSLC stays at 0x3E00. The literal 0x80280C appears at one site per build. No build reads 0x2810 (`exp_reads.py`).

## 2. A one-shot reaches its end (every build, `exp_end.py`, `end-all.log`)

**How the poll notices.** The CA it reads equals the cursor it stored at its previous visit to the port.
- In 13 builds it also requires the loop bit (LPCTL) of the chip's register 0 to be clear.
- 1.80a.3, 1.80b.1, 1.80b.2, 1.80c.1 and 1.80c.2 make no loop test.
- It reads no envelope and no loop flag, and the timer interrupt plays no part.

**What it writes.**
- Register 0 := (register 0 as read back) & 0x87FF. This clears the key bit and bits 13-11 and gives no strobe: the result is 0x0004 for 16-bit and 0x0104 for ADPCM. If bit 15 read back as written, it would be 0x8004, a strobe.
- Three instructions later, the playing byte := 0.

**When.** On the second poll of the port that reads the final CA (two reads of it in every run; one poll visit when the end fell between a visit's monitor write and its read).

| Builds | Delay in samples at 16 / 64 / 256 instructions a sample, 1 port | Same, 9 ports | Poll pass in instructions, 1 / 9 ports | Timer interrupts in the delay at 64 |
|---|---|---|---|---|
| 1.80a.3-1.80e.1 (7) | 144 / 24.5 / 5 | 568 / 114 / 23 | 1,168-1,232 / 4,544-4,768 | 1 / 2 |
| 1.80g.3-1.90h.2 (11) | 110-112 / 35-36 / 7-8 | 515-516 / 105-106 / 20-21 | 1,168-1,184 / 4,544-4,560 | 0 / 0 |

Each port served adds about 420 instructions to a pass.

**The state channel 62 is left in.**
- Key bit 0, and no strobe was issued.
- Bits 6-0 hold the game's address bits 22-16, bits 8-7 the game's format, loop bit 0.
- Registers +0x04..+0x44 are the game's.
- Cursor = previous cursor = loop end, and the voice has stopped.

**An edge case.** At 1,024 or more instructions a sample, the first poll after a key-on reads CA 0, which equals the cursor 0x93 just set. The driver then ends the one-shot while it is still sounding: byte 0, key bit clear, the voice running. I tried 1.80a.3, 1.80d.2 and 1.90h.2. At 512 or fewer instructions a sample, the first read is 1 or more.

## 3. A loop stopped by 0x94 or 0x9D (`exp_stop.py`, `stop-all.log`)

**What the stop writes.**
- 0x94 (byte 2 is the port) writes register 0 := template word 0 & ~0x4200 in 13 builds: 0x8004 for the port set up above.
- In 1.80a.3, 1.80b.1, 1.80b.2, 1.80c.1 and 1.80c.2 it is & ~0x4000 (0x8204): the loop bit stays.
- Either way the write carries KYONEX, so it is a key-off strobe and the chip's release begins.
- 0x9D does the same for each masked port, port 63 first, one strobe per port.

**The playing byte.**
- The stops never touch it (all 18 builds).
- It returns to 0 only through the poll, two polls after CA stands:
  - in the 13 builds, CA stands at the end of the release or at the loop end, whichever comes first;
  - in the 5 early builds, only at the end of the release.
- Register 0 afterwards is 0x0004 in the 13 builds and 0x0204 in the 5.
- On the model at 64 instructions a sample, the byte was 0:
  - 30-60 samples after the stop with no release;
  - 160-180 samples with a 3 ms release;
  - 1,710-1,730 samples (13 builds) against about 4,440 (5 builds) with a 100 ms release.
- If a released voice keeps advancing CA, the byte stays 0xFF until the port is played again (model result).

**Other key-off commands.** There is none. The only writers of register 0 are 0x93, 0xAD and 0x9C (key-on), 0x94 and 0x9D (key-off), and the poll's end write. From 1.90d.2 the game can change the release rate with 0x31.

## 4. Who chooses the port

**The driver never does.**
- **Static:** in all 18 builds the playing table's address is loaded at exactly 4 sites:
  - the 0x93/0xAD path, which writes 0xFF;
  - 0x9C, which writes 0xFF;
  - the poll's read;
  - the poll's clear.
- **Dynamic (`exp_cmds.py`):** I sent every code with port byte 62, 64 or 0xFF, with ports 0-61 all free and then all playing loops.
  - A channel is written only for the port in byte 2 or in the masks.
  - The exceptions write +0x20 of all 64 channels: 0x80, 0x85 and 0x9A.
  - Port bytes 64 and 0xFF write no channel.
  - The results were identical with ports 0-61 busy.
- **There is no allocator.** The driver never reads header words E0, E8, C8 or D0. They exist so that the SH-4 library can find those tables.

**If our bytes were set to 0xFF** (a possible later round), on the driver's side:
- The poll would serve our ports: it would write MSLC and our cursor words.
- It would end them only when CA stands. In the 13 builds the loop bit must also be clear, and our channels loop, so it never would. The 5 early builds make no loop test.

**What the model cannot settle.** It cannot say whether the game's choice reads the playing bytes. The "Toy Commander takes the lowest free port" in `docs/cd-audio-corpus.md:149-151` is a static reading of the game's program, which I did not check (the programs are not here). The console's "62 seven times, never 63" is consistent with a lowest-free choice.

## 5. Writes to 63, to 0xD000-0xFFFF, and to 62 after the end (`exp_after.py`, all 18 builds)

**While the game's one-shot played on 62,** with 8 loops on other ports:
- 0 writes to channel 63 and 0 to 0xD000-0xFFFF.
- 20 writes to channel 62: 0x93's 19 and the poll's end write.
- Two strobes, both through 62's register 0. Our keyed channel 63 was not restarted by them.

**In the 400,000 instructions after the end:** 0 writes to 62, 63 or 0xD000-0xFFFF, and no strobe.

**The game's commands are another matter.** They write a channel whatever its byte:
- 0x94/0x9D (register 0);
- 0x95, 0x96, 0x97, 0x98 and 0xAC;
- 0x31, 0x32 and 0xAE (1.90d.2 on);
- 0x80, 0x85 and 0x9A (+0x20 of all channels).

**A gap this shows.** The running look rewrites only +0x04, +0x0C, +0x18, +0x20 and +0x24 (`src/loader/toy_cdda_output.c:1394`). Registers +0x08, +0x10, +0x14, +0x1C and +0x28..+0x44 are never rewritten. So these commands can change the music's channels without setting a byte, and the change stays:
- 0x96 from 1.90c.3;
- 0x31, 0x32 and 0xAE from 1.90d.2.

None of this applies to 1.80d.2.

## 6. A safe test each heartbeat, and the race windows

**The test, in this order, inside one heartbeat:**
1. **The queue is idle:** all 32 code bytes are 0.
2. **Both playing bytes are 0:** E0+62 and E0+63.
3. **Both channels' register 0 has the key bit (bit 14) clear.** This is `held()`'s key bit (`toy_cdda_output.c:650-656`).

Then the music keys on again from where the drive stands.

**Why it holds within the heartbeat:**
- `bus_begin` raises the interrupt mask to 15 (`toy_cdda_output.c:1520`), so the game cannot queue anything until the heartbeat ends.
- The driver clears an entry only after its handler has run.
- 0x93 sets the byte before it writes any register.
- The poll writes register 0 before it clears the byte, and it only ever clears bytes.
- So after step 1, no command can run before our key-on.
- If the queue is not read first, a 0x93 in progress can set the byte after we read it and finish before the queue is read.

**What the model showed (`exp_retake.py`, all 18 builds):**
- Our re-key is left alone by the driver.
- The game's next 0x93 rewrites every register of 62 and leaves 63 alone, so its take is clean.
- Without step 1, I let a 0x93 queued before the heartbeat run partway through our writes, after k of our 36 writes:
  - With k at 34 or below, channel 62 keeps at least our register 0 (and, at k 0 or 3, our level, plus our address and loop end at k 0) while its byte reads 0xFF.
  - The game's sound then plays with mixed registers. In the 13 builds the poll never ends it, because our register 0 carries the loop bit. In the other cases the take is clean.

**How long the sound CPU takes,** in instructions from the notify to the take:

| Ports playing | Byte set | Key-on |
|---|---|---|
| 1 | 92-776 | 152-836 |
| 9 | 168-4,076 | 224-4,136 |
| 62 | 1,916-23,280 (1.90h.2: 4,224-24,348) | 1,976-24,408 |

At 64 instructions a sample, the longest is about 8.6 ms.

**Remaining windows, after the heartbeat:**
- **The game plays 62 or 63 again:** a clean take, seen at the next look (Test 93's longest gap between looks was 16.9 ms). The output keys the other channel off and waits again. Each time costs the prime of at least 0.1 s.
- **The game sends 0x94/0x9D for 62 or 63:** a drop, keyed on again on the existing Test 93 path.
- **The commands in section 5:** rewritten, or not, as section 5 says.
- **Not closed by the test:**
  - The false end in section 2.
  - Our strobes may restart a game channel whose one-shot has ended but whose key bit is still set (up to two poll passes). The driver's own strobes do the same.
  - In the 5 early builds, a stopped loop whose CA never stands keeps 62 shut.
  - A loop that the game never stops keeps the music off for as long.

## 7. What the host model cannot establish

- **The game's side:**
  - which port the game picks, and whether its choice reads the playing bytes;
  - the commands it sends, at what rate and with which parameters, and whether its sounds on 62 are one-shots or loops;
  - whether it writes the driver's tables directly.
- **The chip:**
  - whether CA stands at a one-shot's end and at the end of a release;
  - whether the loop bit is read live after a key-off;
  - the release time on the console;
  - what bit 15 of register 0 reads back as;
  - whether a strobe restarts a voice that has ended with its key bit still set.
- **Timing:**
  - the sound CPU's instructions per sample, which sets every lag above and decides whether the false end can happen;
  - how often the queue is still busy at a heartbeat;
  - the cost of the test on the console.

**Two corrections to earlier readings:**
- `reading-summary.txt:11` and `docs/cdda-background-test-93.md:60-63` say every build's stop clears the key and loop bits. That holds for 13 builds only. The 5 early builds clear only the key bit, and their poll makes no loop test.
- `tests/test_toy_cdda_output.c:926-931` models a stop as register 0 := 0. The driver writes its template word with the key bit (and loop bit) cleared, which keeps the port's address and format bits.
