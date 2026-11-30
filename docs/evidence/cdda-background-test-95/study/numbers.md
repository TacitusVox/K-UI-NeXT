TEST 95 READING CHECK: the Test 94 console numbers against the code (`baed8c8a`, read-only)

**How I worked**
- **Ran:**
  - Scratch host scenarios. They use a copy of `tests/test_toy_cdda_output.c` with my own `main()`, way 11111, linked against the unchanged `src/loader/toy_cdda_output.c`. Log: `<scratchpad>/t95study/reading/host/run1.log`
  - Cross-compiled object sizes. I built `toy_cdda_output.o` and `vmu_native_passive.o` with Test 94's flags (`BUILD_ID=000000000095`), unchanged and with scratch counters. Results: `<scratchpad>/t95study/reading/sizes.txt`
  - Worktree removed. No tracked file changed. No module build.
- **Read:**
  - the output, card, aux-card, player and report-save sources;
  - `reports.txt` of Tests 93 and 94;
  - Test 94's `study/driver.md`, and the 1.80d.2 section of `t94study/cmds-all.log` (driver model; I did not rerun it).
- **Inferred:** everything marked [inf].

## 1. The split of RST

The restart sites in `toy_cdda_output.c`:

| Site | Line | Spends rearms | Counter | Slot 000 | Slot 001 |
|---|---|---|---|---|---|
| ring run dry | 1564 | no | UND | 8 | 3 |
| key dropped | 1474 (FLAP 1473) | only if under 1 s into the ring | DRP | 0 or 1 (DRP 1) | 0 |
| fix-up moved (+04/+0C/+18) | 1500 (FLAP 1499) | yes | none (FIXES is at least this) | **76 or 77** | **16** |
| bytes lost in a fill | 1393 (PRIME), 1431 (RUN) | no | none | **0** | **0** |
| clock not borne out | 1549 | yes | CLK | 0 | 0 |
| ring lost | 1343 | yes | LOST | 0 | 0 |
| non-AUDIO64 broken fill | 1599 | – | – | unreachable (return at 1597; family 5 throughout, 1 place) | unreachable |
| total | | | RST | 85 (0x55) | 19 (0x13) |

**The split can be told: broken fills are 0, so your last bullet is refuted [code].**
- `O.broken` is set only at 1085-1087 (an offset other than `O.got`) or 1092 (`feed()` short).
- **A short feed** needs `pour()` to come up short: its `drain()`/`budget()` must fail or it must fault (349-359, 989-998). That leaves `b->ok` false, and `bus_end` then counts a timeout (1624). SKIP is 0 in both slots, so timeouts and faults were both 0.
- **An offset gap** needs the card's sink and `O.got` to part. They cannot:
  - The aux writes the sink only contiguously (`toy_cdda_aux_card.inc:103`; otherwise REFUSED and counted).
  - It resets the sink only for a new segment (:232), and its state only at init (:53-55, `native_readahead_aux.c:263`).
  - The worker hands the sink on in order (`toy_cdda_card.c:146-148`).
  - `O.got` restarts with the segment (1109).
  - The only other writer of `O.got` is the gap/refused path (1178-1187), and a refusal is counted (1207). Refusals are 0 in the LOST row, and CD C REF is 0.
- **The stream's parse stops all became re-reads**, never bytes out of order (`aux_card.inc:292-296`). RR is exactly holed + bad CRC + lost token: 949 = 946 + 2 + 1, and 442 = 441 + 1. They feed dry rings, not broken fills. Test 93 slot 001 is the same: RST = UND = 15, with RR 2751 = 2743 + 3 + 5.
- **The one drop decides 76 or 77.** If it came under 1 s into its ring as the ninth rearm, it was itself a FLAP; then the fix-ups are 77.

## 2. What FIXES counts

**Counted [code 1481-1497]:**
- In each RUN look, after `held()` for that side, five registers: +04, +0C, +18, +20 and +24. Their low 16 bits are compared with what the output wants: plane low, 12224, 0, 0 and `O.level`.
- The count is made at 1487, before the write at 1488. With SKIP 0, every counted register was written back.
- +04, +0C, +18 and +20 count whenever they differ.
- +24 counts only when it differs from both `O.level` and `level_set`.
- Only +04, +0C and +18 set `moved` (1495), which leads to the restart or FLAP.

