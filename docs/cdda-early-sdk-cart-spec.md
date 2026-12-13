<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: CART's stop at the table check (early SDK, fix round)

Written 13 December 2026 (CST), from a host diagnosis of the early-SDK
round 1 console result. **Not built. Not run on a console.** For a build
on Opus at high effort. The evidence is in
[`evidence/cdda-early-sdk-cart-2026-12-12/`](evidence/cdda-early-sdk-cart-2026-12-12/README.md).
The round it follows: [cdda-early-sdk-spec.md](cdda-early-sdk-spec.md)
and [its delivery record](cdda-early-sdk-round-1-delivery.md).

**Built, read and delivered** 12 December 2026 (CST): reader
`8f3c7caca525`, a reader-only manual-copy ZIP. Not run on a console.
Record: [cdda-early-sdk-cart-delivery.md](cdda-early-sdk-cart-delivery.md).

Tags: [program] read in the owner's programs; [code] this repository's
source at `c15eff66`; [record]; [count] a host count; [estimate];
[inference]; [design] a choice made here; [console].

## In short

- **The stop.** CART Flag to Flag (U) stops at page 10, detail 7: the
  reader's table route refused it [console, code]. The refusal is
  `early_family()` on the program in memory. It returns −1 at its last
  test, "the plain handler, or the reviewed nesting one"
  (`src/core/native_sdk_sci_family.inc:238`) [count].
- **Why.** Before its start-up call the game switches syInt to its
  nesting mode. The SDK's install routine then writes the nesting
  handler's address into both stub templates, and the handler's stack
  top into its saved-SP word [program]. The stage reads the templates
  from memory, so it sees the nesting handler. It admits that handler
  only with the reviewed install routine, and syInt 1.05's routine is a
  different build of it: the same stores in other registers [program].
- **Who else.** Of the 29 pd 1.09 programs the model takes to the call,
  10 choose the nesting mode: CART, Super Speed Racing (J) and Sydney 2000
  ×8. All 10 are refused this way. The other 19 keep the plain mode and
  are unchanged. All 31 pd 1.09 programs hold the same syInt 1.05 install
  routine [count].
- **The fix.** One behaviour change in the CD music reader's stage only:
  under its existing switch `KUI_NATIVE_SCI_EARLY_LOOP`, with the loop
  initializer, `early_nesting_common()` takes syInt 1.05's install
  routine (its own fingerprint and nine role loads) in place of the
  reviewed one (3).
- **What it opens.** CART and Super Speed Racing pass the table check.
  Sydney 2000 stays refused by K-UI before launch (its exits). On the
  model's memory at all 354 start-up calls the prototype changes exactly
  those 10 answers, from −1 to 1, and no other; with the switch off it
  changes none [count].
- **Delivery.** Reader-only: a manual-copy ZIP with the new CD music
  reader. K-UI `daa1ec0316e1` stays.
- **Estimate.** One build and one console round, then 0 or 1 fix round.
  No part needs the strongest model.

## 1. Baseline and scope

- **The reader:** `2e92c839c1aa`, round 1's CD music reader (366,120
  bytes, SHA-256
  `2fa4d805807f88316d35b7fa9492612622e71b3c95e0d31545d1eb309a702865`,
  payload CRC32 `0AFE03D3`). Recipe:
  `docs/evidence/cdda-early-sdk-round-1/build.sh new` (the stream-ports
  recipe with `TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1`)
  [record].
- **K-UI:** `daa1ec0316e1`, installed (Diagnostics line 1 in round 1)
  [record]. Not rebuilt.
- **Source:** `c15eff66` or later. Before the commit: verify remote Main
  and merge it if it moved (AGENTS.md, "VGA in native reader tests");
  rebuild `2e92c839c1aa` with its recipe and confirm its bytes.
- **In scope:** `early_nesting_common()` and its caller in
  `src/core/native_sdk_sci_family.inc`, under `KUI_NATIVE_SCI_EARLY_LOOP`,
  and its host test.
