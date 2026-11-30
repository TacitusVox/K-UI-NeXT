# Test 94: critic report and final spec (music takes AUDIO64 channels 62/63 back)

**Bottom line.** The design study's core design holds up: "lent" is the SILENT phase with reason TAKE under AUDIO64, the return test reads the playing bytes only, the hold-off is 1 s, there is no limit, and RT goes in RING's place. I changed three things, each measured:
1. **The key-off strobe moves.** It leaves the return (`back()`) and goes to the start of every AUDIO64 ring under the switch. This also covers a pause or a new play while lent, which the design study left open (its v10, +48 bytes, did not fit).
2. **The return also clears `why_detail`.** This costs 0 bytes.
3. **The take's TMU0 stores go after `stop()`** at both take sites. Placed before it, they break an existing mutation's target text.

The result fits: free room 0, with 3 bytes of text slack left. All host and original-image checks pass. The dry-ring counters are deferred: there is no room for them.

Tags: [ran] = I ran it; [read] = read in code or logs; [inf] = my inference.

## 0. What I ran

**Setup**
- Two scratch worktrees at bef2517a, `t94study/crit` and `t94study/crit2`, both removed afterwards. /home/user/K-UI-NeXT is untouched (clean, bef2517a).
- The owner's driver files were read in place. Only hashes, values and counts were printed.

**Builds and room**
- Test 93's recipe at HEAD rebuilt byte-identical to the delivered module e24ff6b4…28d5, with 96 bytes free [ran].
- Room was measured with a copy of the design study's trick: the stack limit raised 1 KiB, measuring only (`c/measure.sh`, `c/measure2.sh`) [ran].
- I built the design study's v9, then variant X (strobe moved), then the final spec "P1" [ran].

**Checks on the spec build**
- Host model: all 7 ways [ran].
- `toy-wire-linked-check` and `toy-wire-host-tests` (report widths) [ran].
- `toy-cdda-output-audio64-check` and `toy-cdda-output-driver-check` with RETURN [ran].
- A new original-image take check that I wrote: each standalone image's own 0x93 and its poll's end [ran].
- Mutations: Test 93's AUDIO64 set and the new RETURN set on the spec build [ran]. The whole list in way 11111 ran once, on variant X [ran].
- The four earlier recipes and the switch-off byte identity [ran].
- `test_toy_test_switches.py` [ran].

**Driver facts**
- I re-ran the driver study's `exp_end.py` for 1.80d.2: output identical to its log [ran].
- I read its stop, play, command-sweep and retake logs [read].

## 1. Final spec

### 1.1 The change

Under AUDIO64, a play whose channel the game took gets its channels back once both ports' playing bytes have read 0 at every look for 1 s. The ring then begins again from where the drive stands.

Under the same switch, every AUDIO64 ring start first keys both channels off with one execute strobe. MANATEE and NAMIHEI are unchanged: the family is gated, and the driver check gives identical lines.

### 1.2 Switch and Makefile (Makefile.vmu-native-toy-suite, HEAD lines)
- **:50** add `TOY_CDDA_RETURN ?= 0`, with a comment.
- **:73-74** ADPCM builds become `TOY_WIRE_TEST := 94`, so the target is `retail-toy-test-94.kui`.
- **After :717**, a block that:
  - errors unless `TOY_CDDA_AUDIO64=1`;
  - adds `-DKUI_TOY_CDDA_RETURN=1` to `TOY_CDDA_OUTPUT_FLAGS` and `NATIVE_FLAGS`;
  - errors unless the value is 0 or 1.
  - Leave out the prototype's `TOY_CDDA_RETURN_EXTRA` and the RETURN_KEYS/RETURN_PORTS options.
- **:739** `toy-suite-config` gets `$(if $(filter 1,$(TOY_CDDA_RETURN)),'TOY_CDDA_RETURN=1')`.
- **:919-920** (`TOY_CDDA_CARD_QUIET`) and **:982-983** (`TOY_CDDA_CARD_OFF`) get `TOY_CDDA_RETURN=0`.
- **:1077** ways become `… 1111 11111`.
- **:1083** add `-DKUI_TOY_CDDA_RETURN=$$(echo $${way}00 | cut -c5)`.
- **:1090** add a `--way 11111` line.
- **:1135** (driver check) and **:1156-1157** (audio64 check) add `$(if $(filter 1,$(TOY_CDDA_RETURN)),-DKUI_TOY_CDDA_RETURN=1)`.
- **Recipe:** Test 93's plus `TOY_CDDA_RETURN=1`. BUILD_ID is the reader-inputs commit, as in Test 93.

