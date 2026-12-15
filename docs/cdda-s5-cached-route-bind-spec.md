<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: fix S5, the heap call's route searches in a guarded cached scope

Written 15 December 2026 (CST), from the COLD 40 diagnosis
([README](evidence/cdda-cold40-dave-mirra-diagnosis/README.md), fix F1). The
owner asked for it on 15 December ("Accept S1 and spec S5"). **Not built. Not
run on a console.**

- Intended build effort: high.
- Evidence: [`evidence/cdda-s5-cached-route-bind-spec/`](evidence/cdda-s5-cached-route-bind-spec/README.md).
- Form: it follows the S1 spec ([cdda-s1-zero-tail-cache-spec.md](cdda-s1-zero-tail-cache-spec.md)).
- Prototype: one was built in a scratch tree to settle the open design point
  and to count room, stack and reach. Its edits are kept as the evidence's
  `proto.patch`. **No module from it is delivered.**

Tags:
- [code]: this repository's source at `f6c87a08`.
- [linked]: read in the bytes of our own builds: the S1 reader, and the
  scratch prototype.
- [program]: read from the original game files, or from the start-up model
  run on them, in place. No game byte is in the evidence.
- [record], [console].
- [count]: a host count.
- [estimate]: arithmetic on counts and stated rates.
- [inference].
- [design]: a choice made here.

## In short

- **The cost** [console, program; the diagnosis 1 to 3]. Dave Mirra waits
  about 18 s on "COLD 40 SDK ROUTE BIND BEGIN", on both pressings.
  - Both SH-4 caches are off at the game's heap call (CCR 0). Bootstrap 2
    writes 0, and the game's entry only ORs in `0x800`. The game turns its
    caches on (`0x105`) only after that call.
  - The CD music reader's late route runs two whole-image searches at that
    call, completely uncached:
    - the discovery, `kui_native_sdk_sci_route_discover`;
    - the waiting route's finder, `kui_native_sdk_sci_family_find`.
  - That is about 254 million instructions for Dave Mirra PAL.
  - F1 Racing Championship sits about 5 s on the same line (S1 Part B).
- **The change** [design]. One behaviour change, in the CD music reader's
  stage only, under a new switch `KUI_NATIVE_CACHED_ROUTE_BIND` (recipe flag
  `TOY_ROUTE_BIND_CACHED`):
  - two new entries in `native_proof_cache_scope.inc`. Each is a copy of the
    standalone reader's guarded SDK scope (`native_sdk_cache_scope.inc`),
    with only four parameters changed: the admitted CCR, the restore value,
    the leaf and the output bound.
    - `kui_native_heap_cached_route_discover`, around the discovery
      (through a 4-argument leaf);
    - `kui_native_heap_cached_sdk_family`, around the finder.
  - The bind and the wait call these entries in place of the searches.
  - One screen line, "COLD 40 CCR xxxxxxxx", prints the CCR the scopes will
    read.
  - The searches' code, arguments and answers do not change.
- **The guard** [design].
  - Run through P2.
  - Enter only when **all** of these hold. Otherwise call the search with
    CCR untouched.
    - SR has MD and IMASK 15 (BL is set by the heap hook);
    - the MMU is off;
    - **CCR reads exactly `0x000`**;
    - the image is `8C010000` with its exact load bounds;
    - the 44- or 16-byte output lies in RAM, aligned and outside the image;
    - the stack is above `8C010000` with room for the 12-byte frame.
  - When it enters: enable `0x909`, which turns both caches on and
    invalidates both. Call the search. Purge all 16 MiB (OCBP). Write
    `0x808`: both caches off and both invalidated, which reads back 0, the
    game's own CCR.
- **The open point, settled** [code, program]. The discovery's live-read
  callback may stay inside the scope; no split is needed (3.5).
  - The callback (`native_read`) reads RAM only, through areas 0, P1 or P2.
    It refuses every other address, so no register, store queue, DMA or GD
    address can be reached.
  - The game is suspended with BL set.
  - The entry invalidate empties the operand cache.
  - P1 writes are write-through.
  - On the five programs that enter, the discovery makes **one** live read,
    `8C00FA00`, and the finder makes none.
- **Both caches** [estimate]. With the operand cache alone, Dave Mirra would
  still take 5 to 9 s. Instruction fetch is most of the 18 s.
- **Reach** [count, program]: of K-UI's 195 READY programs,
  - **5 enter**: Dave Mirra PAL and US, Suzuki Alstare PAL and US, and F1
    Racing Championship. Each is a late-route program with CCR 0 at its call;
  - **182 are shown to decline** (`0x105`, `0x121` or `0x125`);
  - **8 are unresolved**: the model does not reach their call (4.2);
  - the other 231 of the 426 never reach the stage.
- **Saving** [estimate], from COLD 40 to COLD 41:
  - Dave Mirra (both): from 18 s to about 1.6 to 2.4 s, **about 16 s per
    launch**;
  - F1 Racing Championship: from about 5 s to about 0.6 to 0.9 s, **about
    4 s**;
  - Suzuki (both): about 3 to 7 s, never timed.
- **Room** [count, prototype]: the stage grows by 652 bytes, and its end
  moves `8CED8228` → `8CED84A8`, leaving 162,648 bytes below `8CF00000`.
  Stop above +768.
- **Console** (section 9): one launch per game on the new reader.
  - Dave Mirra PAL and F1 Racing Championship PAL, against S1 Part B's
    videos of 14 December (same K-UI, same settings).
  - One control, Vigilante 8: Second Offense PAL. Its CCR line must read
    `00000121`, so the guard declines, and its discovery binds through the
    new entry.
- **Estimate**: one build at high effort, one console round, 0 or 1 fix
  round.

## 1. Baseline and scope

