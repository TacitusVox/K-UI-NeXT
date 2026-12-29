<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music group E: the exit study (six programs)

Written 19 December 2026, about 02:00 CST, as the exit study of
[cdda-group-e-study.md](cdda-group-e-study.md), section 5. **Host reading
only. No build of a deliverable. No console run.** Evidence:
[`evidence/cdda-group-e-exit-study/`](evidence/cdda-group-e-exit-study/README.md).

Baseline: branch head `0d51bfe1` (K-UI launch-check sources as installed
K-UI `080868ab4032`); standard CD music reader `78b9fec622e6`;
Expendable reader `1ad3ccc4bb61`; CART reader `be05b52800ec`.

Tags: [code] K-UI's source at `0d51bfe1`; [program] read in the owner's
programs (addresses and short facts only); [count] a host count from this
study's runs; [record]; [estimate]; [inference]; [design] a choice made
here. Host checks are not console results.

## In short

- **Six causes, four kinds** [count, program]:
  - Viva Rock Vegas (457): **no exit work left.** R3's Viva-only island
    already proves its exit and K-UI builds its record today. Only the
    reader's Viva start (bit 20) is missing, and Viva's console reset at
    race start is not explained.
  - Cool Boarders Burrrn (170): **accepted machinery.** An early pair
    plus an ordinary loader whose unused halfword is `0xFFFF`. Rule c
    wants zero there; rule e already accepts `0xFFFF`. "Rule c with rule
    e's fill" admits 170 and no other program of the 426. But 170 also
    needs round 2b's reader switch, which is delivered, not accepted.
  - Cleopatra Fortune (156): **a new pair witness** of the PVR pair's
    form (precedent: rule 21, accepted). It rides with the driver study:
    156 has no driver family.
  - Vigilante 8 Second Battle (1398) and 4 Wheel Thunder PAL and US (007,
    008): **new kinds.** For the owner's decision; not designed here.
- **Round 3 spec: not written.** Neither round 3 program can be admitted
  with accepted machinery alone. Viva needs the reader's Viva start;
  170 needs 2b's `TOY_HEAP_DIRECT` in the standard reader. Section 5
  says what a round 3 would hold if the owner approves.
- **Round 2 landed no code** [record: `32cff4f0`]: Marionette Handler 2
  J (715) is already READY on today's pair and was played on 19 December.

## 1. How K-UI decides an exit (one paragraph)

`exit_discover` [code: `src/core/vmu_native_exit.c`] must find exactly one
exit pair (ordinary, PVR or early; rule 21 for pd 1.07), then its loader
or firmware check or restart, then a census: every `MOV.L` of the syscall
vector `8C0000E0` or the boot entry `8C008300` must belong to a shape it
knows. Then the interior scan: no branch or pointer may land inside a
hook window, unless the data-word proof shows it is data. K-UI tries a
bare pass, a rule pass (families 12 to 22, the reader's word bits 0 to
10), and the data-word proof, with the driver, initializer and release
windows. The study instruments a host copy so each refusal names its
source line [code; `instrument.py`].

## 2. Per program

| Id | Program | Refused at | Cause | Kind |
|---|---|---|---|---|
| 457 | Viva Rock Vegas PAL (T-45003D50) | line 875 bare; 942 with windows; passes with the Viva island | PVR pair alone; a pool word's low half reads as a BSR into the initializer window | Accepted (R3), reader missing |
| 170 | Cool Boarders Burrrn (T36901M) | line 715 | Early pair with an ordinary loader filled with `0xFFFF` | Accepted machinery; needs 2b reader |
| 156 | Cleopatra Fortune (T16603M) | line 658 | No pair recognized: a new PVR-pair arrangement | New witness, precedent rule 21 |
| 1398 | Vigilante 8 Second Battle (T36501M) | line 715, census `8C008300` | A once-only routine calls the boot entry | New kind |
| 007, 008 | 4 Wheel Thunder PAL, US | line 848, census `AC0000E0` | Three more exits in a second library | New kind |

### 457 Viva Rock Vegas