### 1.3 Source (HEAD lines; prototype in `c/test94-spec-prototype.diff`)

**`include/kui/toy_cdda_output.h`**
- After :14, add the derived `KUI_TOY_CDDA_OUTPUT_RETURN`.
- At :114, `silence_frames`' slot becomes `back` under the switch. No new bss.

**`src/loader/toy_cdda_output.c`**
- **After :152:** default `KUI_TOY_CDDA_RETURN 0`, with `#error` unless AUDIO64. The hold-off constant is 781,250 (1 s of TMU0); a plain define is fine.
- **Under `#if !RETURN` (removals, room):**
  - `O.silence_frames += done` (:1030): dead, and its slot becomes `back`.
  - `O.shadow = value[0]` (:742): never read [read: grep].
  - The three `level_last` stores (:661, :691, :1404).
- **After `owned()` (:1175):**
  - `static const bool both[2]`, shared with the PRIME rekey; its local copy at :1319 goes under `#if !RETURN`.
  - `back(const bool busy[2])`:
    - `now = O.last_tick`.
    - If `busy[0] || busy[1]`: `played_tick = now`.
    - Else, if `played_tick - now >= 781250`:
      - `back += 1 + ((key_tick - played_tick) & ~0xFFFF)`;
      - `why = why_detail = 0`;
      - `phase = OFF`.
- **SILENT branch :1197:** `else { quiet(b, busy); if(O.why == TAKE && O.family == AUDIO64) back(busy); }`.
- **Take by byte (:1232-1236) and take by address (:1371-1376):** after the `stop(...)` call, under the switch, `O.key_tick = O.played_tick = O.last_tick;`.
  - Placed before `stop`, this breaks the target text of `tests/test_toy_cdda_output_mutations.py:136-138` ("a used channel written to at the start" → "not applied") [ran].
  - Storing the ticks inside `stop()` instead (P2) saves 20 bytes [ran], but GCC then stops inlining `stop()`. The stack tool's name-keyed graph then confuses it with the player's own static `stop()` and charges the player 184 instead of 88 (a false path; the bound still passes) [ran]. Not chosen.
- **OFF path, right after `if(!wipe(b))return;` (:1272), before the player's hold (:1281):** `if(O.family == AUDIO64 && !off(b, both)) return;`.

### 1.4 State machine

"Lent" means phase SILENT, reason TAKE, family AUDIO64. There is no new phase or flag.

| Path | Where | Result |
|---|---|---|
| In: take by playing byte | :1232, in OFF, PRIME or RUN | `++takes`; `stop(SILENT, TAKE, 1/2/3)`, which keys off whatever is still ours and never touches the game's channel; then the ticks are set; the drive is let go |
| In: take by another address | :1371, RUN only | The same, detail 4 or 8 |
| While lent | each CADENCE heartbeat (:1557-1570) | `owned()` reads; `quiet()` (nothing once keyed off); `back()`. The card is released at the first lent heartbeat (:1199) |
| Out: return | — | Phase OFF, same play. The next heartbeat: drive over → SILENT with reason 0; a byte busy again → a new take (TK+1) with nothing written; a guard lost → `lost_guard`, restart, place again; otherwise wipe (a no-op), strobe, hold, PRIME, key-on at a later heartbeat |
| Out: pause, play end or new play | :1193-1195 | `stop(OFF)`, `started=0`; the next play resets the reason (:1210); its ring start strobes too |
| Out: driver gone or ARM reset | `family = 0` (:1189) | The gate fails: silent until the play changes, as in Test 93 |
| Out: clock out of profile | :1552-1556 | Treated as a pause |
| Terminal | :1589 | `keyed` is 0 while lent, so nothing happens |

Takes and returns spend none of REARMS, and none of them counts as RST.

### 1.5 The return test and Rule F1

