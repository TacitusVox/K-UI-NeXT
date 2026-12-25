# Plasma Sword (E) with CD music: host read

19 December 2026. Owner decision 3(a) of the
[Star Gladiator 2 and Plasma Sword study](cdda-sg2-plasma-study.md)
(section 8), approved at high effort.

This is a host read of one program. Nothing was built for delivery, no
source file changed, and nothing ran on a console or in an emulator.
Evidence: [evidence/cdda-plasma-sword-e-read-2026-12-19](evidence/cdda-plasma-sword-e-read-2026-12-19/README.md).

Tags: [program] read in the game's program by the scripts; [code] read in
K-UI's source; [count] a number a script printed; [record] from an earlier
document; [inference] reasoned from those; [design] a proposal;
[estimate] a judgement.

**The program:** Plasma Sword (E, T7005D 50), corpus id 890,
`1ST_READ.BIN`, 9,518,936 bytes, CRC-32 `F28415D1`, SHA-256
`ece7c353…ddfbde11` (full in the evidence README). Its pad driver is
pd 1.09: family 4 (`KUI_VMU_NATIVE_FAMILY_PD109_V1`) [record].

## In short

1. **Across the shut-down, nothing reaches the pad server, and no
   completion reaches the reader** [program, code]. The game removes the
   pad's interrupt handlers and switches off Maple's interrupts before
   the Maple finish. Nothing runs the server again until the second
   start-up has set the driver up afresh. The 0x47 path is never reached.
2. **No pd 1.09 controller-shutdown proof is needed** for this program
   [program, code]. The proof is never consulted here. If a stale capture
   is left, fix S's retire covers it at the next submit [code; never run
   on a console for family 4].
3. **The second-start row binds in H2-A's R2 form** [program]. Its
   initializer is DIRECT32, which kit G's stage already replays [code].
   Design M's edits do not touch the row [program]. It is a table
   extension that joins two console-run mechanisms, at high effort
   [design]. The pair has never run together [record].
4. **Recommendation:** write P's spec now. Build and run it after
   design M's round 1 has played Plasma Sword (U). Yield about 0.6 then,
   or about 0.3 if built into M's round 1 [estimate]. Not shelved.
   *Owner, 24 December 2026:* "One shared file". Plasma Sword (Europe) goes
   into the same reader file as Star Gladiator 2, its trial and Plasma Sword
   (US). This replaces P, a file of its own. The rows of this page are used
   there. Its launch still waits until the US disc has played
   ([study](cdda-nine-mb-programs-study.md)).

## 1. The pad server across the shut-down

### 1.1 The driver's roles

[program: `outputs/between-depth8.txt`]

The roles sit at pd 1.09's fixed offsets from the submit window S, as
[cdda-early-sdk-spec.md](cdda-early-sdk-spec.md) finds them.

| Role | Address |
|---|---|
| Submit window S | `8C8BF382` |
| DMA start routine (S−0x8A) | `8C8BF2F8` |
| Gate (S+0x8A) | `8C8BF40C` |
| Ready (S+0xF4) | `8C8BF476` |
| Consumer (S+0x10A) | `8C8BF48C` |
| Driver entry (S−0x3D2) | `8C8BEFB0` |
| Server entry | `8C8B77BC` |
| Completion call (slot `8C8B78BC`) | `8C8B77F4` |
| Maple finish | `8C8BF5EE` |

- The server is reached from 28 sites in 9 routines [count].
- The DMA start routine is called from one routine only, `8C8B7670`
  [count].
- The finish lies at consumer+0x162, not at consumer+0xA2 where the
  family 1 proof binds [program, code].

### 1.2 How the game stops and starts the driver

[program: `outputs/row.txt`, `outputs/between-depth8.txt`]

- **The pad init** `8C8B756C` masks interrupts. It adds four handlers to
  the interrupt chain [program]:
  - event 0900: `8C8B7484`, the frame handler, which runs the DMA start;
  - event 0A00: `8C8B74C6`, which runs the server;
  - event 0A00: `8C8B74DA`, which acknowledges ISTNRM bit 12;
  - event 0A20: `8C8B74E2`.
  It then calls the driver entry and enables bits 12 and 13 of
  `A05F6920` [program].