- **The base** [record: [cdda-s1-zero-tail-cache-delivery.md](cdda-s1-zero-tail-cache-delivery.md),
  `accepted-progress.md`].
  - K-UI `24e67e824a4c`, with the CD music reader `84b6a23bde6c`:
    - 376,392 bytes, SHA-256
      `cd62a1706476f4d00b1b4a0eeea7f31491a69ec5c8e991b6bdbb25889219affc`;
    - payload CRC32 `CB34BB0A`, word `0xFF8003FF`, lease 0x47000;
    - stage end `8CED8228`.
  - Source: A1 `75805fbd` plus S1 `84b6a23b`, and the record `7da1cf88`.
  - Accepted 15 December for the zero-tail speed-up. Every title accepted on
    `75805fbde542` keeps its acceptance.
- **The recipe**: S1's
  (`docs/evidence/cdda-s1-zero-tail-cache/build.sh new`, that is A1's flags
  plus `TOY_ZERO_TAIL_CACHED=1`), plus `TOY_ROUTE_BIND_CACHED=1`.
- **Kept as it is:**
  - K-UI `24e67e824a4c`;
  - the CART lease reader `be05b52800ec`;
  - every other reader and module;
  - round 2b's reader `9d30e9155a1e` and K-UI `fdec3387be2a`, and S2's K-UI
    `5e555cf70a86`. All three are pending on the console, and S5 does not
    touch them;
  - the delivered native candidate `f8807cb16561`, under AGENTS.md's
    measurement checkpoint (check 7).
- **Conditions before commit 1:**
  1. The owner approves this spec (section 10, decision 1).
  2. Verify remote Main's head, and merge it if it has moved. This is a
     module-only delivery, so run `python3 tools/check_gui_lines.py
     --installed-has 40a75f06`. That commit is the late route's K-UI side,
     which is in `24e67e824a4c`; A1 and S1 used the same check.
  3. The build's step 0 (section 7).
- **In scope:**
  - the two scope entries (3.2);
  - the leaf and the two calls (3.3);
  - the switch and recipe (3.4);
  - the CCR line (3.6);
  - host tests (section 6).
- **Not in scope:**
  - K-UI;
  - every other reader (section 4.1);
  - round 2b's code;
  - S3 and S4 (section 12);
  - the bytes of the relay's scopes (discovery, CRC, resolution, extent,
    zero tail) and of the standalone scope;
  - menus, start-up, branding and the updater.
- **By the owner's standing request of 5 December:** do the build's step 0
  and the checks in section 7, and no more, plus one independent read.

## 2. The behaviour change

| Launch | Today (`84b6a23bde6c`) | With S5 |
|---|---|---|
| CCR reads `0x000` at the heap call. This is a late-route program: Dave Mirra ×2, Suzuki ×2, F1 Racing Championship | The discovery runs, then the finder, with both caches off. Dave Mirra takes about 18 s on COLD 40; F1 Racing Championship about 5 s | The same two searches, the same arguments and the same answers, with both caches on. Then a purge, and CCR is written `0x808`. About 1.6 to 2.4 s and 0.6 to 0.9 s |
| CCR reads anything else (`0x105`, `0x121`, `0x125`, …) | The searches run in the game's own cache state | Unchanged. The guard calls the search with CCR untouched. Vigilante 8 (`0x121`) and Star Wars Demolition (`0x125`) use the operand cache as RAM, so a `0x909` write would destroy that RAM. They must not enter |
| An exactly admitted owner (`admit` returns 1) | No discovery. No finder unless the late route waits | Unchanged |
| Any guard condition fails (SR, MMU, bounds, stack) | — | The search runs uncached, as today |

[code: `vmu_native_sdk_sci_route_stage.inc:69-78`, `:81-159`;
`native_sdk_cache_scope.inc:1-148`]

After COLD 40, one new line follows: "COLD 40 CCR xxxxxxxx" (3.6). Nothing
else on the screen or in the report changes. The game finds CCR reading 0
after the stage, exactly as today.

## 3. The design

### 3.1 Where the searches run today

The searches run in the heap-call stage, not the relay [code; the
diagnosis 2].

- The heap hook (`vmu_maple_observe_boot.S`) masks SR (BL, IMASK 15). It
  calls the game's initializer, then jumps to the stage installer on the
  stage's 64 KiB installer stack (`vmu_native_heap_probe_stage.c:316`). It
  does not touch CCR.
- The passive stage's dual bind (`vmu_native_passive_stage.inc:769-781`)
  enters `native_sdk_sci_route_bind`
  (`vmu_native_sdk_sci_route_stage.inc:81`). Inside the bind:
  - `:83` "COLD 40 SDK ROUTE BIND BEGIN";
  - `:128-129` reads SR and VBR;
  - `:136-138` `kui_native_sdk_sci_route_admit` returns 0 for an unknown
    digest, with no reads;
  - `:145-147` runs the discovery
    (`src/core/native_sdk_sci_route.c:141-268`). It does 5 whole-image scans
    for Dave Mirra, then a few live reads through `native_read`. On a late
    program it refuses (-1);
  - `:153-157` `kui_native_sdk_sci_late_waits` admits the late row, and
    `native_sdk_sci_route_wait` (`:69-78`) calls the finder at `:73`
    (`src/core/native_sdk_sci_family.c:24-104`). The finder works on the
    image only;
  - `:77` "SDK SCI ROUTE WAITS / LEVEL 0", then `:159` "COLD 41 SDK ROUTE
    WAITS".
- Both searches are pure. They write only their own stack and their
  output: the 36-byte plan, or the 16-byte family. The discovery's only
  other access is the callback.

### 3.2 The scope entries

The new code goes in `src/loader/native_proof_cache_scope.inc`, after the
zero-tail scope (`:451-533`):

```c
#if KUI_NATIVE_CACHED_ROUTE_BIND
#if !KUI_NATIVE_COLD_CRC_CACHE || !KUI_NATIVE_LATE_ROUTE || KUI_NATIVE_PHYSICAL_DISC
#error "The heap call's cached route bind (docs/cdda-s5-cached-route-bind-spec.md 3.2)"
#endif
/* kui_native_heap_cached_route_discover, kui_native_heap_cached_sdk_family */
#endif
```

