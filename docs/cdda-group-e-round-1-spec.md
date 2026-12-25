<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: CD music group E, round 1: Re-Volt (layout rule D9 and three zero-tail rows)

Written 14 December 2026, about 19:30 CST, with the group E study
([cdda-group-e-study.md](cdda-group-e-study.md)) as one step. **Not
built. Not run on a console.** For a build at high effort. The evidence,
with K-UI's prototype as `outputs/round1-proto.diff`, is in
[`evidence/cdda-group-e-study/`](evidence/cdda-group-e-study/README.md).
It follows the form of round 2b's spec
([cdda-f1-later-round-2b-spec.md](cdda-f1-later-round-2b-spec.md)) and
A1's ([cdda-disc-check-a1-spec.md](cdda-disc-check-a1-spec.md)).

Tags: [program] read in the owner's programs (addresses and short facts
only); [code] K-UI `24e67e824a4c`'s source (git archive `24e67e82`) or
the CD music reader's (`75805fbd`); [record]; [console]; [count] a host
count from this step's runs; [estimate]; [inference]; [design] a choice
made here.

## In short

- **The three programs** [program, count]: Re-Volt PAL (T8107D-50, 962),
  J (T-8101M, 963) and US (T-8109N, 964). Driver family 2, the DIRECT32
  allocator (heap family 3), exit family 7, a zero tail of 131,044 bytes,
  the owner stack: Dave Mirra's accepted shape. K-UI refuses all three
  today: "SDK not recognized".
- **Two checks fail, nothing else** [count]: the layout (the root call is
  a shape no pass accepts) and the call (not proved; a plain site, with a
  zero tail).
- **The change** [design], K-UI only, one behaviour, two commits
  delivered together:
  1. **Layout rule D9**: the uniform root as a function's whole entry,
     with R14 and PR pushed between the three literal loads and mode
     zero set before the call. A final pass, after D4.
  2. **Three zero-tail rows**, one per pressing, in K-UI's start rows.
