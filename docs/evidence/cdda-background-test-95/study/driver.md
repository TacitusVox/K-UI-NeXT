Test 95 study: which host commands write a channel whose port is idle (AUDIO64, all 18 standalone builds, host model)

## Summary
- In every build, no command reads the port's playing byte. On idle ports 62/63, only the pitch commands 0x98 and 0xAC can set off the output's "moved" restart, and they do it through +0x18 alone.
- 0x95, 0x96 and 0x97 change only +0x20/+0x24. The output writes those back without a restart.
- +0x28 is not watched.
- Marking 62/63 as playing would not stop any of these writes on the driver side.
- Your reading of the code holds. The remaining 76 restarts (slot 000) are either moved restarts or broken ones, and the report cannot tell them apart. If they were moved restarts, in Toy Commander's 1.80d.2 they can only have been 0x98/0xAC sent to 62/63.

## Method
**What I ran (host model, not a console).**
- The model is tools/manatee_read.py's ARM7 run, through Test 94's t94study/scripts/a64.py and aica.py, imported in place.
- The 18 images were read in place, 1.80d.2 (477ede3766c2) first.
- I built nothing and made no worktree. `git status` is clean.
- No driver bytes are in the logs or in this report. I deleted the sweep JSONs that held the default template's words; sweep.py regenerates them.
- The rig (rig.py):
  - ports 62/63 are set up as a game would set them up: 0x91; 0x90 with pitch 0x7800 (22,050 Hz); 0x96; 0x97; 0x95;
  - each is played once as a one-shot, and the driver's own poll ends it, so the bytes are 0 and the templates are the game's;
  - then key_on()'s registers (src/loader/toy_cdda_output.c:706-740) go into 62/63 and they are keyed on.
- sweep.py, 47,520 sends:
  - every code that has a handler: 30 codes in 1.80a.3 to 1.90c.3, 33 in 1.90d.2/d.3, 34 in 1.90e.1, 35 from 1.90e.3. In every build the other 77 to 82 dispatched codes go to a bare return (default_check.py).
  - 32 parameter sets (8 structured, 24 random) × port byte 62 and 63, from bytes 0;
  - 8 sets from bytes 0xFF;
  - 8 random sets addressed to ports 0-61;
  - 150,000 instructions of poll and timer after 3 sets.
- sweep2.py: the parametric commands against random templates, 9,000 sends.
- verify.py: every channel-62/63 write of both sweeps matches the formulas in the table. 0 mismatches.
- Also run: order.py, history.py, lit_refs.py, mark.py, mark_cursor.py, pitch_shift.py, room.py.

**What I read.**
- Handler disassembly, to the terminal only: 1.80d.2, 1.90c.3, 1.90e.3 and 1.90h.2.
- toy_cdda_output.c.
- MAME aica.cpp:349-358 and 588-590, and flycast sgc_if.cpp:827-836 and 978-980 (in t94rereview/emu-src).

**Inferences** are labelled where they appear.

## Per command
Notation: T = the port's template word before the command; b3 = entry byte 3; w4/w8/wC = the words at +4/+8/+0xC (b4..b7 are w4's bytes, and so on).

| Code | Channel registers it writes when the port is idle | Value | Template | Builds |
|---|---|---|---|---|
| 0x94 stop | +0x00, a strobe (KYONEX taken from T0) | T0 & ~0x4200; T0 & ~0x4000 in 1.80a.3/b.1/b.2/c.1/c.2 (loop bit kept) | unchanged | all |
| 0x9D group stop | +0x00 of each masked port (w4 bit 30 = 62, bit 31 = 63), one strobe each | as 0x94 | unchanged | all |
| 0x95 send | +0x20 | (b4&0xF)<<4 \| (b3&0xF), absolute | written | all |
| | and also +0x24 | (T24&~0xF00) \| (b5&0xF)<<8 | written | 1.90c.3 on |
| 0x96 level | +0x24 | (T24&~0xF00) \| (b3&0xF)<<8: the pan comes from the template | written | to 1.90b.1 |
| | +0x28 instead | (T28&0xFF) \| b3<<8: TL is the game's level | written | 1.90c.3 on |
| 0x97 pan | +0x24, low byte only (a byte store) | (T24&0xE0) \| map(b3&0x1F): 0→0xF, 1..15→16−x, 16..31 kept. Level bits are untouched. | written | all |
| 0x98 pitch bend | +0x18 | T18's OCT/FNS + w8/w4 (FNS carry goes into OCT) | **not written** | all |
| 0xAC pitch set | +0x18 | (w8&0xF)<<11 \| (w4&0x3FF) | written | all |
| 0x31 | +0x10 = b3\|b4<<6\|b5<<11; +0x14 = b6\|b7<<5\|b8<<10\|b9<<14 | | written | 1.90d.2 on |
| 0x32 | +0x1C = b3<<15\|b4<<10\|b5<<8\|b6<<5\|b7<<3\|b8 | | written | 1.90d.2 on |
| 0xAE | +0x28 = (T28&0xFF00)\|Q bits of w4, written first with 0x20 and then without; +0x2C..+0x44 from w4/w8/wC/b3 | | written | 1.90d.2 on |
| 0x80 (only if b6≠0), 0x85, 0x9A | +0x20 of all 64 channels, whatever the port byte | 0 | — | all |
| 0x93 / 0x9C plays | the byte := 0xFF first, then the registers from T and the strobes | | | all |
| 0xAD | +0x24, +0x24 low byte and +0x20 (from 1.90c.3: +0x28, +0x24 byte, +0x20, +0x24) come 64-96 instructions **before** the byte. Then 0x93's sequence, then +0x18 if bytes 6/7≠0. | | | all |
| 0x90, 0x91, 0x30 | none (template only) | | | 0x30 from 1.90e.1 |
| other handled codes (0x35, 36, 3E, 81, 82, 83, 84, 89, 8A, 8F, 92, 99, 9B, 9E, 9F, AF) | no channel register (they write common, DSP or CD-mixer registers, or memory) | | | |