Each entry is the standalone SDK scope (`native_sdk_cache_scope.inc:9-147`):
- its 112 halfwords;
- its 12 literals (272 bytes);
- its labels renamed (`.Lhdisc_`, `.Lhsdk_`);
- its own marker symbol (`__kui_native_heap_cached_route_discover`,
  `__kui_native_heap_cached_sdk_family`).

The **only** differences from the standalone scope:

| | Standalone scope | Discovery entry | Finder entry |
|---|---|---|---|
| Expected CCR (`.Lx_expected`) | `0x100` | **`0x000`** | **`0x000`** |
| Enable (`.Lx_on`) | `0x909` | `0x909` | `0x909` |
| Restore (`.Lx_restore`) | `0x908` | **`0x808`** | **`0x808`** |
| Output bound (two `mov #n` immediates) | 16 | **44** | 16 |
| Leaf literal | `kui_native_sdk_sci_family_find` | **`kui_native_heap_route_discover_leaf`** | `kui_native_sdk_sci_family_find` |

What the guard keeps, unchanged:
- SR & `0x400000f0` = `0x400000f0` (MD, IMASK 15);
- MMUCR.AT clear;
- image = load = `KUI_RETAIL_EXEC_ADDRESS`, with `0 < bytes ≤ RAM end − image`;
- the output is in RAM, 4-aligned, and does not overlap the image;
- the stack is ≥ `8C010000`, 4-aligned, with room for the 12-byte frame.

The entry sequence:
1. Jump to P2.
2. Write CCR, then 8 NOPs.
3. Fall through to the call. The leaf is called through its P1 literal.

The exit sequence, in P2:
1. Purge `8C000000`–`RAM end` in 32-byte steps (OCBP).
2. Write `0x808`, then 8 NOPs.
3. Return the leaf's r0 unchanged.

On the restore value [design]:
- The relay's exit writes `entry | 0x808` (`retail_stage.S:387`, `:434`).
  With the entry fixed at 0, that is `0x808`.
- OCI empties the operand cache.
- ICI empties the instruction cache. This matters because the game later
  enables its caches with `0x105` (`AC044ADE` in Dave Mirra), and `0x105`
  carries no invalidate. So no line from the stage may be left to hit
  (3.5).
- Both bits read back 0, so the game sees CCR 0, as today.

### 3.3 The leaf and the calls

The scope passes four arguments. The discovery takes nine, so the change
adds a 4-argument leaf in `vmu_native_sdk_sci_route_stage.inc`, before the
late-route block (`:45`):

```c
#if KUI_NATIVE_CACHED_ROUTE_BIND
#if !KUI_NATIVE_LATE_ROUTE || !KUI_NATIVE_SDK_SCI_STRUCTURAL
#error "The cached route bind caches the late route's searches (docs/cdda-s5-cached-route-bind-spec.md 3.3)"
#endif
#include "kui/native_sdk_sci_family.h"
struct native_route_discover_io {uint32_t vbr,sr,callback;struct kui_native_sdk_sci_route_plan plan;};
_Static_assert(sizeof(struct native_route_discover_io)==44u,"the discovery scope bounds 44 bytes");
int kui_native_heap_cached_route_discover(const void *,size_t,uint32_t,struct native_route_discover_io *);
int kui_native_heap_cached_sdk_family(const void *,size_t,uint32_t,struct kui_native_sdk_sci_family *);
int kui_native_heap_route_discover_leaf(const void *,size_t,uint32_t,struct native_route_discover_io *);
int __attribute__((noipa)) kui_native_heap_route_discover_leaf(const void *image,size_t bytes,uint32_t load,
    struct native_route_discover_io *io) {
    return kui_native_sdk_sci_route_discover(image,bytes,load,io->vbr,io->sr,io->callback,
        native_read,NULL,&io->plan);
}
#endif
```

The wait, at `:73`, under the switch:

```c
const bool found=kui_native_heap_cached_sdk_family((const void *)(uintptr_t)load,exec_bytes,load,&f)==1;
```

The bind, at `:145-147`, under the switch:

```c
if(admitted==0) {
    struct native_route_discover_io io={.vbr=vbr,.sr=sr,.callback=exports.callback};
    admitted=kui_native_heap_cached_route_discover((const void *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,
        exec_bytes,KUI_RETAIL_EXEC_ADDRESS,&io);
    plan=io.plan;
}
```

Why copying `plan` after the call is equivalent [code]:
- The bind reads `plan` only when `admitted==1`. Every other value either
  reports 6 or 7, or returns through the late wait (`:153-167`).
- The discovery returns 1 only right after a whole-struct write of `*out`
  (`native_sdk_sci_route.c:186-188`, `:265-267`).
- So on every path that reads `plan`, `io.plan` holds exactly what
  `&plan` would have held. When the discovery is skipped (`admitted≠0`),
  `plan` keeps admit's output as before.

The prototype shows this in the linked bytes [linked; `outputs/same-code.txt`,
`outputs/literals.txt`]:
- The discovery, the finder, `native_read`, SHA-256 and the admission are
  the same code apart from relocated words.
- The wait differs by one word: its call literal.
- Only the bind names the discovery scope. Only the scope names the leaf.
  Only the leaf names the discovery and `native_read`. Only the wait names
  the finder scope, and only that scope names the finder.

### 3.4 The switch and the recipe

In `Makefile.vmu-native-toy-suite`:
- add `TOY_ROUTE_BIND_CACHED ?= 0` beside `TOY_ZERO_TAIL_CACHED` (`:171`);
- add a block after S1's (`:1426-1437`). When the flag is 1:
  - it requires `TOY_LATE_ROUTE=1` and `TOY_ZERO_TAIL_CACHED=1`, so S5 is
    built only on S1's line;
  - it adds `-DKUI_NATIVE_CACHED_ROUTE_BIND=1` to `FLAGS` and
    `NATIVE_FLAGS`.

  Any value other than 0 or 1 is an error.
- add `TOY_ROUTE_BIND_CACHED=1` to the build stamp line (`:1544`).

