# Test 95 code design: one behaviour change, its counters, and room to fit them

Tags: **[ran]** = I built or ran it; **[read]** = read in code or logs; **[inf]** = my inference.

## Bottom line

**The branch moved while I worked.** HEAD went from `3551af9b` to `baed8c8a`, a docs-only commit. It records the owner's words: "other sound effects were fine. I don't think I heard any short breaks". It also adds the inference that the restarts came in bursts. That changed my recommendation.

**The rule I first preferred fails under bursts.** That rule was C1(c): a late fix-up gives the play its starts over back. [ran] On the model it still gives up for writes 0.6 s apart and for a continuous writer.

**Recommended single change: "lend on give-up".** New switch `TOY_CDDA_STEADY` (requires RETURN). Under AUDIO64, a play given up for reason 7 (keys dropped or registers moved too often) is **lent the way a take is**. It comes back once both ports' playing bytes have read 0 for 1 s, with its starts over given back. MANATEE and NAMIHEI keep reason 7 as the play's end.
- [ran] It was the only rule that kept the music in all three burst patterns, with restarts bounded.
- Read-only counters ride along: fix-ups by register, rings begun again for a moved register, rings begun again for lost bytes, lends, and the last pitch word the game wrote.

**Measured, clean source [ran]:**

| | Test 94 | Test 95 |
|---|---|---|
| Worker text | 46,716 | 46,708 |
| Worker rodata | 2,512 | 2,512 |
| Worker bss | 21,312 | 21,280 |
| Worker free | 0 | 32 |
| Text slack | 3 | 11 |
| Module bytes | 349,292 | 349,356 (`retail-toy-test-95.kui`) |
| Output stack depth (of 768) | 296 | 308 |

- Auxiliary stack unchanged at 1,040/1,096 of 1,776.
- With the switch on, only the worker, its relocations and the stage differ from the switch-off build.
- With the switch off, Test 94's module is byte-identical to HEAD's (`e2c54c81…`), and Test 93's recipe too (`94e196c8…`).

## 1. Checking your reading

1. **The ~76 restarts are the RUN loop's fix-ups.** Confirmed [read].
   - `toy_cdda_output.c:1481-1502`: the loop checks +0x04/+0x0C/+0x18/+0x20/+0x24; `i<3` sets `moved`; `if(++O.rearms > REARMS)` gives FLAP, else `restart()`.
   - `restart()` is called at :1343 (lost ring), :1393 (lost bytes in the prime), :1431 (lost bytes in AUDIO64's run), :1474 (drop), :1500 (moved), :1549 (clock), :1564 (underrun) and :1599 (lost bytes in other families' run).
   - So RST 85 = UND 8 + drops (≤1) + CLK 0 + lost 0 + (moved + lost bytes). That leaves 76 or 77 for moved plus lost bytes.
2. **Each fix-up restart spends a start over; the ninth gives up.** Confirmed [read]: REARMS is 8 (:267), and the ninth gives reason 7 (:1499).
3. **Reason 7 is silent until the play changes.** Confirmed [read]: the SILENT branch is :1266-1286, and Test 94 lends only reason 6 (:1274).
4. **A pause resets the count.** Confirmed [read]: the pause takes :1267-1269 and sets `started=0`; the resume takes the OFF path, which resets `rearms` at :1288-1291.
5. **Lost-byte restarts are unlikely to explain much [read + inf].**
   - `take()` (:1083-1093) marks bytes lost only on an offset mismatch, or a short `feed()`.
   - A short `feed()` needs `pour()` to stop early. That only happens through `drain()` failing (`b->ok` false, which counts `timeouts` at :1624) or through `pour`'s guard (`faults`, :990).
   - SKIP was 0 in both slots, and the card counted 0 refusals. So only unmeasured offset mismatches remain. The new BR counter measures them.
