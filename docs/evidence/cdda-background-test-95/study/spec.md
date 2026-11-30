# Test 95: critic report and final spec (AUDIO64: the game's pitch writes to idle 62/63 no longer end the music)

## Bottom line
- **The evidence supports a code change now.** The 76–77 restarts in slot 000 that UND and DRP don't explain are RUN fix-ups: a register of the ring found moved. "Broken" restarts are ruled out by elimination; they are 0. Each of these restarts spends one of the play's 8 starts over, and the ninth gives the music up (reason 7) until the play changes.
  - The console's own counters show the silence. Slot 000 had 40,418 heartbeats, of which 10,829 visited the card. That leaves 29,589 looks with no card visit, about ≥490 s at no more than 60 a second while the drive played. The returned takes' holds explain only about 66 s of that.
- **I do not adopt the design study's "lend on give-up" (STEADY).** If the game keeps writing the pitch, it stutters. At the console's look rate (about 59 a second) the model gives, in 60 s of per-frame writes: 264 restarts, 596 key-ons and 297 fragments of music shorter than 0.1 s.
- **Spec: new switch `TOY_CDDA_LEND`, which requires RETURN.** Under AUDIO64:
  - A register of the ring that the game moves (its 0x98/0xAC pitch for an idle port) spends none of the play's starts over.
  - A ring a second or more into its run begins again.
  - A younger ring is lent as a take is (reason 6, detail 0x10).
  - Every lent play returns only after a second in which neither port played nor had its pitch written. Each look reads one channel's pitch, in turn; a written pitch is put back and holds the return.
  - MANATEE and NAMIHEI keep their rule.