Requiring `TOY_ZERO_TAIL_CACHED` is a design choice. It keeps one line of
readers and makes the switch-off identity (check 1) S1's bytes.

A witness test, as S1's, has two halves:
- the recipe's dry run (`make -n`) with the flag carries the define on the
  stage units;
- without the flag, no unit carries it.

### 3.5 Why the searches are safe in the scope

Each step below was checked against code, the linked prototype or the
programs.

**State at entry** [code, program]:
- SR is `0x700000f1` at the call on all five programs (BL, MD, RB, IMASK
  15), so no interrupt runs.
- The game is suspended inside its own initializer call until the stage
  returns, so no game code runs.
- The MMU is off (checked).

**The callback** [code; `vmu_native_heap_probe_stage.c:416-421`]:
- `native_read` returns false unless the address is word-aligned, in area
  0, P1 or P2, and physically in `0C000000`–`0CFFFFFC`, that is, main
  RAM.
- It cannot reach P4 or area 7. That rules out the store queues, the CCR
  and MMU registers, DMAC, TMU and SCIF. It cannot reach areas 1 to 6
  either: G1 and GD, G2 and AICA, PVR, Maple.
- A read is one 32-bit load.

**Coherence** [code, inference]:
- The entry write `0x909` sets OCI and ICI, so every line the scope later
  holds was filled from RAM inside the scope.
- `0x909` has CB = 0, so P1 writes are write-through. The searches write
  only P1: the stack and the output, both checked to be in P1 RAM. No
  dirty line can hold data RAM lacks.
- A repeat read of the same line could, in principle, see the line as it
  was at its first read. That matters only if another bus master wrote that
  word during the scope. The CPU is the only master the stage controls.
- The live words read are the game's VBR table (`VBR+0x600`) and its code
  words (`live_words`, `:259`). These are CPU-written tables and code, not
  DMA targets [inference].
- **On the five programs that enter there is exactly one live read**
  [program; `outputs/live-points.jsonl`]. It is at `8C00FA00`
  (`VBR 8C00F400 + 0x600`, P1), and the discovery then refuses (-1). No
  line is read twice, and no read is refused or outside P1. The finder
  makes 0 live reads and returns 1.
- By contrast, Vigilante 8 makes 159 reads, 136 of them to repeated lines,
  and binds. Its CCR `0x121` keeps it out of the scope.
- The stale-line question therefore does not arise on any program the
  scope admits today. On the 8 unresolved programs (4.2), a repeat read
  could arise only if they enter, bind structurally, and a DMA wrote their
  vector table during the stage. This is labelled an inference, not
  measured.

**The exit** [code; `outputs/scope-model.txt`]:
- OCBP over all RAM writes back any dirty line and invalidates every line.
  With write-through there are none, so the purge only invalidates. A
  concurrent DMA target in RAM is therefore never overwritten by the purge.
