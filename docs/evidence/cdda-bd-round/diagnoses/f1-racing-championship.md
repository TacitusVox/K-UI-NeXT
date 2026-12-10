# F1 Racing Championship (E): the phase 0xA, detail 7 stop

Diagnosis, 10 December 2026. It is read-only: nothing in the repository was changed, built, committed or pushed.

**Inputs**
- Repository HEAD: `80cd8ba4f50f`. The two commits after `4a1e3a41` change only docs and evidence, so every source line cited here is unchanged.
- Builds that ran: K-UI `1ea24df141e9`, CD music reader `2169b7ca8619`.
- Settings: Virtual VMU Off, Background loading New, CD music On.
- The stop: round 3, slot 008 (`docs/evidence/cdda-bd-round/console-2026-12-09/pages.txt:4-24`).
- The program: 17706D-50, `1ST_READ.BIN`, 2,064,580 bytes, boot CRC 69A8D955, program 425, load address 8C010000.

**Labels**
- [code]: K-UI source, cited by file:line, or the game's own machine code, cited by address. Both are read statically.
- [count]: a host run, made here, over files.
- [record]: the repository's documents and evidence.
- [inference]: concluded from the above, not observed.
- [estimate]: a guess at size or cost.

## In short

- **The page is the native stage's generic stop page.** It does not report an allocator fault. The step that refused is the **SDK SCI route bind**:
  - PHASE 0xA is that bind.
  - DETAIL 7 means the structural route returned -1.
  - The second DETAIL 0xA repeats the phase.
- **The allocator probe had already succeeded.** By the time of the stop:
  - the lease was taken and checked;
  - the worker was installed and armed;
  - the hooks were published;
  - the status read INSTALLED. [code]
- **`0C4DBF20` is not an error.** It is the lease payload `8C4DBF20` written as a physical address, which the stage does on purpose. That is the pool start `8C4DBF00` plus the 32-byte header, inside the pool. [code]
  - The round record's wording, "lies outside the heap's segment" (`docs/cdda-bd-round.md:159`), should be corrected.
- **The cause is the game's start-up order.** It is not D3 or D4, and it is not the allocator record.
  - F1RC's `main` calls its SDK heap initializer first, before any SDK hardware init.
  - The stage binds the SCI route at that heap call. The route needs the vector copy and the default table that the hardware init writes, and neither exists yet. [code]
  - F1RC then runs the whole system start **twice**: `main`+0x26 and `main`+0x70. [code]
- **D4 only let the program reach the stage.** Its own binding runs later, at the first Maple submit, so it never ran.
  - D4's "second root" is very probably the second system start [code; inference]. Both starts call the controller init.
  - D4's open question is still unread.
- **This was the first time.** F1RC never reached the stage in an earlier round. K-UI refused it before D4. [record]
- **Other programs (heuristic count over 426):**
  - 4 programs have this order: F1RC, UEFA Dream Soccer, and the two WWTBAM files.
  - F1RC is the only one admitted today.
  - The other 160 admitted programs with a heap call show the normal order.
  - All 8 discs that played music in round 3 show the normal order. [count]
- **Fix designs:**
  - **A (K-UI only, low risk):** refuse the combined reader when the start order is not proved. The owner then sees the existing "Only standalone New can take this game, but it has no CD music. Set CD music Off" message.
  - **Stop-gap:** withdraw D4, which admits only F1RC.
  - **B (reader, medium to high risk):** bind the route late and bind it again after each refill. This would give F1RC its music. It needs a design study first.
- **No console run is needed to settle the cause.**

## Q1. What drew the page, and what each value means

**The page's lines, in the order the code draws them [code]**