- Program [program]: 1,581,356 bytes, CRC-32 `148A42B9`. PVR pair at
  `8C034F34` and `8C034F6A`.
- Bare pass: line 875, a PVR pair alone needs rule a [count]. Rule pass:
  family 12 [count].
- With the windows (driver `8C03F614`, initializer `8C036B4C`, release
  `8C036CFC`), the rule pass fails at the interior scan (line 942). The
  word at `8C037858` is the low half of the pool word `8C1FB97C` (loaded
  at `8C037762`). As an instruction it is a BSR to `8C036B54`, inside the
  initializer window [program, count].
- Without R3's Viva start, the proof pass fails too: two more pool words
  (`8C038538`, `8C038588`) read as BSRs into the same pool. The island
  proof allows one deferred BRA only (line 351) [count:
  `viva-noviva.jsonl`].
- With today's K-UI (Viva start on), the proof passes family 12 through
  R3's Viva-only island mode, keyed to this size and offsets `0x27858`
  and `0x2785C` [code: `vmu_native_patch.c`; count].
- K-UI's record builds today: exit 12, driver 1, heap 1, call
  `8C0B14D0`, load `8C0B1480` (the R13 far row), tail, proof, layout
  rule 1, Viva [count: `records.jsonl`].
- Today's step 0 says READER_TOO_OLD [record:
  `cdda-r3-merge/outputs/step0-merged.jsonl`]: the standard reader lacks
  bit 20. The host fixture module cannot show READY even with bit 20: it
  lacks the heap-tail capability, and Viva's call is a tail call. R3's
  own step 0 with reader A (bit 20) also showed READER_TOO_OLD [record:
  `cdda-ab-r3-port.md`].

**What earlier Viva work established** [record:
[cdda-ab-r3-port.md](cdda-ab-r3-port.md),
[cdda-r3-merge-spec.md](cdda-r3-merge-spec.md)]:
- The R2 trial reader A reached the menus with music, then reset when a
  race started (17 December). No report was saved.
- R3's probe (drive-status handling) did not settle it. Viva had no R3
  trial slot.
- The R3 merge left `TOY_VIVA_START` out of the standard reader: on hold.
- The exit and row work is done and in K-UI. What is not known is why
  the game reset.

**Should round 3 include Viva?** No; leave it to the owner [design]. The
reset is a console stop whose cause the page does not show: under the
14 December calibration that is max effort, with the owner's go-ahead.
One cheap option for the owner: a diagnostic build with `TOY_VIVA_START`
on and one launch with the report gesture, to get a page.

### 170 Cool Boarders Burrrn (T36901M, V1.002)

- Program [program]: CRC-32 `9807B549`, 1,360,672 bytes. Early pair at
  `8C0C2894`. Ordinary exec loader at `8C0DEA48` with thunk
  `8C0DEAB2`; its seventh call reaches the pair's first routine. The
  loader's unused halfword at +114 is `0xFFFF`.
- K-UI refuses at line 715 (prologues not matched to loaders): rule c
  (family 14, console-accepted on Giga Wing ×3) wants the halfword zero;
  rule e (family 16, accepted on F1 WGP V2.002) accepts `0xFFFF` but
  pairs with an ordinary pair [code, record:
  [cdda-b2-round-1.md](cdda-b2-round-1.md)].
- Prototype "rule c with rule e's fill" [design; `instrument.py --proto`]:
  over the 426 it changes one row, 170 [count: `tabulate.txt`]. It
  passes the rule and proof passes as family 14's shape (entries
  `8C0C2894`, `8C0C289C`, `8C0DEA48`, thunk `8C0DEAB2`), with 2b's heap
  windows too (initializer `8C0C1008`, release `8C0C1168`) [count:
  `cb170-windows-proto.jsonl`]. Today's code still refuses with them
  [count: `cb170-windows-today.jsonl`].
- The heap is the block [record: 2b spec]: two slots, so K-UI's record
  fails today [count: `records.jsonl`]. 2b's prototype had 170's rows
  but left them out. Both need the reader's `TOY_HEAP_DIRECT` (bit 22).