- `0x808` then turns both caches off and invalidates both.
- The scope model tracks lines and requires none to survive. The mutations
  that leave CCR wrong at exit are all rejected:
  - `0x000` (no invalidate);
  - `0x800` (no OCI);
  - `0x008` (no ICI);
  - `0x908` (instruction cache left on);
  - `0x105` (the game's profile).

**The instruction cache.** Enabling it inside the stage requires four
things:
1. The CCR write runs from P2, followed by 8 NOPs. This is the standalone
   shape, and the model rejects every NOP removed and the leaf called
   through P2.
2. The enable invalidates (ICI), so no line from before the stage is used.
3. The stage writes no code inside the scope. The searches are pure (3.1,
   3.3).
4. The exit invalidates (ICI), so no stage line survives into the game's
   `0x105`, which carries no invalidate.

The instruction cache is off again after the scope. The bind's later
publication writes are uncached, as today.

**Operand cache only, or both** [estimate; the diagnosis 3.2]:
- With the operand cache alone (`0x009`), Dave Mirra would take 5.1 to
  9.4 s.
- Most of the 18 s is uncached instruction fetch: the diagnosis's fit gives
  9 to 12 cycles per instruction.
- Both caches give 1.41 to 2.09 s before the purges. Both are on, as in the
  standalone and relay scopes. The model rejects the operand-only enable
  `0x009` as a mutation.

**The stack** [linked; `outputs/stack-depth.txt`]:
- The bind's closed depth goes from 1,100 to 1,156 bytes:
  - its frame grows from 120 to 164 bytes (+44 for `io`);
  - the scope's frame is 12 bytes;
  - the leaf's is 24.
- That is on the 64 KiB installer stack. The guard's own stack check is
  above `8C010000`.

**Things not done:**
- no BIOS call (the literals show none in either search);
- no store queue, no DMA, no GD access;
- no VBR or SR change;
- no publication inside the scope. The bind's slot writes stay outside, as
  the standalone scope's contract requires.

### 3.6 Screen line, report, entry word, K-UI

- **The CCR line** [design]. Under the switch, the bind prints
  `retail_display_hex("COLD 40 CCR",native_word(UINT32_C(0xff00001c)))`
  right after "COLD 40 SDK ROUTE BIND BEGIN".
  - Reading CCR is allowed from P1. It is the value both scopes will
    compare.
  - It settles the cause on the console at the cost of one screen row, as
    the diagnosis's section 7 asked. Predicted values: Dave Mirra and F1
    Racing Championship `00000000`, Vigilante 8 `00000121`.
- No report row, no capability bit. The word stays `0xFF8003FF`, so K-UI
  `24e67e824a4c` gives all 426 programs the same answers (READY 195).
- K-UI is not rebuilt. `gui-lines.json` does not change.

### 3.7 Room

Counted on the prototype [count; `outputs/room.txt`]:
- **Stage**: `stage.bin` grows by 652 bytes, from 368,136 to 368,788:
  - two scopes of 272 bytes each;
  - a 48-byte leaf;
  - the bind +72 bytes;
  - the CCR line's string, and alignment.
- **End**: `8CED8228` → `8CED84A8`, leaving 162,648 bytes below
  `8CF00000`.
- **Other parts**: the worker, resident-sci and resident-legacy are equal
  with the label replaced. The auxiliary is byte-identical. The front page
  stays 2,236 of 4,096. The low hook is unchanged.
- **Stop rule**: stop and ask if the stage grows more than 768 bytes, or if
  any other part changes beyond its label.

## 4. Reach

### 4.1 Which installed readers have the bind

- Only the CD music reader's recipe sets `TOY_LATE_ROUTE`, and S5's switch
  requires it and `TOY_ZERO_TAIL_CACHED` [code].
- Every other installed recipe compiles without the new define (check 2),
  including the CART lease reader, the duals, Standard, the physical-disc
  readers, Smash and Windows CE.
- The standalone scope (`KUI_NATIVE_COLD_SDK_CACHE`) is not changed.

### 4.2 Which launches enter the scope

Counted with the start-up model, with CCR modelled as a register starting
at 0 [program, count; `make_emu_ccr.py`, `outputs/ccr-at-call-ready.jsonl`,
`outputs/ccr-at-site-18.jsonl`]. The model run covers K-UI
`24e67e824a4c`'s 195 READY programs on S1's route E.

| CCR at the heap call | Programs | The scope |
|---|---:|---|
| `0x000` | 5: Dave Mirra PAL 206, US 207; Suzuki Alstare PAL 1284, US 1285; F1 Racing Championship 425 | **enters**, both scopes (discovery, then finder) |
| `0x105` | 168 at the model's break, and 10 more at their stage call site (1107, 1315, 502, 583, 753, 868, 869, 870, 940, 941) | declines |
| `0x121` | 2: Vigilante 8: Second Offense PAL 1399, US 1400 | declines |
| `0x125` | 2: Star Wars Demolition PAL 1232, US 1233 | declines |
| not reached by the model | 8: Toy Ranger 1352, Toy Commander 1354 and 1355, Toy Racer 1356, Grinch 522 and 523, MTV 691 and 692 | **unresolved** |

- **The five.** Each has a single CCR write before the call, the entry's
  `0x800`. That agrees with the diagnosis's section 4 (every late row) and
  its `model-ccr.txt`. Vigilante 8's `0x121` and Star Wars' `0x125` are its
  `0x929` with the invalidates read back as 0.
- **The 8 unresolved.** The model stops before their call:
  - Toy Ranger, Toy Commander and Toy Racer at the 400 M step limit;
  - Grinch leaves the program at 1.39 M steps;
  - MTV jumps to a marked address at 4.26 M steps.

  Each had only the entry write so far. If any of them reads 0 at its call,
  it enters the scope under the same guard and gets the same speed-up. This
  is not established.
- **Round 2b's programs** (1018, 1019, 169, and also 170) read `0x105`. S5
  does not engage for them [`outputs/ccr-at-call-2b.jsonl`].
- **The other 231** of the 426 are not READY on the CD music route, so they
  never reach the stage.
  - UNSUPPORTED 171;
  - POOL_OVERLAP 42;
  - POOL_SMALL 15;
  - POOL_STAGE 2;
  - READER_TOO_OLD 1.
- **What decliners see.** Every decliner that runs the discovery now goes
  through the leaf and the declined guard: about 30 more instructions and
  one CCR read, with the same answer.

## 5. The saving

These are estimates, using the diagnosis's counts and rates
(`evidence/cdda-cold40-dave-mirra-diagnosis/outputs/bounds.txt`), plus the
two purges.

- **Each purge**: 524,288 OCBP steps of 4 instructions, run from P2 at the
  diagnosis's fitted 9 to 12 cycles per uncached instruction. That is about
  0.08 to 0.16 s each [estimate; not counted on the console].
- **Both scopes engage on the five**, so there are two purges.

| Program | COLD 40 today | Caches on | + 2 purges | With S5 | Saving |
|---|---:|---:|---:|---:|---:|
| Dave Mirra PAL | 18 s [console] | 1.41–2.09 s | 0.16–0.32 s | **1.6–2.4 s** | **15.6–16.4 s** |
| Dave Mirra US | 18 s [console] | 1.43–2.12 s | 0.16–0.32 s | 1.6–2.4 s | about 16 s |
| F1 Racing Championship | about 5 s [console, S1 Part B] | 0.39–0.58 s | 0.16–0.32 s | **0.55–0.9 s** | **about 4–4.5 s** |
| Suzuki PAL, US | 4.1–7.9 s [estimate; never timed] | 0.39–0.58 s | 0.16–0.32 s | 0.55–0.9 s | about 3.2–7.4 s |
| Every other program | unchanged | | | unchanged | 0 |

On the video, Dave Mirra's "reader's first screen to black" should fall
from 29 s (S1 Part B) to about 12 to 14 s.

## 6. Commits

One behaviour change in one source commit, then a record, as in S1:
1. **S5:** the scope entries (3.2), the leaf and calls (3.3), the switch
   (3.4), the CCR line (3.6), with host tests (below). The CCR line is under
   the same switch and only reads, so it ships with the change it measures.
2. **The reader-inputs record** (`config/distribution.json`), after the
   comparisons. No source change.

Then the build's evidence and the delivery record go in docs-only commits.
`docs/gui-lines.json` does not change.

**Host tests** [design]:
- **The scopes, linked.** Add a runner `tests/test_native_heap_route_scope.py
  --elf STAGE [--old-elf OLD_STAGE] --report REPORT`. It reuses
  `tests/test_native_stage_discovery_scope.py`'s `Scope` as
  `tests/test_native_standalone_sdk_cache.py` does, parameterised only by
  the entry, the leaf, the output size, the admitted CCR and the restore.
  The standalone test's defaults stay as they are.
  - **Pin.** Each entry's linked body is the standalone shape (112
    halfwords, 12 literals). Only the five parameters in 3.2's table
    differ.
  - **Execute.** Run each entry under the standalone test's configurations,
    plus the CCR profiles `0x000`, `0x100`, `0x105`, `0x121`, `0x125`,
    `0x929`, `0x800`, `0x808`, `0x008`, `0x001` and `0x101`, the four
    output-boundary placements, 3 seeds and 3 results. The prototype ran
    720 cases per entry, 108 of them engaged.
    - The guard enters only on CCR `0x000` with every other condition
      held.
    - R4 to R7 reach the leaf unchanged, and R0 returns unchanged.
    - CCR is written `0x909` then `0x808`, only from P2, with the purge
      before the restore.
    - No operand or instruction line survives the exit.
    - No write falls outside the 12-byte frame and the leaf's frame and
      output.
  - **Mutations**, all of which must be rejected:
    - each of the 11 NOPs after a CCR write;
    - the exit CCR `0x000`, `0x800`, `0x008`, `0x908` and `0x105`;
    - the enable `0x009` and `0x901`;
    - the leaf called through P2;
    - the admitted CCR `0x100`;
    - the purge removed.

    That is 21 in total; the prototype rejects 21 of 21.
  - **The calls.** In the stage ELF:
    - the bind's call literal names `_kui_native_heap_cached_route_discover`;
    - the wait's names `_kui_native_heap_cached_sdk_family`;
    - no literal outside the leaf names `_kui_native_sdk_sci_route_discover`;
    - no literal outside the finder entry names
      `_kui_native_sdk_sci_family_find`.

    With `--old-elf` (the switch-off build), both markers are absent and
    the base's direct calls are present.