6. **Which commands write an idle port.**
   - [read] The Test 94 study's sweep (`t94study/cmds-all.log`) for 1.80d.2: only 0x98 and 0xAC write +0x18 of an idle port. +0x04/+0x0C are written only by plays (0x93/0xAD/0x9C), which set the playing byte first. 0x95 writes +0x20; 0x96/0x97 write +0x24.
   - [ran] On 1.80d.2's model (only values logged):
     - 0xAC writes +0x18 := (word+8 & 0xF)<<11 | (word+4 & 0x3FF), the game's OCT and FNS as given.
     - 0x98 wrote its word (with the default template's pitch 0).
     - 0x96 and 0x97 each write the whole +0x24 word from the port's template.
     - Each wrote channel 62 only.
   - [inf] The moved fix-ups were most likely pitch writes. Fix-ups have no times, so bursts versus spread-out writes is not shown by the report.

## 2. Candidates

### Burst experiment [ran]
Model, standalone AUDIO64, the game writing pitch to idle port 62.

| Rule | Every heartbeat for 6 s | Every 0.6 s for 20 s | Every 1.5 s for 30 s | 4 s after the writes stop |
|---|---|---|---|---|
| Test 94 | 8 restarts, then given up | 8, given up | 8, given up | silent in all three |
| C1(b) no REARMS spent | 168 restarts | 34 | 20 | sounding |
| C1(c) late fix-up gives the count back | 8, given up | 8, given up | 20, alive | silent, silent, sounding |
| **Lend on give-up** | **40 restarts, 5 lends** | **28, 3 lends** | **18, 2 lends** | **sounding in all three** |

### C1(a): the drop rule's form
Code: `if((O.family != AUDIO64 || O.played < RUN_FRAMES) && ++O.rearms > REARMS)`.
- Cost: ±0 on the baseline alone; +24 in the final layout.
- Risk [inf]: early fix-ups still add up over a play. With about half of them early (mean ring life about 1.5 s in slot 000), the music still dies. In the patterns above it behaves like C1(c).

### C1(b): no REARMS for fix-ups under AUDIO64
Code: `if(O.family != AUDIO64 && ++O.rearms > REARMS)`.
- Cost: −12 alone; +8 in the final layout.
- The music never dies of the game's writes.
- Risk [ran + inf]: churn is unbounded. The model showed 28 restarts a second, each with three strobes and a card seek. Strobes can re-key a game channel that just ended. Card seeks and priming fills take CPU time during play.

### C1(c): a moved register a second or more into its ring gives the starts over back
Code: `if(AUDIO64 && O.played >= RUN_FRAMES) O.rearms = 0;` inside the moved block.
- Cost: +28 alone; +28 in the final layout (+44 if placed before `if(moved)`).
- Prototyped and validated: 18 of 18 mutations caught.
- Risk: dies under bursts (table above).

### Lend on give-up (recommended)
Patch, all under `#if KUI_TOY_CDDA_STEADY`:

```c
/* stop(), after the reason is recorded */
if(why == KUI_TOY_CDDA_OUT_WHY_FLAP && O.family == KUI_TOY_CDDA_FAMILY_AUDIO64) {
    O.key_tick = O.played_tick = O.last_tick;
    O.rearms = 0u;
}
/* SILENT branch (:1274) */
if((O.why == WHY_TAKE || O.why == WHY_FLAP) && O.family == AUDIO64) back(busy);
/* both FLAP sites (:1473, :1499): ++O.flaps */
```

- Cost: +40 over the counters-only build. Final sizes are in the Bottom line.
- Risks:
  - Each moved register still costs a break.
  - Every ninth start over spent gives a 1 s silence, even when the writes are spread out. Adding C1(c) would remove that, but it would be a second rule.
  - The drop-flap is now lent too.
  - RT counts the returns of lends as well as of takes.

### C2: pitch put back without a restart
Code: `if(i < (audio64 ? 2u : 3u)) moved = true;`.
- Cost: +12 alone; +28 in the final layout.
- Not recommended [inf]:
  - The game's pitch moves only the channel it was written to, for up to one look (16.9 ms). That skews the two planes: OCT −1 leaves up to 373 frames (8.5 ms) behind, OCT +1 up to 745 frames ahead.
  - The output cannot measure the skew. It reads no CA, and MSLC is the driver's (:50-51).
  - Under bursts, one side would play at the game's rate.
  - The model cannot show any of this: `chip_run` ignores +0x18 (`tests/test_toy_cdda_output.c:453-454`).
  - PV collects the game's pitch words, so C2 can be decided later.

### C3: the counters
Code: a union `fixed.half[8]` in bss, plus `flaps` in `lost_table`'s slot.
- `++half[i]` keeps the same condition as `++O.fixes`.
- `half[5]` = the pitch word | side<<15.
- `half[6]` = lost-byte restarts, at :1393, :1431 and :1599.
- `half[7]` = moved restarts.
- Costs in the final layout: split plus moved and lost-byte counts plus row +64; PV +20; FLAPS +24 (two sites; +32 if inside `stop()`); the third lost-byte site +12.

## 3. Room (each measured alone on Test 94)
All removals are report-only or dead, so MANATEE and NAMIHEI behaviour is unchanged.

| Removal under the switch | Text | Struct bytes | Effect |
|---|---|---|---|
| AT/TM bookkeeping (`clocked`, `chip_first`, `tmu_first`, `chip_ticks`, `tmu_ticks`; :1509-1515) | −60 | −20 | Loses TMU0 against the chip, and the 0x18C comparison in the image check, for the new build only |
| `lead_least`, `lead_run` (:1412, :1554-1556) | −84 | −8 | 8 host witnesses must be guarded |
| `gap_longest` (:1541) | −36 | −4 | |
| `level_last[2]`, `shadow`, `lost_table` (no stores under RETURN/SPARE) | −20 | −16 | |
| `fixes` (replaced by the split) | −36 | −4 | |
| `rekeys` (not taken) | −24 | −4 | |
| `places` (not taken) | −28 | −4 | |

- The five taken together: −176 text, bss 21,312 → 21,280, free 192 [ran].
- With `rekeys` and `places` too: free 256.

## 4. Report fields
Labels keep Test 94's lengths.

| Row | Change |
|---|---|
| `CD O ST V ID RT N` | Unchanged. RT also counts lend returns; the reason while lent is 7. |
| `CD O KEY RST UND CLK DRP TF` | TF replaces TK: takes (16 bits, capped) \| moved restarts<<16 (modulo). |
| `CD O HB LONG TICK KB SKIP` | Unchanged. |
| `CD O MX FA FP FL BR LOST` | FA = address \| loop end<<16; FP = pitch \| send<<16; FL = the game's level/pan \| last pitch word<<16 (bit 31 = channel 63); BR = lost-byte restarts \| MANATEE 2 fallbacks<<16; LOST's low byte = lends (AUDIO64) or give-ups (others). |

- Widths in the report test [ran]: 575 / 740 / **1,008 of 1,012** / 982, against Test 94's 575 / 741 / 1,009 / 983.
- A layout with TK's sum plus PV in the HB row reached 1,012 of 1,012; rejected.
- Test 94's console rows end at 683-722 bytes.

## 5. Tests to add

**Host scenarios (way 111111) [ran, all pass]:**
- `audio64_fixups`, new:
  - 8 pitch writes: each put back, a restart, PV with its side.
  - A level write: put back with no restart.
  - The ninth: lent (silent, reason 7, no stores), back after 1 s with its starts over given back.
  - A port the game plays while lent delays the return.
  - A writer at every heartbeat for 6 s: at least 3 lends, at most 8 restarts a lend, back afterwards.
- `audio64_stops`, amended: its ninth drop is lent and comes back (RT 1).
- `contested`: MANATEE's give-up stays final (RT 0, rearms 9).
- Lost-byte witnesses:
  - `audio64_f1`: BR 3, TF 0.
  - `starved`: BR 1.
  - `ends_together`: BR 1 (its loop runs twice).
- Host model totals [ran]:
  - Way 111111: 2,799,272,800 checks, pass.
  - Way 11111 (switch off): 2,792,884,222.
  - Way 1111: 2,720,894,385.
  - Both of the latter equal Test 94's records.

**Original images [ran]:** with the lend rule, 24 of 24 AUDIO64 images (18 admitted, 6 refused), 18 of 18 takes returned, and the 28 MANATEE-lineage images' lines identical to the switch-off run. Still to add: an image fix-up check using each image's own 0xAC/0x98/0x95/0x96/0x97, and a burst.

**Mutations [ran]:** 19 of 19 caught. They cover:
- the lend: not lent; any family; any reason; rearms not given back; ticks not set;
- give-ups not counted, at either site;
- the split off by one, or counting our own level;
- moved restarts not counted;
- PV losing its side, or being kept for every register;
- lost bytes not counted at each of the three sites;
- Rule F1, retargeted.

**Existing mutations that must change:**
- Retarget two: `tests/test_toy_cdda_output_mutations.py:200` and :432-434.
- Tag {"STEADY": 0} on 12 mutations that hit removed code (lead ×8, gap ×1, clock ×3).

**Other test files:**
- `test_toy_cdda_output_audio64.c:268-272` / `.py:210-216`: guard AT/TM.
- `test_toy_cdda_report_slots.c:133-135`: guard the removed fields and add a Test 95 slot.
- `test_toy_wire_report.c`: number and labels.
- `test_toy_test_switches.py`: a resolver case for the new derived macro.
- Makefile still needs: the config line, CARD_QUIET/OFF given STEADY=0, the new way's flag, `--way 111111`, and the driver-check flags.

**Tool:** I sketched and ran its new lines on a synthetic file. It reads TF and the new row, gives restart causes with "the rest by difference", and decodes PV.

## 6. Open points
- How many of the fix-ups are pitch, and whether the writes come in bursts, are inferred; the console's FP, TF, LOST and RT will show.
- The pitch exposure is heard as a blip of one look at most.
- A continuous writer still churns, about 9 restarts a lend.
- The room left (32 free and 11 bytes of text slack) could hold the dry-ring counters, but by the one-change rule only this change's measurements ride along.

## Files
In `<scratchpad>/t95study/design-files/`:
- `test95-lend-source.diff` — recommended source
- `test95-lend-tests-scratch.diff` — host tests (scratch macro mapping)
- `test95-steady-source.diff` — C1(c) variant
- `test95-prototype-tests-and-tool.diff` — report test and tool sketch
- `mut_rule3.py`, `mut_clean.py` — mutation runners
- `rules.txt`, `single.txt`, `l4*.txt` — measurements
- `params-180d2.log` — the 1.80d.2 command run

All three of my worktrees were removed; `/home/user/K-UI-NeXT` is untouched.
