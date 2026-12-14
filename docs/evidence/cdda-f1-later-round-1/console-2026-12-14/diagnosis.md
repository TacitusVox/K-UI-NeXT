# Vigilante 8's stop in F-1 later kinds round 1: diagnosis

Written 14 December 2026, 08:20 CST. Docs only: no build for delivery, no
change to the delivered K-UI `e3690f642191` or to the CD music reader
`005d600b1889` (SHA-256 `d48d8fda…28519d79a8`). The round:
[the spec](../../../cdda-f1-later-round-1-spec.md), its delivery record, and
this folder's [console result](README.md). The scripts and their outputs are
in [diagnosis/](diagnosis/) (section 13).

Tags: [console] the owner's result (the photo and `STREAM.TXT`); [code] the
delivered source at `e3690f64` (`src/`, `include/` and `tests/` are equal
at this commit) or the delivered worker's own build; [record] this
repository's records; [program] the owner's programs read on the host,
statically or with the round's start-up model; [count] a host count;
[inference]; [estimate].

## In short

- **The cause** [console, code, record, program]. The page is the worker's
  refusal at the game's first Maple submission. Before it touches the
  game's controller traffic, the worker proves that the game's controller
  driver is in the state K-UI's record describes. It read the driver's lock
  cell `8C0305F8` and found `AC0305FC`, the uncached (P2) alias of the lock
  byte. K-UI's record says the driver is family 2 (pd 1.46 with a cached
  lock pointer), and for family 2 the proof requires the cached pointer
  `8C0305FC`. So it refused: code 5, result `FFFFFFFD` (the proof's
  POINTER answer).
- **Where the P2 alias comes from** [program]. Vigilante 8's own start-up
  routine stores it at `8C05BA82`, before its heap initializer's call, as
  family 3's start-up does. Family 3 is K-UI's name for exactly this
  arrangement: a pd 1.46 driver whose start-up installs the P2 alias. The
  reader treats it with a coherence gate. But Vigilante 8's start-up is in
  the form Star Wars Demolition's start-up has, and K-UI's family 3 matcher
  knows only one form (MDK2's). None of that form's three anchors matches
  Vigilante 8's code, so K-UI's discovery settles on family 2 without a
  refusal [code].
- **Evidence level: settled.** The page's VALUE is the lock word [console].
  The check that refused, and the pointer it requires for family 2, are in
  the delivered code [code]. Both records say family 2 [record]. The start-up
  model shows the store and when it runs. The delivered proof, compiled on
  the host and run on the model's memory just after the Maple initializer,
  gives the page's four values exactly for both pressings [program, code].
- **Not the cause** [code, console]: the zero tail, the DIRECT32 heap
  (heap family 3), the reserve, the stack rule, the lease and the exit
  family. The worker is armed only after the stage has passed all of
  these, and it checks the lease again at each submission. Star Wars passes
  because its driver (family 1, pd 1.50) expects the P2 alias that its
  start-up stores.
- **Why the host checks missed it, though it was in reach** [record, code,
  program]. K-UI decides a driver's family from code shape alone. The
  stage's coherence check returns at once for family 2. Step 0's
  comparisons were of code bytes. No check read the lock cell or ran the
  worker's first-submission proof. Yet step 0's first dump (the heap
  initializer's entry) already held `AC0305FC` in the lock cell. And the
  model reaches the Maple initializer at 50.9 million steps, well inside
  the 1.5 billion steps the round ran.
- **Dave Mirra and round 3** [program, code, console]. Dave Mirra keeps the
  cached pointer: there is no P2 store, and the model writes nothing to its
  lock cell up to the Maple initializer's return. This cause does not reach
  it. Round 1's zero tail held on the console in all four launches. Round
  3's spec has the same gap (no first-submission proof on the model). A
  check is suggested in section 8.
- **Also exposed** [count, program]. NBA Showtime (PAL, 780) is family 2 with
  the same kind of store before its Maple call. It has been admitted on the
  CD music route since before round 1, with a stored record. It was not
  modelled here and has not been run on the console as far as the records
  show. It would most likely stop the same way [inference].
- **Fix directions** (section 9): A, withdraw Vigilante 8's two rows (K-UI
  only); B, a K-UI admission guard for this class; C, support Vigilante 8
  as family 3 (a study first); D, relax the worker's lock term (not
  recommended).