- **The witness test** (3.4).
- **Stack audits.** If an existing stage stack or route audit names the
  bind or the wait, add the two entries as 12-byte nodes and the leaf as a
  node. Do not loosen any bound. The closed depth must be ≤ 1,156 + 16
  bytes.
- **Known failures at the base** (those S1's build record names) must fail
  the same way, and no other test may fail.

## 7. Checks for the build

These checks and no more. No game file is needed except for check 6's
stage check, which reads the originals in place as S1's did.

**Step 0** (host, before commit 1):
- Rebuild `84b6a23bde6c` from the merged head by S1's recipe
  (`docs/evidence/cdda-s1-zero-tail-cache/build.sh new 84b6a23bde6c`). It
  must give SHA-256 `cd62a170…9219affc`. The prototype did, twice.
- Run S1's `recipes.sh` on the build's tree. It must give the same output
  (the dry runs do not set the new flag).
- **Stop rule:** if either differs, stop and ask.

1. **Switch off** (the deciding check). At commits 1 and 2, S1's recipe
   without `TOY_ROUTE_BIND_CACHED` (label `84b6a23bde6c`) gives
   `cd62a170…9219affc` exactly.
2. **Preprocessing, switch off.** Run S1's preprocessing comparison with
   the changed files `native_proof_cache_scope.inc`,
   `vmu_native_sdk_sci_route_stage.inc` and the toy-suite makefile.
   - Every translation unit of the installed recipes and K-UI is
     preprocessed without the switch, in the new tree and in the base tree.
     They must be equal, line markers and blank runs aside.
   - Count the units that open a changed file.
3. **Host cases:** section 6's tests, with every mutation rejected. This
   includes the exit CCR left wrong: `0x000`, `0x800`, `0x008`, `0x908` and
   `0x105`. Also run the existing standalone, discovery-scope, extent and
   zero-tail scope tests and the route's host tests, unchanged and passing.
4. **The linked answers, unchanged.** Run the evidence's `same_code.py`
   between `84b6a23bde6c` and the new reader:
   - the discovery, the finder, `native_read`, SHA-256 and admit are SAME
     CODE;
   - the wait differs only in its call literal;
   - `literals.py` gives 3.3's map.

   With check 3, this shows that the answers do not change. The searches
   are not rerun on the originals in the emulator: they are the same code.
5. **K-UI's answers with the actual file.** Run S1's route-E check with
   K-UI `24e67e824a4c` and the new reader.
   - Every row must equal `check5-route-E-s1.jsonl`, the module's digest
     aside.
   - READY 195.
   - The production admission of the packaged reader on the CD music
     route passes.
6. **The stage's answers at both ends.** The stage end moves, so run S1's
   stage check at `8CED8228` and at the new end. It must give 195 records,
   the same records and the same answers.
7. **Other modules keep their bytes.** Run S1's module comparison between
   `f6c87a08` and commit 2:
   - the installed CD music reader recipe;
   - the installed and Test 84 duals;
   - the physical root;
   - the 24 Windows CE recipes.

   Also rebuild the CART lease reader; it must equal `be05b52800ec`'s
   packaged bytes. The native candidate `f8807cb16561` is untouched.
8. **VGA:** `make test-game-vga`, and `tools/check_native_test_vga.py` on
   the new reader: the handoff, the catalog and the packaged boot stage.
9. **Room** within 3.7's stop rule (the evidence's `room.sh`, with the base
   build `84b6a23bde6c` and the new one).
10. **gui-lines:** `python3 tools/check_gui_lines.py --installed-has
    40a75f06`, before the build and again before packaging.

Then one independent read of commit 1.

## 8. Delivery

A manual-copy ZIP, named in America/Chicago time with the builds:
`KUI-CD-Music-s5bind-<DDMMMYYYY>-<HHMM>-CST-24e67e824a4c-<reader build>.zip`.

It holds:
- `KUI/apps/games/retail-native-cdda.kui`: the new reader;
- `KUI/SURVEY/STREAM.TXT`: blank, 100 slots, a new ID;
- `CONTROL/KUI/apps/games/retail-native-cdda.kui`: S1's `84b6a23bde6c`,
  the baseline of the 14 December videos and the way back;
- `README.txt`, `INVENTORY.json`, `SHA256SUMS.txt`.

Not in it:
- K-UI (this is module-only);
- the CART lease reader;
- KUPs, banks, selection records, settings, cards, saves, games.

