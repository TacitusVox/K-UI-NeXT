<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Unreal Tournament round 2: delivery (CD music reader only)

Status: **delivered 6 December 2026, 23:06 CST. Not yet run on a console.**
Spec: [cdda-unreal-round-2.md](cdda-unreal-round-2.md).
Evidence: `docs/evidence/cdda-unreal-round-2/`.

The owner, 7 December 2026, at the room gate: "Go with option 1" (take 768
bytes from the worker's 3 KiB stack under this switch only, after measuring
the deepest path again).

## What changed

- **`859afe7b` (code):** `TOY_HEAP_RESTART=1` in the CD music reader's recipe
  (it needs `TOY_TOP_STACK=1`). For the two reviewed UT images only (PAL
  `1ST_READ.BIN` and US `UTDC.BIN`, by size and SHA-256):
  - the stage checks the words the handler relies on (phase 9, 0x57), finds
    the handler behind the trace table (0x58), fills its block before arming,
    and points the second initializer slot at it after the patches (0x59);
  - the worker's handler runs the game's own initializer, allocate and
    release, with a check before the replay and after each call (0x31,
    0x33 to 0x36), so the lease ends where the first install left it;
  - the release check takes one exception, the initializer's free of the
    whole pool, while armed (0x32);
  - the slot is a hook witness; the RETURN page gains `HEAP RESTARTS`;
  - the worker's stack is 0x900 under this switch only.

  The tests are `tests/test_native_heap_restart.py` and its harness
  `tests/native_heap_restart/harness.c`.
- **The reader-inputs record:** the reader-inputs hash, in its own commit.
- **Not changed:** K-UI (`f6210a1bc96f` stays), every other module, every
  other recipe, menus, start-up, branding and the updater. Manual copy only;
  no updater catalog entry.

## Delivered

`KUI-CD-Music-Unreal-Restart-06DEC2026-2306-CST-859afe7b367c.zip`: 427,435
bytes, SHA-256
`4bb9722b4024cf28bcab4f108b70d86c8507bedf6b39c720e98572a6603e15bc`.

