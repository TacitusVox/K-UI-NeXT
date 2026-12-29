<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Study: CD music group E's 14, the pool and another check

Written 14 December 2026, about 19:30 CST, for the roadmap's group E
([cdda-finish-roadmap.md](cdda-finish-roadmap.md), the 12 December
group table: "The pool and another check", 14 soundtrack discs, "F-1's
rows, then rules as in 1.3"). Docs and host analysis only: nothing was
built for delivery and nothing was packaged. **Not run on a console.**
The first round's spec is
[cdda-group-e-round-1-spec.md](cdda-group-e-round-1-spec.md). The
evidence (scripts, commands and outputs) is in
[`evidence/cdda-group-e-study/`](evidence/cdda-group-e-study/README.md).

It builds on the design notes the roadmap names:
[cdda-groups-b-d-after-e1-study.md](cdda-groups-b-d-after-e1-study.md)
1.3, [cdda-f1-pool-table.md](cdda-f1-pool-table.md) 9 and
[cdda-ef-sizing-study.md](cdda-ef-sizing-study.md); and on the F-1 later
kinds rounds (1, 1b, 2, 3, A1 accepted; 2b being built,
[cdda-f1-later-round-2b-spec.md](cdda-f1-later-round-2b-spec.md)).

Tags: [count] a host count from this study's runs; [program] read in the
owner's programs (addresses and short facts only); [code] K-UI
`24e67e824a4c`'s source (git archive `24e67e82`) or the reader's
(`75805fbd`); [record] an earlier document; [design] a choice made here;
[estimate]; [inference].

## In short

- **The 14** are 14 of the 426 programs, 14 soundtrack discs (4 or more
  tracks each) [count]. Two are refused today at the executable extent
  (4 Wheel Thunder ×2). The other 12 are refused as "SDK not
  recognized" [count: the production launch check, K-UI `24e67e824a4c`
  with the CD music reader `75805fbde542`].
- **Every one fails at least two checks.** None has an F-1 row today.
  The accepted row forms would give the call to 5 of them as they are
  (Re-Volt ×3, Vigilante 8 Second Battle, Cleopatra Fortune), and to
  Vanishing Point ×2 with one row line extended.
- **Re-Volt ×3 is one rule away.** Driver family 2, DIRECT32, a zero
  tail, owner stack, exit family 7: Dave Mirra's accepted shape. Only
  the layout's root call is new. **Round 1** adds one layout rule (D9)
  and three zero-tail rows, K-UI only. Step 0 over the 426: **READY 195
  → 198**, exactly the three; every other row, record and stage answer
  unchanged [count].
- **Round 1 depends on nothing unaccepted.** Not on round 2b, not on S1
  to S4. It carries the zero-tail launch time until S1 to S4 land.
- **Three items need a mechanism with no accepted precedent on this
  route**, marked for a separate study at max effort with the owner's
  go-ahead, not designed here: Vanishing Point's pre-clear of the stage's
  memory; 4 Wheel Thunder's register-fed layout root; Lake Masters'
  13-input layout (a record and reader change).
- **Six fail every exit pass, bare included** (Viva Rock Vegas,
  Vigilante 8 Second Battle, Cleopatra Fortune, Cool Boarders Burrrn
  170, 4 Wheel Thunder ×2). One exit study (high) reads why, before any
  of them gets a round.
- **Estimate:** 3 discs from round 1 (likely); 1 more from round 2
  (Marionette Handler 2, likely); 0 to 4 more after the exit, driver and
  pre-clear studies. In all, 4 to 8 of the 14 [estimate]. The roadmap
  expected 5 to 10.

## 1. The 14

Today's groups come from this study's gate harness (`ge_gates.c`, every
check of the launch check on its own) and the production launch check
(A1's `check4.sh`: round 1b's `route_run.sh`, `SDP=1`, with the reader's
actual file). The harness's record agrees with the launch check in 426
of 426 [count: `outputs/groups-today.txt`]. The launch check reproduces
A1's check 4 exactly: READY 195, UNSUPPORTED 171, POOL_OVERLAP 42,
POOL_SMALL 15, POOL_STAGE 2, READER_TOO_OLD 1; 0 rows differ [count:
`outputs/check4-compare.txt`].