- **The driver exit** `8C8B78D8`, in order [program]:
  1. masks interrupts (`8C8B78F2`);
  2. clears bits 12 and 13 of `A05F6920`;
  3. deletes the four handlers;
  4. calls the finish `8C8BF5EE`;
  5. clears 0x240 bytes of the pad's data;
  6. restores the interrupt mask (`8C8B7932`).
- **The shut-down** `8C863728` ends with the interrupt mask at 15
  (`8C863756`) [program].
- **The start-up** `8C8635E0` masks at `8C8635FE`. It runs the pad init
  again. It clears the mask only at `8C863652` [program].
- The driver entry stores the same manager (`8C7CB8D8`) and the same two
  raw buffers at both starts. The start-up passes them as constants
  [program].

### 1.3 What runs between the finish and the second start

[program, count: `outputs/between-depth8.txt`, `outputs/between-depth16.txt`]

Three spans were walked, following every call to depth 8.

| Span | From | To | Functions |
|---|---|---|---|
| A | the finish's return | the shut-down's return | 20 |
| B | the shut-down's return (main, `8C8A0D20`) | the second start-up's pad init | 197 |
| C | the pad init | the start-up's unmask | 41 |

- Depth 16 gives the same counts. The walk is closed [count].
- **No span reaches** the server entry, the DMA start, the consumer, the
  gate, the finish, the frame handler, the Maple error check or the
  server's handler [count].
- **Spans A and B load no Maple literal and no pad manager literal**
  [count]. B loads Holly interrupt registers only: a vertical-blank wait
  that polls ISTNRM itself (`8C8C9592`), the chain routine, and
  `8C90E4E0`.
- **Span C** reaches Maple and the manager only through the driver
  entry, with interrupts masked [program].
- **Interrupt mask.** Every SR write in spans A and B is a mask, or a
  restore of a value saved just before. One, `8C8D42E6`, clears only the
  BL bit [program]. So the mask set at the shut-down's end stays at 15
  until `8C863652` [inference].
- **No other chain handler** reaches the server or the DMA start. The
  program makes 13 registrations; 11 name their handler as a literal.
  Only the pad init's frame handler and server handler reach either
  [count]. Two registrations (`8C8B725C`, `8C8CA0F4`) take a handler at
  run time [program].
- **The vertical-blank callback.** The 50/60 Hz screen sets one and
  clears it to 0 on its way out (`8C8B4028`) [program].
- **Not followed:** 1 call through a register in span A (a cache purge
  through P2) and 12 in span B [count]. Section 5 of `between.py` finds
  no data word that names a server-calling routine without a load
  [count].

### 1.4 What the reader sees there

- **No submit and no completion** [program, code]. The reader runs only
  at the submit window and at the completion call. Neither is reached
  in the gap.
- **No vertical blank of its own** [code]. The reader takes no interrupt.
  Its CD music feed runs only at controller completions. For family 4
  that means GETCOND completions only
  ([cdda-early-sdk-spec.md](cdda-early-sdk-spec.md)). So the feed stops
  for the whole gap.
- **The gap's length was not measured.** It holds the program's own
  file loads and set-up [inference].
- **Music in the gap is not expected.** The first session is only the
  50/60 Hz screen. The sound driver's name is loaded only after the
  second start (`8C85D0A4`, in `8C85D092`, called from `8C8A0D20`)
  [program]. So the first session should ask for no CD track
  [inference; unmeasured].

### 1.5 Which reader path a completion would take

The H2 spec's rule for a refused family: a completion after the
shut-down stops with 0x47 ([cdda-h2-spec.md](cdda-h2-spec.md), section 4)
[record]. Here no completion comes [program, code]:

- **Before the re-setup:** the server's handler is deleted, and Maple's
  interrupt bits are clear. A DMA end that was in flight at the mask is
  never delivered.