**Your level/send question:**
- **Send (+20)** has no `level_set` exception: any non-zero value counts.
- **Level/pan (+24)** equal to `level_set` is rewritten without a count. That is the output following the CD mixers (MX).

**Host S3 confirms (one look each, ran):**

| Write in the look | FIXES | Restarts |
|---|---|---|
| send | +1 | 0 |
| game level/pan | +1 | 0 |
| CD mixers changed | +0 (register rewritten) | 0 |
| send to all 64 channels (0x80/0x85/0x9A) | +2 | 0 |
| pitch on both channels | +2 | 1 |
| pitch + send + level on one channel | +3 | 1 |

**Not counted:**
- writes during PRIME, OFF or SILENT (`key_on` rewrites +04..+44 at 725-735; SILENT looks read no register);
- several writes between two looks (they count once);
- a value written equal to ours;
- registers +08, +10, +14, +1C and +28..+44. No 1.80d.2 live command writes those (cmds-all.log).

**What FIXES cannot tell:** which register or side, the values, how many per look, or whether the look restarted, went FLAP, or ended in a take or drop on side 1. Side 0's fixes are counted before side 1's `held()`.

**Bounds:**
- Slot 000: at least 76 of the 160 are moved registers in restarting looks, plus 1 per FLAP look. That is about 1.9-2.1 per moved look.
- Slot 001: at least 16 of 55, about 3.1-3.4 per moved look.

**Correction to your reading** [read: model log; inf]. In 1.80d.2 only 0x98 and 0xAC write +18 without a play. +04 and +0C are written only by plays (0x93, 0x9C, 0xAD), which set the playing byte first, so they show as a take. The exception is a play landing inside one look, which is bounded by TK.
- So the "moved" registers are almost surely **pitch**.
- Two or three fixes per moved look fits pitch arriving with +24 and/or +20: a per-frame 3D-style update.

## 3. How many FLAP stops

**The facts [code/report]:**
- **Where starts happen:** rearms is set to 0 only at 1288-1291, on a new generation or after `started` was set to 0. `started` goes to 0 at 1267-1269 when the drive is not PLAYING.
- **Pauses end starts; they do not make them.**
- **Returns do not reset rearms** (`back()` 1238-1248). Host S2: 4 restarts, then a take and its return, then 4 more gives rearms 8; the ninth is a FLAP.
- **Starts are at most PLAY + PLAY2 + RELEASE.** The generation byte 0x0C equals 10 plays + 2 ends, with LOST 0, REF 0 and no STOP/SEEK.
  - Caveat: a TMU0 profile excursion (1641-1645) also ends a start. The player's LOST 0 over 37,155 queries makes that unlikely.
- **Every key-on (739) ends a prime entered from OFF.** OFF is entered only by a restart (1160), a return (1246) or the not-PLAYING stop (1268).
  - So KEY ≤ (starts that keyed) + RST + RT.
  - Test 93 slot 001 is exact: 24 = 9 (8 PLAY + 1 RELEASE) + 15.

| | Slot 000 | Slot 001 |
|---|---|---|
| Starts possible | 10 + 0 + 3 = 13 | 2 + 0 + 2 = 4 |
| Starts that keyed (KEY − RST − RT) | at least 9 | at least 3 |
| Rearm-spending restarts | 76-77 | 16 |
| Starts holding them (at most 8 each), plus the last start (rearms 0 at the save) | at least 10 + 1, so 11-13 starts | at least 2 + 1, so 3-4 |
| Average restarts per start with restarts | 6.3-7.7 (cap 8) | 5.3-8 |
| FLAPs possible | **0-9** | **0-2** |
| If every start with restarts reached the cap | 9 × 8 = 72, plus 4-5 in one more start | 8 + 8 (forced if only 3 starts) |

**Signature of one FLAP episode** (host S1, ran; pitch written every 20 ms after a return):
- RST +8; KEY +8 after a return, or +9 from a new start; FIXES +9 or more; TK and RT unchanged.
- In the model the FLAP came 340 ms after the writes began. Writes during the FLAP silence add nothing.
- A release brought the music back 40 ms later, and the next FLAP came at 380 ms.
- A save during a FLAP would read ST = 0x00099573. Both saves read 0x502, so neither caught one.

**The owner's account, against each explanation:**