## 1. The page, field by field

The page is the worker's `report()` (`src/loader/vmu_native_passive.c`,
lines 1791 to 1980) [code]:

| Line on the page | Value | What it is |
|---|---|---|
| `HYBRID`, `BUILD 005D600B1889`, `NATIVE` | | The delivered reader ran [console] |
| FAULT CODE | `00000005` | `state.error`. The only place the worker sets 5 is `if(!live_boundary(f,0u,state.source,12u,&snapshot)) fail(5u);` (line 2916), in its hook on the game's Maple submission [code]. In the delivered build that is the `MOV #5,R4` at `8C1040BE`. The build's other five `MOV #5,R4` do not reach `fail()` with 5 ([worker-excerpt.txt](diagnosis/outputs/worker-excerpt.txt)) [code] |
| AT | `8C0305F8` | `state.fault_at`: the address of the proof's last read (`boundary_read`, line 2276) [code] |
| VALUE | `AC0305FC` | `state.fault_value`: the word that read returned. A failed read would show `FFFFFFFF` here. This read succeeded [code] |
| EXPECT | `FFFFFFFF` | `state.fault_expect`. `boundary_read` always writes `FFFFFFFF`, meaning "unknown", because the runtime proof does not pass its expectation to the reader. It is not an expected value of `FFFFFFFF` [code] |
| RESULT | `FFFFFFFD` | `state.runtime_result` = −3, `KUI_VMU_NATIVE_RUNTIME_POINTER`. It comes from `kui_vmu_native_live_prepare()`, which `live_boundary()` (line 2378) runs while the live plan is not yet ready, that is, at the first submission that reaches it. A refusal by the layout bind would show `0001xxxx` instead [code] |
| HEAP RESTARTS | `00000000` | No heap restart [code] |
| FRAME PR SR COPY PR SR | all 0 | The hook records the game's frame at line 3003, after the `fail(5u)` at line 2916. Nothing recorded fits a stop at the first proof [code] |
| IMAGE/JOURNAL ONLY | | The CD music reader's persistent-probe worker [code] |

**The term that refused** [code, console]. `kui_vmu_native_runtime_check()`
(`src/core/vmu_native_runtime.c`, lines 92 to 98) first checks the four
Maple registers. It then reads the manager cell and the lock cell, and
answers POINTER if any of these holds:

- the manager pointer is not the record's initial manager;
- the lock word is not `kui_vmu_native_lock_pointer(d)`;
- the lock is not in RAM.

This is the only POINTER answer whose last read is the lock cell.

`kui_vmu_native_lock_pointer()` (`include/kui/vmu_native_discovery.h`;
`8C101870` in the built worker) gives the pointer the proof requires. For a
cached-lock family (2, 4 and 5) it is `lock_cell + 4`, here `8C0305FC`. For
families 1 and 3 it is the P2 alias of that byte, here `AC0305FC`.

The page's VALUE is `AC0305FC`, not `8C0305FC`. So the lock term refused,
whatever the manager term did. The page cannot show the manager term. On
the model's memory it holds (section 2) [program].

## 2. What 8C0305F8 is, and where AC0305FC comes from

- **The lock cell** [record, program]. `8C0305F8` is the lock cell of
  Vigilante 8's pd 1.46 controller driver, as K-UI's records give it for
  both pressings (PAL `f01b1d33…`, US `c815e026…`; driver family 2,
  manager cell `8C33475C` PAL and `8C33443C` US). The driver's server takes
  the lock with TAS.B on the byte the cell points at. In the file the cell
  holds `8C0305FC`: the cached address of the next word, the value family 2
  expects ([lockwords.jsonl](diagnosis/outputs/lockwords.jsonl)).