- **Not in scope:** K-UI; every other reader; Sydney 2000's exits; the
  Sega Dreamcast Browser and Redline Racer (section 6); the 10 pd 1.07
  programs (another study); the worker; menus, start-up, branding and
  the updater.
- **By the owner's standing request of 5 December:** the checks in
  section 4 and no more. No mutation testing.

## 2. Diagnosis

### 2.1 Which check, with which values

The model is the F-1 study's start-up model (`emu.c`), run to the
start-up call; the route is `src/core/native_sdk_sci_route.c` unchanged,
compiled for the host with the stage's switches and called on the
model's memory as the stage calls it (live image, extent, VBR, SR with
MD and IMASK 15) [code]. Output: `outputs/moment.txt`.

**The moment matches the page** [count]. The model's call is the page's:
initializer `8C091748`, pool `8C366420` + `00C99BE0`, return `8C01E158`.
The stage's three allocator calls (placeholder `C52BA0` bytes, lease
`47000`, release) give the lease `8C366440`, the page's ALLOCATED
PAYLOAD. The changed words and the route's answer are the same at the
call and after the three calls. The stage's own patch (the submit at
`8C074E92`) is outside every part the route reads [code].

| Step of `kui_native_sdk_sci_route_discover` | CART (455) | Wetrix+ (U) (1444) |
|---|---|---|
| Entry checks: VBR `8C00F400` (in range, 256-aligned), SR with MD and IMASK 15, load `8C010000`, image 1,219,876 bytes (under `C00000`) | pass | pass (1,475,872) |
| Full or compact vector prefix | none: early path | none |
| `early_family()` on the file | 1, plain handler `8C0DBC78` | 1, plain `8C1551DC` |
| **`early_family()` on the live image (what the stage runs)** | **−1** | 1 |
| INTEVT copy at `8C00FA00` against the live template | equal | equal |
| Handler code, default code (`8C0DBF58`, 0xC4 bytes) against the file | equal | equal |
| ERI and RXI at VBR+0x25C and +0x260 | `8C0DBF58`, `8C0DBF58` = original | `8C1554BC` = original |
| Route answer | **−1** (page 10, 7) | 1 |

The entry checks and the four live comparisons pass for CART. Only
`early_family()` on the live image fails [count]. Inside it, every test
passes up to the last one (`native_sdk_sci_family.inc:238`):
- both live templates name `8C0DBDC4`, which is not the plain handler
  `8C0DBC78`;
- `8C0DBDC4` is the nesting handler (common + 0x14C), and its 0x180
  bytes pass the reviewed fingerprint with its event word `8C0DBF4C`
  [count: `outputs/nesting-roles.txt`];
- but `early_nesting_common()` returns 0: the 0x84 bytes 0x15A before the
  loop initializer (`8C0BE142`), at `8C0BDFE8`, do not match the
  reviewed install routine's fingerprint. No window anywhere in the
  program does [count].

So the answer is −1, "malformed or ambiguous", not 0 [code].

### 2.2 The words that differ, and who writes them

At the call, 5 words of CART's 1,219,876 differ from the file
[count: `outputs/moment.txt`, `outputs/writers.txt`]:

| Word | File | Live | What it is | Writer (pc) |
|---|---|---|---|---|
| `8C07D578` | `00000000` | `80000000` | the install's mode argument cell | `8C08F4A0`, in a 7-instruction routine at `8C08F498` |
| `8C08D488` | `00000000` | `8C312370` | the install's stack-top argument cell | `8C08F4A4` (same routine, delay slot) |
| `8C0DBC40` | `8C0DBC78` | `8C0DBDC4` | the EXPEVT template's handler word (+0x30) | `8C0BE01C`, the install routine |
| `8C0DBC74` | `8C0DBC78` | `8C0DBDC4` | the INTEVT template's handler word (+0x30) | `8C0BE01E`, the install routine |
| `8C0DBF48` | `00000000` | `8C312370` | the saved-SP word (event − 4) | `8C0BE024` (delay slot of `8C0BE022`), the install routine |