- **After the re-setup:** the driver entry sets the ready word
  (manager+0xFB8) to 1. The gate returns −3 unless that word is 0. The
  server calls the consumer only when the gate's result is 0 or more
  (`8C8B77EC`). So a stale DMA end, taken at the unmask, is refused by
  the gate, and the reader's completion is not called. The handler
  `8C8B74DA` acknowledges the bit. This matches
  [cdda-d1-spec-s-h1.md](cdda-d1-spec-s-h1.md) 1.1.
- **The first submit after the re-setup** sees MDEN 1 (set at
  `8C8BF08E`). The STOPPED path (0x46) is not entered [code, program].
- **A capture left pending at the exit** meets fix S's `driver_restart`
  at that submit. Its conditions hold for pd 1.09: R13 is 1, the ready
  word is 1, the manager words are the entry's, MDST is 0. So S retires
  it [code, program]. If a condition failed, the reader would stop with
  0x7000n. S's family 4 branch has never run on a console [record].
- Whether a capture is ever pending at the exit was not read. The finish
  may wait for the DMA end [inference; unmeasured].

## 2. Is a pd 1.09 controller-shutdown proof needed?

- **No, for this program** [program, code]. The proof is consulted only
  at a completion that finds Maple stopped. Section 1.5 shows none comes.
- **If one were ever needed**, it would refuse today at its family test
  (`config.driver.family != KUI_VMU_NATIVE_FAMILY_UNIFORM_V1`), and its
  body is in the wrong place for pd 1.09 [code, program]:
  - the finish sits at consumer+0x162, not +0xA2;
  - the word literals are 0x10EC, not 0x10F4 (pd 1.09's offsets are 8
    lower);
  - the body branches over a 62-byte literal pool at +116 [record:
    study section 8].
- **What it would bind:** the same pair-stopped mark and renewal at the
  next enabled submit, with a second body form for family 4 [design].
- **Extension or new?** An extension of the existing proof: a new body
  table and family test [inference]. One part has no console run: the
  renewal at submit under pd 1.09's caller-level server [record]. That
  would be a high-effort spec, not max. It is not proposed.
- The study's "mechanism with no precedent: a spec at max effort"
  applied only if the proof was needed. It is not [record, program].

## 3. A DIRECT32 second-start row

### 3.1 How the two accepted forms bind

[code: `include/kui/native_heap_restart.h`,
`src/loader/native_heap_restart_stage.inc`]

- **H2-A's start rows** (`KUI_NATIVE_HEAP_RESTART_START`, page 0x5B).
  A row is: size and SHA-256; the startup slot; the load of that slot
  into R3 or R2; the call's return. `native_start_ok` checks, in RAM
  before any patch:
  - `native_restart_init_holds`: the record is the row's, not an arena;
    the startup slot holds the low heap hook; the initializer's six
    instructions are the ones the handler replays;
  - the load is a long load of the slot into the row's register;
  - `JSR @reg` at the return − 4, and NOP (R3) or `ADD #32,R4` (R2) in
    its delay slot;
  - for R2, the five instructions between are Sengoku's.
  The table has four rows, and the bind loop runs `i < 4u`. Both of the
  block's returns are the row's.
- **Kit G's DIRECT32 form** (`KUI_NATIVE_HEAP_RESTART_DIRECT`).
  - Under it, `native_restart_init_holds` is family-aware. For a
    DIRECT32 record it checks the six `741F d3xx E6E0 d7xx 2469 d2xx`,
    and that their loads name the record's copy, begin and bytes cells.
  - The install writes the bytes cell into the block's family word. The
    handler then replays DIRECT32's six. `pr3` falls back to `pr`.
  - Kit G (`TOY_BURRRN`, `b3ece7eaa825`) sets the switch on the stage
    and the worker. It was accepted on 19 December for Cool Boarders
    Burrrn (J), through a call row [record: accepted-progress.md].
  - The plain `TOY_HEAP_DIRECT` recipe, with Roadsters' direct rows, is
    not accepted. Roadsters is shelved [record].