- **The store** [program]. The start-up routine at `8C05BA60` (the same
  address in both pressings) does three things in order:
  - it saves R8 to R14 and PR;
  - at `8C05BA7A` to `8C05BA82` it reads the cell, ORs in `A0000000` and
    writes it back;
  - it then masks interrupts.

  Four calls later it calls the heap initializer (JSR at `8C05BACA`, the
  record's call), and four calls after that the Maple initializer (JSR at
  `8C05BAF2`, the record's layout call). It unmasks interrupts at
  `8C05BAFC`. No RTS lies between the store and the Maple call
  ([between.jsonl](diagnosis/outputs/between.jsonl)).
- **In the model** (both pressings; [model-1399-entry](diagnosis/outputs/model-1399-entry.err),
  [model-1399-maple](diagnosis/outputs/model-1399-maple.err),
  [model-1400-maple](diagnosis/outputs/model-1400-maple.err)) [program]:
  - The lock cell is written exactly once, at step 2,635,987, by
    `8C05BA82`.
  - At the heap initializer's entry (step 2,649,123; R4 `8C34E1C0`, R5
    `00CADE40`, PR `8C05BACE`, SP `8CFFFF8C`, the round's call) the cell
    already holds `AC0305FC`.
  - Nothing else writes the cell before the Maple initializer's call
    returns (`8C05BAF6`, step 50,931,355).
- **The proof on the model's memory** ([lock-1399-maple.json](diagnosis/outputs/lock-1399-maple.json),
  [lock-1400-maple.json](diagnosis/outputs/lock-1400-maple.json)) [program, code].
  `lockcheck.c` replays each record as the stage does, then runs the
  delivered `kui_vmu_native_live_prepare()` as `live_boundary()` calls it.
  It uses the stage's runtime configuration, a reader that records its last
  read as `boundary_read` does, and the Maple registers as at an idle
  submission. The setup in detail:
  - the input is the dump just after the Maple initializer's call;
  - the result is −3 after 61 reads;
  - the page is `8C0305F8 AC0305FC FFFFFFFF FFFFFFFD`, the console's four
    values, for both pressings;
  - the manager cell holds the record's initial manager (`8C333660` PAL,
    `8C333340` US): only the lock term fails.

## 3. Why the record says family 2

- **K-UI's rule** (`src/core/vmu_native_discovery.c`, `finish()` and
  `startup_p2()`, lines 210 to 355) [code]. A driver whose pd 1.46 server
  matches is family 2 (`EARLY_V1`). `startup_p2()` then looks for the
  reviewed early-P2 start-up, and only that makes it family 3
  (`EARLY_P2_V1`). It considers a head when at least two of three anchors
  of one exact form match:
  - the prologue: R14 down to R9 and PR saved, then `ADD #-16,R15`;
  - the lock sequence: `MOV.L @R4,R2`, `OR R3,R2`, `MOV.L R2,@R4` at +34;
  - the heap call's seven words at +72.

  A head with two anchors that fails the full contract refuses the program.
  The code comments that this is so that "a changed prologue, load register,
  literal alias or lock operation cannot silently become cached-lock early
  metadata". A head with fewer than two anchors is no candidate.
- **Vigilante 8's start-up** [program]. It does the same work as that form
  (normalize the lock, mask interrupts, make its set-up calls, size and call
  the heap, then call the Maple initializer). But its registers and order
  differ:
  - its prologue saves R8 up to R14 and PR, then `ADD #-4,R15`;
  - its lock sequence is `MOV.L @R2,R1`, `OR R8,R1`, `MOV.L R1,@R2`, before
    the SR write;
  - its heap call is `JSR @R1` with `ADD #32,R4` at +0x6A;
  - its Maple call is at +0x92.

  None of the three anchors matches, so `startup_p2()` returns "no
  candidate" and the program stays family 2. A −1 would have refused it, and
  there would be no record. Both records exist, with family 2 [record].
