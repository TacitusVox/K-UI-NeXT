# Test 94 (RETURN): code design, study only

**Scope.** Nothing in /home/user/K-UI-NeXT was edited. HEAD is bef2517a and the tree is clean. I built in a scratch worktree, `t94study/wt`, and removed it afterwards. The other worktree in that folder, `t94study/dry`, is the companion driver study's, not mine. Line numbers below are HEAD's unless marked "scratch". Prototype files are kept in <scratchpad>/t94study/:
- `proto-v9-source.diff`: the recommended design (output, header, report, Makefile).
- `proto-v9-tests.diff`: host scenarios and the report test.
- `proto-v10-newplay-option.diff`: option for open question 2.
- `tool-sketch.py`: the report tool's new lines.
- `room.sh`, `measure.sh`, `earlier/summary.txt`: the measuring scripts and results.

**Result.** The recommended design fits, but with no aligned room left.
- Worker text grows from 49,236 to 49,332 bytes; bss stays 24,384.
- Free room drops from 96 bytes to 0. What remains is 27 bytes of text slack inside the last 32-byte step and 4 bytes of bss slack.
- The module grows from 349,228 to 349,324 bytes.
- The auxiliary, both residents, worker.bin and the SD profile keep their bytes.
- `toy-wire-linked-check` passes. The output is 296 bytes deep of the 768 it is given (Test 93: 300). The auxiliary's stack figures are unchanged at 1040/1096 of 1776.
- It fits only with three removals under the switch (f) and RT in RING's place (e).

## a. State
**Choice.** "Lent" is not a new phase or flag. It is phase SILENT with reason TAKE and family AUDIO64. The gate checks the family, so MANATEE and NAMIHEI takes still end the play.
- The reason is cleared at the return (`O.why = 0`). Under the switch, O ST's reason therefore means the current silence's reason, and a later FLAP, RING or end of play in the same play records its own reason.
- At a take the reason is always 0. Every other silence is final for its play, and the clock's reason only arises with the play OFF and is reset at :1206-1211.
- The take's TMU0 count goes into `O.key_tick`, and the count at the last look that found a port busy into `O.played_tick`. Both are dead outside RUN and are rewritten at the next key-on (:695, :1335) before anything reads them, so no new bss is needed.
- Alternatives, not measured: a LENT phase 4 needs `>= SILENT` at :1192/:1196 and a new PHASE name; a flag costs 4 bss plus clearing.

**Paths in and out:**