**The test.**
- It uses `records()`' single stable read of the word at E0+60 (:504-506). Any non-zero byte is busy.
- The return comes at the first look with both bytes 0 and at least 1 s of TMU0 since the last look that found a byte busy (or since the take's look). Looks are every 1/60 s, so the return lands 1.000-1.017 s after.
- If `owned()` is not 1, `busy` stays {true, true} (:489), so the play cannot return.

**Where it runs.**
- In the SILENT branch, after `owned()` (:1183-1191) and `quiet()`, and before the card-release visit (:1199-1203).
- `back()` makes no bus access, so the release visit stays the last access.
- In the OFF heartbeat, the order is: reads (owned, guards) → strobe stores → hold → PRIME → `levels()` reads → fill (the card visit) → return (:1305). The key-on comes at a later heartbeat with no card visit before it, so F1 holds [ran: the model fails any late read; 0 in every scenario and on all 18 images].

### 1.6 Why the strobe, and why at every AUDIO64 ring start

**What the images do** [ran, on all 18 standalone images on manatee_read's model, with bit 15 reading back 0]:
- The 0x93 for port 62 writes the playing byte first.
- It then writes register 0 twice: 0x8004 (a key-off strobe) and 0xC004 (the key-on strobe).
- When the position stands, the poll ends the one-shot with register 0 = 0x0004, no strobe, and then sets the byte to 0. It ends nothing while the position moves.

**Why the strobe is needed.** After that end, the game's channel stays keyed inside the chip (the MAME-like model of the host test, test :473-489). A later key-on starts only a channel that is keyed off (:52-54), and `held()` reads the key bit as 0, so the PRIME rekey (:1316-1323) cannot see it.

**Why at the ring start.** Putting the strobe there also covers:
- a pause or a new play while lent;
- a first play after the game's one-shot on 62/63, which is a latent Test 93 case.

**Cost.** One extra harmless strobe at each other AUDIO64 ring start, such as restarts after a dry ring.

### 1.7 Hold-off and limits

**Hold-off: 1 s** [inf].
- Test 93 recorded no data on hold lengths or clustering.
- Toy Commander gives out the lowest free port (docs/cd-audio-corpus.md:149-151), so 62 is reached only when 0-61 are all busy.
- The hold-off keeps a return from landing inside a burst, where each return costs a card restart and a prime, and the key-on's race window gets wider.
- The price is about 1 s more silence per take, under 1% of the music at Test 93's rate.
- The mutations pin it: 0.5 s, 0.9 s, 1.1 s and 2 s are all caught [ran].

**Limit: none, and no REARMS** [inf].
- Counting against REARMS would bring "music quits during missions" back after 8 takes.
- The hold-off already bounds the rate to about one return per 1.1 s.

### 1.8 Report and tool

**Rows under the switch.**
- `CD O ST V ID RT N`: RT takes RING's place. Under SPARE, RING is a constant per family (:595-605).
  - Bits 0-15: returns.
  - Bits 16-31: the sum over returns of floor(hold / 2^16 TMU0 ticks), each step 83.886 ms. A hold runs from the take's look to the last look that found a byte busy.
- `CD O HB LONG TICK KB SKIP`: LV dropped.
- O ST's reason and detail are cleared at a return.

**Widths** [ran]: 575, 741, 1,009 and 983 of 1,012 bytes. Test 93's recipe gives 582, 754, 989 and 996.

**tests/test_toy_wire_report.c:**
- `TEST_NUMBER "94"` (:119).
- Label macros at :194, :540-541 and :576-578.
- `.back` test value.
- The width check at :628 becomes row-aware: `widest > wide || rows < wide_rows`.

**tools/toy_cdda_report.py:**
- Accept both labels (:42, :69, :161).
- Ring place from the family: 0xD000 for AUDIO64, 0x16000 for MANATEE 2, 0x15000 for the others.
- Print returns, the total and mean hold, and TK − RT.
- Print the HB row without levels; they follow from MX by levels()'s rule.
- Print UND per minute of music.
- Docstring: "Tests 84 to 94".

### 1.9 Room (measured)

| Build | .text | .rodata | bss | Free | Text slack | Module |
|---|---|---|---|---|---|---|
| Test 93 (and switch off) | 46,612 | 2,516 | 21,312 | 96 | 7 | 349,228 |
| v9 | 46,692 | 2,512 | 21,312 | 0 | 27 | 349,324 |
| X | 46,712 | 2,512 | 21,312 | 0 | 7 | 349,292 |
| **spec (P1)** | **46,716** | **2,512** | **21,312** | **0** | **3** | **349,292** |

- bss slack is 4 bytes in every build.
- The output's stack depth is 296 bytes (Test 93: 300).
- The auxiliary stays at 1,040/1,096 of 1,776 (player 88).
- The stack limit stays at 0xac111400.

### 1.10 Host tests (way 11111)

**Scenarios from the design study** (`proto-v9-tests.diff`): all 7. Its `audio64_return_new_play` fails on v9 and passes with the spec.

**Scenarios I added:**
- A faithful 0x93/poll-end helper (byte, two strobes; end without a strobe). It needs the model's pair check (test :424) exempted while the game holds one channel (`game_owns`).
- A 0x94 while lent.
- Two returns, which sum in RT.
- A first play after the game's sound ended.
- MANATEE 2, MANATEE 1 and NAMIHEI ring starts making exactly the 36 key-on register stores.
- A stray take whose bytes stayed 0 gives RT == 1.
- A hold across the TCNT0 wrap.
- A take at a play's first look: returns 1 s later, not at once.

**Test 93 checks** at :1030, :1831 and :1871 get `#if !RETURN` versions.

**Counts** [ran]:
- Ways 111, 011, 110, 100 and 000 give 1,701,712,379 / 1,689,080,258 / 2,391,167,656 / 1,672,211,304 / 1,662,789,012 — Test 92/93's records.
- Way 1111 gives 2,720,894,385, Test 93's record.
- Way 11111 gives 2,757,457,287.

### 1.11 Original-image checks

- **Existing `toy-cdda-output-audio64-check` with RETURN:** 24 images; 18 admitted, 6 refused [ran].
- **New extension** (prototype in `c/a64take.c` and `c/a64take_run.py`):
  - Records each image's own 0x91/0x90/0x93 and poll end, applies them at 30 s and 32 s, keeps per-side key times, and refuses any store to a channel whose port plays.
  - On the spec, all 18 images give: keys 3, key-ons 7, takes 1, RT 0x00170001, both planes start at one strobe, reckoning within 1 frame, 6,793 looks, 0 late reads [ran].
  - Without the strobe, all 18 fail while the reckoning stays at 1 frame. So the per-side check is required [ran].
- **`toy-cdda-output-driver-check` with RETURN:** the 28 MANATEE-lineage images give result lines identical to HEAD's [ran].

### 1.12 Mutations

**New RETURN mutations** (24, in `c/src/mutations-spec-P1.py`): 23 caught [ran]. Three gaps were found and closed along the way:
- "the address take's ticks not set" survived the design study's scenarios on variant X; caught once the stray-hold RT == 1 check was added.
- "the take's last look not begun" survived on P1; caught once the first-look scenario was added.
- "a used channel written to at the start" no longer applied on variant X; P1's tick placement fixes it, and it is caught in ways 1111 and 11111.

The one survivor, "the strobe's failure ignored", is equivalent in every reachable case [inf]: `off()`'s four stores follow the guards' four reads inside one FIFO burst, so no budget check can fail them. The only exception is right after a first ring's wipe, which no scenario reaches.

**Other mutations:**
- Test 93's 27 AUDIO64 mutations are all caught in way 11111 [ran].
- The two LV mutations (:366-367) get `{"RETURN": 0}`.
- Pre-existing, outside Test 94's change: mutations :115, :116 and :182 change code compiled only without AUDIO64. They survive in way 1111 at HEAD (one confirmed against HEAD's own sources), so the way-1111 step of `make toy-cdda-output-mutation-check` already fails at HEAD. Tag them `{"AUDIO64": 0}` in their own test-only commit.

### 1.13 Preservation [ran]

- **Earlier recipes, byte-identical:** installed reader 9dc59fc4…7fd0, Test 83 06fbddcc…78dc, Test 84 a629ed21…89ed, no-sound 05e0a519…6b5c.
- **Test 93's recipe without the switch:** 94e196c8…4de8. Against Test 93's delivered parts:
  - auxiliary, residents, worker.bin and SD profile identical;
  - native-worker.bin differs by 1 byte (0x1744, '3'→'4');
  - its relocations differ by 36 bytes, the stage by 37.
- **Switch on against off:** only native-worker.bin (49,248→49,344), its relocations (6,408→6,400) and the stage differ.
- **`test_toy_test_switches.py`:** passes. Its resolver already treats `KUI_TOY_CDDA_RETURN` as off; add a resolver case like :56-58.
- **Plus Test 93's verification list:** parts, package, save, integration, drive, card, quiet, window, VGA checks, owner admission, and `check_gui_lines --installed-has 72ffad13`.

### 1.14 Console round

**Setup and package**
- Module-only, for the installed K-UI 8e1161da2808. Same options as Test 93.
- Package: the reader replaced, a blank STREAM.TXT, and Test 93's file (77d257cadb52) in CONTROL/ for going back.
- Diagnostics must name the reader's build and payload CRC32.

**The runs**
- PAL Toy Commander, 20-30 min including at least two missions, a pause or two, and a VMU save and load.
- A repeat launch, 2-3 min.
- Mr. Driller, 3 min.

**Questions**
1. Does the music come back during missions (owner's ear)? RT's low half should be at least TK minus the takes ended by a pause, a new play or the save.
2. How long does the game hold the channels? Mean hold is RT's high half × 83.9 ms / RT's low half; also takes per minute.
3. Do the game's sounds suffer: effects missing, cut or garbled, or a short repeating fragment on one side?
4. Do rings run dry more often now that the music plays through missions? Compare UND per minute of music and L2 with Test 93's 15 in 483 s; also RR per second.
5. Do LOST, CLK, DRP, the AT/TM ratio, the movies and the saves stay as in Test 93?
6. Launch timing, first and repeat (Test 93: 6,547 / 5,072 ms).
7. Is Mr. Driller unchanged? Expect TK 0, RT 0, RST 0, L2 about 4.8-5.0k frames, about 6.4% rebuilt.

**Decisions**
- A regression means going back to the CONTROL file, then isolating.
- If RT stays near 0 while takes keep happening, the "mark the ports" round comes next. That round first needs a host reading of how the PAL program chooses a port.

### 1.15 Dry-ring measurements: deferred

After the change, 0 aligned bytes are free; the only slack is 3 bytes of text and 4 of bss. LOWRR+EARLY needs 64 bytes of room, EARLY alone 28 bytes of code. LOWRR also touches `toy_cdda_card.c`, which MANATEE shares and this round otherwise leaves untouched.

The existing rows (UND, LD/L2, CD W, RR/PIO/WAIT) plus the tool's per-minute figures answer question 4 above.

### 1.16 Known limits (unresolved)

- Whether the game's choice of port reads the playing bytes.
- A game loop on 62/63 that the game never stops keeps the music off until the play changes.
- In the five early builds, a stopped loop whose position never stands keeps its byte at 0xFF (model only).
- Pre-existing since Test 93: a game 0x93 for 62/63 landing inside our key-on stores or RUN fix-ups (retake-all.log (b)). The worst case is a looping stale ring fragment on that channel until the game stops it. A queue-idle check would close it, but there is no room.
- A driver restart while lent keeps the play silent until the play changes.
- Chip unknowns: the key state after a one-shot ends, how KYONEX reads back, release times.
- RT leaves out holds not ended by a return, and truncates each hold to whole steps.
- The report keeps only the current silence's take detail.
- Takes by another address also return after 1 s, and the ring-start strobe keys the stray off.
- After a take during a prime, the player's one-second hold bound (toy_cdda_player.c:249-257) can refuse the return's hold. The ring then lags the drive by up to about 0.1 s.

## 2. What the studies and the brief got wrong

**Design study**
- Open question 2 does not need v10: moving the strobe solves it for +20 bytes, and it fits.
- The return left `why_detail` set, so a play that then ended would show "reason none (detail 0x1)".
- `game_sound()` makes no strobes, so its scenarios never model the 0x93 the strobe exists for.
- Its stray scenario does not check RT; the address-take mutation survived it.
- "All 8 console takes were detail 1": only the current silence's detail is stored, so slots 001 and 002 show one each. The other six takes' details are unknown.
- v9 leaves the RETURN_KEYS/RETURN_PORTS/EXTRA options in the source and Makefile.

**Driver study**
- Its three-step test does not suit this round:
  - The key-bit step adds nothing for the driver's own paths: the end write comes before the byte clear, and the byte is set before any register (shown for all 18 images).
  - The queue step closes a race at the key-on, which has existed since Test 93, not at the return test.
  - Neither fits the room.
- Its "false end" needs at least 1,024 instructions a sample. Above the AICA's 33.8688 MHz clock, 768 clocks a sample, so out of reach [inf].
- Its correction of test :926-931 holds only for ports the game set up. For never-set-up ports, all 18 images' own group stop writes 0x8000, which the model reproduces [ran].
- Its 13/5-builds stop split is correct: 1.80a.3 and 1.80c.2 write 0x8204, 1.80d.2 writes 0x8004 [read].

**Dry-ring study**
- Nothing the spec depends on is wrong. Its room condition (64 bytes) is not met.

**Brief and Test 93's record**
- "Detail 1 … never 63" for all seven takes is an inference, not a measurement (see the design study's point above).
- The record's "key and loop bits clear" holds for 13 builds only.
- The way-1111 mutation-check defect (1.12) is pre-existing.

## 3. Scratch artifacts
All files are in <scratchpad>/t94study/c/:

**Spec prototype against bef2517a**
- `test94-spec-prototype.diff`
- `src/out-spec-P1.c`
- `src/host-spec-P1.c`
- `src/mutations-spec-P1.py`

**Original-image take check**
- `a64take.c`
- `a64take_run.py`

**Logs**
- `a64take-p1.log`
- `a64take-out-x-nostrobe.log`
- `host-p1b.log`
- `mutp1.log`
- `mutall.log`
- `muta64.log`
- `drv-head.lines`
- `drv-p2.lines`
- `pres/`
- `my-end-180d2.log`

**Room-measurement scripts**
- `measure.sh`
- `measure2.sh`