- **The form is Star Wars Demolition's start-up** [program]. Star Wars'
  start-up at `8C0C0820` (PAL) has the same form:
  - the same register saves (R8 to R14, then PR), and the same lock
    sequence in the same registers before the SR write;
  - the same heap sizing and heap call (`JSR @R1`, `ADD #32,R4`);
  - nine JSRs from the store to the Maple call, the fifth being the heap
    call, as in Vigilante 8.

  It differs in a few instructions (no `ADD #-4,R15`; one more store after
  the lock's). Read on the host; [between.jsonl](diagnosis/outputs/between.jsonl)
  gives the store and JSR addresses for both. There the store is right, because
  Star Wars' driver is family 1 (pd 1.50), whose proof expects the P2
  alias. Vigilante 8 links this newer start-up with the older pd 1.46
  driver [inference].
- **The wrapper does not tell 2 from 3** [count]. Vigilante 8's Maple
  wrapper `8C03A96C` has the early wrapper form that the reader's family 3
  coherence gate accepts: all 18 fixed words, the `MOV.W` and the `FF0F`
  mask. So does the wrapper of every family 2 program with a layout (66
  without a P2 store, 28 with one) and both family 3 programs
  ([wrapform.jsonl](diagnosis/outputs/wrapform.jsonl)). Only the start-up's
  store tells them apart.

So Vigilante 8 has family 3's arrangement: a pd 1.46 server, the early
wrapper, and a start-up that installs the P2 alias before the heap call.
Its start-up is in a form K-UI does not recognize [inference from program
and code].

## 4. When in the launch

- **The order** [code, program, console]:
  1. Before the game runs, the stage checks the zero tail and replays the
     record over the prefix. It passes the release head and the coherence
     check (at once, for family 2).
  2. At the game's heap call, its hook checks the call against the record,
     the placement with the reserve and the stack rule. It takes the lease
     from the bottom of the pool. The worker is armed only with a valid
     lease (`kui_vmu_native_passive_arm`, line 2137).
  3. The game runs on: its heap and Maple initializers, then interrupts on
     (`8C05BAFC`).
  4. The worker's hook runs at the game's first Maple submission. It
     requires the armed state (line 2859, else code 1) and the lease (line
     2872, else code 3). The first proof at that submission refused (code
     5).
- **In the model** [program]. The Maple wrapper is entered at step
  50,909,753 from `8C030B54`, and the driver's initializer `8C03BB9C` at
  step 50,917,276. The driver's submit routine `8C03C0D8` is never reached
  in 1.5 billion steps; the model has no interrupts, and ends in a wait at
  `8C039492` ([model-1399-submit.err](diagnosis/outputs/model-1399-submit.err)).
- **On the console** [inference]: the stop comes at the first submission
  after start-up. The driver's server runs from the game's interrupts or
  its controller reads, so that is likely within the first frames after
  `8C05BAFC`, before any game screen. The owner's report does not say what
  was on the screen [record].

## 5. Why Star Wars passes, and what did not cause it

- **Star Wars Demolition** [record, program, code, console]:
  - Driver family 1 (pd 1.50), lock cell `8C02AFA8`. The proof requires the
    P2 alias `AC02AFAC`.
  - Its start-up stores it (first at step 4,378,135 by `8C0C0840` PAL;
    4,378,263 by `8C0C0BE0` US). Just after the Maple initializer's call
    the cell holds `AC02AFAC` and the manager cell holds the record's
    initial manager ([lock-1232-maple.json](diagnosis/outputs/lock-1232-maple.json),
    [lock-1233-maple.json](diagnosis/outputs/lock-1233-maple.json)).
  - On the model's memory the proof goes past the lock term. It stops at a
    STATE term: the word at `manager+0x10B0` must be the submission's
    source as a P2 address [code], and it holds 0. The game's submit
    routine sets that word when it submits, and the model makes no
    submission, so this is expected [inference].
  - On the console both pressings played with music [console]: the proof
    passed at their first submission.
- **What did not cause it** [code, console]:
  - The worker is armed, with a valid lease, only after the stage has
    passed:
    - the zero-tail selection and the replay over the prefix;
    - the release head and the coherence check;
    - the placement with the reserve and the stack rule;
    - the lease transaction.

    So the zero tail, the DIRECT32 heap (family 3), the reserve, the stack
    rule and the lease all held for both Vigilante 8 pressings on the
    console.
  - The term that refused reads only the lock cell and compares it with
    the driver family's pointer. Heap family, pool, stack, tail and exit
    family do not enter it.
  - This is not a lease that starves the pool
    ([lease-starves-pool.md](../../../lease-starves-pool.md), read first).
    That shows as a hang with no page, later in play. Here a reader page
    came at the first submission [record, console].
  - The Sega Extreme Sports stop in the same run is not studied here, as
    asked.

## 6. Reach over the 426

[count: [drivers426.jsonl](diagnosis/outputs/drivers426.jsonl),
[normalizers.jsonl](diagnosis/outputs/normalizers.jsonl),
[startform.jsonl](diagnosis/outputs/startform.jsonl),
[routejoin.jsonl](diagnosis/outputs/routejoin.jsonl)]

- **K-UI's driver discovery, by family** (the delivered source, over each
  program's proved extent, or the whole file where none is proved): family
  1, 218 programs; family 2, 130; family 3, 2 (MDK2 PAL and US); no
  driver, 76.
- **A store of the P2 alias into the driver's lock cell** (`normscan.py`: a
  load of the cell's address, then read, OR with an `A0000000` literal and
  store back, in any registers) is found in:
  - all 218 of family 1, whose driver uses the P2 pointer;
  - both of family 3;
  - 42 of the 130 of family 2.