- 2b's reader was delivered on 14 December, not accepted. It played
  169 on a console. It readmits Roadsters, which the owner shelved on
  15 December [record: [accepted-progress.md](accepted-progress.md),
  [shelved.md](shelved.md)].
- 169 (6107174, the other pressing): K-UI's record builds today (exit 7,
  DIRECT32). Refused only because the reader lacks bit 22 [count, record].

### 156 Cleopatra Fortune (T16603M)

- Program [program]: CRC-32 `07C9DEEF`. Two exit routines at `8C0137BC`
  and `8C0137F6`. The body is the PVR pair's with R2 and R3 exchanged,
  plus a load of a global pointer (`8C0874FC`) at the first routine's
  start and in the second's delay slot. Loads: boot entry `8C0137DA`;
  vector `8C0137E6`, `8C0137EE`, `8C013800`. No loader.
- K-UI refuses at line 658: no pair recognized [count].
- Fix: a new pair witness in rule a's arrangement [inference]. Precedent:
  rule 21 (pd 1.07's pair), accepted. That is high effort.
- But 156 has no driver family (library dated 2000.07.11) [record:
  group E study]. The exit witness alone admits nothing. It belongs with
  the driver study, in round 4.

### 1398 Vigilante 8 Second Battle (T36501M)

- Program [program]: CRC-32 `6F076661`. Early pair at `8C043E94`.
- K-UI refuses at line 715: census load of `8C008300` at `8C08F4D4`
  [count].
- The routine at `8C08F4C0` [program]: calls `8C107060`, sets a
  once-only flag at `8C11A6D0`, compares the bytes at `8C00D820` and
  `8C00D821` with `S` and `E`, and if they differ jumps to the boot
  entry through R7. It is not a loader, a firmware check or a restart.
- Unique among the 426 [count]: the other 18 refused the same way have
  different routines. Nearest record: Aero Dancing's unowned boot-entry
  load, classed "a program hand-over, F-2's question" [record:
  [cdda-groups-b-d-after-e1-study.md](cdda-groups-b-d-after-e1-study.md)].
- Its driver is also incomplete (driver result −3) [count].
- **New kind.** Not designed. Max effort, with the owner's go-ahead, if
  ever. Vigilante 8 Second Offense (1399, 1400) has no such load and
  passes bare as family 7 [count].

### 007, 008 4 Wheel Thunder

- Programs [program]: CRC-32 `E20F1DC8` (PAL, T-9706D-50) and `F2B0FA3C`
  (US, T-9708N). Ordinary pair near `8C0BA630`.
- K-UI refuses at line 848 (firmware-exit census) on an `AC0000E0`
  load [count]. A second library sits near the string "IP Ver 1.07
  Build:Apr 27 1999". In it [program]:
  - `8C3865FE` (US `8C38653E`): a timeout routine that calls through
    the uncached vector alias `AC0000E0` with R4 = 0, then returns.
  - `8C38B98C` and `8C38C1E0`: four-instruction exits (vector, R4 = 1).
  - `8C38B968` jumps into `8C00D8AC` (boot area).
- **New kind.** The extent, the register-fed root and the wrapper were
  already new kinds [record: group E study]. Later or never.
  *Corrected 25 December 2026:* the three exits are not in a second library.
  They are in an unused boot sector, 32 KB at the end of the file, and go
  away with it. The other points are not new kinds either
  ([study](cdda-4-wheel-thunder-study.md)).

## 3. By cause

| Cause | Programs | Accepted rule extends? | Effort |
|---|---|---|---|
| Interior hit from a pool word | 457 | Done (R3's Viva island) | none for K-UI |
| Rule c's loader with rule e's fill | 170 | Yes: rules c and e, both console-accepted | high |
| New PVR-pair witness | 156 | Yes: rule 21's precedent | high, with the driver study |
| Unowned boot-entry call, once-only | 1398 | No | max, go-ahead |
| Extra vector exits in a second library | 007, 008 | No | max, go-ahead |

The rest of the 426 that a bare pass refuses fall in the same line
groups (32 at line 658, 19 at line 715 on `8C008300`, …) [count:
`tabulate.txt`]. They are not part of this study.

## 4. The rounds this implies

| Round | Programs | What | K-UI / reader | Depends on | Discs |
|---|---|---|---|---|---|
| 3 (if approved) | 170 and 169 | Family 23 (rule c with rule e's fill); 170's two heap rows; reader `TOY_HEAP_DIRECT=1`; Roadsters' rows withdrawn | both | owner's decision on 2b's reader | 0 or 2 [estimate] |
| Viva diagnosis | 457 | One diagnostic launch with the Viva start | reader | owner's go-ahead; max | 0 or 1 [estimate] |
| Driver study | 156 (1398 is blocked) | Read the driver; the pair witness | — | — | — |
| 4 | 156 | Driver, layout, row, pair witness | both [inference] | driver study | 0 or 1 [estimate] |
| Later or never | 1398; 007, 008 | New kinds | — | owner | 0 [estimate] |

Discs without an owner decision: 0 [estimate].

## 5. Why no round 3 spec, and what it would hold

The task says: if round 3 needs something unaccepted, do not write the
spec. Both programs do.

- Viva: the reader's Viva start, whose console reset is unexplained.
- 170: 2b's `TOY_HEAP_DIRECT`, delivered and not accepted.

If the owner approves bringing 2b's reader switch into the standard
reader, a round 3 for 169 and 170 would be, by commit [design]:

1. Reader: `TOY_HEAP_DIRECT=1` in the standard reader recipe (bit 22),
   rebuilt on the latest accepted reader source.
2. K-UI: withdraw Roadsters' rows, so the shelved title stays refused.
3. K-UI + shared table + reader: exit family 23 (bit 11, one of the free
   bits 11 to 17), "rule c with rule e's fill"; its shape word and
   first window in `include/kui/vmu_native_exit.h`; the reader publishes
   bit 11. B2's pattern: each rule its own family, withdrawable.
4. K-UI: 170's two heap rows from 2b's prototype.

Step 0 should show only 169 and 170 change [inference]. The spec is
high effort; the build is high. The console run: 169 and 170 one launch
each; one control, a Giga Wing (family 14's shape), because commit 3
touches family 14's neighbour in the shared table [design].

**Rebase.** Round 2 landed docs only, so today's pair (K-UI
`080868ab4032`, reader `78b9fec622e6`) is still the baseline. If the
track map or another round lands first, round 3 rebuilds its reader
commit on that round's accepted reader source and takes that round's
accepted step 0 as its baseline [design].

## 6. Decisions for the owner

1. **2b's reader into the standard reader**, with Roadsters' rows
   withdrawn: opens round 3 for 169 and 170. Or leave both waiting.
2. **Viva Rock Vegas:** a diagnosis of the race-start reset at max,
   on the go-ahead (perhaps one diagnostic launch first), or leave it.
3. **Vigilante 8 Second Battle and 4 Wheel Thunder ×2:** new kinds. Max
   with go-ahead, or leave them out of the finish line.
4. **The driver study**, now for Cleopatra Fortune only.

## 7. Not established

- No console run of anything here.
- The prototype rule exists only in a host copy. No reader build, no
  `make test-game-vga`, no `check_gui_lines.py` (nothing was built).
- Viva's reset: cause unknown.
- 170's heap rows: taken from 2b's prototype, not re-derived here.
- Whether 1398's routine is safe to leave in place under a hook: not
  read further (new kind).
- 4 Wheel Thunder's second library: purpose not read further.

## 8. Model and effort, per step

| Step | Effort | Ultracode | Why |
|---|---|---|---|
| Owner's decision on 2b's reader | — | — | owner |
| Round 3 spec (169, 170), if approved | high | off | rules c and e and 2b's reader are accepted or delivered machinery |
| Round 3 build | high | off | a build from a written spec |
| Round 3 results, recording | medium | off | recording |
| Viva reset diagnosis | max, with go-ahead | off | a console stop whose cause the page does not show |
| Driver study (156) | high | off | pd 1.09 and 1.07 are precedents |
| 1398's boot-entry call; 4 Wheel Thunder's exits | max, with go-ahead, if ever | off | new kinds |

No step here is judged to need the strongest model.
