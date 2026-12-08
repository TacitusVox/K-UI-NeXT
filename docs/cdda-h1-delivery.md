<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Round H1: delivery (CD music reader only)

Status: **delivered 8 December 2026, 11:30 CST. Run on the console the
same day: both games play with no page. Heisei's music is choppy, and Spec
Ops' music is cut by AUDIO64's own command history
([result](cdda-h1-result.md)).**
Spec: [cdda-d1-spec-s-h1.md, section 3](cdda-d1-spec-s-h1.md#3-fix-h1-round-h1-after-ss-console-result),
with the updates in [cdda-h2-spec.md, section 1](cdda-h2-spec.md#1-h1-readiness).
Evidence: `docs/evidence/cdda-h1/`.

The owner, 8 December 2026: "Build H1 round after dropping driver restarts".

Baseline:
- K-UI `945f4e0a836c`, installed and not changed.
- CD music reader `5aeb3aa09710`, fix 5b ([record](cdda-speed-devils-5b-delivery.md)).
  Speed Devils with CD music On is shelved ([shelved.md](shelved.md)).
  For every other game, 5b's reader and S's behave the same.

## What changed

- **`402fe7df` (code): the DRIVER RESTARTS row is gone.** This was the
  owner's room choice, option (b) in
  [H2 spec 1](cdda-h2-spec.md#1-h1-readiness). The report no longer draws
  it. The count stays, because the models read it. S's refusal witness
  stays.
- **`c542d3ee` (code): H1.** It is under the switch `TOY_HEAP_ROUTINE=1`,
  which adds `-DKUI_NATIVE_HEAP_RESTART_ROUTINE=1` to the stage and the
  worker and requires `TOY_HEAP_RESTART=1`. It is in this build's recipe
  only.
  - **The rows** (`include/kui/native_heap_restart.h`):
    - one row each for Heisei Mahjong J (T2202M) and Spec Ops US (T41704N);
    - each row holds the size and SHA-256, the startup slot, the slot, the
      routine, the cell, and two callers (load and return);
    - Spec Ops' two callers are the same caller;
    - the table also holds the routine's 26 halfwords.
  - **The proof** (`native_restart_bind`, `src/loader/native_heap_restart_stage.inc`):
    - UT's rows are tried first (0x57), then the routine rows (0x5A);
    - for a routine row it checks the record, the slot, the initializer's
      six instructions and the cells, as for UT;
    - then it checks the routine's 26 instructions and the first call's
      register (r2 or r3, the same in the load and the `jsr`);
    - then each literal: an `rts; nop` function, the cell twice, the three
      constants, and the slot's own address;
    - then the pool worked out from the cell, which must equal the record's
      pool in both its start and its size;
    - then each caller's `mov.l` of the routine and its `jsr` at the
      return − 4.
    - The slot that gets the handler's entry is now the row's (UT's: its
      startup slot; H1's: the routine's word).
  - **The worker:**
    - the handler's block gains the second return at offset 36
      (`BLOCK_BYTES` 40);
    - step 2 accepts the frame's PR when it equals either return, compared
      physically;
    - otherwise it stops with 0x31: AT the frame word, EXPECT the first
      return.
    - For UT's rows the stage fills the first return again.
- **`bd3bf96e` (tests):**
  - `tests/test_native_heap_routine.py` (new);
  - the harness gains the routine rows and K-UI's call discovery;
  - `tests/test_native_heap_restart.py` reads the block size from the
    build (below).
- **`6b42b5f2`:** the reader-inputs record. `tests/test_stage_distribution.py`
  (7 tests) and `tests/test_nightly.py` (19) pass.
- **Not changed:**
  - K-UI;
  - every other module and recipe;
  - menus, start-up, branding and the updater.

  Manual copy only; no updater catalog entry.

### Where the build departs from the spec

- **Refusals: four, not the full mutation list.** This follows H2 spec 1
  and the owner's word of 8 December. Each is refused with 0x5A, in the
  production C on both originals:
  - one routine instruction;
  - the cell;
  - one caller's `jsr`;
  - the startup slot.
- **UT's restart test was adapted, not left exactly as it stood.**
  - Its block-size assertion and its expected block now follow the build
    (36 bytes without the routine switch, 40 with it).
  - Its claim runs skip a header write past the model's RAM. That only
    happens for the H1 pools, which end at `8D000000`; it never happens
    for UT.
  - It passes unchanged in behaviour on both the new reader and the
    control.
- **The stage changed with the switch off.** `native_restart_bind` and
  `native_restart_install` now pass the bound slot through a static
  (`native_restart_slot`), in both modes. So the base recipe at HEAD (the
  row drop plus this) is not the row drop alone:
  - `native_restart_bind` is 676 → 688 bytes;
  - `native_restart_install` is 72 → 64 bytes;
  - UT's test passes on it (10 tests).
- **The spec's step 3a on Heisei's dispatch path** is covered by
  `test_starts`, through the game's own initializer on each start: the
  release exception, then the placeholder. There is no separate test.

## Delivered

`KUI-CD-Music-Heap-Routine-08DEC2026-1130-CST-c542d3eebd59.zip`: 431,154
bytes, SHA-256
`784cd0e22f00f01a41581deb35e68535c41695ccf2b49bd40caf14c11092aa22`.

| File | Build | Bytes | SHA-256 | Payload CRC32 |
|---|---|---|---|---|
| `KUI/apps/games/retail-native-cdda.kui` | `c542d3eebd59` | 361,576 | `bc9a48b3…0c3f69e3` | `A99B790D` |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` (to go back) | `5aeb3aa09710` | 360,940 | `4e491310…04a3d1fd` | `A82DCFB4` |

- `CONTROL/` is fix 5b's delivered file, checked against its recorded hash.
- The new reader's bytes are also in
  `docs/evidence/cdda-h1/retail-native-cdda-c542d3eebd59.kui`.
- The README, inventory and sums are `package-README.txt`,
  `package-INVENTORY.json` and `package-SHA256SUMS.txt`.
- K-UI: `python3 tools/check_gui_lines.py --installed-has 618a538c` passes.
  The README asks first for the Diagnostics first line.

## Room and stack

From the linked worker (`native-worker.map`, `build-output.txt`):

| Build | Code | Read-only data ends | Data starts | Data ends | Stack | Left |
|---|---|---|---|---|---|---|
| `5aeb3aa09710` rebuilt (= delivered) | `0xBF44` | `8C10CA50` | `AC10CA60` | `AC110840` | 0x7C0 | 16 bytes of code |
| Row dropped, no H1 | `0xBF34` | `8C10CA30` | `AC10CA40` | `AC110820` | 0x7C0 | 16 bytes of code, 32 of data |
| `c542d3eebd59` (H1) | `0xBF3C` (+8) | `8C10CA38` | `AC10CA40` | `AC110820` | 0x7C0 | **8 bytes of code, 32 of data** |

- **Dropping the row** freed 16 bytes of code and 16 of strings. The data
  moved 32 bytes lower.
- **H1** took 8 bytes of worker code (step 2: 428 → 436 bytes) and no
  data.
- **The stage** ends at `8CED4828`. 5b's ended at `8CED45A8`, so H1 adds
  640 bytes. That is below K-UI's stage window end, `8CF00000`.
- **Stack** (round 2's `stack_depth.py`, 5b's rebuild and H1):
  - every chain is the same except `kui_native_heap_restart_step`, 696 → 692;
  - the deepest is still `split_submit`, at 1,608 bytes;
  - so S's margin stands: 260 bytes above the guard words, against a floor
    of 256.

## Checked on the computer

In clean worktrees: B at `92c62182` (before the row drop) and U at
`bd3bf96e`, whose build inputs equal `c542d3ee`'s (`build.sh`,
`build-output.txt`, `checks.txt`).

| Check | Result |
|---|---|
| Control | In B, 5b's recipe at `5aeb3aa09710`'s label gives the delivered bytes (`4e491310…`) |
| Other readers | The installed New `f8807cb16561`, Test 84's `4abc63b0cc58` and the Standard physical reader are the same in B and U, and so are all 24 Windows CE recipes |
| Rows against K-UI (`test_rows`) | The 26 halfwords agree in both originals apart from the call register and the displacements. The startup slot, the initializer and the pool are K-UI's own discovery. Each caller loads the routine and calls it |
| The proof (`test_stage`) | Both images bind. The four refusals each give 0x5A. Another image binds no row and writes nothing |
| The starts (`test_starts`) | Run in the SH model with the games' own code, for each caller of each image at game IMASK 0 and 15. Each starts the pool several times in a row, with allocations between. After each start the heap is the first install's, word for word; the count rises by one; R8 to R14, GBR, MACH, MACL and SR are restored. Step 3a's release exception, then the placeholder. Nothing writes the worker's bytes |
| Neither return (`test_other_return`) | 0x31 at the frame word, EXPECT the first return. A stack in neither window: 0x31 at 15 |
| Free and lease checks | Round 3's `FreeCheckTests` on both games' own allocate and release (6 tests): claim runs 13 twice, 15 over, 6 loops, 400 steps; reads per free (10, 32, 9) to (1,500, 2,060, 9) |
| UT | `test_native_heap_restart.py` passes on the new reader and on the control (10 tests each) |
| Existing tests | S's driver restart (8), 5b's memory fit (host and linked), the free differential, the prepared lifetime, top stack, hook put-back (new and control), TV 60, the reader's VGA and `make test-game-vga`, the CD music route (94 cases), the data-word proof (`xrl`) |
| Objects | Row drop (B's control against U's): in allocated sections only `vmu_native_passive.o` (`report` 1,800 → 1,784 and its strings), the stage's `native_restart_bind` and `install` (above), the worker blob and the stage blob. H1 (U's control against the new reader): the worker's step (428 → 436), the stage's rows (136 bytes), its ops (52) and `native_restart_bind` (688 → 1,016), the blobs and the build label |
| Reader inputs | `6b42b5f2`; its tests pass |
| K-UI | `check_gui_lines.py --installed-has 618a538c`: PASS (`945f4e0a836c`) |

No independent review was run, and none was asked for.

## Inputs

The originals were read in place; none is in the repository.

| Input | Bytes | SHA-256 | Used for |
|---|---|---|---|
| Heisei Mahjong J `1ST_READ.BIN` (T2202M) | 1,806,532 | `138dcde30b203880126073f7d5525e1b455c143c0268ee5c634a5a9d776d7149` | Rows, proof, starts, free checks |
| Spec Ops US `1ST_READ.BIN` (T41704N) | 847,492 | `171b3fc09ffed0045d20f9a9f69c294f904c991bdc3c13abcd828f321bfae537` | The same |
| Unreal Tournament PAL `1ST_READ.BIN` (T15113D-50) | 2,611,836 | `101b81464233019e37b4e6c4c7dd5b9323c7aecfd42089a4544d06cc323e4da1` | UT's restart test |
| Unreal Tournament US `UTDC.BIN` | 2,609,020 | `7da438734ab69aa823033da43dcada5c2f7a281f7e078d20189d7373a710adb3` | The same |
| Speed Devils US, PAL, JP `1ST_READ.BIN` | 3,564,486; 3,565,030; 3,564,678 | `622b44d8…822371bd`; `4604500e…c63cbe3a`; `ddd8015f…d1f2aaf7` | S's and 5b's host tests |
| CD music reader `5aeb3aa09710` (delivered) | 360,940 | `4e491310b3450125859cb35e279fededa83e4a5d079f81919868ed3e04a3d1fd` | CONTROL; rebuilt to the same bytes |

**Kinds of evidence:**
- **On the originals:** the rows, the proof and its refusals, and the
  starts and free checks in the SH model, with the games' own code and the
  linked worker.
- **Linked admission:** the route, VGA, put-back and TV tests on the
  packaged module.
- **Console:** the owner's run of 8 December
  ([result](cdda-h1-result.md)).

## On the console (asked for in the README)

Background loading New, CD music On, Virtual VMU Off
([H2 spec 1](cdda-h2-spec.md#1-h1-readiness), H1 spec 3.9):
- the Diagnostics first line;
- **Heisei Mahjong J:** past its first screen, with a whole hand played,
  music, and working controls;
- **Spec Ops US:** into a mission, with music, for 10 minutes;
- any reader page, photographed, with what came just before;
- `KUI/SURVEY/STREAM.TXT`.

The count is asked for only if a page appears, because this reader has
no return page.

**Reading a stop:** as H1 spec 3.9.
- 0x5A at the launch: the proof refused.
- 0x31 AT the frame word: a caller not in the row.
- 0x31 AT 15: the stack at the call is outside both windows.
- 0x32 to 0x36: the steps, as for UT.
- A hang with no page: first [lease-starves-pool.md](lease-starves-pool.md).

## Not measured

- **HEAP RESTARTS on the console.** The run of 8 December showed no page,
  so the count was not taken. That the routine ran is [inference]
  ([result, 1](cdda-h1-result.md#1-h1s-own-question)).
- **Whatever else these games do at their second start.** It reaches the
  reader only on the console; the model proves the heap part only.
- **The full mutation list** of H1 spec 3.7. Four refusals instead, by the
  owner's word.
- **Readers outside the comparison.** The Games readers compared above and
  the 24 CE recipes are the same. No others were rebuilt.

## Next (not started; the owner decides)

- **H1's console result is read** ([result](cdda-h1-result.md)), on the
  session model. Its next steps are in its section 6.
- **Does each H2 program's start refill the vector table** (read-only,
  [5b result](cdda-speed-devils-5b-result.md)): the session model, high
  effort.
- **H2-A's build** waited for H1's console result. H1's part held, by
  [inference]. The owner decides when.