| Line on the page | Code |
|---|---|
| AUTOMATIC NATIVE ALLOCATOR PROBE | `native_report()`, `src/loader/vmu_native_heap_probe_stage.c:399-421`. This is the generic stop page for every phase of the native stage (title at 403) |
| (2nd line, overwritten) | 405 or 407: "PERSISTENT VMU PREPARATION STOPPED" or "NO VIRTUAL VMU / NO SAVE WRITES" |
| PHASE 0000000A, DETAIL 00000007 | 409: the phase and detail passed to `native_report` |
| SDK SUBMIT, INITIALIZER, INITIALIZER SLOT, ALLOCATE | 410-413: the record's driver and heap fields |
| ENTRY HEAP BEGIN, ENTRY HEAP BYTES | 414-415: `c->heap_begin` and `c->heap_bytes`, the game's own initializer arguments at the hook |
| ALLOCATED PAYLOAD | 417: `c->lease` |
| ORIGINAL RETURN | 418: `c->original_pr` |
| PROBE REFUSED - PHOTO THEN POWER OFF, DETAIL 0000000A | 420: `stopped(message, phase)`. `stopped()` prints its second argument as DETAIL (`src/loader/retail_stage.c:674`), so the **second DETAIL is the phase again** |
| LAUNCH STOPPED..., POWER OFF AND ON... | `retail_stage.c:675-676` |
| ONLY THE SURVEY FILE WAS WRITTEN | `retail_stage.c:681`. The reader was built with `TOY_WIRE_SAVE=1`; the survey's launch record is slot 008 in `decoded.txt` |

**Why the survey line appears second in the transcription [code, then inference]**
- Lines start at row 108 (`src/loader/retail_display.c:298`) and are 22 rows apart (`retail_display.c:128`).
- The 17th line would start at row 460, so `if(row>444) row=124;` (`retail_display.c:153`) wraps it to row 124.
- The survey line is therefore drawn last, over line 2.

**PHASE 0xA and its details [code]**
- PHASE 0xA is `native_sdk_sci_route_bind`, in `src/loader/vmu_native_sdk_sci_route_stage.inc:45-149`.
- It is called from `native_dual_reader_bind` (`src/loader/vmu_native_passive_stage.inc:140-148`, called at 659). That runs after:
  - the worker is armed (578-580);
  - the lease is recorded (647);
  - the status is set to INSTALLED (651).
- Its details:

  | Detail | Line | Meaning |
  |---|---|---|
  | 1 | 52 | resident too small |
  | 2 | 56 | descriptor |
  | 3 | 72 | exports |
  | 4 | 78 | status or lease form |
  | 5 | 91 | retained region |
  | 0x0B | 97 | live table overlaps the loader, stage or lease |
  | **6 / 7** | **110** | owner admission |
  | 0x0C | 126 | plan |
  | 8 | 140 | publish verify |
  | 9 | 144 | cookie |

- **How detail 7 arises** (lines 100-110):
  - `kui_native_sdk_sci_route_admit` checks the exact Evolution 1 and 2 owners. For F1RC's digest it returns 0 (`src/core/native_sdk_sci_route.c:106`).
  - The structural route `kui_native_sdk_sci_route_discover` (`native_sdk_sci_route.c:141-268`) then runs.
  - `if(admitted!=1)native_report(10u,admitted==0?6u:7u);` So detail 7 means **discover returned -1**.
  - Detail 7 also shows that this reader was built with `KUI_NATIVE_SDK_SCI_STRUCTURAL=1`. Without it, F1RC would have stopped with detail 6.

**This is not the layout or controller binding [code]**
- The D3/D4 layout is bound at run time in the worker, at Maple submit/completion boundaries:
  - `bind_runtime`, `src/loader/vmu_native_passive.c:2119-2127`, called at 2289, 2709 and 2872;
  - `kui_vmu_native_live_prepare`, `src/core/vmu_native_live.c:28`.
- The game had not reached its first Maple submit.

**K-UI's record**
- Source: the round's harness `docs/evidence/cdda-bd-round/bd_gates3.c` (commit 9's sources, `-DBD_UNALIGNED=1`, rule mask 1ff), rerun here as `g3_c9_on`. Its row equals the round's stored row (`runs/c9on-1ff.json`). [count]

| Field | Value |
|---|---|
| SCI family | 1 |
| Driver family | 1 |
| Submit | 8C1DAF8C |
| Driver initializer | 8C1DAA50 |
| Plain layout | not resolved |
| Layout rule | 4 (**D4**) |
| Heap family | 1 (TAIL32) |
| Initializer | 8C190DB0 |
| Release | yes |
| Call | 8C0CCF66 |
| Call pool | 8C4DBF00, 0x00B24100 |
| Exit family | 4 (entries 8C1930AC, 8C1930DC) |
| record, replay, encode, placed | all true |
| small, overlap, meets_stage | all false |
| Data words | 0 |
| Proof | false |
| Digest | `b02d095d…` |