- **No reader change.** The reader replays K-UI's record; for driver
  family 2 it never runs the layout proof [record:
  [cdda-groups-c-d-study.md](cdda-groups-c-d-study.md), "Why a new K-UI
  is enough"]. The word stays `0xFF8003FF`; no new bit.
- **Step 0 on the host** [count], K-UI's launch check over the 426 with
  the reader's actual file:
  - both commits: **READY 195 → 198**, exactly 962, 963, 964; every
    other row equal to A1's check 4;
  - commit 1 alone: READY 195, 0 rows differ;
  - commit 2 alone: READY 195; the three rows differ only by the new
    zero-tail line before the same refusal;
  - the stage over all 198 records at `8CED8188`: replay, release head,
    coherence, placement and the stack rule hold for the three; the
    other 195 records and answers equal A1's check 7.
- **Base:** K-UI `24e67e824a4c` with the CD music reader `75805fbde542`,
  both accepted. Round 1 depends on no unaccepted change: not round 2b,
  not S1 to S4. Rebasing onto round 2b's pair is a medium-effort
  amendment (section 0).
- **The cost**: K-UI code +572 bytes, read-only +201 [count]. K-UI's code
  crosses `8C21E000` (64 bytes left today) under round 3's rule.
- **Console:** Re-Volt ×3 (the pressings at hand); one control, Dave
  Mirra PAL, or none (the owner decides; section 7).
- **Known cost carried:** the zero-tail launch time, as Dave Mirra's,
  until S1 to S4.

## 0. Amendment, 18 December 2026: the build's base

Section 0's amendment, in its form, for the base the owner's line has
today. It sets the base for the build; the sections after the original
section 0 below stand as written, read with these identities.

1. **The identities** [record]:
   - K-UI: current Main `187cea66` (remote head, verified 18 December).
     Its K-UI sources equal `375214250dae`, the tree of the installed
     K-UI `67db511b7a9d` (payload CRC32 `C351A138`;
     [virtual-vmu-browser.md](virtual-vmu-browser.md), `installed` in
     [gui-lines.json](gui-lines.json)). Since `24e67e824a4c` it carries,
     and this round keeps unchanged: S2 (the prefix SHA from the
     whole-file pass, `GUI_ZERO_TAIL_MARKS`), S3 (stored zero-tail
     records, `GUI_ZERO_TAIL_STORE`), the launch-preparation speed-up
     (`GUI_SCAN_INDEX`, `GUI_GMCACHE_LIST`), round 2b's K-UI side
     (`KUI_NATIVE_HEAP_RESTART_DIRECT`), and the menu, SCI2 and Virtual
     VMU work of the other lines.
   - CD music reader: S5 `713ffc33dbcf`
     ([cdda-s5-cached-route-bind-delivery.md](cdda-s5-cached-route-bind-delivery.md)),
     `evidence/cdda-s5-cached-route-bind/retail-native-cdda-713ffc33dbcf.kui`:
     377,044 bytes, SHA-256
     `74aeedcafe33e88598fbf294e4dd2081b4194f4d17e3ae1764236f8f4a15f369`,
     payload 376,980 bytes, CRC32 `E9CBD75C`, word `0xFF8003FF`, lease
     0x47000, stage end `8CED84A8` (not A1's `8CED8188`); source commit
     `713ffc33`. It publishes bit 26 (zero tail), as A1 did.
   - CART lease reader `be05b52800ec`:
     `evidence/cdda-early-sdk-cart-lease/retail-native-cdda-cart-be05b52800ec.kui`,
     367,660 bytes, SHA-256 `7806f089…c397f5` (check 10's title route).
   - Round 2b: its K-UI code is on Main, but S5's word lacks bit 22. So
     K-UI refuses the three DIRECT32 restart programs (1018, 1019, 169)
     with this reader, as S5's record shows (READY 195, not 2b's 198).
     This round's count is S5's plus three, not 2b's plus three (201).
     Nothing in this round reaches 2b's rows or its bit.
2. **The source**: this round's two commits on `187cea66`. Checked
   against its text [code]:
   - The row insertion point is unchanged: after Star Wars Demolition
     (US), inside the first `KUI_NATIVE_ZERO_TAIL` block of
     `start_rows[]`, before the late-route rows.
   - The rule-key lists are now three: the row-image list and the plain
     list (3.4), and S3's stored zero-tail list (`{0, D2, D1, D3, D4}`,
     counts 5 and 3). A Re-Volt record is a zero-tail row record with a
     layout rule, so S3 stores it under its tail key with D9's text. D9
     joins all three lists after D1 and before D3: counts 5 and 3 (the
     first two) and 6 and 4 (S3's), where today 4 and 2, and 5 and 3.
     Without D9 in S3's list a stored Re-Volt record would never be read.
   - `RAW_ALIGNMENT` is still `(unaligned?1u:4u)` (3.2's change applies
     as written).
   - The passes now run through the scan index (`KUI_SCAN_FOR`); D9's
     pass uses it as the other `JSR` passes do (class `KUI_SCAN_JSR`,
     from offset 12).
   - The switch is a `Makefile.dc` knob, `GUI_ENTRY_ROOT ?= 1` (as S2's
     `GUI_ZERO_TAIL_MARKS`), setting `KUI_NATIVE_ENTRY_ROOT` on
     `GUI_LAYOUT_RULE_OBJECTS` and `vmu_native_heap.o`, with a config
     file so those objects rebuild when it changes. `GUI_ENTRY_ROOT=0`
     builds the base's K-UI (check 2).
3. **Step 0's counts** [design: expected], the launch check over the 426
   with S5's actual file, through a harness that runs today's production
   launch check (S2's prefix-SHA path, S3's store, round 2b's code and
   the speed-up switches as `Makefile.dc` sets them; first and repeat
   launch):
   - base: READY 195;
   - commit 1 alone: 0 rows differ from the base;
   - commit 2 alone: only 962, 963 and 964 differ, by the zero-tail line
     before the same refusal;
   - both: READY 198; exactly 962, 963 and 964 UNSUPPORTED → READY; every
     other row equal to the base's.
   The stage, with S5's source at `8CED84A8`: the three new records hold
   (replay, release head, coherence, placement, stack); every other
   record's answer equals the base's. Checks 4 and 5 compare with this
   base's own run, in place of A1's checks 4 and 7.
4. **Room** [count: the base rebuilt by check 1's recipe]: `.text`
   `8C010000` to `8C234E80`; LOAD segments `8C010000` [.text],
   `8C236000` [.init .fini .rodata .eh_frame], `8C3E18A8` [.ctors .dtors
   .data .got .bss]. Code room below `8C236000`: 4,480 bytes. This
   round's +572 (3.8) fits without a crossing; if it crosses, round 3's
   crossing rule applies (one 8 KiB step, sections and order kept), and
   3.8's stop rule (code +1 KiB, read-only +512 bytes) stands.
5. **The control** (section 7): Dave Mirra PAL stays the zero-tail
   control. Round 2b does not change Dave Mirra's path (its rows are
   1018, 1019 and 169), and S5's record ran it.
6. **Main and the GUI lines**: remote Main's head is `187cea66`, the
   branch's base; no merge. `python3 tools/check_gui_lines.py` passes on
   it.
- The ZIP's name (section 6) carries S5's build in place of
  `75805fbde542`, and its CONTROL pair is the installed K-UI
  `67db511b7a9d`.

## 0. The base, and the amendment that rebases this spec

- **What this step measured against** [record]:
  - K-UI `24e67e824a4c`: boot.kui and runtime.kui identical, 3,897,980
    bytes, SHA-256
    `ffe0156e23ed46071faa026ac479e44abe54872b6e3db1e8329437703f19b18c`,
    payload 3,897,916 bytes, CRC32 `AE031F93`
    [record: [cdda-f1-later-round-3-delivery.md](cdda-f1-later-round-3-delivery.md)].
  - The CD music reader `75805fbde542` (fix A1): 376,232 bytes, SHA-256
    `b284a4a39e9e2c6f3b46c17cdb4f6b5815bf21f8cbc3e691d3838bbd361443dd`,
    payload 376,168 bytes, CRC32 `F3DC12C1`, word `0xFF8003FF`, lease
    0x47000, stage end `8CED8188`; source commit `75805fbd`
    [record: [cdda-disc-check-a1-delivery.md](cdda-disc-check-a1-delivery.md)].
  - Accepted 15 December for Dave Mirra ×2, with Suzuki ×2 and F1 Racing
    Championship [record: [accepted-progress.md](accepted-progress.md)].
- **The build's base** [design]: the same pair. K-UI is
  `24e67e824a4c`'s source plus this round's two commits. The reader is
  not rebuilt.
- **Round 2b** (DIRECT32 heap restarts) is being built on the same base.
  It changes K-UI (rows, a bit, the word `0xFFC003FF`) and the reader.
  This round does not depend on it.
- **The amendment, if 2b is accepted first** (medium effort; a new
  section 0 in this form, before commit 1):
  1. **The identities**: 2b's K-UI and reader (bytes, SHA-256, payload
     CRC32, word, lease, stage end) from its delivery record.
  2. **The source**: this round's commits on 2b's K-UI commit. The
     row insertion point and the rule arrays (3.4) are checked against
     2b's text.
  3. **Step 0's counts**: 2b's READY count plus exactly three (962, 963,
     964). With 2b's expected 198, that is 201. Every other row equals
     2b's check 4; the stage at 2b's stage end gives the 2b records'
     answers unchanged.
  4. **Room**: 2b crosses `8C21E000` first. This round must fit in the
     same 8 KiB step (3.8); it must not need a second.
  5. **The control** (section 7): Dave Mirra PAL stays the zero-tail
     control; if 2b changes Dave Mirra's path, the amendment says so.
  6. **Main and the GUI lines**: verify remote Main's head and merge it
     if it moved; `python3 tools/check_gui_lines.py`.
- If the owner picks another base, the same amendment applies.

## 1. Baseline and scope

- **In:** 962, 963, 964. K-UI's layout proof, start rows, repeat key and
  launch check's log line.
- **Not in:** the reader; every other program (step 0 shows them
  unchanged); the other 11 of group E (the study, section 5); S1 to S4.
- **Also reached, no change in answer** [count]: the Re-Volt demo disc
  (961, 6100003-50, 1 to 3 tracks). D9 finds its layout, but it has no
  row, so K-UI still refuses it with the same line.
- **Today** [count: A1's check 4, reproduced here]: READY 195,
  UNSUPPORTED 171, POOL_OVERLAP 42, POOL_SMALL 15, POOL_STAGE 2,
  READER_TOO_OLD 1.

## 2. The behaviour change

| Who | Today (`24e67e824a4c`, `75805fbde542`) | With round 1 |
|---|---|---|
| Re-Volt PAL, J, US | "SDK not recognized"; Background New refused | READY: a record with layout rule D9, the zero-tail row, exit family 7 through the data-word proof key; the log shows "reviewed zero tail", "data-word proof", "layout rule D9" |
| Re-Volt demo (961) | refused | refused, the same line |
| Every other program | as A1's check 4 | the same row, record and stage answer |
| The reader | `75805fbde542` | unchanged, not rebuilt |

## 3. The rules

### 3.1 The programs [program, count]

| | 962 PAL | 963 J | 964 US |
|---|---|---|---|
| File, bytes | 2,940,068 | 2,940,484 | 2,937,156 |
| `1ST_READ.BIN` CRC-32 | `73EB47AF` | `778C5BF7` | `070F7850` |
| Prefix (row bytes) | 2,809,024 | 2,809,440 | 2,806,112 |
| Zero tail | 131,044 | 131,044 | 131,044 |
| Slot (one; one load) | `8C0786AC` | `8C0786AC` | `8C07860C` |
| Load, call | `8C078678`, `8C078680` | `8C078678`, `8C078680` | `8C0785D8`, `8C0785E0` |
| Pool | `8C2BDCC0` + `D42340` | `8C2BDE60` + `D421A0` | `8C2BD160` + `D42EA0` |
| Pool end | `8D000000` | `8D000000` | `8D000000` |
| sp at the call (model) | `8C00F3BC` | `8C00F3BC` | `8C00F3BC` |
| Exits | family 7, data-word proof | family 7, first pass | family 7, first pass |

Each pool begins inside the file, at the prefix's end, so the zero-tail
form applies: K-UI loads only the prefix and checks the tail's zeros.
The start-up model's call is reached with the interrupt table set before
it (route 1), so no late route is needed [record: F-1 study's start
order].

### 3.2 K-UI: layout rule D9 (commit 1)

The uniform root's reviewed continuations end in three literal loads
(target, RX, TX) and the call, with mode zero in the delay slot. They
follow a prior call or the full R14..R8/PR entry prologue
[code: `uniform_root_registers`, `vmu_native_layout.c:422`]. Re-Volt's
root is a whole function entry of seven instructions, then the delay
slot (offsets from the call):

| Offset | Instruction | Writes |
|---|---|---|
| −12 | `MOV.L R14,@-R15` (`2FE6`) | R15, the stack |
| −10 | `MOV.L @(d,PC),R5`: RX | R5 |
| −8 | `MOV.L @(d,PC),Rt`: the upper wrapper | Rt |
| −6 | `STS.L PR,@-R15` (`4F22`) | R15, the stack |
| −4 | `MOV.L @(d,PC),R6`: TX | R6 |
| −2 | `MOV #0,R4` (`E400`) | R4 |
| 0 | `JSR @Rt` | PR |
| +2 | `MOV R15,R14` (`6EF3`), the delay slot | R14 |

**The rule** [design]: `uniform_entry_root(p,n,base,call,upper,...)`
holds when:
1. the call is `JSR @Rt` with t in 0 to 3 (the reviewed target
   allocations: today's 0, 2, 3 and R1's);
2. the words at −12, −6, −2 and +2 are exactly `2FE6`, `4F22`, `E400`,
   `6EF3`;
3. −10 loads R5 and −4 loads R6 from literals in the image, and −8 loads
   Rt with the proved upper wrapper (`target`);
4. the function at −12 is named by exactly one image word and loaded by
   exactly one immediate `JSR`/no-op caller (`called_once`, as the tail
   and leaf roots);
5. RX and TX pass the same `ram()` checks with 4-byte alignment as every
   aligned pass.
The slots are `((base+call−6)&~3)+4·d(−10)` and `((base+call)&~3)+4·d(−4)`,
as `literal()` computes them.

**The pass** [design]: in `uniform_from_bound`, after the D2 store pass,
`if(!found && unaligned==KUI_VMU_NATIVE_LAYOUT_RULE_D9)`, a scan from
offset 12 that counts roots exactly as the other passes (two roots
refuse). `RAW_ALIGNMENT` becomes 1 only for D3 and D4 (today it is 1 for
any non-zero selector; D9 must stay aligned). In `layout_from_bound`,
after D4: `if((rules&KUI_VMU_NATIVE_LAYOUT_RULES_D12) && !variable_found
&& !uniform_found && uniform_from_bound(...,KUI_VMU_NATIVE_LAYOUT_RULE_D9))
applied=KUI_VMU_NATIVE_LAYOUT_RULE_D9`. Last, so every program with an
earlier proof keeps it. Under the D12 bit, so for every reader the rules
run for: it needs no reader binding.

`KUI_VMU_NATIVE_LAYOUT_RULE_D9` is `5u` in `vmu_native_layout.h`.

**Why it is sound** [code, inference]:
- SH-4 samples `JSR`'s target before the delay slot; the delay slot
  writes R14 only. R14 is neither an argument nor the target.
- The two pushes write R15 and memory below the stack. The uniform form
  passes its arguments in R4 (mode), R5 (RX) and R6 (TX) only; the upper
  wrapper's witnessed body reads its own frame, below the eight
  registers it pushes, not its caller's [code: the `upper` witness in
  `uniform_from_bound`; inference]. So the pushes cannot supply or change
  an argument. The existing entry continuation already accepts a root
  after pushes (R14 to R8 and PR) for the same reason.
- Straight-line: no branch lies in the window. A function entry has no
  earlier instruction that could be skipped, and `called_once` leaves
  one caller, which enters at −12.
- What it does not prove: anything after the call. No pass does.

### 3.3 K-UI: the three zero-tail rows (commit 2)

In `start_rows[]` (`vmu_native_heap.c`), after Star Wars Demolition (US),
inside the `KUI_NATIVE_ZERO_TAIL` block and under the new switch (3.5):
three rows {prefix bytes, prefix SHA-256, load, call, begin, pool bytes,
whole}. The values are in `outputs/rows14.jsonl` and, as C, in
`outputs/round1-proto.diff` [count]:

| | bytes | SHA-256 of the prefix | load | call | begin | pool bytes | whole |
|---|---|---|---|---|---|---|---|
| 962 | 2,809,024 | `353d70be…5e679` | `8C078678` | `8C078680` | `8C2BDCC0` | `00D42340` | 2,940,068 |
| 963 | 2,809,440 | `f64ae148…c9e94` | `8C078678` | `8C078680` | `8C2BDE60` | `00D421A0` | 2,940,484 |
| 964 | 2,806,112 | `cd3cee4b…d6a21` | `8C0785D8` | `8C0785E0` | `8C2BD160` | `00D42EA0` | 2,937,156 |

Full digests: `353d70be96a54bac7d27de0e8cf4a3249604f8b9608754999ede5be89584e679`,
`f64ae148d8ed2d507d5ced9fced7b4017f40da924d2d57c309d8af4fc7fc9e94`,
`cd3cee4b22383c218dffad0afdabdb03a8f46403ff4f62ce01a453964b0d6a21`.

Each row passes the eight lines of `start_row_call` as they are
(DIRECT32; the ordinary proof finds no call; the plain form, the call 8
bytes after the load; `MOV.L @(d,PC),R1` and `JSR @R1`; one slot, one
load; a 32-aligned pool in main RAM) and `start_row_extent` (the prefix
ends where the pool begins; the tail is zeros; the prefix digest
matches) [count: step 0]. No row line changes.

### 3.4 The repeat key and the log (commit 1)

- `games_native_repeat.inc`: D9's own key text `"layout rule D9 1"`,
  after the proof's text, as D2 to D4 have theirs.
- `games_native_cache.inc`: D9 joins both rule-key lists (the row-image
  list and the plain list), read after D1 and before D3, for every reader
  (counts 3 and 5 where today 2 and 4).
- The log line reads "Native reader: layout rule D9".
- Records whose layout came from a rule are not saved to the card file
  (unchanged: `!layout_rule`).

### 3.5 The switch

- **`KUI_NATIVE_ENTRY_ROOT`**, K-UI only. Set in `Makefile.dc` for
  `GUI_LAYOUT_RULE_OBJECTS` and for K-UI's
  `build/dc/src/core/vmu_native_heap.o`. Never in a reader recipe.
- It guards: the D9 define's use, `uniform_entry_root`, its pass and
  `layout_from_bound`'s call, the `RAW_ALIGNMENT` change, the key text,
  the list entries (with the old counts when off) and the log text; and
  the three rows (`KUI_NATIVE_ZERO_TAIL && KUI_NATIVE_ENTRY_ROOT`).
- Off, every preprocessed unit equals the base's (check 2).
- No reader bit and no withdraw value: the rows already need the
  reader's bit 26 (zero tail, `KUI_NATIVE_ZERO_TAIL_ALLOWED`); without
  it, K-UI refuses the three as before.

### 3.6 The reader

Not changed. With `75805fbde542`:
- the stage replays the record (driver family 2: no layout proof), checks
  the zero tail (bit 26's code), places the lease below the pool, and
  binds family 7's exits with A1's rule (no disc-check entry, no early
  head) [code, count: step 0's stage check];
- whether Re-Volt names its BIOS disc check, as Dave Mirra does, was not
  read here. With A1's reader it does not matter: A1 hooks no such entry
  for any program [record]. Check 7 reads it for the record.

### 3.7 What stays the same

Every other program's row, record and stage answer [count]; the reader's
bytes; the word; the lease; the card file's rules; every other module.

### 3.8 Room

[count: `outputs/kui-objects.txt`, the three objects built by
`Makefile.dc` with the Dreamcast toolchain in both trees; sums of
`.text*`, `.rodata*`, `.data*`]

| Object | Code | Read-only |
|---|---|---|
| `vmu_native_layout.o` | 25,280 → 25,828 (+548) | 4,096 (0) |
| `vmu_native_heap.o` | 26,416 (0) | 3,202 → 3,370 (+168: three rows of 56) |
| `games_retail.o` | 89,260 → 89,284 (+24) | 30,779 → 30,812 (+33) |
| **K-UI** | **+572** | **+201** |

K-UI's `.text` ends at `8C21DFC0`, 64 bytes below `8C21E000` [record:
round 3's check 9]. **It crosses**, under round 3's section 0 rule:
- the second segment starts at `8C220000`, one 8 KiB step;
- the three LOAD segments keep their sections and order;
- `runtime.kui` grows by 8,192 bytes plus the read-only growth;
- the payload stays under 4 MiB and the memory under 8 MiB.
Anything else is a stop. If round 2b lands first it crosses first; this
round must then fit in the same step (2b +1,430 and this +572 are under
8 KiB [count, estimate]).

**Stop rule** over the base: K-UI code +1 KiB, read-only +512 bytes.

## 4. Commits

One behaviour change, in two source commits delivered only together,
then a record:
1. **Layout rule D9** (3.2, 3.4, 3.5): the define, the root check, its
   pass, the key text, the list entries, the log, the switch; host tests
   in `tests/test_vmu_native_layout_rules.c` (an authored image with the
   entry root, found under D9 only and only with the D12 bit; refused
   when: the delay slot writes R4, R5, R6 or Rt; a third push sits in the
   window; the target register is R4 or above; the function has a second
   caller or a second naming word; two such roots; an unaligned buffer)
   and `tests/test_games_native_cache.c` (D9's key is written and read;
   a K-UI without the switch reads none). With commit 1 alone, no
   program's answer changes (step 0: 0 rows differ).
2. **The three rows** (3.3), under `KUI_NATIVE_ZERO_TAIL &&
   KUI_NATIVE_ENTRY_ROOT`; host test: each row's eight lines and extent
   on an authored image of the same shape.
3. **The record** (no source): evidence folder, delivery document.

## 5. Checks for the build

These and no more. The originals are read in place.

**Step 0** (done here, on `24e67e824a4c`'s archive with the prototype;
run again on the build's tree before packaging) [count]:

| Run | K-UI | READY | Rows differing from A1's check 4 | File |
|---|---|---|---|---|
| A1's check 4, reproduced | `24e67e824a4c` | 195 | 0 | `outputs/check4-compare.txt` |
| Commit 1 alone | prototype, rule only | 195 | 0 | `outputs/step0-compare-rule.txt` |
| Commit 2 alone | prototype, rows only | 195 | 3: 962, 963, 964 gain the zero-tail line, then the same refusal | `outputs/step0-compare-rows.txt` |
| **Both** | prototype | **198** | **3: 962, 963, 964 UNSUPPORTED → READY** | `outputs/step0-compare-both.txt` |

The three records (digests of the 1,024-byte record):
`bf8611b16d5873dbca124ca1339251325cb12028a613d1e06cb1aaddba6b2114` (962),
`76b2b84794e24fdf8a0ccd74ced7ef8e61418a88d7acad29f856c9bc0dbde57d` (963),
`02b4ee32f3f371a6f9e8fe8c3e46439f08ab293da593a908fc9a733a6dc70f31` (964).

The stage (round 1b step 0's `stage_f2b.sh`, A1's check 6 switches, the
reader's source `75805fbd`, stage end `8CED8188`, the model's stack for
the named programs): 198 records; replay, release head, coherence and
placement true for all 198; the three with `stack_today` true. The 195
records shared with A1's check 7 give the same record and the same
answers; 0 differ [count: `outputs/step0-stage-compare.txt`].

The gate harness on the prototype: only 961 to 964 change; 961 gains a
layout (rule 5) and stays without a call [count].

**Checks:**
1. **The base.** `24e67e824a4c`'s K-UI rebuilt from the merged head by
   its recipe gives its recorded bytes. The reader file is
   `75805fbde542`'s (SHA-256 `b284a4a3…361443dd`).
2. **Switch off** (the deciding check). With `KUI_NATIVE_ENTRY_ROOT`
   unset, `vmu_native_layout.c`, `vmu_native_heap.c`,
   `vmu_native_resolution_cache.c` and `games_retail.c` (with its
   `.inc` files) preprocess equal to the base's (whitespace aside); and
   every reader recipe's preprocessed units are unchanged (the switch is
   never set there).
3. **Host cases:** section 4's, by commit; `make test-shared-game-launch`
   as before.
4. **The launch check over the 426** (A1's `check4.sh` form, the build's
   tree): exactly the step 0 table's "Both" row, the three records equal
   to the prototype's digests above, every other row equal.
5. **The stage** at `8CED8188` (as step 0): the same 198 answers.
6. **Other modules** keep their bytes (round 3's `check5.sh`): the
   installed dual, the Test 84 dual, the physical root, the Windows CE
   recipes, the CART lease reader, and the CD music reader.
7. **The disc check, for the record.** A1's `reach.sh` on the build's
   route: whether 962 to 964 name their BIOS disc check. Either answer is
   recorded; neither stops the round (3.6).
8. **Room** within 3.8's stop rule, the crossing recorded (new segment
   addresses, room left).
9. **VGA**: `make test-game-vga`; the packaged K-UI's handoff unchanged.
10. **K-UI's admission** of the reader's actual bytes on the CD music
    route and of the CART title route passes as before.

One independent read of the two source commits.

## 6. Delivery

A manual-copy ZIP, named in America/Chicago time with both builds:
`KUI-CD-Music-groupE1-<DDMMMYYYY>-<HHMM>-CST-<K-UI build>-75805fbde542.zip`.
It holds:
- `KUI/boot.kui` and `KUI/runtime.kui`: the new K-UI, identical;
- `KUI/apps/games/retail-native-cdda.kui`: `75805fbde542`, retained,
  exact bytes (so the pair is complete; copying it over the same file
  changes nothing);
- `KUI/SURVEY/STREAM.TXT`: blank (100 slots, a new ID);
- `CONTROL/KUI/boot.kui` and `CONTROL/KUI/runtime.kui`: `24e67e824a4c`,
  to go back;
- `README.txt`, `INVENTORY.json` (changed: the two K-UI files;
  retained: the reader), `SHA256SUMS.txt`.

Not in it: KUPs, banks, selection records, settings, cards, saves,
games, other modules. The README's first step: confirm that the
Diagnostics page's first line names the new K-UI build (no photo).
Before packaging: `runtime_package verify`, `--verify-gui` of the K-UI
against the staged software, and `python3 tools/check_gui_lines.py`
(merge any line it names first). Record the K-UI as `installed` in
`docs/gui-lines.json`.

## 7. The console round

Background loading New (X), CD music On, Virtual VMU Off; a cold CD boot
from the copied root before each disc (not Restart K-UI). End each run
with the report gesture, as in earlier rounds. Bring back
`KUI/SURVEY/STREAM.TXT`.

| Run | Disc | `1ST_READ.BIN` CRC-32 | Before | Look for |
|---|---|---|---|---|
| 1 | Re-Volt (PAL, T8107D-50) | `73EB47AF` | K-UI refused it | No refusal message; the game starts, the pad works; a race to its end with music; back to the menus and a second race |
| 2 | Re-Volt (US, T-8109N), if at hand | `070F7850` | Refused | The same |
| 3 | Re-Volt (J, T-8101M), if at hand | `778C5BF7` | Refused | The same |
| C1 (if the owner keeps it) | Dave Mirra Freestyle BMX (PAL, T8120D 50) | `94735121` | Played, 92.1 s, none dry (A1) | As on A1's round |

- **The discs.** Run the ones at hand; a disc not at hand is not run,
  and the record says so.
- **Why C1, and why it may be dropped:** the new K-UI's code changes
  reach only the layout proof's last pass, the rule-key lists and the
  rows; step 0 shows every other program's route, record and stage
  answer unchanged, which AGENTS.md accepts without a control. Dave
  Mirra PAL is the accepted program of the same record kind (a zero-tail
  row, DIRECT32, exit family 7, this reader), and the rule-key list it
  is read through changes. Kept, it also gives a same-session zero-tail
  launch time beside Re-Volt's. The owner decides (the study's decision
  2).
- **Not run:** the other CD music games (host checks cover them).
- **Record per run:** music taken and rings run dry
  (`tools/toy_cdda_report.py`), any page with its fields, the K-UI build
  the owner's Diagnostics check names, the reader's path, build and
  payload CRC, and the two times: K-UI to the bootstrap, and the
  bootstrap to the game, first launch.

| Result | Meaning |
|---|---|
| The three play with music; C1 as before | Accept round 1 for Re-Volt |
| K-UI still refuses Re-Volt | The wrong K-UI ran, or the reader lacks bit 26: check the Diagnostics line and the reader's CRC |
| A page at the start (exit or stage) | Read the page's fields before any change; compare with Dave Mirra's 14 December page (A1's diagnosis) |
| Re-Volt starts, then hangs in play with no page | The lease beside the pool: read [lease-starves-pool.md](lease-starves-pool.md) first |
| C1 fails and Re-Volt plays | A fault in the shared key list or the build; revert to the base and compare |

**The decision it answers:** can a layout found by a K-UI-only entry-root
rule, with a DIRECT32 zero-tail row, take Re-Volt to play with CD music
on `75805fbde542`?

## 8. The estimate

One build at high effort; one console round; 0 or 1 fix round
[estimate]. Three soundtrack discs if it plays.

## 9. Model and effort

| Step | Effort | Ultracode |
|---|---|---|
| The build from this spec (both commits, the checks, the ZIP) | high | off |
| The independent read | high | off |
| Section 0's amendment, if rebased onto 2b | medium | off |
| Recording the console result | medium | off |
| A console stop whose page names the failing check | high | off |
| A stop whose cause the page does not show | max | off |

No step is judged to need the strongest model.

## 10. Not established

- Any console behaviour.
- Re-Volt's play past its first heap start, its saves and its own exit.
- Re-Volt's heap use beside the lease in play (its pool is 13.9 MB; the
  lease 290,816 bytes) [count].
- Whether Re-Volt names its BIOS disc check (check 7).
- The zero-tail launch time on Re-Volt (expected about Dave Mirra's
  [inference]; S1 to S4 not built). S2's planned form assumes prefixes
  of whole SHA-256 blocks; 963's and 964's are not (the study, 3).
- A crossed K-UI on the console (round 3's room study).

## 11. Working names

| Name | Meaning |
|---|---|
| D9 | layout rule 9: the uniform root as a function's whole entry |
| `uniform_entry_root` | its root check |
| `KUI_VMU_NATIVE_LAYOUT_RULE_D9` | its rule number, 5 |
| `KUI_NATIVE_ENTRY_ROOT` | the K-UI switch for D9 and the three rows |
| `"layout rule D9 1"` | its repeat-key text |

## 12. Later

Round 2 (Marionette Handler 2: D1 with R0, the wrapper form on TAIL32)
and the studies are in the group E study's section 5.
