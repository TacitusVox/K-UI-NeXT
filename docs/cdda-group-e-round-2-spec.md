<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: CD music group E, round 2: Marionette Handler 2 (no build needed)

Written 19 December 2026 for round 2 of the group E study
([cdda-group-e-study.md](cdda-group-e-study.md), section 5). Docs and host
reading only. **Nothing was built and nothing was packaged.** The outputs
are in [`evidence/cdda-group-e-round-2/`](evidence/cdda-group-e-round-2/outputs/).

Tags: [code] this tree's source at `0d51bfe1`; [count] a host count
(step 0 outputs, re-read here); [record] an earlier document; [console]
the owner's runs; [inference]; [estimate].

## In short

- **Round 2 is already done.** Marionette Handler 2 (J, T2204M, id 715)
  is READY on today's baseline and has played with CD music on the
  console twice [count, console].
  - It came in with ChatGPT's A+B revision 3, ported as is on 18 December
    (`7c7b3055`, [cdda-ab-r3-port.md](cdda-ab-r3-port.md)). Makefile.dc
    names it "Round E2" (`GUI_MH2`) [code].
  - 18 December: played on trial reader A `1523735084fd`, 0 underruns
    [console].
  - 19 December: played on the merged standard reader `78b9fec622e6`,
    184,373 CD blocks, 0 underruns, BOOTCRC `0C19FAEA`. Accepted
    ([cdda-r3-merge-spec.md](cdda-r3-merge-spec.md), section 9) [console].
- **The study's plan was right in kind** [code]: layout rule D11 (D1's
  variable root with R0 as count and target) and a wrapper on TAIL32.
  R3 did both, each bound to this one image.
- **Two differences from the study's guess** [code]:
  - The wrapper is not pd 1.07 round 4's form. It is a three-instruction
    tail-jump thunk, proved inside MH2's start row only.
  - It is not K-UI only. The standard reader carries MH2's port-split
    row (`KUI_NATIVE_R3_ROWS`), already in `78b9fec622e6`.
- **Step 0** [count]: no prototype, since there is no change to make.
  The earlier runs give READY 198 → 200 across R3. 715 is one of the
  two that became READY, with "layout rule D11" in its log. Only splash
  music files changed since, so today's answer is the same [code].
- **No build, no ZIP, no console round.** Nothing for the other specs to
  rebase onto.

## 0. Baseline identities [record]

| Part | Identity | Where |
|---|---|---|
| Branch head | `0d51bfe1` | this tree |
| K-UI, installed and accepted | `080868ab4032` (source `080868ab`) | [gui-lines.json](gui-lines.json) |
| CD music reader | `78b9fec622e6`: 380,096 bytes, payload CRC32 `cba66e0a`, word `0xFFA407FF` | `KUI/apps/games/retail-native-cdda.kui`; recipe: the E1b line plus `TOY_EXIT_J=1 TOY_R3_ROWS=1` |
| Expendable reader | `1ad3ccc4bb61` | `KUI/apps/games/retail-native-cdda-exp.kui` |
| CART reader | `be05b52800ec` | unchanged |

- `7c7b3055` (R3's K-UI, which holds D11 and MH2's row) is an ancestor of
  `080868ab` [code: `outputs/source-since-merge.txt`].
- Since the R3 merge's K-UI (`a95d2975`), only `src/apps/music.c` and
  `src/dreamcast/main.c` changed under `src`, `include`, the Makefiles
  and `config` [code: same file]. Neither is in the launch check.

## 1. The reading: what admits 715 today [code]

Read from the source, not from the game. The checks below compare exact
words in the image; step 0's READY on the real program shows they hold
[count].

### 1.1 Layout rule D11 (`vmu_native_layout.c`, `variable_from_bound`)

`KUI_VMU_NATIVE_LAYOUT_RULE_D11` is `6u`. The pass runs last in
`layout_from_bound`, after D9 and R14, under the D12 bit, and only when
the image is MH2's (`kui_vmu_native_heap_mh2_image`: its start row's
size and SHA-256). The root, by offset from the call:

| Offset | Word | Meaning |
|---|---|---|
| −18 | literal load into R0 | a prior call's target, `8C15C13E` |
| −16, −14 | `400B`, `0009` | `JSR @R0`, no-op slot |
| −12 | `E00C` | `MOV #12,R0`: the count |
| −10 | `2F06` | `MOV.L R0,@-R15`: the count pushed |
| −8, −6, −4 | literal loads into R7, R6, R5 | TX, inputs, indices |
| −2 | literal load into R0 | the upper wrapper |
| 0, +2 | `400B`, `E400` | `JSR @R0`, `MOV #0,R4` in the slot |
| +4 | `7F04` | `ADD #4,R15`: the pushed count retired |

One root only. The count is fixed at 12, so the record stays inside the
variable form's 12 inputs. This is the study's D11 [record: study 4.1].

### 1.2 The start row and the wrapper (`vmu_native_heap.c`, `start_row_call`)

MH2's row is `start_rows[0]`: 1,650,382 bytes, its SHA-256, load
`8C049610`, call `8C049612`, pool `8C3C9FC0` + `C36040` (ends at
`8D000000`), no zero tail. For this row only, before the usual lines 5
to 8:
- the heap is TAIL32, its slot `8C08946C`, holding the initializer
  `8C15CE5C`;