- The base run (`runs/base-3f.json`, without the round's rules) has no record: F1RC was in group D. [count]
- **The page agrees with this record** [count]:
  - SUBMIT = submit.
  - INITIALIZER = initializer.
  - ENTRY HEAP = the call pool.
  - ORIGINAL RETURN 8C0CCF6A = call + 4.
  - The INITIALIZER SLOT 8C0CCFF4 is the literal loaded at 8C0CCF5C for the JSR at 8C0CCF66.

## Q2. Why the stage refused

**`0C4DBF20` against `8C4DBF00` [code]**
- The stage stores the lease as `lease->payload & 0x1fffffff` on purpose (`vmu_native_passive_stage.inc:647`).
- The route bind requires exactly that form (`vmu_native_sdk_sci_route_stage.inc:78`, detail 4). It passed.
- The allocator's actual return was already checked against the planned payload: `actual!=l->payload` fails (`src/core/vmu_native_heap.c:848-861`), and the stage then stops at phase 6, detail 0x61 (`vmu_native_heap_probe_stage.c:631-635`). It did not.
- So `8C4DBF20` = begin `8C4DBF00` + the 32-byte header, at the bottom of the pool.
- **The value is not a refusal, not a P0 return and not an arithmetic error.**

**F1RC's start-up order [code, program at 8C010000]**
- **The heap call:**
  - The entry goes through crt0 to `main` 8C0C8C20.
  - `main`'s first call (JSR at 8C0C8C34) is the heap wrapper 8C0CCF40.
  - The wrapper reads `*8C1EEA24`, rounds it down to 32 bytes, adds 32, and calls syMallocInit 8C190DB0 (JSR at 8C0CCF66) with begin 8C4DBF00 and size 0x8D000000 − begin.
  - The stage's heap hook runs here.
- **The SDK hardware init** `8C1917E0` runs only later, inside two system-start routines. Each first raises IMASK to 15:

  | System start | Called from | Hardware init at | Then calls the controller init 8C1906EC at |
  |---|---|---|---|
  | `8C0CD020` | 8C0CAA40, which `main` calls at 8C0C8C46 (`main`+0x26). Every branch calls it (sites 8C0CAABC and 8C0CAAE0), with no earlier return | 8C0CD038 | 8C0CD06A |
  | `8C0CCF7C` | 8C0CABC0, called by 8C0CACA0, which `main` calls at 8C0C8C90 (`main`+0x70). All three branches at 8C0CABD2 and 8C0CABF4 call it | 8C0CCF92 | 8C0CCFA6 |

  - `main` reaches both call sites with no branch in between.
- **The hardware init `8C1917E0`:**
  - resets the interrupt controller (BSR 8C191880);
  - calls the vector install 8C1BA878 (JSR at 8C1917EE), its only caller. The install copies the SCI family's source vector (8C1DA1D4) into the current VBR's copies and writes the default handler 8C1DA0A4 into VBR+0x1C8..0x2C4;
  - calls 8C1BAA50;
  - calls the cache init 8C1B9AB4 through P2;
  - tail-jumps to 8C1918F8.
- The VBR is K-UI's boot VBR 0x8C00F400 (`include/kui/retail_loader_layout.h:30`). The game does not change it before the install [inference].

**What discover checks, and what can and cannot pass at the heap call**
- **Argument checks** (`native_sdk_sci_route.c:149-155`: VBR range and alignment, SR MD and IMASK 15, callback range): they pass [code + inference].
  - VBR 0x8C00F400 is in range and 256-aligned.
  - The stage runs at IMASK 15, or it would have stopped at phase 3.
  - The callback is the same reader's as for the discs that played.
- **The image-only family**: found. The production `kui_native_sdk_sci_family_find`, run on the host on the unmodified file, returns 1 with [count]:
  - vector 8C1DA1D4;
  - normal handler 8C1DA260;
  - FPU handler 8C1DA3C8;
  - default 8C1DA0A4;
  - helper 8C1E66F8.
- **The live checks cannot pass before the hardware init** [code + inference]:
  - 24 words at VBR+0x600 must equal the vector, word 22 being the normal or FPU handler (247-256);
  - the selected, default and helper code must be live (257-262);
  - ERI and RXI at VBR+0x25C and +0x260 must hold the default (263-264).
  - The game's install has not yet run, so the copy and the default slots are not there, and discover returns -1.
- **Which live check fired first is not shown**: every one returns the same -1. It does not matter, because all of them need the hardware init to have run.

## Q3. Cause, D3/D4, the allocator record, history

**The cause: the heap initializer runs before the SDK hardware init.**
- The stage binds the SDK SCI route at the heap initializer call, assuming the SDK is already initialized there.
- K-UI's header states that assumption for the borrowed call: "The call is chosen to follow the SDK hardware init, as an SDK allocator initializer would" (`include/kui/vmu_native_heap.h:129`). [code]
- K-UI's combined-reader admission never checks the start order [code]:
  - `src/apps/games_native_cache.inc` calls `kui_native_sdk_sci_family_find` only for the reader-only fallback (111-119);
  - `src/core/vmu_native_resolution_cache.c` has no SCI check.

**Not D3/D4** [code, record]
- D4 made the record pass, so F1RC reached the stage.
- D4's binding itself never ran.
- D4's open question (`docs/cdda-groups-b-d-after-e1-study.md:389`: "the game calls the initializer twice with the same buffers. Whether the second call disturbs the bound controller was not read") is still unread.
- That second call is very probably the second system start [inference from code]: both starts call the controller init 8C1906EC → 8C1BB328 → the driver initializer 8C1DAA50 (literal at 8C1BB352).

**Not the allocator record** [code, count]
- Heap family 1, the initializer, the slot, the pool and the lease all agree and passed their checks.

**Was the stage reached in an earlier round? No.** [record]
- Before round 3, K-UI refused F1RC: `docs/library-compat-world.md:488` gives "Maple layout not resolved", CD music Off.
- D4 is new in round 3 (`docs/cdda-bd-round.md:125`, `:159`).
- The docs hold no other console record of the program.
- The D1 stops study recorded the call site and its caller (`docs/evidence/cdda-d1-stops-study-2026-12-07/starts.json`: call 8C0CCF66 in 8C0CCF40, called from `main` at 8C0C8C34). It did not record the order against the hardware init.
- The only earlier phase 10 / detail 7 stop, The House of the Dead 2 (`docs/native-zr-family.md:154`), had a different cause: the early family's nesting handler.

## Q4. Other programs, and fix designs

### Count: does the heap call come after the SDK hardware init? [count, heuristic]

**Method** (`order.py`, static; all 426 programs; records from `runs/c9on-1ff.json`):
1. The install routine is the function holding the first literal that names the family's source vector. The production finder supplies the vector.
2. H is that routine and its callers, to 5 levels: the hardware init, the system starts and so on.
3. From the record's heap call, the method walks every caller chain, up to 8 levels.
4. A chain is safe at the first level whose window, from its function's start up to the call it makes, loads an address in H or branches to H.
5. Function entries are literal-loaded addresses, plus BSR targets that open with a prologue.
6. The groups are `docs/evidence/cdda-groups-b-d-after-e1/groups.py`'s rule over the same run.

| K-UI group | Programs | Safe, same function | Safe, one caller up | **Suspect** | No heap call in the record | No SCI family |
|---|---|---|---|---|---|---|
| A (admitted with CD music) | 162 | 154 | 6 (Record of Lodoss War 978-982, 984) | **1: F1RC 425** | 1 (Unreal Tournament E, 1388) | 0 |
| B | 24 | 24 | 0 | 0 | 0 | 0 |
| C | 48 | 48 | 0 | 0 | 0 | 0 |
| D | 32 | 26 | 3 (Evil Twin 416, 417; Lodoss 983) | **3: UEFA Dream Soccer 1370; WWTBAM 1446, 946** | 0 | 0 |
| E | 97 | — | — | — | 97 | — |
| F | 63 | — | — | — | 36 | 27 |
| **All** | **426** | **252** | **9** | **4** | **134** | **27** |

**Validation** [count]
- Every disc that played music in round 3 comes out safe, in the same function:
  - KOF DM 1999 (US) 651;
  - F1 WGP 432;
  - Ms. Pac-Man 765;
  - Sega Extreme Sports 1077;
  - EOS 422;
  - Sega GT 1079;
  - Soul Fighter 1195;
  - Kao 629.
- MagForce 697 is safe too, so its hang before the game has another cause [inference].

**The suspects**
- **UEFA Dream Soccer** has F1RC's shape [code; inference]:
  - its wrapper 8C10FA40 is the same code, with initializer 8C110C60 called at 8C10FA66;
  - its only caller, 8C10FA7C, first calls a stub (8C11126C: `rts; mov #0,r0`).
  - It is in group D (layout not resolved), so it is not admitted.
- **The WWTBAM pair** are possibly artifacts. Their hardware-init caller sits behind a callback pointer registered at 8C01AE02, which the heuristic counts as part of the function at 8C01AD9C. They are not resolved, and not admitted.

**Caveats**
- Address order within a function stands in for execution order.
- Calls through tables and callbacks are invisible.
- Finding function entries is heuristic. Earlier versions reported 432 and EOS as false suspects because a literal-pool halfword decoded as a BSR.
- "Safe" says nothing about **a second system start after the heap call** (Speed Devils' class, and F1RC itself). That count was not made.

### Fix designs

**Design A: K-UI proves the start order (recommended)**
- **Where:** in `src/apps/games_native_cache.inc`, add a check beside the other combined-reader refusals (610-631). The pattern is `if(dual && !order_proved){log(...); native_cache_standalone(boot,map,standalone); result=...; goto finished;}`.
- **The check:** the record's heap call must be preceded by an SDK hardware init, in its own function or up its caller chains (the method above, made conservative).
- **What the owner sees:** with CD music On, the existing message "Only standalone New can take this game, but it has no CD music. Set CD music Off" (`games_native_cache.inc:203`, `210`) [code].
  - No new string is needed.
  - It stays within the authorized "show the reason where it cannot".
- **With CD music Off,** New already selects the reader-only module for F1RC [code: 536-542; 348-352, D3/D4 are offered only to the CD music reader that publishes bit 30]. That module binds the route late, at the game's GD calls (`src/loader/retail_async.c:1483` → `src/loader/native_standalone_reader.inc:19-60`).
- **Cost** [estimate]:
  - one K-UI commit, about 150-250 lines: the proof in `src/core`, a host test, and the call;
  - one host run of the production admission path over the 426. The expected change is exactly F1RC moving A → refused (reader-only), with no other change;
  - the GUI-lines check and a manual-copy ZIP.
  - No reader change. No console run is needed to establish the refusal.
- **Risk: low.**
  - A proof that is too strict refuses working discs. The count above shows none among the other 161 admitted programs.
  - The scan's launch-time cost on the console should go into the cached record. If it adds time, K-UI-to-bootstrap should be measured. [inference]
- **Model:** Opus, high effort, ultracode off. This diagnosis can serve as its spec, or a short spec can be written first at medium effort.

**Stop-gap: withdraw D4**
- D4 admits only F1RC today (`docs/cdda-groups-b-d-after-e1-study.md:47`).
- Removing its bit returns F1RC to its pre-round refusal [code; inference].
- **Cost:** a few lines in K-UI and a host run over the 426 [estimate].
- **Risk:** very low.
- **Limit:** it leaves the order unguarded for any future rule that admits a program of the same shape (UEFA is one).
- **Model:** Opus, medium effort.

**Design B: late bind, and bind again after each refill (would give F1RC its music)**
- **What:**
  - At the heap call, keep the lease. Do not stop when only the live checks fail and K-UI's record carries the proved "heap before hardware init" order.
  - Defer the route, read-ahead and loader-timeline binds until the live table first matches.
  - Use the same check the reader-only module makes at each GD call (`native_standalone_reader.inc:19-60`).
  - Bind again after every later refill. This is Speed Devils' fix F1, designed and not built: `docs/cdda-speed-devils-5b-result.md` "The fix, F1"; `docs/cdda-h2-spec.md` 5.12.
- **A one-shot borrowed call after the first hardware init is not enough** [code; inference]:
  - F1RC's second system start (`main`+0x70) refills the table again.
  - Other references reach the system-start paths later and may run in play: 8C056652 and 8C05D20E → 8C0CAA40; 8C0C9820 → 8C0CACA0; 8C0F29A2 and 8C0F2B02 → 8C0CABFE → 8C0CABC0. These are not read.
  - Without re-binding, the route would be lost for good, as in Speed Devils (`docs/cdda-speed-devils-5b-result.md` §1).
- **Questions for its study (unread):**
  1. How the stage tells "not started yet" from "changed context" without weakening the exact refusal (`vmu_native_sdk_sci_route_stage.inc:104-105`).
  2. What the two later hardware inits do to reader state installed before them:
     - the interrupt-controller reset;
     - the vector re-copy over VBR+0x100, +0x400 and +0x600, where the resident keeps route words (`R.vector600[...]`) and the reader-only source record (`R.vector100`);
     - the cache init 8C1B9AB4 → 8C1BA264, then CCR with OCI and ICI. Whether 8C1BA264 writes the operand cache back is not read. The game's own heap header is written before it, which suggests it does [inference].
  3. D4's second controller init in the same start.
- **The AGENTS.md rules that apply:**
  - one behaviour change per commit: F1 (re-bind) first, with its own console round, then the late first bind;
  - gate the change by the structural record flag, so that the other 160 programs keep their exact path.
- **Cost** [estimate]:
  - a design study;
  - two reader + K-UI builds;
  - two console rounds: F1RC with CD music On, Speed Devils menu-race-menu, and two controls (for example KOF DM 1999 and EOS), first and repeat launches.
- **Risk: medium to high.** It touches the shared reader and the stage's refusal.
- **Model:**
  - **The study: the strongest model (Fable), max effort, ultracode off.** This step would run on Fable and use the owner's Fable usage, so it needs the owner's go-ahead first. Without it, use Opus at max effort.
  - The builds: Opus, high effort.

## Console run

- **None is needed to settle the cause.**
- **One optional run** (not requested, about one launch): F1RC with Background New, CD music Off, Virtual VMU Off on the current K-UI. It would show whether F1RC runs at all on the reader-only module that Design A leaves it with.
  - That module binds at the game's GD calls. It would probably bind between the two system starts and then lose the route at the second one. Its reads would then stay in the foreground, with no stop [inference].
  - Record the module path, build and payload CRC, and the Diagnostics first line.

## Left unmeasured (by the owner's usage rule)

- Which of discover's live checks fired first. The page cannot show it, and it does not change the cause.
- Whether 8C1BA264 writes back the operand cache (Design B).
- When the later references to the system-start paths run during play: a 50/60 Hz change, a soft reset, or something else (Design B).
- D4's second-controller-init question.
- UEFA's and the WWTBAM pair's order beyond the heuristic (all three are not admitted).
- How many admitted programs run a system start again after the heap call (Speed Devils' class).
- The heuristic itself: it has no control-flow analysis and no indirect calls.

## Record correction for the caller

`docs/cdda-bd-round.md` has two wordings to correct:
- **Line 6:** "stopped on the allocator probe's page". The step that stopped was the SDK SCI route bind; the allocation had succeeded.
- **Line 159:** "the allocated payload `0C4DBF20` lies outside the heap's segment (`8C4DBF00`)". `0C4DBF20` is the lease payload `8C4DBF20` in physical form, 32 bytes above the pool start.

Suggested model: Opus or Sonnet, low effort.

## Scratch files (all in the scratchpad, none in the repository)

All paths below are in `/tmp/claude-0/-home-user-K-UI-NeXT/ab916df9-0d73-5544-8f98-7ed71687a0dd/scratchpad/bdr/`.

- **This file:** `diag-f1rc.md`.
- **The ordering heuristic:** `f1rc-tools/order.py`.
- **The group join:** `f1rc-tools/bygroup.py`.
- **The host harness for the production family finder:** `f1rc-tools/scifam.c`. Built with `gcc -O1 -std=gnu11 -Iinclude -Isrc/core scifam.c src/core/native_sdk_sci_family.c src/core/hash.c -Wl,--unresolved-symbols=ignore-all`.
- **Results:**
  - `f1rc-work/order-all5.json`: the final run.
  - `f1rc-work/g3_c9_on-425.json`: the record rerun.
- **Private program copies and disassembly:** `f1rc-work/prog.bin` and `prog.dis`, and `f1rc-work/p432/`, `p1370/` and `p1446/`. They are kept out of the repository; delete them when the diagnosis is closed.