| | FLAP | Long lent hold | Key-on race (stuck 62) |
|---|---|---|---|
| "dies" | yes: the 8 restarts come as a stutter, then silence until the play changes | yes | poorly: channel 62 keeps looping the 277 ms plane on one side (`quiet` keys off only the non-busy side, 700-705), and a game sound is lost |
| Back briefly after pause/unpause | yes: the release starts a new play with rearms 0 (S1) | yes, if the pause stops the game's loop and the game takes 62 again soon after | only if the pause frees 62 |
| Counters per episode | RST +8, KEY +8/+9, FIXES ≥ +9, no TK | TK +1, a take without a return (TK − RT = 2 / 0) | TK +1 without a return |

## 4. Test 93's 7 takes

**Yes, the writes could have been there unseen [code].**
- Without RETURN, a take is SILENT for the rest of the play, and SILENT reads no register. The fix-up runs only in RUN.
- Test 93's 483 s of RUN covered only each play's start up to its first take (7 of 9 plays had one), plus its one release.
- Its 0 fixes and RST = UND rule the writes out of those periods.
- At Test 94's rate there would have been about 200 moved looks in 483 s [inf].
- So the writes depend on something absent there. The simplest condition is that the game used 62 earlier in the play [inf]. A different mission cannot be excluded.
- Takes per minute of music support this: 0.9 in Test 93 against 4.6 in Test 94 [report; inf].

## 5. What the next round must measure

These should be read-only, under the new switch:
- **M1:** FLAP stops, by site (1473 drop, 1499 fix-up).
- **M2:** moved looks (the RST split, no longer inferred).
- **M3:** which registers changed: a 10-bit mask (5 registers × 2 sides), or counts.
- **M4:** time silent by reason: FLAP, and takes without a return (2^16 ticks).
- **M5:** moved looks before and after a return in the same play.
- **Optional:**
  - the starts and the highest rearms reached;
  - a "stuck" look: channel 62 still names the ring, keyed on, while its byte reads 0xFF;
  - the CD's playing time (PJ also counts paused and ended time, player 378-384).

**Room (measured on objects, before link alignment):**

| Measure | Output text |
|---|---|
| M1 | +12 |
| M2 | +24 |
| M3 (mask) | +24 |
| M5 | +52 |
| M4 (FLAP time only) | +48 |

- Two state words cost +8 bss.
- Two more fields on the CD W row (3 of its 6 places used) cost +16 report text and +4 rodata.
- All five together: about 188 bytes. M1-M3 with the two fields and two words: about 88 bytes.
- The worker has 0 free bytes (3 bytes of text slack), so all of it must be found first.
- The report file has room: 1,012 bytes for rows, and slot 000 used 722 (290 free). Existing rows have 5 spare places: CD W 3, the ST/RT row 1, the HB row 1.
- DRP's high half (rekeys, 0 in Tests 93 and 94) could carry M1 without a new field. That is a design choice, and the tool would change.

## Ranked explanations

1. **FLAP from the game's per-frame live-parameter (pitch) writes to an idle 62/63, after it has used that port.**
   - For:
     - at least 76 fix-up restarts, with 0 broken fills;
     - they must spread over at least 10 of at most 12 starts at 6.3-7.7 each, against a cap of 8;
     - slot 001's 16 fits 8 + 8;
     - the release reproduces the owner's "came back briefly" (S1);
     - Test 93's null result;
     - the owner heard no short breaks (bursts);
     - music fell to 184 s in 1,277 s, against 483 s in 1,030 s.
   - Against:
     - no counter records a FLAP;
     - F = 0 is arithmetically possible;
     - the CD's playing time is unknown.
2. **A long lent hold.**
   - For: 2 takes without a return in slot 000; it fits the pause story if the game re-takes 62 after unpausing.
   - Against:
     - at most 2 episodes, and none in slot 001;
     - returned holds were short (4.53 s and 3.52 s);
     - it does not explain the 76 + 16 restarts.
3. **The track's own end (repeat byte 00; 2 and 1 ends).**
   - Against: a RELEASE ignores an ended play (player 289-301), so pause/unpause would not bring it back.
4. **The key-on race (stuck port).**
   - Against:
     - the window is well under 1 ms per key-on, over 106 key-ons, at about 0.08 plays of 62 a second: under 0.01 expected;
     - it would leave an audible loop on one side, not silence.

**Unresolved:**
- the number of FLAPs;
- the registers and their values;
- whether the writes follow takes;
- the time silent by each cause.

All of these need M1-M5.