Each is written once, before the call, and not again in the model's
reach [count]. This is the SDK choosing its nesting mode: a small
routine stores `0x80000000` and a stack top into two cells, and the
install routine, called with them, takes its nesting arm [program]. It
is not self-modifying code, relocation or decompression. It is the same
mechanism the route re-bind spec found in Monaco Grand Prix (US):
"syHwInit passes two words ... 0x80000000 and a stack's top"
([cdda-sci-route-rebind-spec.md](cdda-sci-route-rebind-spec.md), 1.2 (b))
[record].

**Super Speed Racing (1280) does the same** [count]: the same 5 words,
`0x280` lower (`8C07D300`, `8C08D208`, `8C0DB9C0`, `8C0DB9F4`,
`8C0DBCC8`), the templates to `8C0DBB44`, the stack top `8C3120F0`, by
`8C08F220`/`8C08F222` and the install routine at `8C0BDD68`.

### 2.3 The early-SDK set

The same run on the 41 early-SDK programs (`outputs/set.jsonl`,
`outputs/tally.txt`; the study's list) [count]:

| | pd 1.09 (29) | pd 1.09a (2) | pd 1.07 (10) |
|---|---|---|---|
| Model reaches the start-up call | 27 | 2 | 0 |
| `early_family()` on the file | 1 in 27 | 1 in 2 | −1 in all 10 (no loop or reviewed initializer) |
| Nesting mode at the call | **10**: 455, 1280, 1289-1296 | 0 | not reached |
| Plain mode at the call | 17 | 2 | not reached |
| Route on the live image | −1 in the 10 nesting; 1 in 16 plain; −1 in Redline Racer | 1 in 2 | not run |

- In all 10 nesting programs the route's parts differ from the file in
  exactly three words: the two template handler words and the saved-SP
  word. The live comparisons pass in all 10 [count].
- The 14 programs whose image changes include Star Gladiator 2 and Plasma
  Sword (82 to 84 words), outside the route's parts: plain mode, route 1
  [count].
- Redline Racer (987) is refused for another, known reason: it sets up
  its table after the start-up call (the copy at VBR+0x600 is still
  zero; F-1 study, section 16) [count, record].
- Not reached: the two Sega Dreamcast Browser discs and the 10 pd 1.07
  programs. Their mode is not established.

**One routine in all 31 pd 1.09 programs** [count: `outputs/static-all.txt`].
Over the 426 files, `early_family()` (switch on) gives 1 in 160 programs:
- 129 have the reviewed initializer, and the reviewed install routine
  0x15A before it;
- 31, exactly the pd 1.09 set, have the loop initializer, and 0x15A
  before it one 0x84-byte window with SHA-256
  `98e0abcc8479b7de6ab82b014916f25116418568c9ccdb8b2b131be0b84fcfe1`,
  whose nine literal loads name their roles (below);
- the nesting handler passes its reviewed fingerprint in all 160.

No program mixes the two shapes. Wetrix+ has the same routine and runs
it in its plain arm.

### 2.4 syInt 1.05's install routine against the reviewed one

Read side by side in CART (`8C0BDFE8`) and Monaco Grand Prix (US)
(`8C13CB94`) [program]. Of the window's 66 halfwords, 58 are equal,
the literal pool's constants among them. The 8 that differ (+0x2E,
+0x32, +0x36, +0x38, +0x3C, +0x48, +0x4A, +0x4C) choose other registers
for the same four addresses. Both arms store the same values to the same places:

| Arm | Reviewed (Monaco) | syInt 1.05 (CART) |
|---|---|---|
| Nesting (R4 = `0x80000000`) | EXPEVT word ← nesting (@R0), INTEVT word ← nesting (@R7), event+4 ← 0 (@R2), event−4 ← R5 (@R3) | EXPEVT word ← nesting (@R0), INTEVT word ← nesting (@R2), event+4 ← 0 (@R3), event−4 ← R5 (@R7) |
| Plain | both words ← plain, event+4 ← 0, event−4 ← 0 | the same |