Group E today: 92 programs, 33 with 4 or more tracks. The 33 are these
14, Roadsters ×2 (round 2b), the 16 of E2 (the start-up model does not
reach their call: [cdda-ef-sizing-study.md](cdda-ef-sizing-study.md))
and Idol Janshi wo Tsukucchaou. The 14 are the 9 December split's E3
with 4 or more tracks that fail another check (11), E4's Cool Boarders
Burrrn 170, and E1's Vanishing Point ×2 [record, count]. The early-SDK
discs of the F-1 pool table's section 9 list now fall in F, not E.

| Id | Game | Disc | Size (bytes) | Refused today |
|---|---|---|---|---|
| 1395 | Vanishing Point | PAL, T-8110D-50 | 1,514,304 | SDK not recognized |
| 1396 | Vanishing Point | US, T-8110N | 1,512,224 | SDK not recognized |
| 1398 | Vigilante 8 Second Battle | J, T36501M | 3,556,324 | SDK not recognized |
| 457 | Viva Rock Vegas | PAL, T-45003D50 | 1,581,356 | SDK not recognized |
| 663 | Lake Masters Pro Dreamcast Plus | J, T42401M | 1,113,092 | SDK not recognized |
| 715 | Marionette Handler 2 | J, T2204M | 1,650,382 | SDK not recognized |
| 962 | Re-Volt | PAL, T8107D-50 | 2,940,068 | SDK not recognized |
| 963 | Re-Volt | J, T-8101M | 2,940,484 | SDK not recognized |
| 964 | Re-Volt | US, T-8109N | 2,937,156 | SDK not recognized |
| 1440 | Sega Dreamcast Browser 2.62 | US, MK-51142 | 3,604,480 | SDK not recognized |
| 007 | 4 Wheel Thunder | PAL, T-9706D-50 | 3,662,048 | executable extent not proved |
| 008 | 4 Wheel Thunder | US, T-9708N | 3,661,856 | executable extent not proved |
| 156 | Cleopatra Fortune | J, T16603M | 558,756 | SDK not recognized |
| 170 | Cool Boarders Burrrn | J, T36901M | 1,360,672 | SDK not recognized |

## 2. Every check each one fails