| File | Build | Bytes | SHA-256 | Payload CRC32 |
|---|---|---|---|---|
| `KUI/apps/games/retail-native-cdda.kui` | `859afe7b367c` | 359,832 | `b73f7dd9…52f8ad87` | `A2C19641` |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` (to go back) | `0cdf4e4cd875` | 357,456 | `a0033864…a8788259` | `138CFB0F` |

- `CONTROL/` is the stack fix's delivered file
  (`docs/evidence/cdda-unreal-stack/`), checked against its recorded hash.
  It has the same file name as the new reader; the README says so.
- The new reader's bytes are also in
  `docs/evidence/cdda-unreal-round-2/retail-native-cdda-859afe7b367c.kui`.
- The README, inventory and sums are `package-README.txt`,
  `package-INVENTORY.json` and `package-SHA256SUMS.txt`.
- K-UI: `python3 tools/check_gui_lines.py --installed-has 431ea8de` passes
  (the installed `f6210a1bc96f` has UT's K-UI change). The README asks the
  owner to confirm the Diagnostics first line before the first launch.

## Room

| What | Value |
|---|---|
| Worker data end | `AC1106C0` |
| Worker stack | `AC110700..AC111000` (0x900, 2,304 bytes); 64 bytes left between them |
| Deepest worker stack path (`stack.txt`) | 1,660 bytes (`split_submit`), the same as the control; an indirect call counts as the deepest non-entry callback. The new entries: release check 772, step 696 |
| Stage end | `8CED4148`, below K-UI's fixed stage window end `8CF00000` (A2) |
| Hook witnesses | At most 30 of 32 for UT: submit ≤ 4, release 3 and initializer 3 (both word-aligned), two slots, exits ≤ 4 × 4, the coherence word, the restart slot. A bound, not UT's exact count |

## Checked on the computer

| Check | Result |
|---|---|
| Readers, byte for byte (`readers.txt`) | In clean worktrees before (`81e1248d`) and after (`859afe7b`): the CD music recipe with `TOY_TOP_STACK=1` and without the new switch gives `0cdf4e4cd875`'s delivered bytes in both. The installed New `f8807cb16561`, Test 84's `4abc63b0cc58` and the Standard physical reader are the same before and after. The 24 Windows CE recipes: 17 the same so far; the comparison is still running (`ce.txt`) |
| Host and linked model (`test_native_heap_restart.py`, on the clean build) | Both programs. UT's own code runs in one SH model: the second-start function, the initializer, allocate and release. With it run the linked handler and release hook, copied from the built worker with their literals moved. The production C covers the bottom transaction, the stage's bind and install, the lifetime plan, and the worker's step and release checks. Six heap starts (the first install, then five level changes); between them five allocation patterns, up to filling the pool. All of it at game IMASK 0 and 15. After each level change: the cells, the sentinel, the cursor and both headers equal the first install's, word for word; the lease's payload is unchanged byte for byte, and no write touches it; R8 to R14, GBR, MACH, MACL and SR are restored; the count rises by one |
| Mutations (same test) | 0x31 for a wrong R4, R5, SP or PR, the worker not armed or in error, the stack check failing, the slot holding another alias, a changed lease header, dispatch table or dispatch cell, and a free block inside the lease. 0x32 for another armed payload, a changed dispatch table after the call check, a wrong R4 or PR at the release. 0x33 to 0x36 for a moved cursor, a wrong placeholder, a wrong payload, or changed headers. The stage: 0x57 for each RAM word of 5.2, each window word, the startup slot and an arena; 0x58 for each descriptor word and a misaligned table; 0x59 for a lost publish |
| Negative controls (run by hand, not committed) | Each makes the test fail: step 6 answering the wrong block; no exception (gives the console's 0x30 stop on the payload); the handler's `mov.l @r15+,r9` replaced by a nop |
| The reader's table | Equals K-UI's reviewed rows; the return addresses equal `call_discover`'s on both programs |
| Every other program (`rows.txt`) | Of 993 `.BIN` files (the 426-program corpus and `UTDC.BIN`), only PAL UT's `1ST_READ.BIN` and `UTDC.BIN` choose a row |
| Objects (`objects.txt`) | 90 identical, 31 differ. In allocated sections only the stage object, the worker object, the hook objects, the blobs that carry them and the build-ID text differ |
| Existing reader tests on the new module | `test_native_top_stack.py` (against the recipe without `TOY_TOP_STACK`, which rebuilds `b3fd7835b486`'s delivered bytes), `test_stage_hook_putback.py` on the new reader and the control, `test_stage_tv60.py`, `check_native_test_vga.py`, `make test-game-vga` (64 profiles): pass |
| CD music routes with the new module | 94 cases on FAT32 and exFAT, as before |
| K-UI's view of the module (`xrl`) | Publishes `0x3f`; allowed as the combined reader |
| Reader-inputs record | `tests/test_stage_distribution.py` (7) and `tests/test_nightly.py` (19) pass |

## On the console (asked for in the README)

PAL UT, Background loading New, CD music On, Virtual VMU Off:
- a match starts and plays, with no reader page;
- three or more level changes;
- after them, the RETURN page with `HEAP RESTARTS` equal to the count.

No change: POD SpeedZone with CD music On, and one other CD music game.

## Not established

- **The stage's checks as linked.** They were run from source on the host
  (the harness compiles the same `.inc`), not as the linked stage.
- **UT's sound restart:** whether the CD music survives a level change
  (spec, section 9).
- **The largest map's pool peak** against the 284 KiB lease.
- **The US route:** K-UI does not start `UTDC.BIN`; its row is tested on
  the host only.
- **The exact hook witness count** for UT; only the bound above.
- **The host model was written new** (`test_native_heap_restart.py`), not as
  an extension of the stack fix's `lease_ut.py` as the spec put it. It covers
  the same steps, plus the linked handler.
- **No independent review** was run. The spec offers one; it was not asked
  for.

## Effort

| Step | Model and effort |
|---|---|
| This build, its checks and packaging | High, then medium |
| Reading the console result | The strongest model at max if it fails; medium if it matches |
| Ultracode | Off |