- the outer call's target is a thunk at `8C089464`: `MOV.L @(1,PC),R0`,
  `JMP @R0`, `NOP` (`D001 402B 0009`), whose literal is that slot;
- the outer load is `D02C` and the JSR's delay slot is `3548`
  (`SUB R4,R5`, which finishes R5);
- `call_expression` gives exactly the row's pool;
- the thunk's slot is read by nothing else (`row_slot_exclusive`).
The proof then goes on with the inner slot. Only the inner slot is
hooked.

This differs from pd 1.07 round 4's wrapper form, which is a general
pass in `call_discover` for syMalloc 1.01 (Godzilla's 27-instruction
wrapper) [record]. MH2's is one exact shape inside one row, as the study
expected each new wrapper to be [record: study 4.2].

### 1.3 Other gates [code]

- K-UI refuses MH2's image unless the launch is dual, rows are allowed,
  the proof stands, the layout is D11 and the reader publishes the FORM3
  bit (`games_native_cache.inc`). `78b9fec622e6` publishes it.
- D11 has its own repeat key, `"layout rule D11 1"`.
- The reader's port-split catalog has MH2's row (`T2204M`, `V1.004`,
  `J`, 1,650,382, `0x0C19FAEA`) under `KUI_NATIVE_DIRECT_TAIL ||
  KUI_NATIVE_R3_ROWS`. The standard recipe sets `TOY_R3_ROWS=1`.

### 1.4 Settled

The accepted pieces cover it. D11 and the thunk row are now accepted
machinery themselves, on the console's word [console]. Nothing here has
no precedent. Nothing goes to the owner for a max-effort step.

## 2. The change, by commit

None. The commits that made the change are already in:

| Commit | What | Side |
|---|---|---|
| `7c7b3055` | R3's K-UI work, ported as is: D11, MH2's row, the thunk proof, the key, the gate | K-UI |
| `45d8fcdb` | MH2's port-split row kept out of the E1b reader | reader source |
| `78b9fec6` | the merged reader switches (`TOY_R3_ROWS` carries the row) | reader |
| `d2f05a9b` | K-UI routes MH2 to the standard reader | K-UI |

## 3. Step 0 [count]

No new run. With no change, a prototype would equal the baseline. The
earlier runs, compared with `compare.py` (first and repeat launch:
result, record digest, log lines):

| Run | K-UI | Reader | READY | 715 |
|---|---|---|---|---|
| Round 1b port | `fc488c22a2ff` | `d485bb93f67b` | 198 | UNSUPPORTED: "SDK not recognized" |
| R3 port, `std` | `85eb1c0e71b1` | standard | 200 | READY |
| R3 merge | `a95d29752500` | `78b9fec622e6` | 200 | READY: "reviewed start-up pool", "layout rule D11" |

- 1b port → R3 merge: 3 rows differ. 715 and MagForce US (698) become
  READY. Viva Rock Vegas PAL (457) becomes READER_TOO_OLD (on hold, no
  bit 20). Every other row, record and log is equal.
- 715's record digest: `f3a36cb8…24dd4`; the same on the repeat launch,
  from the card file.
- Today's K-UI `080868ab4032` changes no launch-check source since
  `a95d2975` [code], so its step 0 is the merge's [inference].

Files: `outputs/step0-compare.txt`, `outputs/row-715.txt`,
`outputs/source-since-merge.txt`.

## 4. Host checks for a build

None: there is no build. Not run here: `make test-game-vga`,
`check_gui_lines.py`, any K-UI or reader build. The merge ran its own
(its section 8).

## 5. Console test

None needed. MH2 J played with music on the accepted pair's reader on
19 December [console]. No control. Every other program's route is
unchanged by this step, since nothing changes.

## 6. For the other specs being written now

- The exit study and the track map rebase onto nothing from round 2.
  Today's baseline already has D11 and MH2's row.
- A new layout pass must go before or after D11 with care: D11 runs
  last, only for MH2's image. Step 0 of any later round shows 715 still
  READY with "layout rule D11" [inference].
- 4 Wheel Thunder ×2 also call through a wrapper (study 3). Whether
  theirs is the same thunk shape was not read.
  *Corrected 25 December 2026:* it is the form accepted for Marionette
  Handler 2, with one jump more ([study](cdda-4-wheel-thunder-study.md)).

## 7. Not established

- No independent read of R3's E2 code on this branch. The R3 port and
  merge both left it out [record].
- MH2's play past what the owner ran, its saves and its own exit.
- MH2's heap beside the lease in long play. Its pool is 12.8 MB
  (`C36040`) [count].
- MH2 with Virtual VMU On, or other reader options.
- The study's and the roadmap's tables still list round 2 as to do. They
  were not edited here.

## 8. Model and effort, per step

Under the owner's 14 December calibration (AGENTS.md):

| Step | Effort | Ultracode |
|---|---|---|
| This reading and record | high (as asked); it found no build | off |
| Marking round 2 done in the study and roadmap tables | low | off |
| An independent read of R3's E2 code, only if the owner wants one | high | off |

No step needs max or the strongest model. Nothing waits on the owner's
go-ahead.

## 9. Decisions for the owner

1. Close group E round 2 as done by R3 (MH2 J accepted 19 December).
2. Whether to have one independent read of R3's E2 code (high), since
   neither the port nor the merge had one. It would not change the
   console result.