- **Room:** it fits with free 0 and 11 bytes of text slack. Report-only measurements are left out under the switch: AT/TM, LD (the least lead and the longest gap), the ring's place count, and dead fields.
- **What it cannot fix:** a game that writes the pitch for the rest of the play (the owner's "came back briefly" fits that). The music then stays lent: silent, without stutter, until the writes stop or the play changes. The new counters show this plainly.

Tags: **[ran]** I ran it; **[read]** code or logs; **[inf]** inference.

## 0. What I ran, read and inferred
- **Ran.** All in my own worktree `t95study/critic` at baed8c8a, now removed; /home/user/K-UI-NeXT is clean at baed8c8a.
  - **Baselines:**
    - Test 94's recipe at 000000000095 → e2c54c81…
    - Test 94's recipe at b2748fb1cfe3 → c04c0119…, the delivered file.
  - **About 35 room builds** (stack limit raised 1 KiB, measurement only).
  - **Model experiments** on the host model: 7 rules × 9 write patterns, at the model's own heartbeats and at 60 Hz.
  - **Final prototype** ("fin2"): module on and off, parts compared, linked check, host ways 11111 and 1111, the whole suite under LEND, my 7 LEND scenarios, 29 mutations, the three original-image checks (owner's drivers read in place, nothing copied), the four earlier recipes, report widths, the tool, and Test 94's verification list.
- **Read:**
  - `toy_cdda_output.c` and `.h`, `toy_suite_report_save.inc`, `toy_cdda_card.c`, `toy_cdda_aux_card.inc`;
  - the Makefile and tests, `tools/toy_cdda_report.py`;
  - Test 94's record, study and console reports, and the three study reports with their logs.
- **Inferred:** the write patterns (A, B, C below), the silent-time estimate, and the reading of the owner's account.

## 1. Claims the spec depends on (HEAD baed8c8a)

1. **Restart sites [read]:**
   - `toy_cdda_output.c:1343` ring lost; :1393 broken in PRIME; :1431 broken in AUDIO64's RUN; :1474 drop; :1500 moved; :1549 clock; :1564 underrun; :1599 non-AUDIO64 broken.
   - Only :1500 (moved, via :1495 `if(i < 3u)moved = true`) comes from a register the game writes.
2. **Broken restarts are 0 [read].**
   - `O.broken` is set only at :1086 (offset ≠ `O.got`) and :1092 (short `feed()`).
   - A short feed needs `drain()`/`budget()` to fail or a fault, and either one counts `timeouts`/`faults` (:1624, :990). SKIP is 0 in both slots.
   - Offsets cannot part: the aux writes the sink only contiguously (`toy_cdda_aux_card.inc:103`), resets it only for a new segment (:232), and the worker hands it on in order (`toy_cdda_card.c:146-148`).
   - So moved = 85 − 8 − DRP's 0 or 1 = **76 or 77** (slot 001: **16**).
3. **Each moved restart spends a start over; the ninth gives up [read].** `++O.rearms > REARMS` (:1499, REARMS 8 at :267). A pause or resume resets it: `started = 0` at :1268, reset at :1288-1291.
4. **Only the pitch can be "moved" in 1.80d.2 [read, and the cmdwrites study's sweep, ok80 for 0x98/0xAC].**
   - 0x98 and 0xAC write an idle channel's +0x18.
   - +0x04/+0x0C change only through plays, which set the byte first and so show as a take.
   - Level, pan and send (+0x24/+0x20) are put back without a restart: only i < 3 sets `moved`.
5. **Console figures [read, `reports.txt`]:**
   - Slot 000: TK 0x00A0000E (14 takes, 160 fixes); RT 0x0288000C (12 returns, 648 × 83.9 ms = 54.4 s); RST 0x55; UND 8; DRP 1; ST 0x502 (playing, rearms 0).
   - Slot 001: RST 0x13, UND 3, TK 0x00370002.
6. **The console's look rate [inf from counters].** Card-visit heartbeats ÷ music seconds:
   - 10,829 ÷ 184.4 = **58.7 a second** (Test 93: 29,006 ÷ 483.3 = 60.0).
   - So RUN looks are about 17 ms apart (the longest was 16.9 ms).
   - The tool's "219.2 heartbeats a second of music" counts about 29,600 silent looks as well.
   - Non-visit heartbeats as a silent-time estimate: slot 000 29,589 (≥ about 490 s), slot 001 5,269 (about 88 s), Test 93 slot 001 16,476 (about 275 s).

## 2. Why this rule

The model is the host model, final source, heartbeats about 60 Hz [ran]. "Music" is the share of the time both channels were keyed on. The model applies no pitch.

| Game's pitch writes to idle 62 | Test 94 | Design's lend on give-up | **Spec (LEND)** |
|---|---|---|---|
| A: a take, then every 16.7 ms for 60 s, then 10 s quiet | 0.2% (dead after 8 restarts) | 20.8%, 264 restarts, 596 key-ons, 297 fragments | **12.7%**, 0 restarts, 2 key-ons (silent while written, back 1 s after) |
| A2: as A without the take | 0.2% | 21.6%, 270 restarts | **12.8%**, 1 restart |
| B: 3 s bursts every 15 s, ×6 | 0.2% | 78.1%, 96 restarts | **73.0%**, 6 restarts, 6 lends |
| B2: a take, then every 50 ms for 8 s, 20 s quiet, ×3 | 0.3% | 74.6%, 103 restarts | **67.8%**, 2 restarts |
| C: one write every 10 s / 2.5 s / 2.2 s / 1.5 s | 88% / 32% / 28% / 19% | 98% / 94% / 92% / 89% | **99% / 97% / 97% / 95%** |
| C4: one write every 0.8 s | 9.8% | 80.2% (61 restarts) | **1.3%** (lent until the writes stop) |

- **Other rules:**
  - A lend at every moved register drops to 50% at 2.2 s and 28% at 1.5 s.
  - Lend on give-up plus the pitch check matches LEND under A, but gives 8 restarts a burst under B.
- **Which pattern the console showed [inf]:**
  - The owner heard no short breaks, and the music came back only briefly after a pause.
  - At Test 93's rate of takes, Test 94's 184 s of music leaves room for only about 1 s of RUN per give-up episode.
  - Both point to dense writes (A or B). Under A no rule on 62/63 keeps music, because the plane drifts up to 373 frames per write at 17 ms looks. LEND is the only rule that is good under A/B (no churn) and under C.

## 3. FINAL SPEC

### 3.1 Switch and Makefile (`Makefile.vmu-native-toy-suite`, HEAD lines)
- **After :53:** add `TOY_CDDA_LEND ?= 0`, with a comment.
- **:77:** ADPCM builds `TOY_WIRE_TEST := 95`; the target is `retail-toy-test-95.kui`.
- **After :737:** a new block:
  - errors unless `TOY_CDDA_RETURN=1`;
  - adds `-DKUI_TOY_CDDA_LEND=1` to `TOY_CDDA_OUTPUT_FLAGS` and to `NATIVE_FLAGS`;
  - errors unless the value is 0 or 1.
- **:759 `toy-suite-config`:** add `$(if $(filter 1,$(TOY_CDDA_LEND)),'TOY_CDDA_LEND=1')`.
- **:940 (`TOY_CDDA_CARD_QUIET`) and :1003 (`TOY_CDDA_CARD_OFF`):** add `TOY_CDDA_LEND=0`. Without it `toy-cdda-card-quiet-check` stops at the LEND error [ran].
- **Host test:**
  - :1098 ways: add `111111`;
  - :1102 loop: add `-DKUI_TOY_CDDA_LEND=$$(echo $${way}000 | cut -c6)`;
  - :1112: add a `--way 111111` line.
- **Driver checks:**
  - :1158-1159 `TOY_CDDA_DRIVER_AUDIO64`, :1182 (audio64-check) and :1200 (take-check): add `$(if $(filter 1,$(TOY_CDDA_LEND)),-DKUI_TOY_CDDA_LEND=1)`;
  - add the new target `toy-cdda-output-audio64-pitch-check` (§3.7).
- **Recipe:** Test 94's plus `TOY_CDDA_LEND=1`. BUILD_ID is the reader-inputs commit. Re-record `config/distribution.json` as b2748fb1 did.

### 3.2 Source (prototype `crit/test95-spec-prototype.diff`, output file `crit/fin2-output.c.keep`)

**`include/kui/toy_cdda_output.h`**
- Add the derived `KUI_TOY_CDDA_OUTPUT_LEND`, as RETURN's.
- Under LEND only:
  - :94 becomes `level[2], level_set[2], mixer[2], mixer_zero` (no `shadow`, `lead_least`, `gap_longest`);
  - :113 becomes `union { uint16_t half[4]; uint32_t word[2]; } lend;` (half 0 moved restarts, 1 PV, 2 idle lent looks, 3 rewrites);
  - :131 becomes `faults, lost_guard, lends`.

**`src/loader/toy_cdda_output.c`**
- **Defaults:** default `KUI_TOY_CDDA_LEND 0`, with `#error` unless RETURN.
- **Removals under `#if !LEND`, all report-only:**
  - `++O.places` (:607);
  - the AT/TM bookkeeping (:1509-1515);
  - `gap_longest` (:1541);
  - `lead_least` (:1555); :1412 becomes `if(!O.keys)O.lead_run = UINT32_MAX;`.
  - :1335-1336 becomes `++O.lost_guard;`: under SPARE `clear` is the constant 1, so it already was.
- **New function, before `back()`:**
```c
static bool rewritten(struct bus *b) {
    const unsigned side = ++O.lend.half[2] & 1u;
    uint32_t value;
    if(!stable(b, channel(side) + 0x18u, &value))return true;
    if(!(value & 0xffffu))return false;
    ++O.lend.half[3];
    (void)put(b, channel(side) + 0x18u, 0u);
    return true;
}
```
- **`back()` (:1238) under LEND:**
  - it takes `(struct bus *b, const bool busy[2])`;
  - after the unchanged line `if(busy[0] || busy[1])O.played_tick = now;` add `else if(rewritten(b))O.played_tick = now;`.
- **SILENT branch, :1274, under LEND:** the same line, calling `back(b, busy)`.
- **Fix-up loop, after :1487:** `if(i == 2u)O.lend.half[1] = (uint16_t)(value | side << 15);` (every family; report only).
- **Before :1498 `if(moved)`, which stays byte-identical:**
```c
    if(moved && O.family == KUI_TOY_CDDA_FAMILY_AUDIO64) {
        if(O.played < RUN_FRAMES) {
            ++O.lends;
            stop(b, busy, KUI_TOY_CDDA_OUT_SILENT, KUI_TOY_CDDA_OUT_WHY_TAKE, 0x10u);
            O.key_tick = O.played_tick = O.last_tick;
        } else {
            ++O.lend.half[0];
            restart(b, busy);
        }
        return;
    }
```
- **How these behave:**
  - Rule F1 holds: the lent reads come before the release visit, and the moved block comes before any fill.
  - The pitch is stored only when both bytes read 0.
  - A refused read holds the return.

**`toy_suite_report_save.inc`**
- Under LEND:
  - N without the places byte;
  - row `CD O MX MV L2 WR LOST`, five values: MX, `lend.word[0]`, L2 unchanged, `lend.word[1]`, and LOST with `lends` in its low byte.
- :865: `test=95u`.

### 3.3 Room [ran]

| | Test 94 / switch off | **Test 95** |
|---|---|---|
| Worker text | 46,716 | **46,744** |
| Rodata | 2,512 | 2,508 |
| Bss | 21,312 | 21,280 |
| Free / text slack | 0 / 3 | **0 / 11** |
| native-worker.bin / reloc / stage | 49,344 / 6,392 / 341,036 | 49,376 / 6,480 / 341,164 |
| Module bytes | 349,292 | **349,420** |
| Output stack depth (of 768) | 296 | 308 (704 clear, 2.29×) |

- The auxiliary stays at 1,040/1,096 of 1,776.
- The removals alone: text 46,584 (−132), rodata −4, bss −32, free 160.
- On top of the removals: the moved block +64, the pitch check +52, PV +28 (each alone); +160 together.
- Two from-nothing builds are identical: f098c83c…, CRC32 05345443 at the scratch ID.

### 3.4 Counters and report fields (read-only)
- **ST:** reason 6 with detail 0x10 means lent for a moved register.
- **N:** bits 16-23 are 0.
- **MV:**
  - low half: rings begun again for a register moved a second or more into the ring (the RST split, no longer inferred);
  - high half: PV, the last pitch word a running look found (bit 31 = channel 63).
- **WR:**
  - low half: lent looks with both bytes 0;
  - high half: those that found a pitch written.
  - About 0.5 means one port is written at every look; about 1 means both ports.
- **LOST:** the low byte counts young lends (capped at 255).
- **Widths [ran]:** 570 / 732 / **1,000** / 1,007 of 1,012 (Test 94: 575 / 741 / 1,009 / 983).

### 3.5 Tool (`tools/toy_cdda_report.py`, prototyped and run)
- Read the LEND row:
  - decode PV as OCT/FNS/Hz;
  - print the RST split (UND, CLK, MV, and the rest by difference);
  - lent plays = TK + lends, against RT;
  - WR's looks, about seconds at 60 a second;
  - lends in LOST;
  - "places not counted";
  - detail 0x10;
  - for LEND reports only, "heartbeats without a visit of the card's: HB − C.HB".
- AT/TM is printed as not kept.
- **Output for Test 93 and 94 files is unchanged [ran]:**
  - Test 94's console STREAM.TXT reads byte-for-byte as its `reports.txt`;
  - `toy-cdda-report-tool-test` passes on the switch-off recipe.

### 3.6 Host tests (`tests/test_toy_cdda_output.c`, way 111111)
- **Guards under LEND (HEAD lines):**
  - keep the `lead_run` part of: :1025, :1254, :1266, :2110, :2568, and `leads()` :2290-2325;
  - drop: :1112-1113, :1121, :1489, :2371-2373;
  - drop the places term at :1486, :1507, :2548, :2829;
  - drop `shadow` at :1891 and `level_last` at :1935;
  - :1525-1554 are in the non-SPARE branch and need nothing.
  - With these guards the whole suite passes under LEND: **2,787,184,307 checks** [ran].
- **New scenarios [ran, `crit/test95-host-scenarios-scratch.c`], 25,663,292 checks:**
  - 12 old-ring writes 1.5 s apart: put back and begun again, rearms 0, MV 12, PV with its side; a level write is put back without a restart.
  - A young write lends (detail 0x10); 5 s of per-frame writes keep it lent with no ring store; back about 1 s after, RT hold 60 steps.
  - The threshold: 0.85 s lends, 1.15 s restarts.
  - A torn pitch read holds the return.
  - A take's leftover pitch is put back once; back 1 s later.
  - The right channel alone is found within two looks.
  - MANATEE 2 still gives up at the ninth.
- **Other test files:**
  - `test_toy_cdda_output_audio64.c:270-272`: count/ticks under LEND.
  - `test_toy_cdda_output_audio64.py:212-216`: say "0x18C not kept"; today it passes vacuously as "+0".
  - `test_toy_wire_report.c`: :119 "95"; row-4 label macros including the :218 table; :580-589 initializer; asserts at :624-628, :644, :704 (prototyped).
  - `test_toy_cdda_report_slots.c`: a Test 95 slot. `test_toy_cdda_report.py`: add Test 94's STREAM.TXT as a second fixture.
  - `test_toy_test_switches.py`: a LEND resolver case.

### 3.7 Original-image checks
- **Existing checks with LEND [ran]:**
  - audio64-check: 24 images, 18 admitted, 6 refused. Lines are identical to the switch-off run except the 0x18C figure.
  - take-check: 18 images, lines identical (RT 00170001).
  - driver-check: 28 MANATEE-lineage images, identical.
- **New `toy-cdda-output-audio64-pitch-check` (specified, not built):** per standalone image (18):
  - **On the model:** from the image's own start-up state, run its 0x91/0x90 for port 62, then its own 0xAC and 0x98 for the idle port. Record the +0x18 words it writes; nothing else of 62/63 changes, and the byte stays 0.
  - **On the harness, at 13,021 ticks a heartbeat:**
    - the 0xAC word at 30 s (old ring) restarts it: MV 1, no start over;
    - the 0x98 word within a second of the next key-on lends it (LOST 1, detail 0x10);
    - the 0xAC word every 16.7 ms for 5 s keeps it lent, each write put back, WR's high half ≥ 140;
    - it is back 60 looks after the last write, RT 1;
    - one strobe for both planes, and no late read.
  - One line per image with its full SHA-256.

### 3.8 Mutations [ran, `crit/test95-mutations-scratch.py`]
- **29 new, all caught:**
  - the young test: always, never, ½ s, 2 s;
  - the old restart spends a start over;
  - any family;
  - ticks not set; detail 1; reason FLAP;
  - lends or moves not counted;
  - the pitch check: not put back, does not hold, not asked, one side only (×2), rewrites or idles not counted, low byte only, puts back 1, a refused read returns;
  - PV: side lost, any register, not kept;
  - a lent play never returns;
  - LEND twins of "the music never returns", "a take returns under any family", "a silence for any reason returns", and "the run's least lead not begun".
  - 26 are caught by the LEND scenarios; the last three twins need the full suite.
- **Tag `{"LEND": 0}` on 12 existing mutations whose code LEND compiles out [ran]:**
  - lead and gap: "the run's least lead not begun with the first key" and "…begun again at every key-on"; "the least lead not kept" and "…counted from nothing"; "the longest wait between looks not kept"; "the look that found the ring dry not in the least lead";
  - clock: "the driver's clock not begun again…", "TMU0's ticks counted the other way", "the two clocks looked at once only";
  - the three SILENT-line RETURN mutations.
- Placing the LEND block before :1498 keeps "a play moved again and again never given up" applicable (the MANATEE path).

### 3.9 Preservation [ran]
- **Earlier recipes, byte-identical:** installed reader 9dc59fc4…7fd0, Test 83 06fbddcc…78dc, Test 84 a629ed21…89ed, no-sound 05e0a519…6b5c.
- **Test 94's recipe without the switch, at b2748fb1cfe3, against HEAD's (= the delivered c04c0119…):**
  - native-worker.bin differs only at 0x1740, '4'→'5';
  - its relocation differs in 35 bytes, the stage in 36;
  - aux, residents, worker.bin and SD profile are identical.
- **Switch on against off:** only the worker, its relocation and the stage differ.
- **Host ways with the new source (switch off):** way 11111 2,792,884,222, way 1111 2,720,894,385 (Test 94/93's records).
- **MANATEE/NAMIHEI:** the driver-check lines are identical; the MANATEE 2 give-up scenario passes.
- **Test 94's verification list on the LEND build:** pass — parts, package, save, integration, drive, mixed-pad, card host, card quiet, window, VGA, switches, linked, report widths.

### 3.10 Console round
- **Setup:** module-only for K-UI 8e1161da2808. CONTROL holds Test 94's file (b2748fb1cfe3). Blank STREAM.TXT; same options as Test 94; Diagnostics names the build and CRC32.
- **The runs:**
  1. PAL Toy Commander first, 20–30 min: two or more missions, several pauses, a VMU save and load.
  2. A repeat launch, 2–3 min.
  3. Mr. Driller, 3 min.
- **Questions:**
  1. Does the music still die? Does it come back seconds after the game's sounds? Any stutter or chirps? (Owner's ear.)
  2. Lends (LOST), returns (RT) against TK + lends.
  3. Does the writing persist: WR's rewrites/idles, the length of the holds, a lent play at the save?
  4. MV: old-ring restarts (sparse writes) and breaks heard; PV's value.
  5. The RST split: what is left after UND + CLK + MV should be ≤ DRP.
  6. Silent looks (HB − C.HB) against Test 94's 29,589.
  7. The game's sounds, movies and saves; rings run dry per minute (2.60 before); launch timing.
  8. Mr. Driller: TK 0, RT 0, RST 0, MV/WR/LOST 0, L2 about 4.8–5.0k, about 6.4% rebuilt.
- **Decisions:**
  - Lends return → keep LEND.
  - WR shows writes that persist and lends that never return → the next round keeps the game off 62/63, which first needs the PAL program's port choice read.
  - Many MV restarts with audible breaks → consider tolerating the pitch, using PV.
  - A regression → back to the CONTROL file.

### 3.11 Known limits (unresolved)
1. **A writer that persists:** the music stays lent until the play changes.
2. **Writes 0.1–1.1 s apart** keep the play lent until they stop.
3. **Level, pan and send writes** still blip for up to one look (about 17 ms) and do not hold a return.
4. **Only the pitch is watched**, one channel a look, so a write can be found up to two looks late. A pitch written as 0 is unseen (and harmless).
5. **The race:** the pitch store can race a game 0x93 that lands between the bytes' read and the store. The window is microseconds; it is the same class as the fix-up's race.
6. **Early drops** still give the play up.
7. **Counters are 16-bit modulo** (WR wraps after about 18 min of lent looks). PV comes from RUN only. AT/TM, LD and places are not kept, so the 0x18C ratio is not measured this round.
8. **The model applies no pitch:** chip_run ignores +0x18 (test :443-499). What the sound does is the console's to answer.

## 4. What the studies got wrong

**Command study**
- "The 4.56 ms gap is the console's 219 heartbeats a second." RUN looks run at about 59 a second (17 ms). The 16.9 ms column applies, and its room estimates are about 3.7× optimistic.
- "The report cannot tell moved from broken." It can: broken is 0 (§1.2).
- "FIXES ÷ 76 = 2.1." This omits the give-up looks and the fix-ups that didn't move the ring; it is no measured packet size.

**Design study**
- **Its chosen rule:** it stutters under a writer that persists (§2).
- **Its burst table:**
  - every pattern ends;
  - its writer ran at 156 a second, 2.6× the console's look rate;
  - its "4 s after" column hides what happens during the writes.
- **Wiring and naming:**
  - its Makefile comment describes C1(c), not its rule;
  - the name STEADY clashes with TOY_WIRE_STEADY;
  - it keeps the number 94 when the switch is off, against Test 94's precedent and the brief's "only the digit".
- **Its counters and removals:**
  - it removes L2, Mr. Driller's check;
  - its BR counter measures a quantity that is already 0 by elimination.

**Console-numbers study**
- Nothing load-bearing is wrong.
- It misses the HB − C.HB silent-time estimate.
- Its M1/M5 are moot under LEND.

**Brief**
- Level, pan and send never restart the ring (:1495), and 0x98 does not write the template, so the restarts are pitch writes.
- O.broken explains none of the 76.

**Test 94's record**
- "Next: … would not restart where only the level, pan or send changed": that is already the case.
- 0x98 does not write the template.
- The tool's 219.2 a second mixes in silent looks.

## 5. Files
All in `<scratchpad>/t95study/crit/`:
- `test95-spec-prototype.diff`
- `fin2-output.c.keep`
- `test95-host-scenarios-scratch.c`
- `test95-mutations-scratch.py`
- `exp/run60-final.log`, `exp/r60b-*.log`
- `m-f2-*.log` (room)
- `linked-c95b.log`, `img2-*.log`, `imgoff-*.log`, `host2-11111-1111.log`, `v-*.log`, `wirehost-c95.log`, `quiet-c95.log`

The worktree was removed. No tracked file in /home/user/K-UI-NeXT changed. No driver bytes are in any output.