- **The 42, by where the store stands** (`startform.py`):
  - 3 are in Vigilante 8's start-up form: 1398 (Vigilante 8: Second Battle),
    1399 and 1400.
  - 7 are 0x26 bytes into a routine that opens with the reviewed family 3
    prologue's first seven words: WWF Attitude ×2, ECW Anarchy Rulz ×2,
    ECW Hardcore Revolution ×3. Each also has another store. Why
    discovery still gives family 2 for these is not studied here.
  - 32 are elsewhere.
- **On round 1's CD music route** (the round's check 4: delivered K-UI with
  the new reader's word):
  - 186 READY, of which 38 are family 2.
  - Three of those 38 have a P2 store: 1399 and 1400 (new in round 1), and
    780, NBA Showtime (PAL), READY with a stored record since before round
    1 (check 4's base).
  - The other 35 keep the cached pointer as far as this scan sees.
- **NBA Showtime (PAL, 780)** [program; not modelled]:
  - Its start-up routine (PR saved at `8C0E0640`) stores the P2 alias into
    its lock cell `8C2D9768` at `8C0E0652`. That is before the JSR at
    `8C0E06CE`, which passes a sized heap range in R4 and R5 as Vigilante
    8's heap call does (static reading; K-UI's heap discovery was not run
    for it here), and before its Maple call (`8C0E0702`). No RTS lies
    between the store and the Maple call.
  - Its wrapper has the early form. Its cell holds `8C2D976C` in the file.
  - It would most likely stop the same way, with `8C2D9768 AC2D976C
    FFFFFFFF FFFFFFFD`, at its first submission with CD music On
    [inference].
  - No record in this repository shows it run with a native worker on the
    console [record: a search of `docs/`].
  - Left unmeasured under the owner's 5 December rule: a model run and
    `lockcheck` would settle it in minutes.
- **Consistent with the console history** [record, count]. KOF Dream Match
  1999 (US) and Monaco Grand Prix (US) have played with the CD music reader
  ([accepted-progress.md](../../../accepted-progress.md)). They are family 2
  with no P2 store. No family 2 program with a P2 store has a console result
  with a native worker before this one.

## 7. Why the host checks missed it, and that it was in reach

- **K-UI** [code]. The driver's family comes from code shape alone.
  Nothing in discovery, the record or the launch check reads what the
  start-up leaves in the lock cell. The guard against a changed family 3
  start-up needs two of three anchors of one exact form. Vigilante 8's
  form, which is also Star Wars', has none.