- **The start-row path already handles a DIRECT32 record** when the
  switch is on: `native_start_ok` goes through the family-aware check,
  and the install sets the family word for any row kind [code].

### 3.2 Plasma Sword (E)'s row

[program: `outputs/row.txt`]

| Field | Value |
|---|---|
| Size, SHA-256 | 9,518,936; `ece7c353…ddfbde11` |
| Startup slot | `8C8636B8` (holds the initializer `8C8C6F04`) |
| Load | `8C86361C` (`MOV.L` into R2) |
| Return | `8C86362C` (`JSR @R2` at −4, `ADD #32,R4` at −2) |
| Register | 2 |

- The five instructions between the load and the JSR are the R2 form's
  [program].
- The slot is loaded once in the whole program [count].
- The initializer's six are DIRECT32's. Its cells: copy `8C7CCCB4`,
  begin `8C7CCCAC`, bytes `8C7CCCB0` [program].
- Both start-up calls (`8C8B3FCA` first, `8C806E4C` second) run the
  same start-up, so both return to `8C86362C` [program].
- **With design M's six edits** every check still holds. No edit falls
  inside the row's call or the initializer's six [program].

### 3.3 The heap and the lease at the second start

- **The heap finish** `8C8C6F3A` is empty. The second start sets the
  heap up again from the same end-word literal [record, program].
- **With M's raise**, that literal names a new word: the pool is
  `8C923F60` + 0x6DC0A0, to `8D000000` [program].
- **The lease** (0x47000 + 64 bytes of headers) sits at the pool's
  bottom: `8C923F60`–`8C96AFA0`. It is the same at both starts: one
  start-up and one literal [program, inference].
- **Between the starts** the spans load no literal into the pool except
  two masks above it (`0CFFFFFF`, `ACC00000`) [count]. Writes through
  pointers kept from the first session were not traced [unmeasured].
- **The vector table.** The start-up's hardware init `8C8B5600` calls
  `8C8D4154`. It refills VBR+0x1C8 to +0x2C0 with its default handler
  `8C8E5E08` [program]. Its loop constant is 0x820; H2-A's games use
  0x620 [program, record]. The serial route re-bind
  (`TOY_ROUTE_REBIND`) answers a refill when the vector base and the
  default are those saved at the bind
  ([cdda-sci-route-rebind-spec.md](cdda-sci-route-rebind-spec.md))
  [code]. Both are the same at both starts here [inference]. The
  re-bind was accepted on Monaco GP's second set-up [record]. Music
  after a whole start again through H2-A has never been heard: the H2-A
  games asked for no track [record].

### 3.4 Table extension or new mechanism?

- **A table extension, at high effort** [design]. Each part has run on
  a console: H2-A's start rows (Doraemon, Sengoku: HEAP RESTARTS 1,
  [cdda-h2a-result.md](cdda-h2a-result.md)) and kit G's DIRECT32 replay
  [record]. The code already joins them [code].
- **What is new:** the pair on one console run; a fifth start row; and
  the switch that turns DIRECT32 on beside the start rows without
  Roadsters' direct rows [design].

## 4. Recommendation

### 4.1 Yield

[estimate]

- The study put P at about 1 in 5, chiefly for the unknown controller
  path [record]. This read removes that unknown.
- **About 0.3 if built into M's round 1.** M's own yield (about 0.45 for
  all three) carries over, since 890 shares their shape. Then the
  start-row and DIRECT32 pair (about 0.85), the route across the second
  refill (about 0.9) and the controller across the restart (about 0.9).
- **About 0.6 if built after M has played Plasma Sword (U).** M's parts
  are then shown on the same shape.
- The main risks, in order: something host checks do not model (as
  with kits D and L); the pair's first console run; music after a whole
  start again; the game's use of the lease between the starts.

### 4.2 Changes on top of design M

[design]

**Reader P: a separate trial file** (for example
`retail-native-cdda-p.kui`), M's recipe plus one switch.

*Corrected 25 December 2026:* a separate file is not needed. The rows fit in
the shared file M, as the owner chose on 24 December
([study](cdda-nine-mb-programs-study.md)).