The launch check stops at the first failing check, so it shows one. The
gate harness runs each check on its own: the extent, the driver, the
layout, the heap scans, the call, the release, the exits (bare, first
pass, rule pass, data-word proof), and the pool refusals. Where the call
is not proved, the start-up model's first heap call stands in for it
(the F-1 study's `model-base.jsonl`), so the later checks still run.
That is "each check removed in turn", on the host only [count:
`outputs/gates426.jsonl`; layout traces `outputs/why-layout.jsonl`; row
fields `outputs/rows14.jsonl`].

"Pool" means the model's call: no POOL_OVERLAP, POOL_SMALL or POOL_STAGE
refusal unless the table says so. "Stack" is the owner-stack rule on the
model's stack pointer.

| Id | Extent | Driver | Layout | Heap | Call | Release | Exits | Pool, stack |
|---|---|---|---|---|---|---|---|---|
| 1395, 1396 | ✓ | family 1 | ✗ (3.2) | syMalloc 2.01 (family 5) | ✗: a plain site, refused by row line 2 (family 5 without a zero tail) | ✓ | ✓ first pass, family 4 | pool `8C900000`+`6F0000`; stack ✓. The game writes all of `0CE00000`–`0CFF0000` before its call [record: F-1 study `tables.txt` 3] |
| 1398 | ✓ | incomplete (−3) | ✗ (no driver) | DIRECT32 | ✗: a plain site; a zero tail of 131,044 bytes | ✓ | bare ✗ | pool `8C354400`+`CA7C00` overlaps the file (the zero tail); sp `8CFFFF8C`: the top-window reserve ✓, as Vigilante 8 Second Offense |
| 457 | ✓ | family 1 | ✓ (D2) | TAIL32 | ✗: `JSR @R13`, its slot loaded 80 bytes before, into R13 | ✓ | ✗ in every pass, bare included | ✓; stack ✓ |
| 663 | ✓ | family 1 | ✗: the variable form with count 13 | TAIL32 | ✗: a plain site, but the slot has a second load (row line 7) | ✓ | ✓ first pass, family 1 | ✓; stack ✓ |
| 715 | ✓ | family 1 | ✗: the variable form with R0 as both count and target | TAIL32 | ✗: a wrapper (the slot's load is in another function) | ✓ | ✓ through the data-word proof, family 2 | ✓; stack ✓ |
| 962, 963, 964 | ✓ | family 2 | ✗: the uniform root as a function's entry (3.1) | DIRECT32 | ✗: a plain site; a zero tail of 131,044 bytes | ✓ | ✓, family 7 (962 through the proof, 963 and 964 first pass) | the pool ends at `8D000000` and overlaps the file (the zero tail); stack ✓ |
| 1440 | ✓ | family 1 | ✗: an FPSCR save and AND inside the root's window | TAIL32 | ✗: the model does not reach the call | ✓ | ✓ first pass, family 9 | not known (no call) |
| 007, 008 | ✗ | family 1 | ✗: a register-fed root (3.6) | TAIL32 | ✗: a wrapper (slot load `8C01A9EE`, call `8C015D82`) | ✓ | ✗ in every pass, bare included | pool `8C3A6100`+`C41860` (PAL); stack ✓ |
| 156 | ✓ | none (0): no driver family; library build 2000.07.11 | ✗ (no driver) | TAIL32 | ✗: a plain site (load `8C03B4CE`, call `8C03B4DA`) | ✓ | bare ✗ | pool `8C18C940`+`E736C0`; stack ✓ |
| 170 | ✓ | family 2 | ✓ | ambiguous (−2): two slots, DIRECT32 | ✗ | ✗ (no heap) | bare ✗; no exit pair in any pass [record: round 2b's spec] | not known |

The comparison programs give what the harness should: Vigilante 8
Second Offense ×2, Star Wars Demolition and Dave Mirra ×2 show a row, a
zero-tail row and a record; Fushigi no Dungeon shows layout ✓, exits
through the proof, and no call [count].

## 3. What each needs

"Accepted row form" means a start row as K-UI's `start_rows[]` and its
eight-line check (`start_row_call`) accept today, with the zero-tail
form of round 1 and 1b. No program here has a row yet.

| Id | Accepted row form covers the call? | New rule(s) | Unaccepted work it depends on |
|---|---|---|---|
| 962, 963, 964 | **Yes**: plain, DIRECT32, zero tail, as Dave Mirra | Layout rule D9 | None (round 1) |
| 715 | No: a wrapper. pd 1.07 round 4's wrapper form is accepted for syMalloc 1.01 only | Layout rule D11 (D1 with R0); the wrapper form on TAIL32 | None |
| 1395, 1396 | Almost: plain, but family 5 without a zero tail (line 2) | Layout rule D10 (D2's delay slot writing R8); row line 2 for family 5 without a zero tail; **the pre-clear** | The pre-clear: new on this route (4) |
| 457 | No: lines 4 and 5 (far, callee-saved R13) | A far-register row form; **an exit rule** | The exit study |
| 1398 | **Yes**: plain, DIRECT32, zero tail, the top-window stack, as Vigilante 8 Second Offense | **The driver** (incomplete); **an exit rule** | The driver study; the exit study |
| 663 | Almost: plain, but a second load of the slot (line 7) | **The 13-input layout** (record and reader); the second load's reading | A new record field (4); round 2b for the second load, if it is a restart |
| 170 | No: two slots | **An exit rule** | Round 2b (its call row for 169 is 170's heap side); the exit study |
| 156 | **Yes**: plain, TAIL32 | **A driver family**; the layout; **an exit rule** | The driver study; the exit study |
| 007, 008 | No: a wrapper | The extent; **the register-fed root** (4); the wrapper form on TAIL32; **an exit rule** | The register-fed root: new (4); the exit study |
| 1440 | Not known: the model does not reach the call | The FPSCR layout; a model that reaches the call | Per title; last |

**S1 to S4** (the zero-tail launch time;
[cdda-s1-zero-tail-cache-spec.md](cdda-s1-zero-tail-cache-spec.md)): no
admission here depends on them. Each zero-tail program (Re-Volt ×3, and
Vigilante 8 Second Battle later) launches as slowly as Dave Mirra until
they land. S1 (the stage's check in a cached scope) and S4 (the stage
reuses the first proof's family) are generic. S3 (K-UI keys zero-tail
records) is generic if written over every listed row. **S2** was sized
on prefixes that are whole SHA-256 blocks ("both prefixes are a multiple
of 64 bytes": [diagnosis](evidence/cdda-f1-later-round-3/console-2026-12-14/diagnosis.md)
S2). Re-Volt PAL's prefix is (2,809,024 = 64 × 43,891); Re-Volt J's
(2,809,440) and US's (2,806,112) are not, by 32 bytes [count]. S2's spec
must either finish a partial block from a copy of the state, or leave
those two out.

## 4. The rules, grouped

### 4.1 Layout continuations (K-UI only)

The layout rules D1 to D4 are accepted machinery: each is a final pass
of the layout proof, tried only where no earlier pass found one, with
its own repeat key ([cdda-groups-c-d-study.md](cdda-groups-c-d-study.md),
Round D-1). The reader replays K-UI's record and never runs the layout
proof for driver families 1 and 2, so a layout rule needs no reader
change [record]. Three more fit that pattern:

- **D9, Re-Volt ×3** [program, design]. The root call is the whole entry
  of a function: R14 pushed, RX loaded into R5, the upper wrapper into
  R1, PR pushed, TX into R6, mode zero into R4, `JSR @R1`, and
  `MOV R15,R14` in the delay slot. The reviewed continuations want mode
  zero in the delay slot and the three loads straight before the call,
  so the two pushes stop them. The pushes and the delay slot write only
  R15, R14 and the stack, never R4, R5, R6 or R1, so the call still
  receives exactly the three literals and mode zero. The function is
  named by one image word and called once (`called_once`, the tail and
  leaf roots' check), so there is no second way into the window.
  Designed and prototyped: round 1's spec, 3.2. It also finds the layout
  of the Re-Volt demo disc (961, 1 to 3 tracks), which stays refused at
  its call [count].
- **D10, Vanishing Point ×2** [program, inference]. The reviewed
  continuation after a prior call, with the standard load order; only
  the prior call's delay slot is `MOV #8,R8`. Like D2's store, it writes
  no argument or target register. D10 would be D2's pass with "an
  immediate into R8 to R14" beside "a store". Not prototyped.
- **D11, Marionette Handler 2** [program, inference]. D1's variable
  root after a call with a no-op delay slot, but R0 carries both the
  count (pushed first) and then the upper wrapper. The push comes before
  the reload, so the count pushed is the immediate. D11 would be D1's
  pass with this one register allocation. Not prototyped.

Not in this pattern:
- **Lake Masters' count 13.** The variable form's record holds 12 inputs
  and its bank distance follows the count; the C/D study found the same
  for D6 (6 inputs): "a record and reader change" [record]. A count
  above 12 also needs room in the record. No accepted precedent.
- **4 Wheel Thunder's root.** RX and TX come by register moves from an
  earlier call's R0, not from literals. The reviewed design says no
  inherited register may authorize a buffer [code:
  `uniform_root_registers`]. A new kind.
  *Corrected 25 December 2026:* the buffers come from the game's own heap
  and land on the same addresses at every start
  ([study](cdda-4-wheel-thunder-study.md)).
- **The Browser's root** has an FPSCR save and AND inside the window. It
  could be a continuation, but without a call it gains nothing. Last.

### 4.2 Start rows (K-UI only, accepted F-1 machinery)

- **Plain zero-tail rows**: Re-Volt ×3 now (round 1); Vigilante 8
  Second Battle once its driver and exits are settled. Same form as
  Vigilante 8 Second Offense and Dave Mirra; `whole` set and the
  prefix's SHA-256 [code: `start_rows[]`].
- **Line 2 for family 5 without a zero tail** (Vanishing Point): the
  row's family line allows syMalloc 2.01 only with `whole`. Star Wars
  Demolition's 2.01 rows are accepted [record], so allowing a non-zero
  -tail 2.01 row extends an accepted line. Waits on the pre-clear.
- **A far, callee-saved register** (Viva Rock Vegas): line 4 wants the
  call 2 to 16 bytes after the load, line 5 R0 to R3. A row form whose
  load and call are 80 bytes apart through R13 needs a proof that
  nothing between them writes R13 or leaves the block. Extends accepted
  lines; waits on the exit study.
- **The wrapper form on TAIL32** (Marionette Handler 2; 4 Wheel Thunder
  ×2 later): pd 1.07 round 4's wrapper form is accepted for syMalloc
  1.01 only, one exact shape [record:
  [cdda-early-sdk-pd107-round-4-spec.md](cdda-early-sdk-pd107-round-4-spec.md)].
  Each new wrapper is its own reviewed shape. Marionette Handler 2's
  wrapper was not read in detail here.
  *Corrected 25 December 2026:* 4 Wheel Thunder's wrapper is the form
  accepted for Marionette Handler 2, with one jump more
  ([study](cdda-4-wheel-thunder-study.md)).
- **A second load of the slot** (Lake Masters): line 7 refuses a slot
  with any other PC-relative load. Round 2b's Roadsters form (one slot
  loaded twice, a restart routine) is the nearest precedent, not yet
  accepted. Which kind Lake Masters' second load is was not read.

### 4.3 Exits

Six programs fail every exit pass, bare included: Viva Rock Vegas,
Vigilante 8 Second Battle, Cleopatra Fortune, Cool Boarders Burrrn 170
and 4 Wheel Thunder ×2. The exit rules and the data-word proof are
accepted machinery [record: round 1 of CD music, B2]. Why these six fail
was not read. One exit study (high) reads them together and says which
take an exit rule of the accepted kind. Vigilante 8 Second Battle is
worth reading first: Vigilante 8 Second Offense's bare exit passes.

### 4.4 Drivers

- **Vigilante 8 Second Battle**: the driver found but incomplete (−3),
  as Slave Zero ×3 in the C/D study [record].
- **Cleopatra Fortune**: no driver family. pd 1.09 and pd 1.07 were new
  driver families, accepted [record], so a new family is accepted
  machinery; its reading is a study (high).

### 4.5 New kinds: separate studies, not designed here

Each needs the owner's go-ahead, at max effort, before any spec:
1. **Vanishing Point's pre-clear.** The game writes all of
   `0CE00000`–`0CFF0000` before its heap call: the stage's own memory
   while it waits [record: [cdda-f1-pool-table.md](cdda-f1-pool-table.md)
   9, Fushigi no Dungeon's kind]. A reviewed pre-clear plan exists in the
   source for the disc VMU route (`kui_vmu_native_heap_preclear_plan`,
   `disc_vmu_stage.c`), not for the CD music reader. Support on one
   route does not establish another (AGENTS.md).
2. **4 Wheel Thunder's register-fed root** (4.1).
3. **Lake Masters' 13-input layout** (4.1): a record field and the
   reader's binding.

## 5. The rounds

One behaviour change per source commit; each round one console run, at
most two controls.

| Round | Programs | What | K-UI / reader | Depends on | Discs |
|---|---|---|---|---|---|
| **1** | Re-Volt ×3 | Layout rule D9; three zero-tail rows | K-UI only | nothing unaccepted | 3 [count: step 0] |
| 2 | Marionette Handler 2 | Layout rule D11; the wrapper form on TAIL32 (its reviewed shape) | K-UI only [inference] | round 1's base | 1 [estimate] |
| Exit study | the six of 4.3 | Read why the exits fail; name the rules | — | — | — |
| 3 | from the exit study: Viva Rock Vegas (far-register row), 170 (after 2b) | Exit rule(s); rows | K-UI, and the reader if a rule needs a hook | the exit study; 2b for 170 | 0 to 2 [estimate] |
| Driver study | Vigilante 8 Second Battle, Cleopatra Fortune | Read the drivers | — | the exit study's answer for them | — |
| 4 | from the driver study | Driver, layout, row | K-UI and reader [inference] | driver study | 0 to 2 [estimate] |
| Pre-clear study (max, go-ahead) | Vanishing Point ×2 | Can the CD music stage survive the pre-clear | — | owner's go-ahead | — |
| 5 | Vanishing Point ×2 | D10; line 2 for 2.01; the pre-clear | K-UI and reader | the pre-clear study | 0 or 2 [estimate] |
| Later or never | Lake Masters; 4 Wheel Thunder ×2; the Browser | 13 inputs; extent, register root, wrapper, exits; FPSCR and the model | — | new kinds | 0 [estimate]<br>*Corrected 25 December 2026:* 4 Wheel Thunder needs three K-UI rows for each disc, at high effort; about 0.65 [estimate] ([study](cdda-4-wheel-thunder-study.md)). The Browser never asks for a CD track, so no fix would give it music ([study](cdda-dreamcast-browser-study.md)). |

Round 1 is fully specified:
[cdda-group-e-round-1-spec.md](cdda-group-e-round-1-spec.md). Round 2
needs a short reading of Marionette Handler 2's wrapper before its spec;
it can be written at high effort, since D1 and the wrapper form are
accepted machinery.

## 6. Decisions for the owner

1. **Round 1 as specified:** Re-Volt ×3, K-UI only, on
   `24e67e824a4c` with `75805fbde542`. Or wait and rebase onto round 2b's
   pair once 2b is accepted (a medium-effort amendment; round 1's spec,
   section 0).
2. **Round 1's console control:** one (Dave Mirra PAL) or none. Host
   checks show every other program unchanged, which AGENTS.md accepts
   for a change reaching only named programs. The control's value is a
   same-session zero-tail launch time beside Re-Volt.
3. **The exit study** for the six (high effort, one step). Of everything
   after round 2, it reaches the most programs.
4. **The pre-clear study** for Vanishing Point ×2, at max, on the
   owner's go-ahead. Or leave Vanishing Point for later.
5. **S2's spec** must cover prefixes that are not whole SHA-256 blocks,
   or leave Re-Volt J and US on the slower path.
6. Whether Lake Masters, 4 Wheel Thunder ×2 and the Browser are left
   out of the finish line.

## 7. Not established

- No console run of anything here.
- The exit failures' causes (six programs), the incomplete driver, the
  missing driver family, Marionette Handler 2's and 4 Wheel Thunder's
  wrappers, Lake Masters' second load: not read.
- The stage's own path for D9's records was checked on the host (the
  stage replays K-UI's record; round 1's spec, step 0), not on a console.
- Re-Volt's play past the first heap start, its saves and its own exit:
  not known. The model runs to the first heap call only.
- Re-Volt's gameplay heap use beside the lease: not read. Its pool is
  13.9 MB (`D42340`); the lease is 290,816 bytes [count].

## 8. Model and effort, per step

| Step | Effort | Ultracode | Why |
|---|---|---|---|
| Round 1 build (from its spec) | high | off | a build from a written spec |
| Round 1's rebase onto 2b, if chosen | medium | off | a spec amendment |
| Round 1 console results, recording | medium | off | recording |
| Round 2 reading and spec (Marionette Handler 2) | high | off | accepted machinery (D1, the wrapper form) on a new program |
| The exit study (six programs) | high | off | names failing checks in accepted machinery; may become max if a new exit kind appears |
| The driver study (two programs) | high | off | pd 1.09 and 1.07 are precedents |
| The pre-clear study (Vanishing Point) | max, with the owner's go-ahead | off | no accepted precedent on this route |
| 4 Wheel Thunder, Lake Masters 13 inputs | max, with the owner's go-ahead, if ever | off | new kinds |

No step here is judged to need the strongest model.