- **The stage** [code, record]. The SDK coherence check returns at once for
  family 2 (`vmu_native_sdk_coherence_stage.inc`: "A pd 1.46 or pd 1.09
  driver keeps its cached lock pointer: there is no P2 alias to retire, so
  no gate is admitted or installed for it"). Step 0 recorded "passes
  (driver 2: returns at once, cached lock)".
- **Step 0's live comparisons** [record:
  `docs/evidence/cdda-f1-later-round-1-step0/README.md`]. They compare code
  (the heap code, the release head, the exit entries, the submit head, the
  completion slot) at the heap initializer's return and after the stage's
  three calls. Every step 0 dump is before the Maple initializer. None
  reads the lock cell or runs the worker's proof.
- **The spec** [record]. Checks 1 to 9 (spec, section 5) hold no check of
  the worker's first-submission proof. The reading table (section 7) has
  no row for a NATIVE page with fault code 5.
- **In reach** [program, code]:
  - Step 0's first dump, at the heap initializer's entry, already held
    `AC0305FC` in the lock cell
    ([lock-1399-entry.json](diagnosis/outputs/lock-1399-entry.json):
    `lock_matches_family` false).
  - The delivered proof, compiled on the host, gives the console's page
    exactly from a dump just after the Maple initializer. The model reaches
    it at 50.9 million steps, well within the round's 1.5 billion.
  - Estimate: about an hour's host work with the round's own tools
    [estimate].
- **No earlier result exercised the case** [count, record]. Every family 2
  program run with a native worker before kept the cached pointer.

## 8. Dave Mirra and round 3

- **Dave Mirra Freestyle BMX** (206 PAL, 207 US) [program, code]:
  - Driver family 2, lock cell `8C04F8C8`, word in the file `8C04F8CC`
    (family 2's pointer). No P2 store anywhere in the program.
  - The model writes nothing to the lock cell up to the Maple initializer's
    return: `8C145744` at step 51,038,422 (PAL), `8C14B884` at step
    51,041,561 (US) ([model-206-maple](diagnosis/outputs/model-206-maple.err),
    [model-207-maple](diagnosis/outputs/model-207-maple.err)).
  - So Vigilante 8's cause does not reach Dave Mirra as far as the model
    goes. The rest of the first-submission proof was not run for it: that
    needs round 3's record, which is not built.
- **Round 3's other programs** [count: static only]:
  - F1 Racing Championship (425) is family 1; its stores are its wrapper's.
  - Suzuki ×2 (1284, 1285) are family 2, with the cached pointer in the
    file and no P2 store.
- **Round 1's zero tail on the console** [console, code]. It held in all
  four launches: Star Wars ×2 played, and Vigilante 8 ×2 reached the
  worker, which is armed only after the replay over the prefix and the
  lease.
  Round 3 says "Dave Mirra needs round 1's zero tail to hold on a console"
  and makes round 1's result its condition 1. On this evidence the zero
  tail is not what stopped Vigilante 8. The owner decides whether that
  meets condition 1.
- **What round 3's spec lacks** [record]. Like round 1's, its step 0 has no
  check of the worker's first-submission proof, or of the lock word, on the
  model's memory. Suggested addition (an owner decision; this diagnosis
  does not edit the spec). For each of the five, with the round's record:
  - take a model dump just after the Maple initializer's call returns, and
    run `lockcheck.c` on it;
  - the lock word must equal `kui_vmu_native_lock_pointer()`, and the
    manager cell the record's initial manager;
  - the proof must not answer POINTER;
  - a STATE answer at the submission's own fields is expected while the
    model makes no submission.

  Estimate: about an hour [estimate].

## 9. Fix directions

None is built or tried here.