- **Does any command read the playing byte first? None does.**
  - Writes are identical from bytes 0 and 0xFF in all 18 builds.
  - The playing table's address appears at exactly 4 sites per build: the bodies of 0x93/0xAD and 0x9C (which store 0xFF), and the poll's read and clear (lit_refs.log).
  - The only command-phase reads of that range are 0xAF and 0x9A indexing tables out of range when given absurd parameters.
- No command arms a later write: in the 150,000-instruction tails, the only 62/63 writes are the poll's end of the game's own one-shot.

## (a) Which commands set off the moved restart, and which only need a write-back
- **The moved restart** (the compare at :1481-1495, then rearm, FLAP or restart at :1498-1501):
  - At an idle port, only **0x98 and 0xAC** can set it off, through +0x18, in all 18 builds.
  - 0x98 sets it off unless T18 plus the bend comes to 0 (a 44.1 kHz template with no bend leaves nothing to fix). 0xAC sets it off unless it sets 0.
  - +0x04, +0x08 and +0x0C are written only by the plays, and they set the byte first, so the output sees a take.
  - A play could still give a "move" only by landing between one look's byte read (:528-529) and its register reads. That is a race of a few reads.
- **Written back without a restart:**
  - 0x95 (+0x20; from 1.90c.3 also +0x24);
  - 0x96 up to 1.90b.1 (+0x24);
  - 0x97 (+0x24 low byte).
  - 0x80, 0x85 and 0x9A write 0, which equals the output's wanted value (:1482), so nothing is written back or counted.
- **+0x28 is not watched.** The fix-up list (:1481) is +0x04, +0x0C, +0x18, +0x20, +0x24. key_on writes 4 there (:707, index 6).
  - From 1.90c.3, 0x96 writes TL into +0x28; from 1.90d.2, so does 0xAE.
  - 0x31 (+0x10/+0x14), 0x32 (+0x1C) and 0xAE (+0x2C..+0x44) also write registers nobody watches.
  - All of these stay changed until the next key-on. None of them exists in 1.80d.2.
- **Register 0:** 0x94 and 0x9D strobe a key-off. That goes through the output's drop path (:1464-1476), not the fix-up.

**Your reading, checked (code read):**
- A moved restart does ++O.rearms. REARMS is 8 (:267), and the ninth gives SILENT/FLAP.
- The silent path brings the music back only after a TAKE (:1266-1276). A pause takes `wanted` away, which goes to OFF with started=0 (:1267-1269). On the resume, OFF resets rearms (:1287-1291).
- RST − UND − DRP − CLK − LOST gives 76 (slot 000) and 16 (slot 001). Those are moved restarts (:1500) or broken ones (:1392-1394 and :1428-1433). Broken restarts spend no rearm and have no counter.
- take() (:1083-1093) breaks the ring in one of two ways:
  - an offset that is not O.got;
  - feed() falling short, which needs a bus timeout or a refused store. Both are 0 in SKIP, which is capped at 255 (toy_suite_report_save.inc:317-320).
- So only an out-of-order offset from the card is left as a cause of broken restarts. I did not study the card.

## (b) What a wrong pitch does to the ring's timing
**Ran.** The driver's own 0x98 and 0xAC were sent to idle port 62 while the ring ran. I patched the chip model to apply pitch live, as MAME and flycast do; Test 94's aica.py fixes the pitch at key-on. The pitch was written back after the gap, and channel 62 was compared with channel 63.

| Command | Template or setting | 4.56 ms gap | 16.9 ms gap |
|---|---|---|---|
| 0x98, no bend | 22.05 kHz template | −99 frames | −371 frames |
| 0xAC | OCT −2 | −148 | −556 |
| 0xAC | OCT +1 | +197 | +742 |

- The shift is e = (rate−1)·44.1·t (rate = 2^OCT·(1+FNS/1024)). The 4.56 ms gap is the console's 219 heartbeats a second.
- Any rate below 1 moves the chip back by at most 745 frames in 16.9 ms. OCT +7 moves it forward 189,956 frames.