| Path | Where | What happens |
|---|---|---|
| Take by playing byte | :1232-1236, in OFF, PRIME or RUN (a take during PRIME is this one) | `++takes`; both ticks set from `O.last_tick` (this heartbeat's count, set at :1572); `stop(SILENT, TAKE, 1/2/3)` as now: what is still ours is keyed off (:675), the game's channel is never touched; drive let go (:1094) |
| Take by another address | :1371-1376, RUN only | Same, detail 4 or 8 |
| Lent heartbeat | SILENT branch :1192-1205 | `quiet()` (does nothing once keyed off), then `back()`; card released as now (:1199) |
| Return | Next heartbeat's OFF path (:1206-1293) | Same play, no reset. `drive_now()` finds the play over → SILENT, reason 0, no second return. A byte busy again → a take again. Guard lost → `lost_guard`, restart, place again. PRIME holds the drive; key-on at the next heartbeat's start (:1305) |
| Pause, new play or play ended while lent | `wanted` false → :1193-1195 | `stop(OFF)`, `started=0`; the next play's reset clears the reason; a port still busy there is a new take (TK+1) |
| Another driver or ARM reset while lent | `owned()` returns 0 → `family=0` (:1189) | Gate fails; silent for the rest of the play, as in Test 93 |
| Clock out of profile | :1552-1556 | Treated as a pause |
| Terminal | :1589 | `keyed` is 0 while lent, so nothing happens |

Sketch (scratch, measured):
```c
#if KUI_TOY_CDDA_RETURN
static const bool both[2] = {true, true};          /* PRIME's :1319 shares it under the switch */
static void back(struct bus *b, const bool busy[2]) {
    const uint32_t now = O.last_tick;
    if(busy[0] || busy[1])O.played_tick = now;
    else if(O.played_tick - now >= KUI_TOY_CDDA_RETURN_HOLD) {
        if(!off(b, both))return;                   /* one execute strobe */
        O.back += 1u + ((O.key_tick - O.played_tick) & ~UINT32_C(0xffff));
        O.why = 0u;
        O.phase = KUI_TOY_CDDA_OUT_OFF;
    }
}
#endif
/* :1197 */ else { quiet(b, busy); if(O.why == KUI_TOY_CDDA_OUT_WHY_TAKE && O.family == KUI_TOY_CDDA_FAMILY_AUDIO64)back(b, busy); }
/* both take sites, before stop() */ O.key_tick = O.played_tick = O.last_tick;
```
`busy` is {true, true} whenever the records were not read (state ≠ 1), so an unproved driver, a hybrid or no driver never returns.

**The key-off strobe at the return is required.**
- The driver's end of a one-shot writes register 0 &= 0x87FF with no execute strobe. The Test 93 helper's log `t93read/check64c.log` shows "reg0 writes 62=0, playing byte 62 00" in all 18 standalone builds. The companion study's `t94study/after-all.log` (its work in progress, not my run) shows "strobes none" after the end.
- So the game's channel stays keyed inside the chip, and "a key-on starts only a channel that is keyed off" (:52-54).
- Without the strobe, the host model fails at the check that both channels started together. Any execute strobe with both key bits clear is enough, so keying off only one channel is an equivalent mutation that the tests rightly do not catch.

## b. Return test
Where it runs: in the SILENT branch, after `owned()`'s reads (:1183-1191) and before the lent heartbeat's only card visit, the release at :1199. The key-off stores also come before it. Rule F1 held in every new scenario (no chip read behind a card visit). Lent heartbeats run at CADENCE (:1560-1570), so the hold-off is resolved to about 17 ms.

Choices, as compile-time parameters:
- **A (default):** both playing bytes 0 (the same records() read as admission, :498-507) at every look for `KUI_TOY_CDDA_RETURN_HOLD`, then the strobe. No extra reads.
- **B (`RETURN_KEYS=1`):** A, plus both channels' register-0 key bits clear (two reads). Costs +56 bytes, which does not fit without removals. It only guards against a sound keyed while its byte stays 0. No AUDIO64 command is known to do that, and all 8 console takes were detail 1. Under A, such a stray key is keyed off by the return's strobe, as Test 93 already does at any key-on (:1318).
- **C:** A, plus ports 60 and 61 free (the low half of the word records() already reads). About +48 bytes; not recommended.

**Hold-off recommendation: 1 s** (781,250 ticks, the same as `KUI_TOY_CDDA_HOLD_TICKS`). This is inference.
- **What we know:** the console saw 7 takes in 1,030 s, all on port 62, one of them 18 s into the music. Nothing says how long each hold lasted or whether takes cluster. Toy Commander gives out the lowest free port (docs/cd-audio-corpus.md:149-150), so 62 is reached only when every lower port is busy, a moment that can repeat at once.
- **What 1 s costs:** about one extra second of silence per take, under 1% of the music at the console's rate.
- **Without it:** a burst of takes means a card restart and a prime for every gap, with snippets of music in between.
- **The race:** every return's key-on gives the game's 0x93 on port 62 a chance to land inside our 36 register stores. This race has existed at every key-on since Test 93; the companion study's `retake-all.log` is measuring its window. Returns put key-ons right after the game's use, and the hold-off moves them into quiet. Removing the hold-off saves only 12 bytes.

## c. REARMS
Takes and returns spend none of the play's eight starts and have no limit of their own, as with Test 93's late drops (:1382). The hold-off bounds the rate to one return per second plus a prime. For a game that takes the channel again and again:
- **Counted against REARMS:** the music returns after the first 8 takes of a track at most, then stays off for the rest of it. That is "quit during missions" again, only later.
- **An own limit N:** the same after N takes.
- **Recommended, no limit:** the music plays whenever 62 and 63 have been free for 1 s, is silent through sustained use, and always comes back. Each return costs one card restart and an 18 KB prime.

## d. Card and drive
- **Card:** keep the release on the first lent heartbeat (:1199-1203). The model's card had no stream while lent, and no card visit happens while lent.
- **Drive:** its clock runs on TMU0 on its own. At the return, `drive_now()` (:1069) reckons the sector without moving it. The OFF path holds the play while priming (:1281) and lets it go at key-on (:1332), exactly as a restart does.
- **Limit:** if the take came during a prime, the player's one-second bound (toy_cdda_player.c:252-255) refuses a new hold at a return more than a second later. That ring then lags the drive by up to one prime (about 0.1 s). The scenario passes against the model's drive position.

## e. Report
- **`CD O ST V ID RT N`:** RT takes RING's place. Under SPARE, RING is a constant per family (0xD000, 0x16000 or 0x15000, :595-605), and N's kind byte still says ADPCM in spare memory.
  - RT bits 0-15: returns.
  - RT bits 16-31: the game's holds of the takes that returned, measured from the take to the last busy look, in whole 2^16 TMU0 ticks (83.9 ms each; the half wraps at 91.6 min).
  - Holds ended by a pause, a new play or the save are not counted; TK − RT counts those takes.
- **`CD O HB LONG TICK KB SKIP`:** LV goes under the switch. It can be worked out from MX by levels()'s rule (:711-731), except when MANATEE 2's fallback stood in, which L2's high half counts.
- **Widths** (I ran the scratch report test):
  - Test 93's recipe: 582 / 754 / 989 / 996 of 1,012.
  - RETURN: 575 / 741 / 1,009 / 983. The audio rows are 13 bytes narrower.
  - At "wide", the first movie player's row now fits too, so the check `widest > wide` (tests/test_toy_wire_report.c:628) must take the row count into account.
- **Alternative placement:** RT as CD W's 4th value, keeping RING, costs about +16 bytes (estimated to fit in the slack) and makes the report 1 byte wider than Test 93's.
- **tools/toy_cdda_report.py (:42-58, :69-76):** accept both labels, take the ring's place from the family, and print "the music came back N time(s) after the game took its channels; the game held them X s in all before those returns (Y s a time; whole 83.9 ms steps; holds a pause, a new play or the save ended are not in it)". Print the HB row without levels, and note that the reason is the current silence's. The sketch ran on made-up rows.
- **Snapshot of ports 32-63 at a take:** not recommended.
  - Measured cost: +92 bytes text, +4 rodata, +4 bss, using the packing `(w & 0x80808080) >> i`; free room becomes −96, so about 69 bytes would have to come out.
  - The question it would answer — does the game pick ports by the driver's playing bytes, so that marking 62/63 would steer it away — can be answered on the host from the PAL game's own code, at no room cost.
  - An OR over takes cannot show "every lower port busy at one take"; that needs an AND, or an OR of the inverted bits.
  - A lite version (ports 60-63 from the word already read) costs +56 bytes and leaves free room at −64.

## f. Room (all measured)
Section ends in the worker; free room must stay ≥ 0.

| Build | .text | .rodata | bss | Free |
|---|---|---|---|---|
| Test 93's recipe, relabelled 94 (baseline) | 46,612 | 2,516 | 21,312 | 96 |
| v1: 5 new words, `now` passed, key reads, RT in CD W | +260 | +4 | +32 | −224 (link fails) |
| v3: compact, reused ticks | +184 | +4 | +4 | −96 |
| v4: bytes only, with hold-off | +120 | +4 | +4 | −32 |
| v5b: RT stored in `silence_frames`' slot, RT in RING's place | +84 | 0 | 0 | 0 |
| v6: + shadow and LV removed | +56 | −4 | 0 | +32 |
| v9 (recommended): + key-off strobe, shared array | +80 | −4 | 0 | 0 |

Options measured on v9:

| Option | Text bytes | Free |
|---|---|---|
| RETURN_KEYS | +56 | −32 |
| Full port snapshot | +92 (+4 rodata, +4 bss) | −96 |
| Lite snapshot | +56 (+4 rodata, +4 bss) | −64 |
| v10, key-off before a new play's ring | +48 | −32 |
| No hold-off | −12 | — |

Removed under the switch. These are dead stores or a report-only field, so MANATEE and NAMIHEI behaviour does not change:
- `O.silence_frames += done` (:1030) saves 16 bytes. No report has read it since Test 86, and its slot (header :114) becomes `O.back`.
- `O.shadow = value[0]` (:742) saves 4 bytes. It has been unread since Test 89.
- LV saves 24 bytes of text and 4 of rodata: the three `level_last` stores (:661, :691, :1404) and the report value (:299-303).

Further candidates, measured on v7 but not recommended because they feed open diagnostics: `gap_longest` 12, `fixes` 16, the lead minima 32, the AT/TM bookkeeping 56, `rekeys` 8.

## g. Tests
**Host model, way 11111** (way 1111 with RETURN). Makefile: add 11111 to the ways at :1077, `-DKUI_TOY_CDDA_RETURN=$$(echo $${way}00 | cut -c5)` at :1083, and `--way 11111` at :1090. Two model helpers: `game_sound` sets the port's byte to 0xFF and register 0 to 0x4003 with no strobe; `game_sound_ends` clears the key bit with `&= 0x07ff` and the byte, with no strobe.

Prototyped and passing on v9:
1. **audio64_return** — take on 62:
   - After 0.1 s: TK 1, reason 6, detail 1, 63 keyed off, 62 left as the game's, no stores.
   - While lent: card released.
   - After the end: still lent at 0.9 s; RT 1 at 1.1 s.
   - Then: KEY 2, every frame from the drive's position, RST 0, rearms 0, F1 held, RT 00170001.
2. **audio64_return_both** — detail 3; a re-take within the second starts the second again; RT 00280001.
3. **manatee_keeps_take** — MANATEE 2 stays silent after the record frees, RT 0.
4. **audio64_return_ends** — a play that ends while lent stays silent with reason 0 and RT 1; paused while lent and resumed still busy gives TK 2, then the music returns.
5. **audio64_return_prime** — taken during the prime and the guard overwritten while lent: lost_guard 1, places 2, the music returns.
6. **audio64_return_stray** — a channel keyed with another address while its byte stays 0 (detail 8): the music returns 1 s later and its strobe keys the stray off.
7. **audio64_return_new_play** — fails on v9 at the model's both-started check, which is open question 2. It passes with v10, where way 11111 runs 2,743,467,707 checks.

Way 1111 on the prototype sources gives 2,720,894,385 checks, the same as Test 93's record. Test 93's host checks at :1030, :1831 and :1871 need `#if !RETURN` versions.

Still to add: another driver while lent; a group stop while lent (bytes stay 0xFF until the poll); the hold-off's edge; two returns summing RT; a take across the TCNT0 wrap.

**Mutations** (I ran them, way 11111):
- **Caught, 12 of 12:** no key-off strobe at the return; no hold-off; hold-off 0.5 s; hold-off 2 s; any family returns; reason not cleared; only port 62 watched; take ticks not set; last busy look not kept; never returns; returns spend starts; hold measured to the return.
- **Equivalent, correctly not caught:** keying off one channel only.
- **To change:** Test 93's two LV mutations (tests/test_toy_cdda_output_mutations.py:366-367) need `{"RETURN": 0}`.

**Original images** (`tests/test_toy_cdda_output_audio64.{c,py}`): the existing check passes unchanged with RETURN compiled in (24 images: 18 admitted, 6 refused). Proposed extension:
- `study()` sends the image's own 0x93 for port 62, with the heap-sample parameters `t93read/cmds_all.py` used, and records the byte and the register-0 writes with their execute bits.
- It then runs the poll with the position still, as `check64.py` step 4 does, and records the cleanup.
- Two new harness arguments carry these values; the take is applied at 30 s and the cleanup at 32 s.
- Expected: TK 1, RT 1 within 1.1 s of the cleanup, the reckoning within 8 frames, no late reads.

**Report test:** TEST_NUMBER becomes "94" (:119); the labels (:194, :540-541, :576-578) go through macros; the test value for `O.back` is 0x2b0007, printed "2B0007"; the width check (:628) becomes row-aware. Passes in both builds.

**Byte identity** (I ran all of these):
- Test 93's recipe built from the prototype tree equals HEAD with only the relabel: both 94e196c8…4de8.
- Against Test 93's delivered module (e24ff6b4…28d5, which rebuilds identical): the auxiliary, residents, worker.bin and SD profile are identical. native-worker.bin differs in 1 byte (offset 0x1744, '3'→'4'), its relocations in the 36 bytes of their hash, and the stage in 37 bytes.
- The switch on against off at 77d257cadb52: only the worker, its relocations and the stage differ.
- The installed reader (9dc59fc4…7fd0), Test 83 (06fbddcc…78dc), Test 84 (a629ed21…89ed) and the no-sound build (05e0a519…6b5c) are unchanged.

## h. Suite number
As Test 93 did:
- Makefile :72-75: `TOY_CDDA_ADPCM=1` gives `TOY_WIRE_TEST := 94`, so the target is `retail-toy-test-94.kui`.
- Report :838-842: `test=94u`, with "Test 94: Test 93's with the music's return under AUDIO64 (RETURN)" in the comment's list.
- tests/test_toy_wire_report.c:119 and the tool's docstring ("Tests 84 to 94").

Switch plumbing:
- `TOY_CDDA_RETURN ?= 0` after :50.
- A block after :717 that errors unless AUDIO64 is on and adds `-DKUI_TOY_CDDA_RETURN=1` to `TOY_CDDA_OUTPUT_FLAGS` and `NATIVE_FLAGS`.
- `toy-suite-config` (:739) gets `TOY_CDDA_RETURN=1`.
- `TOY_CDDA_CARD_QUIET` (:917) and `TOY_CDDA_CARD_OFF` (:982) get `TOY_CDDA_RETURN=0`.
- The driver checks at :1135 and :1157 are built with RETURN where the recipe has it.
- The header gets a derived `KUI_TOY_CDDA_OUTPUT_RETURN`, like :10-14.
- tests/test_toy_test_switches.py gets a resolver case like :57.

## Open questions
1. **For the companion driver reading (decides B):** does any AUDIO64 path key a channel without setting its byte, and is a playing byte ever anything other than 0xFF?
2. **A take that ends by a pause or a new play.** This exposure has existed since Test 93; the host model shows it, the console has never measured it. The next ring's key-on does not restart a channel the game left keyed inside the chip, unless some execute strobe came in between (any sound the game starts or stops gives one). v10 fixes it for +48 bytes, which needs about 21 bytes removed (for example the `fixes` and `rekeys` counts). If v10 is not taken, record it as a known limit.
3. **The 1 s hold-off** was chosen without data on hold lengths or clustering. Test 94's RT, TK and hold sum will answer it.
4. **Does the game pick ports by the driver's bytes?** Read the PAL game's code on the host before the "mark the ports" round.
5. **RT leaves some holds out:** holds not ended by a return, and a hold still running at the save, are not counted.
6. **The race** of the game's 0x93 landing inside our key-on stores, which predates this change.
7. **Room after Test 94** is 0 aligned bytes; anything more needs removals.
8. **Report semantics change under the switch:** the reason becomes the current silence's, and RING and LV are gone. The tool must read both forms.
9. **A driver restart while lent** keeps the play silent until the play changes, as in Test 93.