- A switch (say `TOY_PSE`) that requires `TOY_SG2=1`. Like `TOY_BURRRN`,
  it sets `KUI_NATIVE_HEAP_RESTART_DIRECT` on the stage and the worker.
- Under it, Roadsters' direct rows stay compiled out (the stage's
  `!KUI_NATIVE_BURRRN` guard widened). The spec also decides whether the
  fourth call row stays out, so that P's only new rows are 890's.
- 890's memory-fit row: M's six edits for 890 (the study's 6.1), in M's
  catalog under the new switch.
- The fifth start row of 3.2. The table size and the bind loop take a
  count macro: 4, or 5 under the switch.
- With the switch off, every reader rebuilds to its delivered bytes.

**K-UI** (one behaviour change, after M's N1):

- An N1 row for 890 from M's tool. The tool's premise (A and B differ
  only in the image hash and the two call values) must hold for 890.
  Its record's initializer slot must be `8C8636B8`.
- A trial row for T7005D 50 (`E`, 9,518,936 bytes, CRC-32 `F28415D1`,
  the SHA-256) naming reader P.
  *Corrected 25 December 2026:* the row names the shared file M instead.

**Host checks:**

- the start-row proof on the original, with M's edits applied;
- the handler's DIRECT32 replay with 890's six and cells, in kit G's
  model;
- S's `driver_restart` retire for family 4, with pd 1.09's offsets, in
  a model;
- every accepted reader byte for byte; P against M differs only in the
  stage, the worker and their package bytes;
- VGA: `make test-game-vga` and the linked check on P;
- the production route over the 426 programs: with P only 890 moves.

### 4.3 Effort

- The spec: high. It extends an existing table and reuses accepted
  machinery.
- The build from it: high. The independent read: high.
- Packaging and records: medium.
- The strongest model is not needed. Ultracode off.

### 4.4 Console plan

One launch, in the round after M's result.

- **K-UI:** the round's build, confirmed on the Diagnostics line.
- **Settings:** CD music On, Background loading New, Virtual VMU Off,
  RAM patches Off. Cold boot from CD.
- **Game:** Plasma Sword (E, T7005D 50), CRC-32 `F28415D1`.
- **Look for:**
  - `MEMORY FIT:` with the product on the bootstrap;
  - the 50/60 Hz screen; choose either;
  - the game goes on to its title with no page (the second start);
  - music in the menus and in one match.
- **Save a report** at the menu after the match. HEAP RESTARTS should
  read 1, as in [cdda-h2a-result.md](cdda-h2a-result.md).
- **Bring back:** `launch-timing.txt`, `KUI/SURVEY/STREAM.TXT`, a photo
  of any page.
- **No control.** Every new row is pinned to 890's size and SHA-256,
  and P is its own file. Host checks show every other program's route,
  record and reader bytes unchanged.

Reading the result:

| Seen | Meaning |
|---|---|
| A page with 0x5B | the start row's proof refused |
| 0x100 at the second start | the handler was not installed |
| 0x46, 0x47 or 0x7000n | the controller across the restart |
| Silence after the second start, no page | the route or the sound path: `STREAM.TXT` |
| A hang later in play | [lease-starves-pool.md](lease-starves-pool.md) first |

### 4.5 What stays unmeasured

- Whether a capture is pending at the driver exit, and S's family 4
  retire on a console.
- The start row with DIRECT32 on a console.
- The 13 calls through a register (1 in span A, 12 in span B).
- The gap's length (no tick read).
- The route re-bind across this refill.
- The stack at the second heap call.
- Writes into the lease between the starts beyond the literal check.
- P's room beside M's (the study gives 284,384 bytes for 890 with M)
  [record].
- Whether the first session asks for a CD track.
- Soft reset, saves, repeat launches, Virtual VMU On.

## Owner decision, 19 December 2026

The owner chose to build option P after M's console result, not in M's
round. P waits until Plasma Sword (U) has run on design M. Nothing for P
is built yet.
