<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: the early SDK, round 1: syInt 1.05's table and pd 1.09's driver

Written 12 December 2026 (CST), from
[the study](cdda-early-sdk-study.md). **Not built. Not run on a
console.** For a build on Opus at high effort. The evidence is in
[`evidence/cdda-early-sdk-2026-12-12/`](evidence/cdda-early-sdk-2026-12-12/README.md).

**Built, read and delivered 12 December 2026 (CST)**: K-UI
`daa1ec0316e1` and the CD music reader `2e92c839c1aa`, in one manual-copy
ZIP; not run on a console. Record:
[cdda-early-sdk-round-1-delivery.md](cdda-early-sdk-round-1-delivery.md).

Tags: [program] read in the owner's programs; [code] this repository's
source at `87157b67`; [record]; [count] a host count; [estimate];
[inference]; [design] a choice made here.

## In short

- **What it opens.** 31 programs carry syInt 1.05 and pd 1.09 (or
  1.09a). With this round, **7 of them** reach the CD music reader:
  Super Speed Racing (J) and CART Flag to Flag (U), one game; Wetrix+ (E)
  and (U); and three discs with one CD track [count, design]. 4 of the 7
  are soundtrack discs. The other 24 stay refused before launch, by the
  later check the study names for each, with today's text.
- **Two parts, one behaviour change.** The reader's table finder learns
  syInt 1.05's loop initializer (3.1). K-UI and the reader learn a fourth
  driver family, pd 1.09's (3.2 to 3.8). Neither part alone opens any
  program.
- **Switches.** Every other reader keeps its bytes. K-UI builds a
  family-4 record only for a reader that publishes a new bit (bit 29),
  only with Virtual VMU Off, and only where today's driver and layout
  check fails. K-UI can withdraw the rule with no new reader.
- **Delivery.** A new K-UI and a new CD music reader, together, in one
  manual-copy ZIP. The installed K-UI finds no driver in these programs
  and ignores the new bit, so the reader alone opens nothing [code].
- **Room.** Worker about +0.2 to 0.5 KB of its 4,612 free bytes; stage
  about +0.5 to 2 KB of 174,680 [estimate].
- **The biggest risk.** A wrong offset, register or word in the new
  family stops all 7 the same way: a page 8 or 9 before play, or a page
  from the reader's transfer checks at the first controller read. One fix
  round, not 7 losses.
- **Estimate.** One build and one console round, then 0 or 1 fix round.
  No part needs the strongest model.

## 1. Baseline and scope

- **The reader:** the accepted CD music reader `87b0cf7e4123` (365,052
  bytes, SHA-256
  `971504bfa0cf78c7c17e742d6c57f4551696a17ce0d545518ae3acd76702a701`,
  payload CRC32 `941D4D47`). Its recipe:
  `docs/evidence/cdda-room-round-2-build/build.sh BUILD LABEL
  TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1`
  [record: `cdda-stream-ports-round-1-delivery.md`]. If another reader is
  accepted before the build starts, the base is that one; say so in the
  record.
- **K-UI:** `70cec325e38a`, installed [record: `gui-lines.json`]. The new
  K-UI is built from the current K-UI line by
  [docs/gui-lines.md](gui-lines.md), "Building the owner's K-UI".
- **Read first:** `docs/accepted-progress.md`, as AGENTS.md asks.
- **Before commit 1:** verify remote Main's head and merge it if it moved
  (AGENTS.md, "VGA in native reader tests"); run
  `python3 tools/check_gui_lines.py` from the clean checkout and merge any
  line it names; rebuild `87b0cf7e4123` with its recipe at the base and
  confirm its bytes.
- **In scope:** the Games loading path for the CD music route. The
  reader's stage and worker, the shared native core under the new
  switches, K-UI's record builder, gate, admission and key, their tests.
- **Not in scope:** the 10 pd 1.07 programs (syMalloc 1.01, the unrolled
  table, PenPen's EXPEVT word); F-1's pool rows and late route bind;
  computed layout inputs; today's R5 root form for family 4 (Hydro
  Thunder (U)); Sydney 2000's exits; Shutokou Battle's allocator; the
  Maple error path's behaviour (section 10); the witness test's repair
  (3.4); menus, start-up, branding, the updater; every other reader and
  route.
- **By the owner's standing request of 5 December:** the checks named in
  section 5 and no more. No mutation testing. One independent read.
  Anything else is asked for first.

## 2. The behaviour change

With CD music On, Background loading New and Virtual VMU Off, these 7
programs reach the CD music reader instead of K-UI's refusal "Native
reader: SDK not recognized; the stage would stop" [count: `landing.json`]:

| Program | Disc | Audio tracks | Exits | Pool K-UI proves |
|---|---|---|---|---|
| 1280 | Super Speed Racing (J, HDR-0013) | 20 | family 7 | `8C3661A0` + `C99E60` |
| 455 | CART Flag to Flag (U, MK-51007) | 20 | family 7 | `8C366420` + `C99BE0` |
| 1443 | Wetrix+ (E, T40504D 50) | 9 | family 7 | `8C782A80` + `87D580` |
| 1444 | Wetrix+ (U, T8111N) | 9 | family 7 | `8C782860` + `87D7A0` |
| 235 | Demolition Racer: No Exit, free demo (U, T15112N, V0.800) | 1, of 6 seconds | family 10 | `8C08BFE0` + `F74020` |
| 923 | Pro Yakyuu Team de Asobou Tokubetsuban (J, 6107350) | 1, of about 4 minutes | family 7 | `8CC00000` + `400000` |
| 927 | Pro Yakyuu Team wo Tsukurou (J, HDR-0022, V1.007) | 1, of about 4 minutes | family 8, by the data-word proof | `8CC80000` + `380000` |

- Audio tracks are the high-density ones of the corpus list; the lengths
  are its sector counts at 75 a second [record:
  `cd-audio-corpus-2026-11-20/games.json`].
- All 7: allocator DIRECT32, its start-up call and release proved;
  K-UI's three pool rules pass; one game call of the driver with two
  literal, 4-aligned raw buffers that today's first root form matches
  [count].
- Sound: Wetrix+ ships `MANATEE.DRV` with the same SHA-256
  (`906e3b8a1336…`) as KOF Dream Match 1999, MANATEE 1.01.3b, whose music
  plays on the reader [record: corpus list, `accepted-progress.md`].
  Super Speed Racing and CART embed a driver with the same build text in
  `SOUND.BIN`; its bytes were not compared [count].
- Every other program: nothing changes. K-UI tries family 4 only where
  today's driver and layout check fails, and the reader's other families
  take the same values through every changed line [design; checks 1 and
  4].

## 3. The rule

Working names are in section 11. One table and one family:

| Switch | Default | Set for | What it does |
|---|---|---|---|
| `KUI_NATIVE_SCI_EARLY_LOOP` | 0 | the CD music reader's stage only | the table's loop initializer (3.1) |
| `KUI_NATIVE_EARLY_SDK` | 0 | every K-UI object; the CD music reader's stage, worker and entry | family 4 is a valid record; its live paths (3.2, 3.5 to 3.8) |
| `KUI_NATIVE_EARLY_SDK_DISCOVERY` | 0 | K-UI only, never a reader's recipe | family 4's discovery, its layout proof and the builder's flag (3.3, 3.4) |
| `KUI_NATIVE_EARLY_SDK_ALLOWED` | 0 | `games_retail.o` only | K-UI's withdraw value, as E1's (`Makefile.dc:304-308`) |

### 3.1 The table: syInt 1.05's loop initializer (the reader's stage only)

In `early_family()` (`src/core/native_sdk_sci_family.inc:179-222`), under
`KUI_NATIVE_SCI_EARLY_LOOP`, after the reviewed initializer's loop
(`:203-210`), a second loop over even offsets:
- the window starts with `96xx` (`MOV.W @(disp,PC),R6`) and `E540`
  (`MOV #64,R5`);
- its 0x32 bytes, with the 4-byte literal at +0x2E as the one hole, match
  a new fingerprint in the file's form (a `static const uint8_t [32]`
  read by `normalized()`): SHA-256
  `22307affcebea2887016c283e8eb84590825a5fe730eb081027d0a90c206e519`
  [program: 31 of 31];
- `literal_at(p+at,load+(uint32_t)at,8u,14u,0x2eu)` holds (the `MOV.L`
  at +8 loads R14 from +0x2E); the original default handler is
  `u32(p+at+0x2e)`;
- it counts in the same `initializers`: exactly one across both shapes,
  else −1.

Everything after it is today's: the default handler's fingerprint and
event words, `early_nesting_common()` (it finds no reviewed install
routine 0x15A before a loop window and gives 0), and "the plain common
handler, or the reviewed nesting one". All 31 name the plain one [count].

The switch is set only for the CD music reader's stage, which compiles
`src/core/native_sdk_sci_route.c` (`Makefile.vmu-native-sdk-sci-route`,
in the recipe's include chain). K-UI's `native_sdk_sci_family.o` stays
without it. K-UI's finder decides whether Background New falls back to
the reader-only module when the combined module refuses a game
(`src/apps/games_native_cache.inc:111-119`). Taught the loop, it would
send the other 24 pd 1.09 programs to that module, whose own stage does
not know the loop: a change to another module's route, not made here
[code, design]. K-UI does not check the table on the CD music route, as
today. The 7 pass the stage's rule [count: `sci.json`].

### 3.2 Family 4: the record form (shared)

In `include/kui/vmu_native_discovery.h`, under `KUI_NATIVE_EARLY_SDK`:
- `KUI_VMU_NATIVE_FAMILY_PD109_V1 4u`;
- `kui_vmu_native_family_valid()` accepts 1 to 4;
- `kui_vmu_native_early_server()` stays 2 and 3: it also chooses pd
  1.46's server span, constructor and wrapper (`vmu_native_layout.c:164`,
  `:400`, `:527`);
- new helpers, each with today's value for families 1 to 3:

| Helper | Family 4 | Families 1 to 3 |
|---|---|---|
| `kui_vmu_native_caller_level_server(f)` | true | `kui_vmu_native_early_server(f)` |
| `kui_vmu_native_manager_shift(f)` | 8 | 0 |
| `kui_vmu_native_start_value(frame,f)` | `frame->r13` | `frame->r12` |
| `kui_vmu_native_has_gun(f)` | false | true |
| `kui_vmu_native_server_span(f)` | 0x38 (used only by `gun()`, which family 4 skips) | today's (0x3A or 0x4A) |
| `kui_vmu_native_lock_pointer(d)` | lock cell + 4, as family 2 | today's |

The record's fields are today's struct, filled for pd 1.09 [program;
`driver.json` gives every value for the 31]:

| Field | Family 4 | In Wetrix+ (E) |
|---|---|---|
| `submit` | S, the window, at 2 mod 4 | `8C039226` |
| `resume` | S+12 | `8C039232` |
| `initializer` | the driver entry, S−0x3D2 | `8C038E54` |
| `manager_cell` | the DMA start routine's R14 literal | `8C748DF4` |
| `manager_initial` | `manager_cell` − 0x10F4 (today `manager_cell` − 0x10FC) | `8C747D00` |
| `lock_cell` | the gate's literal: the cell, which holds lock cell + 4 | `8C1557A0` |
| `completion_call` | the server's `JSR @R2` to the consumer | `8C031D8C` |
| `completion_slot` | that call's literal slot | `8C031E54` |
| `consumer`, `gate`, `ready` | S+0x10A, S+0x8A, S+0xF4 | `8C039330`, `8C0392B0`, `8C03931A` |
| `gate_register` | 12: the `CMP/PZ R12` before the call, today's meaning | 12 |

No new field, no new wire version and no new detector epoch. The
installed K-UI and every other reader refuse a family-4 record at
`schema()` (`src/core/vmu_native_resolution_cache.c:182-197`), because
their `kui_vmu_native_family_valid()` does not know 4 [code]. The layout
record is today's uniform form with `gun_flag` 0.

### 3.3 Family 4's discovery and layout (K-UI only)

A new file, `src/core/vmu_native_discovery_pd109.c`, under
`KUI_NATIVE_EARLY_SDK_DISCOVERY`, in K-UI's objects (beside
`native_sdk_sci_family.o`, `Makefile.dc:115`) and the host tests only. It
finds exactly one candidate or none, from the image alone. The builder
derives each witness list from the programs, as exact halfwords with the
PC-relative literals as holes (as `early_wrap[]`,
`vmu_native_layout.c:522-526`); check 2 proves them on all 426.
1. **The window** at S, S at 2 mod 4: `904E 63E2 023E 12D6 904F E500`;
   the halfwords at S+0xA0 and S+0xAA are `10EC` and `0FD0` (the two
   `MOV.W` literals).
2. **The DMA start routine** at S−0x8A, to its `RTS`: its R14 literal is
   the manager cell; its lock literal is the lock cell.
3. **The server**: one; the `JSR @R2` of `4C11 8F46 ED00 D232 420B 0009`
   (`CMP/PZ R12`, `BF/S`, `MOV #0,R13`, the consumer's load, `JSR @R2`,
   `NOP`) 0x38 bytes after its entry; the gate's slot 12 bytes before the
   consumer's slot and the ready's 16 after; the consumer's slot loaded
   once and the consumer's address in exactly one image word.
4. **The gate, the consumer and the ready** at S+0x8A, S+0x10A and
   S+0xF4: at least their first 0x20 bytes each, the range the study
   hashed.
5. **The driver entry** at S−0x3D2: it loads the static manager
   (cell − 0x10F4) and stores the two buffers at +0xFBC and +0xFC0.
6. **The lock cell**: it holds lock cell + 4, and no store goes through
   any load of it (the study counts 11 words, 56 loads, 0 stores).
7. **The record's header** and the image's SHA-256 from K-UI's one pass,
   as `finish()` does (`src/core/vmu_native_discovery.c:345-368`).

The study's hashes identify each part (`driver.json`): routine
`4e6fd6ec7d44b475`, server entry `3b06f42fa9f94912`, server
`40f706c5eaa75263`, gate `9efbc067b9fbcc6c`, consumer `a14822b62bcddc38`,
ready `b60dd1b4fe78be59`. The entry, the wrapper and the API were found
by their calls; their code was not hashed (section 10).

**The layout**, in `src/core/vmu_native_layout.c` under the same
switch: a new function placed after `layout_from_bound()` and before
`bool kui_vmu_native_layout_discover(`, so the witness test's pinned text
(`:755-806`) does not move. It takes the steps of `uniform_from_bound()`
(`:509-623`) with witness lists of its own:
- the driver entry (`uniform_initializer()`'s place): where it or a
  constructor it calls holds a manager offset as a word literal, that
  offset is today's less 8 (0xFBC for 0xFC4, 0xFC0 for 0xFC8, 0xFE0 for
  0xFE8, and so on);