Its nine `MOV.L @(disp,PC),Rn` loads, offsets from the routine's start
(the role table of 3.2):

| Offset | Register | Role |
|---|---|---|
| +0x1E | R7 | event − 4 (the saved-SP word) |
| +0x2C, +0x3E | R2 | INTEVT template + 0x30 |
| +0x2E, +0x40 | R3 | event + 4 |
| +0x30 | R4 | the nesting handler (common + 0x14C) |
| +0x32, +0x44 | R0 | EXPEVT template + 0x30 |
| +0x42 | R4 | the plain handler (common) |

### 2.5 Is accepting it safe

[code, record, inference]
- **The words the route relies on are unchanged or proved.** The route
  compares the stub copy with the live template, the selected handler's
  code, the default's code and the two entries. In nesting mode the
  selected handler is the reviewed nesting handler, fingerprinted with
  its event word (`EARLY_NESTING_BYTES`) [code].
- **The changed words are the SDK's own, written by its own routine, by
  its documented choice.** The fix proves that routine (fingerprint and
  nine roles) instead of excusing a word [design].
- **The reader's plan does not carry the changed words.** It holds the
  VBR, the selected handler, the two entry slots, the callback and the
  saved default (`native_sdk_sci_route.c:186-188`). The saved-SP word is
  the nesting handler's own [code].
- **The nesting handler with this reader plays.** Monaco Grand Prix (US)
  selects it, and plays CD music on this reader line [record:
  `accepted-progress.md`; rebind spec 1.2 (b)]. The bind keeps only the
  default and the base, not the kind (rebind spec 2.5) [code].
- **The games that play are untouched.** Plain-mode programs never reach
  the changed lines' result (`selected==common`). Off the switch, the
  stage of every other reader and K-UI compile the same code [design;
  count: section 2.3 and `outputs/compare.txt`].
- **Not proved:** how deep the reader's SCI callback goes on the game's
  nesting stack, and whether nested interrupts above the SCI level reach
  the reader during its callback. Monaco shows one game where it works
  [record]; for CART and Super Speed Racing it is for the console.

### 2.6 The fixes weighed

| Fix | Opens | Risk to games that play | Cost |
|---|---|---|---|
| **A. Recognise syInt 1.05's install routine with the loop initializer** (chosen) | CART, Super Speed Racing; Sydney 2000's table (still refused by K-UI) | none on the host: 344 of 354 answers equal, 354 of 354 with the switch off [count] | stage only, one fingerprint and one role table |
| B. A reviewed exception: allow the three words to differ | the same 10 | admits a nesting address without proving the routine that wrote it; weaker than today's rule for 129 programs | the same size, a new kind of rule |
| C. Compare against expected rewritten words | the same 10 | needs the same routine proof to know which words are expected: A in another form | larger |
| D. Another moment (before the install runs) | the same 10 | the stage is entered at the start-up call; the table is written before it; no earlier moment exists without a new hook | large, new route |
| E. Refuse these games in K-UI | none | none, but K-UI reads the file, which is plain mode; it would need to model the mode routine | new K-UI build; opens nothing |

A is the smallest change that keeps the existing standard: the nesting
handler is admitted only with an exactly reviewed install routine and
handler [design].

## 3. The behaviour change

### 3.1 The rule