| | Direction | What changes | Cost [estimate] | Risk |
|---|---|---|---|---|
| A | Withdraw Vigilante 8's two rows | K-UI only: its start rows for 1399 and 1400 (or a K-UI refusal of the two). The reader is unchanged, Star Wars ×2 stay. Vigilante 8 goes back to what it was before round 1 on this route. Check 4 over the 426 must show exactly 1399 and 1400 change (READY 186 to 184), and round 1's check 5 that the reader and the other modules keep their bytes | About 2 to 3 hours: one K-UI build (with `check_gui_lines.py`), check 4, the package. No console round needed for the change itself | Low. Leaves 780 as it is |
| B | A K-UI guard for the class | K-UI only: refuse a native worker route (CD music, and any virtual VMU route) for a cached-lock driver whose program stores the P2 alias into that driver's lock cell. That is `normscan.py`'s pattern, or, narrower, a store before the record's Maple call in the same routine. On today's CD music route it takes exactly 1399, 1400 and 780 [count]. It also guards round 3 and later rounds without a title check | About half a day to a day: a short spec, one K-UI build, the census and check 4 | Low to moderate: it only refuses. A false match costs a game its music or virtual VMU, not a stop |
| C | Support Vigilante 8 as family 3 | Shared discovery (K-UI and the reader's replay): a second family 3 start-up form, Vigilante 8's. The family 3 record schema and call sites: today the heap call is at start+82 with its literal load 12 bytes before it, and the Maple call at +108 (or +126); Vigilante 8's heap call is at +0x6A with its load 2 bytes before it, and its Maple call at +0x92. Start rows are refused to family 3 today ("its replay proves the call again"), and Vigilante 8's rows are zero-tail start rows. Then new records for 1399 and 1400, and the stage's family 3 gate at the early wrapper (Vigilante 8's wrapper has that form). 780 has a third form; Second Battle (1398) shares Vigilante 8's but is refused for other reasons | A design study first, then about 1 to 2 days' build and host checks, then 1 or 2 console rounds | Moderate to high: shared, safety-critical discovery code. Whether the family 3 gate has run beside a CD music reader on a console is not settled here (section 11) |
| D | Accept the P2 alias for family 2 in the worker's lock term | One condition in shared runtime code (the reader) | Small to write | Not recommended. The term exists because a game on the P2 alias needs the coherence gate that families 1 and 3 have. This would run family 2 without it, for every family 2 program on every native route |

## 10. The owner's decisions

1. **Vigilante 8 with CD music On**: A (withdraw), B (guard), C (support,
   after a study), or leave round 1 as delivered (both pressings stop with
   this page when CD music is On). Star Wars ×2 are already accepted
   (commit `c46c020d`).
2. **NBA Showtime (PAL, 780)**, admitted since before round 1 and likely to
   stop the same way. The options:
   - withdraw it as in A;
   - cover it by B;
   - first have its model check run: minutes of host work, beyond this
     step, so it is not done here.
3. **Round 3**:
   - whether round 1's result (the zero tail held in all four launches;
     Vigilante 8's stop is in the driver proof) meets its condition 1 for
     Dave Mirra;
   - whether to add the first-submission check (section 8) to its step 0.
4. Whether the other family 2 programs with a P2 store (section 6; none
   admitted on the CD music route besides the three) need anything now.
   This diagnosis suggests not, beyond B.

## 11. What is unsettled, and what a console run would need to show

- **Settled from the host and the page.** The term that refused: the
  page's VALUE is not family 2's pointer. Where and when the P2 alias is
  stored. Why the record says family 2.
- **Not settled:**
  1. Whether the manager term would also fail on the console. The model
     says it holds. The page cannot show it, because the lock term already
     refuses.
  2. Whether a later term of the proof (the TX and RX banks, the manager's
     fields, the lock byte at `0x80`, the timers) would refuse Vigilante 8
     once its lock term is right. The model reaches no submission.
  3. Whether the family 3 coherence gate works beside the CD music reader.
     This matters only for C. MDK2 (PAL) played on 9 December under the
     test reader `116aa23527c4`, but which gate ran is not settled here.
     Today's route sends both MDK2 rows standalone.
  4. NBA Showtime's behaviour (not modelled, not run).
  5. What the screen showed before the page (not in the report).