- the wrapper: one, whose call of the entry has the capacity 0xC000 in
  R7 [count: `driver.json`, the entry's callers];
- the API that calls the wrapper: one;
- today's `timers()`; no `gun()`: `gun_flag` 0;
- today's first root form, `uniform_root()`, only: exactly one call,
  literal R5 and R6, raw buffers 4-aligned, as today without rule D3;
- the record's fields as `uniform_from_bound()` sets them (`:615-622`),
  then today's `source_buffers()` and version (`:723-731`).

No layout rule (D1 to D4) and no other root form applies to family 4 in
this round. A public wrapper beside it,
`kui_vmu_native_discover_layout_pd109()`, runs the discovery and then
the layout, and fills nothing on failure.

### 3.4 K-UI: the gate, the builder, admission and key

Following E1's pattern (`docs/cdda-e1-allocator-spec.md` 3.2 and 3.4):
- **The bit.** `KUI_NATIVE_EARLY_SDK_BIT 0x20000000` in
  `include/kui/native_exit_rule_capability.h`, beside bits 31 and 30
  (`:46`, `:53`), and `kui_native_early_sdk_allowed(module,bytes,dual)`
  as `kui_native_heap_v201_allowed()` (`:85-88`), with
  `KUI_NATIVE_EARLY_SDK_ALLOWED`. `kui_native_exit_rules_allowed()`
  already masks it off the rule bits (`:80-82`).
- **The launch check.** In `src/apps/games_native_cache.inc`, beside
  `layout_unaligned` and `heap_v201` (`:357-365`): `early_sdk` = allowed
  for this module and `!allow_persistent_cache` (Virtual VMU Off). It
  passes the builder a new flag, `KUI_VMU_NATIVE_RESOLUTION_EARLY_SDK
  UINT32_C(0x08000000)`, declared beside the others
  (`include/kui/vmu_native_resolution_cache.h:75-86`). Like them it is no
  rule bit: `discover()` takes it off first, as it does the start rows'
  flag (`vmu_native_resolution_cache.c:268-269`).
- **The builder.** In `discover()` (`vmu_native_resolution_cache.c:261-289`),
  in the `KUI_NATIVE_LAYOUT_RULES` branch: where
  `kui_vmu_native_discover_layout_rules()` fails and the flag is set,
  `kui_vmu_native_discover_layout_pd109()`; the builder returns false
  only where both fail. Everything after it is today's: allocator, call,
  release, exits with the three windows the reader patches
  (`{driver.submit,12}`, `{heap.initializer,12}`, `{heap.release,20}`),
  pool rules. It adds one scan only to a launch K-UI refuses today; no
  launch that has a record today does more work [design]. The two lines
  the witness test asserts in this function stay as they are.
- **Admission.** In `kui_native_reader_admits_sdk_proof()`
  (`include/kui/native_sdk_proof_capability.h:17-41`), beside E1's line: a
  family-4 record, fresh or stored, only where
  `kui_native_early_sdk_allowed()`.
- **The key.** A family-4 record's repeat key adds the text
  `"controller pd 1.09 1"` after the proof's, as `heap_v201_text`
  (`src/apps/games_native_repeat.inc:64-65`). Its reads and writes follow
  E1's (`games_native_cache.inc:487-497`, `:705-715`): read only where
  `early_sdk`, with and without the proof's text. A family-4 record has
  no layout rule; in the 426 it has no syMalloc 2.01 and no start row
  (check 1 counts it).
- **The card.** A family-4 record is never written to the `.nvr` cache,
  as E1's (`games_native_cache.inc:599-618`).
- **The log.** "Native reader: controller pd 1.09", fresh or stored, as
  E1's line (`:657-660`).
- **`Makefile.dc`:** `KUI_NATIVE_EARLY_SDK=1` for every K-UI object;
  `KUI_NATIVE_EARLY_SDK_DISCOVERY=1` for the new file,
  `vmu_native_layout.o`, `vmu_native_resolution_cache.o` and
  `games_retail.o`; `KUI_NATIVE_EARLY_SDK_ALLOWED=1` for `games_retail.o`
  only; with a comment as `GUI_LAYOUT_RULE_OBJECTS`' (`:297-303`): never
  in a reader's recipe.

**The witness question** (`tests/test_games_native_witness.py`): can a
combined module's stage now start a program that has no even site at
which the 32 words of `words` match? Only from K-UI's family-4 record,
and K-UI builds one only for a program it holds whole. A program too
large to hold gets no record; the stage's own check, pinned and
unchanged, refuses it as today. So the launcher's streamed refusal stays
right for every program it applies to, and
`src/apps/games_native_witness.inc` stays as it is. The round brings its
K-UI, as [docs/gui-lines.md](gui-lines.md) asks of a reader that accepts
another family.

The test fails at the base, before its pins run: its statement at line
121 and the layout step's pin still hold the text from before the layout
rules [code; record: `cdda-f1-f2-round-1-delivery.md`, "Not
established"]. This round does not repair it (section 10). It adds one
statement, placed before line 121 so that it runs: the family-4 discovery
is called only in the builder's `discover()`, under
`KUI_NATIVE_EARLY_SDK_DISCOVERY`, and no loader makefile sets that
switch. Check 8 compares the pins directly.

### 3.5 Shared live paths, under `KUI_NATIVE_EARLY_SDK`

Each line takes the helper named; for families 1 to 3 every value stays
today's [code]:

| Place | Today | Family 4 |
|---|---|---|
| Mask exemptions: `vmu_native_runtime.c:62`, `vmu_native_live.c:64`, `vmu_native_passive.c:2352`, `vmu_native_split_controller.inc:64` | `early_server` | `caller_level_server` |
| Early policy: `vmu_native_reader_capture.inc:87`, `:303`; `vmu_native_passive.c:2627-2633`, `:2870-2884` | `early_server` | `caller_level_server`: half the card window, one read-ahead block per visit, services only on GETCOND completions, as pd 1.46 |
| Start value: `vmu_native_passive.c:2357`, `:2720`; `vmu_native_split_controller.inc:64`, `:143` | `f->r12` | `start_value(f)`; the driver-restart witness at `:143` names register 13 |
| Manager offsets: `vmu_native_passive.c:2375`, `:2464-2467`, `:2483`; `vmu_native_split_controller.inc:83-88`, `:150`; `vmu_native_live.c:90-95`, `:102`; `vmu_native_runtime.c:52`, `:93`, `:111-115`, `:126`; `vmu_native_layout.c:946`, `:952-957` | offset | offset − `manager_shift` |
| The gun flag read, spanned or reserved: `vmu_native_runtime.c:49`, `:117`; `vmu_native_live.c:97`; `vmu_native_layout.c:850`; `vmu_native_passive.c:1031`, `:2468` | checked | skipped where `!has_gun` |
| The gun flag in overlap lists: `vmu_native_runtime.c:53`, `:57`, `:104-105`, `:132`; `vmu_native_layout.c:658`, `:862`; `vmu_native_sdk_coherence_stage.inc:102` | a 4-byte span | an empty span |
| No coherence gate: `vmu_native_passive.c:1071`; `vmu_native_sdk_coherence.c:40`; `vmu_native_sdk_coherence_stage.inc:121`, `:144` | family 2 | family 2 or 4: the lock keeps its cached pointer, no P2 alias to retire |
| The bind's schema: `vmu_native_layout.c:824-825` | `family_valid` | unchanged text; accepts 4 by the header |

Left as they are:
- `vmu_native_controller_shutdown.inc:51`: pd 1.50's shutdown routine
  only. Family 4, like family 2 today, has no controller-shutdown
  cancellation [code].
- `vmu_native_evolution_fault_stage.inc:46` and
  `vmu_native_fault_capture.c:91`: one listed image each, refused first
  by its digest.
- Lines that name family 3 alone (for example `vmu_native_layout.c:723`,
  `vmu_native_resolution_cache.c:174`, `vmu_native_passive_stage.inc:231`)
  do not apply to 4.
- `kui_vmu_native_layout_discover()` (`vmu_native_layout.c:755-760`) and
  the `.nvr` codec's check (`vmu_native_cache.c:79`) run today's
  discovery again and so refuse family 4. Neither is on the record's
  path.

With the switch off every helper is a constant, and every other reader
compiles to its bytes (check 4).

### 3.6 The reader's stage

In `src/loader/vmu_native_passive_stage.inc`, for family 4 only:
- **8, 1** (`:426-428`): the arm refuses a submit not at 0 mod 4. For
  family 4 it takes 2 mod 4.
- **9, 2** (`:584-586`, the completion slot holds the consumer): today's
  line.
- **9, 3** (`:587-588`): the six halfwords at S are
  `904E 63E2 023E 12D6 904F E500`, and those at S+0xA0 and S+0xAA are
  `10EC` and `0FD0`.
- **The patch** (`:623-625`):
  `kui_vmu_native_patch_encode(native_driver.submit,e->submit_hook,patch)`,
  which at 2 mod 4 gives `D001 402B 0009 lo hi 0009`
  (`src/core/vmu_native_patch.c:334-344`). Families 1 to 3 keep today's
  fixed array.
- **9, 4** (`:628-631`): today's verify, against that patch.
- Record replay is today's (`native_resolution_replay()`, `:300`). The
  stage's own scan does not learn family 4: with no matching record the
  stage shows "NO MATCHING NATIVE CACHE - SCANNING" and stops at page 2,
  10 (`vmu_native_heap_probe_stage.c:1172-1184`,
  `native_cold_discovery.inc:13-14`) [code].
- The table: 3.1.

### 3.7 The reader's worker

- **The submit hook** (`src/loader/vmu_native_passive_hooks.S:20-195`):
  one entry, two tails. After it pops R2 to R13 and before it pops R0 and
  R1 and restores SR (`:100-103`), it reads a worker word that arm sets
  for family 4 and branches; R0 and R1 are still free there, and the SR
  restore puts T back. Each tail pops R0 and R1, restores SR and replays
  its own six instructions; nothing after the restore writes T or SR.
  Family 4's replay: R0 = 0x10EC; `MOV.L @R14,R3`; `MOV.L @(R0,R3),R2`;
  `MOV.L R13,@(24,R2)`; R0 = 0x0FD0; `MOV #0,R5`; then today's jump
  through the resume cell with R2 saved and restored (`:172-178`). The
  exports table and its ABI asserts
  (`include/kui/vmu_native_passive.h:74-90`) do not change.
- `KUI_NATIVE_MAPLE_DELAY_POST_START_ISOLATION` is not in the recipe (its
  makefile is in no include chain). Family 4's tail has no such block,
  and the source refuses the two switches together (`#error`).
- **The arm** (`vmu_native_passive.c:1943`) sets the worker word from
  `c->driver.family`.
- **Alignment:** `prepare_installed_hooks()` (`:1098`) and the arm's
  persistent check (`:2012`) refuse a submit not at 0 mod 4. For family 4
  they take 2 mod 4; the release and the initializer keep their check.
  `prepare_hook_entry()` (`:1048`) already witnesses the encoder's form
  at either alignment [code].
- **The C side:** the lines of 3.5.

### 3.8 The reader's entry and recipe

- `src/loader/retail_entry.S:226-235`: under `KUI_NATIVE_EARLY_SDK`, the
  published word also carries bit 29. Without it the word is today's.
- `Makefile.vmu-native-toy-suite`: `TOY_EARLY_SDK ?= 0`. With 1:
  `KUI_NATIVE_EARLY_SDK=1` in `FLAGS` and `NATIVE_FLAGS`;
  `$(STAGE_OBJ): private FLAGS += -DKUI_NATIVE_SCI_EARLY_LOOP=1`, as
  `:1199` does for another stage switch; `entry_asm.o` depends on the
  config. It requires `TOY_CDDA_OUTPUT=1` and `TOY_EXIT_RULE_FORMS=1`
  (the bit lives in their record), with an `$(error)` each, as
  `TOY_HEAP_V201` does (`:1204-1218`); its item in the `toy-suite-config`
  line (`:1308`).
- **The recipe:** `87b0cf7e4123`'s plus `TOY_EARLY_SDK=1`.

### 3.9 What stays the same

- Every other reader's bytes, and `87b0cf7e4123`'s with the switch off.
- Every record K-UI makes today: family 4 is tried only where today's
  check fails.
- The installed K-UI with the new reader: no family-4 record, so no
  change for any game.
- K-UI's table finder, the stage's own scan, the four pins that hold
  today and the layout step's pinned text, the compact Background
  profile (`tools/check_native_compact_background_profile.py` pins the
  route's code for a module that keeps the switch off).

### 3.10 What a refusal does

- K-UI finds no family-4 driver, or a later check refuses: today's text,
  no record written. The log line of 3.4 shows only for a family-4
  record.
- The stage: page 8, 1 or page 9 (2, 3 or 4) at the arm and install;
  page 10 (6 or 7) for the table; page 2, 10 if the record did not
  replay. No new page and no new report code [design].

### 3.11 Room

- The worker: the second tail (about 20 instructions and two literals),
  the arm's word, the shifts and the start-value reads: about +0.2 to
  0.5 KB of 4,612 free [estimate].
- The stage: the table's loop and fingerprint, the alignment and install
  branches, the bind's shifts and gun skips: about +0.5 to 2 KB of
  174,680 below `8CF00000` (stage end `8CED55A8`) [estimate]. K-UI's
  placement rule assumes the whole window `8CE00000` to `8CF00000`
  (`include/kui/vmu_native_stage_window.h`); the 7 programs' leases start
  far below it.
- **Stop rule:** if the worker grows by more than 1 KiB, or the stage by
  more than 4 KiB, stop and ask before going on.
- K-UI: the discovery, the layout proof and the gate, about +3 to 6 KB
  [estimate].

## 4. Commits

One behaviour change, in two source commits that are delivered only
together, then a record (as E1's, `docs/cdda-e1-allocator-spec.md` 4):
1. **The reader's side:** 3.1, 3.2's header, 3.5 to 3.8, with their host
   tests. Nothing produces a family-4 record yet.
2. **K-UI's side:** 3.3 and 3.4, with their host tests and the witness
   test's statement.
3. **The reader-inputs record** (`config/distribution.json`), after the
   comparisons. No source change.

Then the evidence and the delivery record, in docs-only commits, and
`docs/gui-lines.json`'s `installed` when it is delivered.

## 5. Checks for the build

These and no more. No mutation testing. The originals are read in place
with `python3 -I`, never committed; each check's kind is named, as
AGENTS.md asks.

1. **Records over the 426** [original-backed, production code]: the F-1
   study's harness
   (`docs/evidence/cdda-f1-study-2026-12-11/proto/rows_gates.c`, run by
   `docs/evidence/cdda-groups-b-d-after-e1/run_all.py`), given the new
   flag, with the study's input inventory (`inputs.py`, 426 of 426 equal)
   and the new reader's stage end:
   - switch off, and switch on with a reader without bit 29: 426 of 426
     equal to the same runner at the base;
   - switch on with bit 29: exactly the 7 of section 2 gain a record, all
     family 4; every other row equal, record digest included; the other
     24 pd 1.09 programs refused by the check `landing.json` gives each
     (B 9, C 6, E 9);
   - each new record replays in the new decoder and encodes to the same
     wire; the installed K-UI's decoder and every other reader's refuse
     each at `schema()`.
2. **Family 4's discovery on the originals** [original-backed]: one
   driver in each of the 31 pd 1.09 and 1.09a programs, with the study's
   roles (`driver.json`), and none in the other 395. The layout's word
   literals in the driver entry and its constructor are today's offsets
   less 8, in all 31. Four targeted refusals, each no record: one window
   word changed; the `10EC` literal changed; a second server; the
   consumer's address in a second word.
3. **The table on the originals** [original-backed]: with the switch,
   `early_family()` gives 1 for the 31 and today's result for the other
   395; without it, today's result for all 426 (`sci.json`). Two
   refusals: a loop window's fixed word changed, and a second loop
   window, each −1.
4. **Bytes** [linked]: with `TOY_EARLY_SDK=0`, the recipe at the same
   label gives `87b0cf7e4123`'s bytes; the other readers' bytes and the
   24 CE recipes are unchanged;
   `tests/test_native_compact_background_profile.py` passes.
5. **The stage's install on the host** [original-backed]: for the 7, the
   family-4 word check passes on the original words and the patch is the
   encoder's 2 mod 4 form. For one pd 1.50 program and one pd 1.46
   program: today's words and today's patch.
6. **The hook's tails** [authored model]: on `tests/sh4_mini.py`, from
   each tail's first replayed instruction through its jump, R0, R2, R3,
   R5, the MDST store, the jump target and every other register equal
   what the six original instructions give from the same state (the
   model maps them and their two literals at a 2 mod 4 address). The
   same for today's tail against pd 1.50's words. The model has no SR:
   in the linked listing, the branch comes before `ldc r0,sr` and nothing
   after it writes T or SR.
7. **The live checks** [authored model]: the runtime check, the live
   check and the layout bind accept one family-4 manager image built
   from Wetrix+ (E)'s offsets and refuse the same image laid out at pd
   1.50's offsets. The existing tests of families 1 to 3 pass unchanged.
8. **The standing checks** [linked]: `make test-game-vga` and the linked
   catalog and handoff in the selected module, `test-game-tv60`,
   `test-game-low-keep`, `test-game-port-split`,
   `python3 tools/runtime_package.py verify`; the new K-UI's production
   admission of the exact new reader file and of every other packaged
   module; `python3 tools/check_gui_lines.py`. The witness test runs and
   fails at line 121 as at the base, and no earlier statement fails; its
   four pins that hold at the base still hold, computed with its own
   `pinned()`, and the layout step's text still hashes to
   `23f5ba568654f9134d994ad0055e0a84d5c405b53165af4d02971e82f28f9b7d`,
   its value at `87157b67`.
9. **One independent read** of the two source commits (Opus, high): the
   window and literal words, the offsets, the start register, the tails'
   registers and T, the alignment exceptions, the switches' reach.

## 6. Delivery

A manual-copy ZIP, named in America/Chicago time with both builds:
`KUI-CD-Music-Early-SDK-<DDMMMYYYY>-<HHMM>-CST-<K-UI build>-<reader build>.zip`.
It holds:
- `KUI/boot.kui` and `KUI/runtime.kui`, the new K-UI, identical;
- `KUI/apps/games/retail-native-cdda.kui`, the new reader;
- `KUI/SURVEY/STREAM.TXT`, blank (100 slots, a new ID, from
  `tools/toy_survey.py blank`);
- `CONTROL/KUI/boot.kui` and `CONTROL/KUI/runtime.kui`: `70cec325e38a`,
  SHA-256 `890b59429fffb6982d1f4388b72c285315e322bb76483d52985695d1ce60ae0d`
  (`docs/evidence/cdda-f1-f2-round-1/kui-runtime-70cec325e38a.kui`);
- `CONTROL/KUI/apps/games/retail-native-cdda.kui`: `87b0cf7e4123`, its
  delivered bytes (SHA-256 `971504bf…a702a701`, kept in the stream-ports
  round's evidence);
- `README.txt`, `INVENTORY.json`, `SHA256SUMS.txt`.

Not in it: KUPs, banks, selection records, settings, cards, saves, games,
other modules. The README's first step: confirm that the Diagnostics
page's first line names the new K-UI build (no photo). Both halves must
be copied: either one alone changes nothing for these games. Record the
K-UI as `installed` in `docs/gui-lines.json`.

## 7. The console round

Background loading New (X), CD music On, Virtual VMU Off; a cold boot
each time; the report saved at the end of each run.

| Run | Disc | Before | Look for |
|---|---|---|---|
| 1 | Wetrix+ (E or U, whichever is at hand) | K-UI refused it | The log line "controller pd 1.09". The game starts and the pad works. Music in play, a few minutes |
| 2 | Super Speed Racing (J) or CART Flag to Flag (U) | Refused | The same, in a race |
| 3 (optional) | Pro Yakyuu 923 or 927 (J); else the Demolition Racer demo (U) | Refused | Starts, the pad works. Their one track is not expected to play (below) |
| C1 | KOF Dream Match 1999 (US) | Plays | As before: pd 1.46, family 2, through the changed early-server lines |
| C2 | POD SpeedZone (US) | Plays | As before: pd 1.50 |
| C3 | Toy Commander (PAL) | Plays | As before |

Bring back `KUI/SURVEY/STREAM.TXT` as it is after the session: its slots
name the reader that ran.

**The decision it answers:** does the reader's hook hold on pd 1.09's
driver in play (the patch at 2 mod 4 with R13, the manager 8 bytes
lower, no light gun, the loop-built table)? If yes, family 4 stays, and
the other 24 pd 1.09 programs wait only for their own checks.

**Expected** [inference]: runs 1 and 2 start and play; Wetrix+'s music is
the most likely to be heard (its sound driver file is KOF Dream Match
1999's); the controls as before. No disc with one to three tracks or a
short track has been heard playing so far (50 discs) [record:
`cdda-e1-allocator-spec.md` 8.1], so run 3 checks start and pad only.

| Result | Meaning | Next |
|---|---|---|
| K-UI's refusal text before the bootstrap | No family-4 record | First check the Diagnostics line and that the new reader is in place; then K-UI's log |
| "NO MATCHING NATIVE CACHE - SCANNING", then page 2, 10 | The record did not replay | Diagnose the replay |
| Page 8, 1 | The arm's alignment exception | Diagnose 3.6 |
| Page 10 with 6 or 7 | The table rule or the live table | Diagnose 3.1 |
| Page 9 with 2, 3 or 4 | The install: the slot, the words, the patch | Diagnose 3.6 |
| A page from the transfer checks at the first controller read | An offset, the start value or the lock pointer | The page's code and address name the check (`vmu_native_passive.c:2348-2394`) |
| The game runs, the pad is dead or wrong | The hook's replay | Check 6's registers against the page or report |
| A hang with no page | A reader's lease can starve the game | [lease-starves-pool.md](lease-starves-pool.md) first; then the replay |
| Music stops, play goes on | The playback page's reason, as before | Read the report |
| A control differs | The changed shared lines reached it | Stop. Run it on `CONTROL/` |

## 8. The estimate

- **Rounds:** one build and one console round; 0 or 1 fix round
  [estimate]. Of 27 discs newly admitted by K-UI rules, 9 stopped at
  their first run [record: `cdda-e1-allocator-spec.md` 8.1]; a new driver
  family has never run, so one fix round is worth planning.
- **Playable with CD music On after the round:** 2 games (4 soundtrack
  discs) if the hook holds, plus up to 3 discs with one track
  [estimate].
- **Music heard:** Wetrix+ likely; Super Speed Racing and CART likely if
  their embedded driver is 1.01.3b's code [inference].
- **Later, not in this round:** Airforce Delta ×2, Deadly Skies and Hydro
  Thunder (U) after F-1's pool rows for them (and a computed-layout rule
  for the first three; today's R5 root form for Hydro Thunder); Redline
  Racer after F-1's late route bind; Shutokou Battle with its allocator's
  two words; the 10 pd 1.07 programs after their own study. Star
  Gladiator 2 and Plasma Sword stay out of reach.

## 9. Model and effort

| Step | Model and effort | Ultracode |
|---|---|---|
| The build from this spec | Opus, high | off |
| The one independent read | Opus, high | off |
| Packaging and records | medium | off |
| Reading a console result that is as expected | medium | off |
| Diagnosing a result that is not | The strongest model at max effort. That step would run on Fable and use the owner's Fable usage: ask first | off |

## 10. Not established

- Nothing here was built or run. The room figures are estimates.
- Everything under "Not established" in
  [the study](cdda-early-sdk-study.md#6-not-established) stands. Three
  matter most here:
  - five manager fields are placed by the uniform 8-byte shift, not read
    one by one; check 2 reads the ones the entry and its constructor
    name, and the console round tests them in play;
  - the Maple error interrupt calls the server and restarts the DMA
    through the patched window from an interrupt handler. Whether the
    reader's frame checks take that entry is not known; it runs only on a
    Maple bus error;
  - the early-server policy is pd 1.46's; whether pd 1.09 needs anything
    more from the reader is for the console.
- The driver entry's, the wrapper's and the API's code were found by
  their calls and not hashed: whether one witness list each fits all 31
  is for check 2.
- `tests/test_games_native_witness.py` fails at the base (line 121 and
  the layout step's pin) and was not repaired here. Repairing it is a
  separate test-only step (Opus, high, one commit), to ask for first.
- Whether Pro Yakyuu's one track of about 4 minutes is game music; the
  Demolition demo's is 6 seconds.
- Whether family 4's missing controller-shutdown cancellation matters to
  any of the 7.

## 11. Working names

`KUI_NATIVE_SCI_EARLY_LOOP`, `KUI_NATIVE_EARLY_SDK`,
`KUI_NATIVE_EARLY_SDK_DISCOVERY`, `KUI_NATIVE_EARLY_SDK_ALLOWED`,
`KUI_NATIVE_EARLY_SDK_BIT`, `KUI_VMU_NATIVE_FAMILY_PD109_V1`,
`KUI_VMU_NATIVE_RESOLUTION_EARLY_SDK`, the helpers of 3.2,
`vmu_native_discovery_pd109.c`, `kui_vmu_native_discover_layout_pd109()`,
`TOY_EARLY_SDK`, the key text and the log line. The builder may change
them, in every place at once.
