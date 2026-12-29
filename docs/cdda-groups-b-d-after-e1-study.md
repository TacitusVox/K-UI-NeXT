<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music reader: groups B and D after rule E1, and the next widening round's spec (study 1.3)

Status: **host study, 9 December 2026 (CST). Documentation only.** Nothing
was built for delivery, packaged or run on a console. No source file
changed. This is step 1.3 of the [roadmap](cdda-finish-roadmap.md). The
owner approved it on Opus at max effort, ultracode off.

Baseline: K-UI `2ef39f4e2f3c` with the CD music reader the card ran last,
`116aa23527c4` (low keep; its worker is E1's `36d3b303a1cd`, label aside)
[record: [class launch](cdda-class-launch-result.md),
[room round 2 spec](cdda-room-round-2-spec.md)]. The study read this
branch's source at `0f1b986c8dd2`. Its `src/core` equals K-UI
`2ef39f4e2f3c`'s; since then only the low-keep files changed [code: `git
diff 2ef39f4e2f3c HEAD -- src/core include src/loader`].

Every number is a host reading of the owner's 426 startup programs (the
bundle of 20 November), read in place. None is a console result.
Evidence, scripts and outputs:
[evidence/cdda-groups-b-d-after-e1/](evidence/cdda-groups-b-d-after-e1/).

Labels: [code] read in the source; [count] a host run over the 426
programs; [record] another record; [estimate]; [inference] reasoned, not
measured.

A number after a disc is its CD music tracks: the audio tracks of the
disc's high-density area, the count behind "four or more" [record:
`coverage.py`, `tracks`]. The library's count in `outputs/in-scope.tsv`
is one higher, because it also counts the low-density area's track.

## In short

- **The 40 programs read:** the 20 that E1 moved (15 to B, 5 to D), B's
  seven with exit code of their own, the seventh rule's three, and D's
  leftover shapes D3 (with Magic the Gathering and Max Steel), D4, D6, W
  and S.
- **Six rules admit 20 programs, 12 of them soundtrack discs** (four or
  more CD tracks) [count]:

  | Rule | Kind | Soundtrack discs it admits | Others |
  |---|---|---|---|
  | g | Exit: the ordinary pair beside the compact loader | 5: Sega Extreme Sports (E, J), Xtreme Sports (U), EOS (E), Sega GT (E) | SF Rush 2049 (E), Rush 2049 (U) |
  | h | Exit: the ordinary pair and one restart routine | 2: Kao the Kangaroo (E, U) | Conflict Zone (E, U), Dragonriders (E, U), MoHo (E) |
  | i | Exit: as h, with the firmware check | 1: MagForce Racing (E) | — |
  | Census data words | Exit, K-UI only: a census load proved to be data | 1: F1 World Grand Prix V1.011 (J) | — |
  | D3 | Layout: raw buffers of any alignment | 2: Soul Fighter (E, U) | Magic the Gathering (J) |
  | D4 | Layout: D3, and a second root with the same buffers | 1: F1 Racing Championship (E) | — |

- **That is 9 of B's 12 soundtrack discs and 3 of D's 7** (the roadmap's
  counts [record]).
- **No other record changes** [count]. Two other programs change group:
  Virtual-On (J) passes its exits and the pool rule then refuses it (B to
  C); Max Steel passes D3 and its exits refuse it (D to B). Fourteen more
  pass one more check and keep their group and record. Of those, only
  Guilty Gear X is a soundtrack disc
  ([below](#programs-that-pass-a-check-and-keep-their-group)).
- **Not reached:** Virtual-On (U, J), MagForce Racing (U), UEFA Dream
  Soccer, Seventh Cross Evolution, Marionette Handler, Stunt GP. Each
  needs a design question answered first, or would land in C. Below.
- **What each rule needs:** g, h and i need a new K-UI and a new reader
  (the reader learns three record forms, and the stage pre-arms the
  restart entry). D3 needs a new reader's binding as well. The census rule
  and D4 are K-UI only (D4 rides on D3's reader).
- **Room** [estimate]: the worker needs 6 bytes of read-only data (three
  shape rows). Today's worker has 11 bytes there before its data moves
  [record], so the rows fit even before room round 2. The stage needs
  about 210 to 250 bytes; it has about 176 KB free [record]. D3's
  binding change is the same size [estimate].
- **The round:** one build, nine source commits, one console round: three
  controls and eight new discs.

## What was read, and how

- `bd_gates2` runs every gate of K-UI's CD music launch check on one
  program, from the production sources: the record, then the reader's
  replay and encode of it, then the stage placement (round D-1's method).
- `make_bd_proto.py` copies the exit check, the patch scanner and the
  layout proof into a scratch folder, with each candidate rule behind a
  rule bit or a build switch. With none of them, the copies decide exactly
  as production does: all 426 rows identical [count].
- `bd_exit_why` compiles the production exit check unchanged and answers,
  for one program, why it refuses: which pair, loader, census loads and
  owners, restart routines and the first witness condition that fails,
  and what refers into each hook window.
- Game files were read in place: by the C harnesses above, as in round
  D-1, and by Python run with `-I`. Nothing from them was copied.
  Disassembly stayed in the scratch folder.

Today's groups [count], equal to the sizing study's trial [record]:

| Group | Programs | Soundtrack |
|---|---:|---:|
| A | 142 | 70 |
| B | 40 | 19 |
| C | 47 | 11 |
| D | 37 | 10 |
| E | 97 | 49 |
| F | 63 | 24 |

B's 19 soundtrack discs are the roadmap's 12 and 7 magazine, demo and
launcher discs (F-2's question) [record].

## Group B, program by program

### The exit check, briefly [code]

K-UI looks for exactly one exit pair: the ordinary one, the PVR one or the
early one. Beside it, it looks for an executable loader (the ordinary SDK
loader, the PVR one, or the compact one) or the firmware check. Then the
census: every PC-relative load of the system-call vector (`0x8c0000e0`)
or the boot entry (`0x8c008300`) must belong to one of the shapes found.
A load no shape owns refuses the program. Last, no outside branch,
pointer or PC-relative read may reach inside a hook window
(`src/core/vmu_native_exit.c`, `vmu_native_firmware_exit.inc`).

Two facts explain most of B [code]:
- The compact loader is tried only beside the PVR pair (family 3) or the
  early pair (family 8). Beside the ordinary pair, its prologue is counted
  but no loader matches, so the check refuses.
- A restart routine (the SDK's second CRT, which clears memory and calls
  the boot entry) is accepted only beside the ordinary loader (family 6),
  and only with its stack exactly 32 bytes below the end of the range it
  clears, 32-aligned, and the range starting at the program's end.
  Elsewhere its boot load at routine + 36 is a census load no shape owns.

### The fifteen that E1 moved to B

| Disc (CD music tracks) | Why it is refused today | Nearest rule today | Rule |
|---|---|---|---|
| Sega Extreme Sports (E, 34), (J, 34); Xtreme Sports (U, 34) | Ordinary pair, compact loader. Census: the pair's own loads and the loader's at + 78 [count] | Family 3: the same loader beside the PVR pair | g |
| EOS (E, 7) | The same; its loader sits before the pair | Family 3 | g |
| SF Rush 2049 (E, 1), Rush 2049 (U, 1) | The same | Family 3 | g |
| Rush 2049 (E, 9D-0800-50, 1) | The same, and a firmware check (its two loads at + 16 and + 24) [count] | Rule d: the PVR pair, the compact loader and the firmware check | j, not in this round |
| Kao the Kangaroo (E, 54), (U, 54) | Ordinary pair, no loader, one restart routine. Its stack is 78,604 bytes above the cleared range's end, not 32 below it (witness step 11) [count] | Family 6, which wants the ordinary loader too and the strict witness | h |
| Conflict Zone (E, 1), (U, 1) | The same. E: step 11 (the stack 394,060 above). U: step 7 (the stack not 32-aligned) | Family 6 | h |
| Dragonriders (E, 1), (U, 1); MoHo (E, 1) | The same; step 7 | Family 6 | h |
| Sample disk T0000M (3) | Ordinary pair, compact loader, firmware check and a restart routine whose cleared range starts below the program's end [count] | None | None: four shapes at once, no soundtrack |

The witness steps are `bd_exit_why`'s numbers for `crt_bootstrap`'s
conditions, in order: step 7 is the stack's 32-alignment, step 9 the range
starting at the program's end, step 11 the stack 32 bytes below the
range's end [code: `bd_exit_why.c`, `crt_step`].

No word and no encoded branch anywhere in these programs names the entry
of any of the eight restart routines h and i take [count:
`entry_refs.py`]. So the routine is not on the boot path through any
encoded route [inference]. A computed call is not excluded.

### B's seven with exit code of their own

| Disc (CD music tracks) | Why it is refused today | Rule |
|---|---|---|
| MagForce Racing (E, 9) | Ordinary pair, the firmware check and a restart routine. Step 7: the stack is not 32-aligned; it is 8 bytes below the range's end, not 32 [count] | i |
| MagForce Racing (U, 9) | The same arrangement. And one outside halfword (offset 438112) reads as a branch into the release window. It is the low half of a pointer inside a data table, not a literal pool, so the island proof cannot hold it [count: `island_at`] | None this round. A data-table proof would be new: a question, below |
| F1 World Grand Prix for Dreamcast V1.011 (J, 19) | Rule e's shape (the ordinary pair and loader with the 0xffff tail), plus one census load at the pair − 24. That halfword is the low half of a pool literal. The pool follows an RTS whose alignment halfword is 0xffff, and the island proof takes only 0009 or 0000 there [count: `island_at` holds it only with 0xffff]. V2.002 is admitted by rule e and plays [record: [B2 round 1](cdda-b2-round-1.md)] | Census data words |
| Aero Dancing i (J, 1), Aero Dancing i Jikai Saku Made Matemasen (J, 1) | Ordinary pair and compact loader, plus three census loads no shape owns: one boot-entry load and two system-call loads far from the pair [count]. Read in scratch, they are a launcher that copies a block to `0x8c008300` and jumps there, and two system-call exits [inference] | None: a program hand-over, F-2's question |
| Draconus (U, 1, short) | Early pair and a restart routine. Step 7: the stack is not 32-aligned; the range also starts 4 bytes past the program's end (step 9). The submit window has an outside source in a pool the island proof refuses [count] | None; no soundtrack |
| Dragons Blood (E, 1) | Early pair and a restart routine. Step 7, and the range starts 4 bytes past the end (step 9) [count] | None this round: an early-pair h, which would also need step 9 relaxed; no soundtrack |

### The seventh rule's three

| Disc (CD music tracks) | Why it is refused today | Rule |
|---|---|---|
| Sega GT (E, 11) | Ordinary pair, compact loader. Its release window has one outside source, which the data-word proof already holds as data [count] | g |
| Cyber Troopers Virtual-On Oratorio Tangram (J, 54) | Ordinary pair, compact loader. g passes its exits. Then its pool is too small to spare the lease: the pool rule moves it to C [count] | g, then C (group C's small pools are work for one title) |
| Cyber Troopers Virtual-On Oratorio Tangram (U, 54) | Ordinary pair, compact loader. Two words of the pool before the pair read as references into the loader; one is a BT into its 12-byte entry window. The island proof refuses that pool: a word of the previous function's pool reads as a MOV.W that loads half of one of this pool's 4-byte constants [count: `pool_reads.py`]. Taking any alignment halfword does not change that [count: `island_at_any`] | None this round. A second island would have to vouch for the first; the data-word proof excludes that by design [code: `vmu_native_patch.c`, the island proof's comment] |

### Rule g and family 8's closure

Family 8 (the early pair with the compact loader) also refuses any
outside branch, pointer or PC-relative read into the loader's whole body
[code: `exec_compact_no_external_interiors`]. Family 3 (the PVR pair with
the same loader) does not; its census and hook windows bind the loader
[code]. With family 8's closure, g admits only SF Rush 2049 (E) and Rush
2049 (U), one track each [count]. Every other disc with g's shape has
outside references into its loader's body [count: `closure_hits.py`]:
- Sega Extreme Sports (E, J), Xtreme Sports, Sega GT and Rush 2049 (E,
  9D-0800-50): one pool word each. Virtual-On (J): three. The island
  proof holds each as data [count: `island_at`].
- EOS: three words of a pointer table just before the loader. They are
  not in a literal island [count].
- Virtual-On (U): two, which the island proof refuses (below).

The spec takes g as family 3 takes the same loader: no closure.

## Group D, program by program

| Disc (CD music tracks) | What the layout proof sees | Rule |
|---|---|---|
| Soul Fighter (E, 11), (U, 11) | One uniform root of the reviewed shape. Both raw buffers are 3 mod 4 (E: `8c0f0a07`, `8c0fca27`) [count] | D3 |
| Magic the Gathering (J, 2) | The same; both 1 mod 4 [count] | D3 |
| Max Steel (U, 1, short) | The same; the TX buffer 3 mod 4. Then its exits refuse it: early pair and restart routine (step 7; its range also starts 4 bytes past the program's end). D3 moves it to B [count] | D3, then B |
| F1 Racing Championship (E, 8) | Two uniform roots with the same raw buffers, also not 4-aligned: refused as two roots [record: C/D study; count] | D4 (with D3) |
| UEFA Dream Soccer (E, 4) | The root's buffers are R14 + 32 and R14 + 0xc040, R14 loaded from a literal at the function's start. No reviewed pass follows a register [count: the root trace]. Its exits need j and the census rule [count] | None this round: a register root rule (K-UI only), later with j |
| Who Wants to Be a Millionaire (E, two discs, 1 each) | The buffers are offsets from the function's argument: not static. Its exits pass with h [count] | None |
| Evil Twin (E, two discs, 1 each) | The buffers come from `malloc(0xc000)`, kept in a structure: not static. Its restart routine's range lies inside the file (step 9), and one pool word reads as a BRA into its body; the island proof holds that word as data [count] | None |
| Guilty Gear X (J, 34) and its Sample (J, 34): D6 | D1's shape with 6 inputs where the variable form takes 12 [record]. Their sound driver is AICADRV, which the reader does not play [record: roadmap] | None: low value |
| Seventh Cross Evolution (U, 13), Marionette Handler (J, 12): W | Traced further than the C/D study. The upper wrapper is named nowhere: no word of its address, no literal load, no BSR or BRA, and no BSRF or BRAF whose offset decodes to it (all 555 BSRF and BRAF in Seventh Cross read, all 486 in Marionette Handler). The initializer wrapper and the SDK initializer each have one reference, from the level above [count]<br>*Corrected 25 December 2026:* this fits only an unused twin routine. Each game openly calls the other one ([study](cdda-hidden-start-study.md)). | None: the start-up K-UI knows is reached by no visible route [inference] |
| Stunt GP (E, 21): S | A layout rule would move it to C: its pool takes 1,292 bytes of program data [record: C/D study]<br>*Corrected 25 December 2026:* those bytes are code that never runs again, not data. The game's two controller buffers also overlap, which is a second refusal ([study](cdda-stunt-gp-study.md)). | None |

### Why D3 is safe [code]

- The SDK's uniform initializer rounds both raw buffers up to 32 bytes
  before it stores them. K-UI's reviewed witness covers those words (a
  test against 31, an AND with −32, an ADD of 32), at + 34 to + 84 of the
  initializer (`uniform_initializer` in `vmu_native_layout.c`).
- The reader computes the same bases: `(raw + 31) & ~31`, in P2. Its
  binding checks that the record's bases equal that
  (`kui_vmu_native_layout_bind_checked`).
- Only two checks want the raw addresses 4-aligned: K-UI's final uniform
  check and the reader's span check of the raw buffers. The spans
  (0xc020 and 0x6020 bytes) already allow the up to 31 bytes the
  rounding skips.

## Programs that pass a check and keep their group

With the spec's rules on, 14 programs outside the 20 pass one more check
[count: `outputs/compare.txt`, "gate only"]. An earlier check still
refuses each, so its group and its record do not change:

| Programs (track class) | What now passes | Why the group stays |
|---|---|---|
| Surf Rocket Racers (E, U; 1-3) | g: the exits (family 18) | E: the start-up call is not found |
| Guilty Gear X (J, 4+) | g: the exits | D: no layout rule (D6); AICADRV as well |
| Who Wants to Be a Millionaire (E, two discs; 1-3) | h: the exits (family 19) | D: the buffers are not static |
| WWF Attitude (E, U), ECW Anarchy Rulz (E, U), ECW Hardcore Revolution (three discs), J.League Pro Soccer Club Maker (J); short or 1-3 | D4 alone: the layout. Each has one uniform root repeated with the same 4-aligned raw buffers | E: the heap scan finds more than one candidate |
| Boku Doraemon (J, short) | The census rule: its data-word proof pass now passes, as family 2 | It was A already. Its record stays rule f's (family 17) |

With j as well, UEFA Dream Soccer's exits pass (family 21). It stays in D
(its root, above).

None of the 14 gets a new or changed record, so the reader sees no
difference [count]. The eight E programs matter later: once their heap
has a rule, D4 already covers their layout [inference].

## The spec: the next widening round (roadmap round 3)

### Scope

- **Roles:** K-UI (`boot.kui` and `runtime.kui`) and the CD music reader
  (`KUI/apps/games/retail-native-cdda.kui`) only. Every other reader keeps
  its bytes. The new reader code sits under `KUI_NATIVE_EXIT_RULE_FORMS`,
  which only the CD music recipe and K-UI set [code:
  `Makefile.vmu-native-toy-suite` line 780, `Makefile.dc` line 279].
- **Baseline:** the accepted reader after room round 2, if that round
  lands first (the roadmap's order); else the reader on the card and E1's
  recipe. K-UI `2ef39f4e2f3c`, merged with Main and with every line in
  `docs/gui-lines.json`.
- **Rules:** g, h and i (families 18, 19 and 20), census data words, D3,
  D4. Not j: it gains no soundtrack disc until UEFA's root has a rule.
- **Each rule is withdrawn by K-UI alone,** by dropping its bit, with no
  new reader [code: `include/kui/native_exit_rule_capability.h`].
- **Numbers:** a rule is never changed under its number [code:
  `vmu_native_exit.h`]. The family numbers here follow round 1's 12 to 17.

### The commits

One behaviour change each. K-UI's rule code stays out of every reader, as
round 1's did.

| # | Commit | Side | The behaviour change |
|---|---|---|---|
| 1 | Families 18, 19, 20: their shape rows, `RULE_LAST` 20; the reader publishes bits 6 to 8 (KUIXRL01 word `0x800001FF`) | Reader and headers | The reader takes records of 18 to 20. K-UI's bits stay `0x3f`, so it makes none |
| 2 | The stage pre-arms the restart entry of family 19 (`entries[2]`) and 20 (`entries[3]`), as it does family 6's `entries[3]` | Reader (stage) | Before any game code runs, that entry is terminal, for those families only |
| 3 | Rule g, family 18; K-UI bit `0x40` | K-UI | The ordinary pair beside the compact loader |
| 4 | Rule h, family 19; bit `0x80` | K-UI | The ordinary pair and one restart routine |
| 5 | Rule i, family 20; bit `0x100` | K-UI | h with the firmware check |
| 6 | Census data words | K-UI | In the proof pass, a census load the island proof holds as data is not counted |
| 7 | The binding takes raw buffers of any alignment; the reader publishes bit 30 | Reader (worker) | Layout records with unaligned raw buffers bind |
| 8 | Layout rule D3 (rule 3) | K-UI | Raw buffers of any alignment, only for a reader that publishes bit 30 |
| 9 | Layout rule D4 (rule 4) | K-UI | D3, and a second root with the same raw buffers |
| 10 | The record of reader inputs, after the comparisons | Docs | None |

### The rules, exactly

**g (family 18).** In the ordinary pair's path, the compact loader counts
as the loader exactly as beside the PVR pair: its full witness, its two
literals, its thunk's boot load and its six calls (`exec_compact`). One
loader only. Census: the pair's loads and the loader's boot load at + 78;
nothing else. No firmware check: its loads would be unowned. Windows: the
pair's two and the loader's entry, 12 bytes each, as for family 3. Record:
count 3; the pair, the pair + 48, the loader; the thunk at the loader +
76; `entries[3]` zero. Row: count 3, mask third, thunk and fourth, zero
fourth, flags PAIR48 and COMPACT.

**h (family 19).** The ordinary pair, no loader and no loader prologue.
Exactly one restart routine prologue in the program (`crt_prologue`, on
4-byte steps). Its body passes today's restart witness (`crt_bootstrap`)
with two conditions dropped: the stack 32-aligned, and the stack 32 bytes
below the range's end. Kept: the stack direct and 4-aligned; the range
direct, in one area, starting at the program's end and longer than 32
bytes; initialize and cleanup outside the body; the boot load
`0x8c008300` at + 36. The body is closed (`crt_no_external_interiors`). No
firmware check. Census: the pair's loads and the routine's boot load at +
36. Record: count 3; the pair, the pair + 48, the routine; thunk zero;
`entries[3]` zero. Row: count 3, mask third, thunk and fourth, zero thunk
and fourth, flag PAIR48.

Keeping the range's two conditions changes no result: the prototype with
and without them gives identical rows for all 426 [count]. So the spec
takes the tighter witness.

**i (family 20).** As h, with the firmware check found
(`firmware_exit_extra` answers 1; its body's loads at + 16 and + 24).
Record: count 4; the pair, the pair + 48, the firmware check's entry, the
routine; thunk zero. Row: count 4, mask third, thunk and fourth, zero
thunk, flag PAIR48. It is the first count-4 family with no thunk [code:
the rows].

**Census data words.** Only in the data-word proof's pass. A census load
at a position no shape owns is skipped when the literal island proof
holds that halfword as data. For this question only, the island's
alignment halfword may also be 0xffff, the fill rule e already takes for
the loader's tail [code: rule e]. Each skipped load counts as a data word
in the record. The hook windows' island proof is unchanged: 0xffff stays
refused there. Without 0xffff, the census rule admits nothing [count].

**D3 (layout rule 3).** A final pass of the uniform proof, after D2 and
D1, only with the layout rules and only for a module that publishes bit
30. As the reviewed uniform roots, but the raw buffers may have any
alignment. Their spans stay 0xc020 and 0x6020 bytes of RAM. Own repeat
key and log line ("Native reader: layout rule D3"), as D2 and D1 have.

**D4 (layout rule 4).** D3's pass, and a second uniform root whose two
raw buffers equal the first's is not counted as a second root. The first
root's call stays the record's.

**The reader's binding (commit 7).** In
`kui_vmu_native_layout_bind_checked`, the two raw-buffer span checks of
the uniform form take alignment 1 instead of 4. Everything else stays: the
bases must equal the rounded raw addresses; the spans must lie in RAM.

### Host checks

Every commit:
1. `python3 tools/check_gui_lines.py` from a clean checkout before the
   K-UI build; the K-UI recorded `installed` in `docs/gui-lines.json`.
2. Every reader other than the CD music reader is byte-identical to its
   accepted build (E1's `build.sh` method: the control, the installed and
   Test 84 dual readers, the physical root).
3. The CD music reader's objects are compared: only the expected objects
   change. The worker's map: its data stays at `AC10CA60` (E1's stop rule,
   spec 3.9); `stack_depth.py` passes.

Per commit:
- **1:** the shape check takes every record this study made for 18 to 20
  (16 programs: the 15 admitted and Virtual-On (J), each replayed and
  encoded [count]). It refuses mutations: a wrong count, pair distance
  other than 48, a thunk where none belongs or none where one does, a
  compact thunk other than + 76. A K-UI without commit 1 refuses those
  records (`kui_native_exit_rule_admitted`).
- **2:** a host test of the pre-arm with a mocked record: families 6, 19
  and 20 patch the right entry and refresh its saved window; every other
  family is left alone. Then the linked stage: the function present, the
  stage end moved by under 512 bytes.
- **3 to 6:** the production record path over the 426 programs. Each rule
  admits exactly its programs (`outputs/compare.txt`). Every other program
  keeps its record and group. Its other gate fields change only as listed
  in [Programs that pass a check and keep their
  group](#programs-that-pass-a-check-and-keep-their-group). Fixtures and
  mutations: g beside a PVR pair stays family 3; two loaders refuse; a
  firmware check beside g refuses. h with two restart routines, a
  reference into the routine's body, a boot load not at + 36, or the
  range not at the program's end refuses. i with a firmware load
  elsewhere refuses. A census load outside an island, or a 0xffff
  halfword that is not the alignment halfword, stays refused.
- **7:** the binding accepts unaligned raw buffers and gives the same
  bases as the SDK's rounding; spans outside RAM still refuse.
- **8 and 9:** D3 admits Soul Fighter (E, U) and Magic the Gathering; D4
  adds F1 Racing Championship; Max Steel moves to B; D4 passes the layout
  of the eight E programs, which stay in E; nothing else changes.
  K-UI makes no D3 or D4 record for a reader without bit 30.
- One independent read of the diff before the build.

### What each rule admits, and its risk

Base rate: a third of new discs stop at their first run; of new discs
that asked for music, 47% played at the first run and 65% in the end
[record: roadmap, base rates]. Among these 12 soundtrack discs, about 4
stops are to be expected [estimate].

| Rule | Soundtrack discs | Others | The risk in this rule |
|---|---|---|---|
| g | 5: Sega Extreme Sports (E, J), Xtreme Sports (U), EOS (E), Sega GT (E) | SF Rush 2049 (E), Rush 2049 (U); Virtual-On (J) goes to C; the exits of Guilty Gear X (it stays D) and Surf Rocket Racers (E, U; they stay E) | Both halves are known on the console (the ordinary pair; the compact loader of family 3 and rule d) [record]. Four of the five are also 2.01 records, which two games have run (E1) [record] |
| h | 2: Kao the Kangaroo (E, U) | Conflict Zone (E, U), Dragonriders (E, U), MoHo (E); WWTBAM's exits (it stays D) | New stage code (the pre-arm at entry 2). A fault there stops the reader at its page before the game, report code 2/0x67 or 2/0x48 [code: `disc_vmu_stage.c` 460, `vmu_native_heap_probe_stage.c` 1178]. All seven are 2.01 records |
| i | 1: MagForce Racing (E) | — | The first count-4 record with no thunk; the stage and worker paths were not run on the host for it |
| Census data words | 1: F1 World Grand Prix V1.011 (J) | Boku Doraemon's proof pass (its record is unchanged) | Low: the same game's V2.002 plays on rule e [record]; the reader is unchanged |
| D3 | 2: Soul Fighter (E, U) | Magic the Gathering (J); Max Steel goes to B | The binding relaxed in the reader. Soul Fighter's exits are family 7, known on the console [record] |
| D4 | 1: F1 Racing Championship (E) | The layout of eight E programs (they stay E) | The game calls the initializer twice with the same buffers. Whether the second call disturbs the bound controller was not read |

### Room

| Part | Needs | Has | Labels |
|---|---|---|---|
| Worker | 6 bytes of read-only data: three shape rows at 2 bytes. The shape check's code (212 bytes) and the window function (38) do not change | 11 bytes of read-only data before its data moves; 4 bytes of variables before the stack [record: [room round 2 spec](cdda-room-round-2-spec.md), E1's map] | [estimate: the shape check compiled alone, table 34 to 42 bytes for four rows] |
| Worker, D3's binding | 0: `kui_vmu_native_layout_bind_checked` is 3,740 bytes either way | — | [estimate] |
| Stage | About 210 to 250 bytes: the pre-arm grows from 176 to 384 bytes once its family is not a constant, and the shape table grows 2 bytes a row. `disc_vmu_stage.c` holds the table already (`disc_vmu_return_stage.inc` checks the shape of any family). `vmu_native_heap_probe_stage.c` does not: there the pre-arm brings it, about 40 bytes [code: the only shape check in that object is the pre-arm's, folded for family 6 today; `outputs/sizes.txt`: the pre-arm compiled alone holds no table today, and the table once generalized] | About 176 KB [record: roadmap] | [estimate] |
| Stage end | Moving it up 1 KiB changes no program's placement | — | [count] |
| K-UI | Not measured | Not constrained | — |

So round 3 does not need room round 2's 4,608 bytes [estimate]. If the
build's map shows the worker's data moving, it waits for room round 2.

### The console round

One round, as round 1 had. Each new disc is admitted by one rule (F1
Racing Championship by D4 on top of D3, which Soul Fighter tests alone),
so a stop names its rule.

Settings: Virtual VMU Off, Background loading New, CD music On, cold CD
boot. The owner checks the Diagnostics page's first line names the
round's K-UI build first (no photo).

| Disc | Rule | Why it is in the round |
|---|---|---|
| KOF Dream Match 1999 (US) | Control | The standing control row (E1 spec, section 7) |
| F1 World Grand Prix V2.002 (J) | Control | Rule e; played 5 December |
| Ms. Pac-Man Maze Madness (US) | Control | A 2.01 record; played 9 December |
| Sega Extreme Sports (E) | g | 2.01 record |
| EOS (E) | g | Its loader before its pair |
| Sega GT (E) | g | With the data-word proof |
| Kao the Kangaroo (E) | h | The pre-arm at entry 2 |
| MagForce Racing (E) | i | Count 4 with no thunk |
| F1 World Grand Prix V1.011 (J) | Census | The disc the README of round 1 did not name |
| Soul Fighter (E) | D3 | The new binding |
| F1 Racing Championship (E) | D4 | Two roots |

Optional: Xtreme Sports (U), Conflict Zone (E), Magic the Gathering (J).
Each launched once, played to where its music should be, the report saved.

What an outcome means:
- Starts and plays: the rule holds for that disc.
- The reader's page before the game, code 2/0x67 or 2/0x48: the pre-arm
  failed (h or i).
- Page 0x100 during play: the game reached an exit the rule found, as
  Kanon did [record]. Try the disc with CD music Off before blaming the
  rule.
- A refusal shown on Diagnostics: the K-UI and reader do not agree on the
  bits.

### Model and effort for each step

| Step | Model and effort | Ultracode |
|---|---|---|
| The owner's decisions below | No model needed | — |
| A design review of this spec, if wanted | The strongest model (Fable) at max. **This uses the owner's Fable usage: ask first** | Off |
| The build (commits 1 to 10) and host checks | Opus, high | Off |
| Packaging and the round's record | Opus, medium | Off |
| Reading the console result | Opus, medium if every disc starts; Opus, max for a stop. Fable only after Opus has read the same fault twice, and only on the owner's word | Off |

### Decisions for the owner

1. Build round 3 with g, h, i, census data words, D3 and D4
   (recommended), or a subset.
2. g without family 8's closure, as family 3 (recommended). With it, g
   admits only the two one-track Rush 2049 discs (SF Rush 2049 E, Rush
   2049 U).
3. j now, for Rush 2049 (E, 9D-0800-50, one CD music track), or later
   with UEFA's root (recommended).

## Questions this study names, not studied

Each could need the strongest model. None was started.
- **A second island vouching for a source** (Virtual-On U): may a proven
  literal island clear a load that reads into another island? The
  data-word proof excludes it now.
- **A data-table proof** (MagForce Racing U): may a halfword inside a
  table of pointers be shown to be data, when no RTS opens it?
- **A layout bound at run time** (WWTBAM, Evil Twin, W): the buffers are
  known only when the game runs, or the start-up is reached by no visible
  route.
- **A register root rule** (UEFA): follow one register loaded from a
  literal at the function's start. Probably Opus work; it was not
  prototyped.

## Not established

- **No reader and no K-UI were built.** The room figures come from
  compiling single functions with the reader's compiler and flags, not
  from linked maps.
- **No console run.** Nothing here says a disc will play.
- **The stage pre-arm for families 19 and 20** was compiled for size only.
  No host test ran it.
- **The stage and worker paths for count 4 with no thunk** (rule i) were
  not run on the host. Only K-UI's record, the reader's replay and encode,
  and the placement were.
- **Computed calls into the restart routines** were not excluded. Only
  encoded references were counted.
- **D4's second initializer call** while the reader is bound was not read.
- **Whether the game ever calls its restart routine** (a soft reset path)
  was not read.
- **The census rule's 0xffff choice** was reasoned from rule e, not
  reviewed.
- **F1 Racing Championship's raw buffers** come from the C/D study's
  record; this study did not print them.
- **The 2.01 games' music** depends on E1, run on two games so far.
- **Programs outside this study's 40** were read only by the gate runs
  over all 426 (the "no other record changes" check). Why the 14 gate-only
  programs stop earlier was not re-read beyond their gate fields. D5
  (DreamOn), D7, D8, D's nine with no driver and B's seven magazine, demo
  and launcher discs were not re-read.
- **The repository's host test suites** were not run: no source changed.
- **Regional copies the owner does not have** were not read.