- **What a console run would need to show:**
  - Only C needs one. Vigilante 8, with a family 3 record, would go past
    its first submission to the title screen with music, and the report
    would carry the gate's rows. A code 5 page with RESULT `FFFFFFFC`
    (STATE), or another AT, would point at the next term.
  - For A or B, host checks cover the change. Vigilante 8 would show
    K-UI's refusal before the bootstrap, and no control is needed when
    host checks show every other route unchanged (the owner's 13 December
    rule).

## 12. Model and effort for the next steps

"The build model" is the one the owner uses for builds. "The strongest
model" is the one the owner keeps for hard work (AGENTS.md). A step on the
strongest model needs the owner's go-ahead first, because it uses that
model's limited usage.

| Step | Model and effort | Ultracode |
|---|---|---|
| Recording this diagnosis in the delivery record and accepted progress | The build model, low to medium | off |
| A: withdraw Vigilante 8's rows (from a short written spec) | The build model, high | off |
| B: the guard's spec and build | The build model, high (the strongest model, max, only if the owner wants the static rule reviewed; ask first) | off |
| C: the design study for a second family 3 start-up form | The strongest model, max (ask first) | off |
| C: the build from that study | The build model, high | off |
| NBA Showtime's model check | The build model, low | off |
| Adding the first-submission check to round 3's spec | The build model, medium | off |

## 13. Evidence: scripts, outputs, commands and inputs

All in [diagnosis/](diagnosis/). The command is
`B2_CORPUS=<scratch>/cdaudio-20nov diagnosis/run.sh WORK OUT`, which
regenerates every output. `LONG=1` adds the 1.5-billion-step run, which was
run once with that command line, giving `model-1399-submit.*`.

The final script was run into a fresh folder and reproduced every output
here byte for byte (only its usage comment changed after). An earlier run,
before `between.py` and `routejoin.py` were added, matched the first,
hand-run outputs. The record dump prints "fatal: not a git repository"
for the archived tree; this is harmless, as the spec's README notes. The
model's memory dumps hold program bytes and stayed in the scratch folder.
They are deleted, and no program bytes are committed.

- **Tools**:

  | File | What it does |
  |---|---|
  | `lockcheck.c` | Record replay, driver facts and the worker's first-submission proof on a model dump |
  | `drivers426.c` | K-UI's driver discovery over the 426 |
  | `normscan.py` | P2 stores into the lock cell |
  | `startform.py` | Where each store stands |
  | `wrapform.py` | The early wrapper form |
  | `lockwords.py` | Lock cells' words in the files |
  | `between.py` | Stores against the Maple call |
  | `routejoin.py` | The CD music route's READY rows with a P2 store |

  The model, the stage defines and the record dump are the round's own:
  `make_emu_r3s.py`'s chain (generated source SHA-256 `8d184260…`, equal
  to step 0's), `stage_defs_host.txt` and `dump_records.sh`.
- **Outputs** (`diagnosis/outputs/`): addresses, values and counts only.

  | File | Contents |
  |---|---|
  | `records.jsonl` | The four rows and record digests, equal to check 4's |
  | `model-*.json`, `model-*.err` | The model's stops, registers and watched writes |
  | `lock-*.json` | The proof on the model's memory |
  | `drivers426.jsonl` | Paths as `<games>/…` |
  | `normalizers.jsonl`, `startform.jsonl`, `wrapform.jsonl`, `lockwords.jsonl`, `between.jsonl`, `routejoin.jsonl` | The census and its joins |
  | `worker-excerpt.txt` | The delivered worker's lock pointer and its code 5 site |
  | `inputs.txt` | Below |
- **Inputs** (`inputs.txt`):
  - the tree, `git archive e3690f64 src include tests`;
  - the reader `d48d8fda…28519d79a8`;
  - `stage_defs_host.txt` `07590635…`, `stub.c` `d0f3278f…`;
  - the corpus's `library.json` `bddfc05a…`;
  - by SHA-256, the programs and IP.BINs modelled or read by address:
    1399 `bf1c70dd…`, 1400 `06f5a6fc…`, 1232 `bea87970…`, 1233
    `5a2e46e7…`, 206 `230b694e…`, 207 `92a40167…`, 780 `80261f3b…`;
  - the census read all 426 programs in place.