In `src/core/native_sdk_sci_family.inc`, all under
`#if KUI_NATIVE_SCI_EARLY_LOOP` (so off the switch the preprocessed
source is today's):
1. `early_family()` remembers whether its one initializer is the loop
   one (the loop branch at `:219-228`).
2. `early_nesting_common()` takes that flag. With the loop initializer,
   the window 0x15A before it (`EARLY_INSTALL_BEFORE_INIT`, today's
   distance) must match a new fingerprint `early_install_loop`, SHA-256
   `98e0abcc8479b7de6ab82b014916f25116418568c9ccdb8b2b131be0b84fcfe1`,
   0x84 bytes (`EARLY_INSTALL_BYTES`), no hole, read by `normalized()`.
   Its bytes hold no address: the same SHA in 31 programs at different
   places [count].
3. With the loop initializer, the role check uses the nine loads of 2.4
   (`install_literal()`, today's helper), each against its role computed
   as today's four are. All nine must hold, else 0.
4. With the reviewed initializer: today's fingerprint and today's four
   roles. Neither initializer accepts the other's routine.

Everything after is today's: "the plain handler, or the nesting one
when its routine and handler are exactly the reviewed ones". The host
prototype (`proto.py`) is this rule; the build may write it differently
if checks 1 and 2 give the same answers.

### 3.2 What stays the same

- The route's live comparisons, its plan, the page and report codes.
- K-UI: its `native_sdk_sci_family.o` is built without the switch
  (round 1 spec 3.1) [code]. K-UI does not check the table on the CD
  music route [record]. No K-UI change.
- The worker, the entry and every other module.

### 3.3 Room

The stage: one 32-byte fingerprint, a nine-entry role table and about
20 to 40 instructions: about +0.2 to 0.4 KB (stage end `8CED59E8`)
[estimate]. The worker: 0. **Stop rule:** if the stage grows by more
than 1 KiB, stop and ask.

## 4. Commits and checks

### 4.1 Commits

One behaviour change:
1. **The reader's stage:** 3.1, with its host test (check 3).
2. **The reader-inputs record** (`config/distribution.json`
   `reader_inputs_sha256` from
   `tools/stage_distribution.py --print-reader-inputs`), as round 1's
   third commit. No source change.

Then the build evidence and the delivery record, docs-only, separate.

### 4.2 Checks for the build

| # | Kind | Check | Pass |
|---|---|---|---|
| 1 | original-backed, production code | `rerun.sh` steps 2 to 5 with `route_steps` built from the new source in place of the prototype: at all 354 start-up calls the model reaches, the new route equals the prototype's answers (`outputs/compare.txt`: 10 from −1 to 1, 344 unchanged); without the switch, 354 equal to today's | equal |
| 2 | original-backed | `static_all.py` with the new source: the same counts as `outputs/static-all.txt` (file images are plain mode, so unchanged); CART's and Super Speed Racing's live images at the call: `early_family()` 1 with the nesting handler | equal; 1 |
| 3 | authored model | `tests/test_native_sdk_sci_early_family.c` (switch on): an authored loop-initializer fixture with syInt 1.05's routine in its nesting arm is admitted with the nesting handler; refused (−1) with one of the nine loads naming another word, with the reviewed routine before the loop initializer, and with the 1.05 routine before the reviewed initializer. Four named cases, no bit sweep. The existing cases pass unchanged | pass |
| 4 | linked | The CD music reader with `TOY_EARLY_SDK=0` at label `87b0cf7e4123` gives the accepted bytes (`971504bf…a702a701`), and the other readers' bytes equal the base's (round 1 check 4's lists) | equal |
| 5 | linked | `make test-game-vga`; the VGA catalog and handoff in the new module | pass |
| 6 | linked | `runtime_package.py verify` on the new module; K-UI `daa1ec0316e1`'s production admission (`--verify-gui`) against the staged module bytes; `python3 tools/check_gui_lines.py --installed-has c0f17b54` | pass |
| 7 | linked | Room (3.3) | under the stop |

No independent read is named: the change is one rule with a host
prototype already checked against the originals. If the owner wants
one, ask first (Opus, medium).

## 5. Delivery and the console round

### 5.1 Delivery

Reader-only manual-copy ZIP, America/Chicago time:
`KUI-CD-Music-Early-SDK-CART-<DDMMMYYYY>-<HHMM>-CST-<reader build>.zip`:
- `KUI/apps/games/retail-native-cdda.kui`, the new reader;
- `KUI/SURVEY/STREAM.TXT`, blank (100 slots, a new ID);
- `CONTROL/KUI/apps/games/retail-native-cdda.kui`: `2e92c839c1aa`'s
  delivered bytes (SHA-256 `2fa4d805…309a702865`), round 1's reader;
- `README.txt`, `INVENTORY.json`, `SHA256SUMS.txt`.

No K-UI, KUPs, banks, selection records, settings, cards, saves or
games. The README's first step: confirm that the Diagnostics page's
first line names K-UI `daa1ec0316e1` (no photo).

### 5.2 The console round

Background loading New, CD music On, Virtual VMU Off; a cold boot each
time; the report saved after each run.

| Run | Disc | Before | Look for |
|---|---|---|---|
| 1 | CART Flag to Flag (U, MK-51007) | Page 10, 7 twice | No page; the game starts, the pad works, music in a race |
| 2 | Super Speed Racing (J, HDR-0013) | Not run; expected page 10, 7 | The same |
| C1 | KOF Dream Match 1999 (US) | Plays (before round 1) | As before |
| C2 | POD SpeedZone (US) | Plays (before round 1) | As before |
| C3 | Toy Commander (PAL) | Plays (before round 1) | As before |

The controls were not run in round 1; they check round 1's reader and
this one together. Bring back `KUI/SURVEY/STREAM.TXT`.

**The decision it answers:** does the CD music reader hold with syInt
1.05's nesting handler and pd 1.09's driver in a game that selects it?

| Result | Meaning | Next |
|---|---|---|
| Page 10, 7 again | The rule did not admit the live table | Check the reader in place (STREAM.TXT names it); then the route on the page's values |
| Another page before the game | A later stage check | Read its code; Wetrix+ passed them on the same reader [console] |
| Starts, hangs or stops in play | The nesting stack or the driver | Report and page first; then [lease-starves-pool.md](lease-starves-pool.md) |
| Plays, no music | The embedded driver in `SOUND.BIN` (its bytes were never compared with MANATEE 1.01.3b) | Read the report |
| A control differs | Round 1's or this change reached it | Stop. Run it on `CONTROL/` |

## 6. Estimate

- **Rounds:** one build and one console round; 0 or 1 fix round
  [estimate]. The table rule is proved on the model's memory; what is
  new on a console is the nesting handler with pd 1.09's driver in play.
- **Playable with CD music On after the round:** CART and Super Speed
  Racing, one game on two discs, 20 tracks each, if the route holds and
  the rest of round 1's path holds as for Wetrix+ [estimate].
- **Still refused:** Sydney 2000 ×8 (exits; its table now passes on the
  host), Redline Racer (table after the call), the Browser ×2 (not
  reached), and round 1's other refusals [count, record].

## 7. Model and effort

| Step | Model and effort | Ultracode |
|---|---|---|
| The build from this spec | Opus, high | off |
| Packaging and records | medium | off |
| Reading a console result that is as expected | medium | off |
| Diagnosing a result that is not | The strongest model at max effort. That step would run on Fable and use the owner's Fable usage: ask first | off |

## 8. Not established

- Nothing here was built or run on a console. The room is an estimate.
- The model has no interrupts, timers, drive or memory unit. The stage's
  own SH code was not executed; its route code was, on the host.
- How deep the reader's callback goes on CART's nesting stack (top
  `8C312370`), and whether that stack has room.
- Whether CART's or Super Speed Racing's embedded sound driver plays
  through the reader (round 1 spec, section 2).
- The mode the two Browser discs and the 10 pd 1.07 programs choose: the
  model does not reach their call. The pd 1.07 programs have neither
  initializer, so the stage refuses them earlier.
- Who calls the mode routine (`8C08F498` in CART): found by its writes,
  not by its callers.
- Wetrix+ was not run again: its route answer is unchanged on the host
  [count].
- Whether 3.1 places the nine-role table in the same object as today's
  four; the build decides, by checks 1 to 3.