**The room (from the code, room.log).**
- The writer fills to `most` = RING_ROOM − MARGIN − EDGE = 9,871 (:1591, :462-466, :435). It looks early once the lead is ≤ 9,615 (:1655-1657).
- Room behind (chip slower) = 12,224 − 9,871 = 2,353 frames (53.4 ms). This room includes DRIFT_FRAMES (2,048).
- Room ahead = the lead itself. The underrun check guards only down to MARGIN (241), and the console saw 0.

**Would writing the right pitch back, without a restart, keep the ring in its room?** For one write below 44.1 kHz, yes. For a write up to about +2 octaves, only while the lead is full. Inferences:
- **The shift is never measured.** Under AUDIO64 the clock is TMU0 (:1527) and the chip's position is never read, because the monitor select belongs to the driver (:49-50). So shifts add up within a ring's life.
- **How long the room lasts.** At 22.05 kHz:
  - 6.3 writes at the longest gap fill the room behind;
  - about 23 writes at a 4.6 ms gap fill it;
  - if the game sent pitch every frame, the room would be gone in about 1 s.
- **The two planes drift apart.** Only the written channel shifts, so the planes stay apart until the next key-on: 2.3-8.5 ms at 22 kHz.
- **Pitch above 44.1 kHz** eats into the underrun margin without the output noticing.
- **The ADPCM decoder** keeps in step at any rate (MAME aica.cpp:1141-1170) unless the chip laps or is lapped.

## (c) Would marking 62/63 as playing (byte 0xFF) stop these writes?
**No, on the driver side**, because no command checks the byte (see the per-command section).

**What marking sets off (run, at 64 instructions a sample, mark.log):**
- **The poll serves both ports every pass:**
  - it writes the monitor select naming 62/63 and reads their CA, 1,331-1,345 times in 1M instructions;
  - it writes their cursor and previous-cursor words (E8+4·62/63 and E8+0x100+4·62/63). Those words then follow the ring's real position to within 26 frames (mark_cursor.log), a position the output cannot get today.
- **The poll pass gets longer:** 757 to 1,610 instructions (748 to 1,593 from 1.80g.3).
- **No channel writes.** The poll writes nothing to 62/63's registers, and the bytes stay 0xFF while the ring runs.
- **The end test after the output's own key-off** (whose word keeps the loop bit):
  - in 13 builds the poll never ends the ports, so the bytes stay 0xFF;
  - in 1.80a.3/b.1/b.2/c.1/c.2 it ends them about 10-11.6k instructions later: register 0 &= 0x87FF with no strobe, then byte := 0.
- **0x98 to a marked port** writes +0x18 exactly as before.
- **The output's own logic (reading):** records() treats a nonzero byte as a take (:528-529). With the ports marked, the game's take would show only through held() (:673-678, :1455-1463).
- **Unknown:** whether the game's library reads the bytes, either to choose a port or to gate its parameter commands.

## (d) What could tell which commands the game sends to an idle port
- **The registers themselves.** In 1.80d.2:
  - a changed +0x18 can only come from 0x98 or 0xAC, and port 62's template +0x18 tells them apart (0xAC rewrites it; 0x98 leaves it). In 1.80d.2 that template is at 0x2CA8, so its +0x18 is at 0x2CC0.
  - +0x20 means 0x95;
  - a whole-word change of +0x24 means 0x96; a low-byte-only change means 0x97.
- **The driver's command history.** It is the same in all 18 builds (history.log):
  - 128 records of 16 bytes at 0xC800, indexed by the word at 0xB40C, with four 0xFFFFFFFF words after the newest;
  - each record holds the entry's word 0 (code, 0xFF, port, b3), w4, w8, and the word at 0xB410, which is cleared after each record. Nothing in my runs adds to it, so I don't know what it counts.
  - This is the direct record of what the game sends to 62/63.
- **Inference from the counts.** FIXES divided by the unexplained restarts is 2.1 (160/76) and 3.4 (55/16). That fits pitch arriving together with level, pan or send, and the bursts (commit baed8c8a) fit a stream of updates per sound. Neither is established.
- **What the model cannot establish:**
  - the game's command stream: which commands, how often, with which values;
  - the game's own port bookkeeping, and whether its library reads the bytes;
  - its sample rates, which set the size of each shift;
  - any direct register writes from the SH-4.
- **Correction to Test 94's driver.md §1:** it says 0x98 writes the template as well as the channel. It does not write the template; 0x98 is a bend from it.

## Files
- Scripts: <scratchpad>/t95study/cmdwrites/scripts/ (rig.py, sweep.py, sweep2.py, verify.py, order.py, history.py, lit_refs.py, mark.py, mark_cursor.py, pitch_shift.py, room.py, dispatch.py, default_check.py)
- Logs: <scratchpad>/t95study/cmdwrites/logs/ (summary-all.txt, verify-sweep.log, verify-randtmpl.log, order.log, history.log, lit_refs.log, mark.log, mark_cursor.log, pitch_shift.log, room.log, dispatch.log, rt-g*.json)