The README's first step: confirm that the Diagnostics page's first line
names K-UI `24e67e824a4c` (no photo). If it names another K-UI (round 2b's
`fdec3387be2a` or S2's `5e555cf70a86`), the owner says so before running.
Both carry `40a75f06` and give these three games the same records, but the
baseline videos ran on `24e67e824a4c`.

Before packaging, run `runtime_package verify` on both modules.

## 9. The console round

**Settings:**
- Background loading New (X), CD music On, Virtual VMU Off;
- the same images, card and settings as S1 Part B;
- a cold CD boot from the copied root before each launch, not Restart
  K-UI.

**Each launch:**
- **one launch per game, no repeats**;
- start the phone video **before pressing A**;
- end with the report gesture once the game plays, so `STREAM.TXT` names
  the reader's build and the program's CRC-32.

**One part only.** Copy `KUI/apps/games/retail-native-cdda.kui` and the
blank `KUI/SURVEY/STREAM.TXT`. No new baseline runs: the baseline is S1
Part B, recorded 14 December on `84b6a23bde6c`:
- the same K-UI and settings;
- video marks ±1 s;
- `evidence/cdda-s1-zero-tail-cache/console-2026-12-14-partB/README.md`.

| Run | Reader | Disc | `1ST_READ.BIN` CRC-32 | Role |
|---|---|---|---|---|
| B1 | new | Dave Mirra Freestyle BMX (PAL, T8120D-50) | `94735121` | target |
| B2 | new | F1 Racing Championship (PAL, 17706D-50) | `69A8D955` | second changed program |
| B3 | new | Vigilante 8: Second Offense (PAL, T13002D) | `8B124A00` | the one control |

**Marks** (from the video):
- M0: A pressed;
- M1: the reader's first screen;
- C40: "COLD 40 SDK ROUTE BIND BEGIN" first seen;
- **the value on the "COLD 40 CCR" line**;
- C41: "SDK SCI ROUTE WAITS / LEVEL 0" or "COLD 41 …" first seen;
- black;
- M4: the game's first picture.

Record per run:
- C41 − C40;
- M1 to black;
- M4 − M1;
- the CCR value.

If the game plays, add a few seconds of play and the report gesture.

**Why these games:**
- **Dave Mirra PAL** is the owner's complaint (18 s) and the largest image.
  It is the program the saving is for.
- **F1 Racing Championship PAL** is the second family. It is a
  vector-family late program, where Dave Mirra is the early family. It has
  its own 5 s baseline on the same reader and settings. Dave Mirra US and
  Suzuki run the same code path (4.2).
- **The control, Vigilante 8 PAL.** It is the one launch that goes
  **through the new discovery entry and declines**. Its CCR is `0x121`,
  and it uses the operand cache as RAM, so the guard must leave it alone.
  It then binds structurally, through the leaf and the `plan` copy (3.3).
  - On the console it shows that the guard declines a non-zero CCR: its
    line must read `00000121`.
  - It shows that the leaf forwards the discovery's arguments and plan:
    the route binds as before.
  - It shows that the moved stage (every address after the new code moves)
    still starts a game.
  - Host checks 4 to 7 cover every other program's route, record and the
    other readers' bytes. No second control.

**Not run:**
- Dave Mirra US and Suzuki PAL/US. They run the same code path; check 6
  shows their answers unchanged.
- Star Wars Demolition, which declines as Vigilante 8 does.
- Repeat launches. S5 acts on every launch the same way, and no record is
  stored.

**The decision it answers:**
- Does COLD 40 take about 2 s instead of 18 s on Dave Mirra, and well
  under 1 s instead of about 5 s on F1 Racing Championship, with both
  still starting?
- Does the CCR line confirm the cause (`00000000`)?
- Does Vigilante 8 decline (`00000121`) and start as before?

**Expected** [estimate]:

| Run | CCR line | C41 − C40 (baseline) | Predicted | M1 to black (baseline → predicted) |
|---|---|---:|---:|---:|
| B1 Dave Mirra PAL | `00000000` | 18 s | **1.6–2.4 s** (1 to 3 s on the video) | 29 s → about 12 to 14 s |
| B2 F1 Racing Championship PAL | `00000000` | about 5 s | **0.55–0.9 s** (0 to 2 s on the video) | 12 s → about 7 to 9 s |
| B3 Vigilante 8 PAL | `00000121` | ≤ 1 s, not seen | unchanged (≤ 1 s) | 13 s → 13 s (±1) |

M1 − M0 is K-UI's phase. K-UI is unchanged, so it should stay the same
within the owner's spread. All three should reach their game.

| Result | Meaning | Next |
|---|---|---|
| B1 and B2 CCR `00000000`; C41 − C40 at about 1 to 3 s and 0 to 2 s; B3 `00000121`, as before; all start | S5 works | Accept S5. Then the combining build with round 2b and S1 (section 12) |
| B1 CCR `00000000` but still about 18 s | The guard declined on CCR 0: another condition (SR, MMU, bounds, stack) failed on the console | Check the report's build line first: `84b6a23bde6c` means the old reader ran. Otherwise read the linked guard against the console's state with check 3's model. Diagnosis at medium effort |
| B1 CCR not `00000000` (e.g. `00000100`, `00000105`), about 18 s | The diagnosis's cause is refuted: the caches are not both off | Stop. The screen names the CCR. Diagnosis at high effort; max only if that does not settle it |
| B1 CCR `00000000`, C41 − C40 between about 4 and 12 s | The scope engaged, but the cached cost or the purge cost is higher than assumed | Record it as a partial saving. Ask the owner before any measurement |
| No COLD 41 on B1 or B2; a page that names its check (10, …) | The scope changed an answer (a build defect in the leaf or the `plan` copy) | Run the same disc on CONTROL. Diagnosis at high effort; check 3's model names the path |
| A hang or a fault with no page after COLD 41, on B runs only | Stale cache state after the scope, or the moved stage | Run the same disc on CONTROL. A page that names its check: high effort. No page: max effort |
| B3 CCR not `00000121`, or B3 differs from S1 Part B | The control's state or route changed | Stop. Run it on CONTROL |
| M1 − M0 differs from Part B | Not S5 (K-UI is the same): the owner's timing spread, or the card | Note it; do not attribute it to S5 |

## 10. Owner decisions

1. **Approve S5** as specified:
   - the standalone scope's shape around the two heap-call searches,
     admitted only for CCR exactly 0;
   - in the CD music reader only, recipe flag `TOY_ROUTE_BIND_CACHED`, on
     S1's line;
   - with the "COLD 40 CCR" line;
   - built at high effort.
2. **The baseline.** Recommended: no new baseline runs; use S1 Part B's
   videos of 14 December (same K-UI, settings and reader as CONTROL). Fresh
   baseline runs of Dave Mirra and F1 Racing Championship on CONTROL would
   add two launches.
3. **Games.** Recommended: Dave Mirra PAL and F1 Racing Championship PAL,
   plus one control (Vigilante 8 PAL), for three launches in all. Adding
   Suzuki (PAL or US) would give it its first COLD 40 time (predicted 0.55
   to 0.9 s, against an untimed 4 to 8 s), for one more launch.
4. **Video**, as in S1: the C40, CCR and C41 marks need it.
5. **The purge** stays the standalone scope's: all 16 MiB, once per scope,
   about 0.08 to 0.16 s each [estimate]. A purge of the stack frame and
   output only would be a new scope shape, and is not proposed.

## 11. Not established

- Nothing here was built for delivery or run on a console. The prototype
  was built and modelled on the host only.
- **The CCR at the heap call on the console.** It is shown from the
  original code and the start-up model, and it fits the 18 s. No console
  line has printed it yet; the CCR line does.
- **Every time is an estimate.** The cached rates, the uncached fetch cost
  (fitted, not measured), the purge cost and the line-fill cost are
  assumed.
- **The 8 unresolved programs' CCR** (4.2), and therefore whether S5
  engages for them.
- **Whether any DMA can write a live word that the discovery reads twice
  inside the scope.** It does not arise on the five programs that enter
  (one read each). For others it is argued, not measured (3.5).
- Dave Mirra US and Suzuki on the console with S5. Their COLD 40 has never
  been timed.
- How S5 interacts with round 2b's reader on the console. The code sites
  are disjoint and 2b's programs read `0x105` (section 12), but no combined
  build exists.
- Check 6 at the new end. It is a build check and was not run on the
  prototype.
- Gameplay and music past the intros (as in S1 Part B).

## 12. Later

- **Combining with round 2b** (reader `9d30e9155a1e`, K-UI `fdec3387be2a`;
  console pending).
  - Do not combine in this round.
  - After both are accepted, one combining build: round 2b's recipe plus
    `TOY_ZERO_TAIL_CACHED=1` and `TOY_ROUTE_BIND_CACHED=1`, on a merge of
    both lines, with K-UI `fdec3387be2a`.
  - The code sites are disjoint. Round 2b changes the heap restart handler
    and stage, the entry, the passive hooks and the report row
    (`native_heap_restart_stage.inc`, `native_heap_restart_worker.inc`,
    `retail_entry.S`, `vmu_native_passive_hooks.S`,
    `toy_suite_report_save.inc`). S5 changes the route bind and adds two
    scopes.
  - Round 2b's three programs read `0x105` at the heap call, so S5 does
    not engage for them.
  - The estimated stage end is about `8CED8908` [estimate: 2b's +0x400,
    S1's +0xA0, S5's +0x280 over `8CED8188`]. That build reruns check 6 at
    its own end, K-UI `fdec3387be2a`'s route check (READY 198), and the
    scope tests on its stage.
  - Whether it needs a console round is the owner's decision at that point.
- **S4** (reuse the discovery's family, and drop the finder). After S5 it
  saves only about 0.5 to 0.8 s on Dave Mirra (diagnosis 6). It has its
  own spec, and is not proposed now.
- **S3** (the stored zero-tail record) and **S2** (K-UI; built, console
  pending) are as recorded.

## 13. Effort per later step

Under AGENTS.md's 14 December rule. The strongest model is used only with
the owner's go-ahead, and only after max effort has tried.

| Step | Effort | Ultracode |
|---|---|---|
| The build from this spec (step 0, commits 1 and 2, checks 1 to 10) | high | off |
| The one independent read | high, a separate agent | off |
| Packaging, records | medium | off |
| Reading a console result that is as expected | medium | off |
| A result with no saving and CCR `00000000` | medium | off |
| A CCR line other than `00000000` on Dave Mirra | high (max only if unsettled) | off |
| A page that names its check after S5 | high | off |
| A stop whose cause the page does not show | max; the strongest model only with the owner's go-ahead | off |

**Why high, not max, for the build.** The build reuses accepted machinery:
- the P2 CCR write with 8 NOPs;
- the `0x909` enable;
- the whole-RAM purge and restore. The relay's extent and S1 scopes do
  this, and both are accepted on the console;
- the standalone scope's guard and output bound, unchanged.

It extends that machinery to one more CCR state and one more call site.
Three elements have **no console precedent**, and this spec names them so
that the independent read checks each:
1. admission from CCR `0x000` at the heap call (instruction cache off
   before the scope);
2. a live-read callback inside a cached scope. The settled argument is in
   3.5;
3. an exit that leaves both caches off and invalidated (`0x808`) before
   the game's own `0x105`.

Each is covered by the host model and its mutations. None needs a new
mechanism.

## 14. Working names

- **S5:** the heap call's route searches in a guarded cached scope.
- **Switch:** `KUI_NATIVE_CACHED_ROUTE_BIND`; recipe flag
  `TOY_ROUTE_BIND_CACHED`.
- **Entries:** `kui_native_heap_cached_route_discover`,
  `kui_native_heap_cached_sdk_family`. Markers: the same names with `__`.
- **Leaf:** `kui_native_heap_route_discover_leaf`; object
  `struct native_route_discover_io` (44 bytes).
- **Searches:** `kui_native_sdk_sci_route_discover`,
  `kui_native_sdk_sci_family_find`, both unchanged.
- **Screen line:** "COLD 40 CCR xxxxxxxx".
- **Runs B1 to B3, marks M0, M1, C40, C41, M4:** section 9.
