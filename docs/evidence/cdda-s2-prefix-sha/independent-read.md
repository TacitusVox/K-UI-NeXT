<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Independent read: fix S2, commit `0b5abffe`

Read 15 December 2026 (America/Chicago), at high effort, as the one independent read that
[cdda-s2-prefix-sha-spec.md](../../cdda-s2-prefix-sha-spec.md) section 7 asks for. The diff (`git show 0b5abffe`)
was read against the code it touches at that commit: `src/core/vmu_native_heap.c`, `include/kui/vmu_native_heap.h`,
`include/kui/sha256_prefix.h`, `src/core/hash.c`, `src/apps/games_native_cache.inc`,
`src/apps/games_native_repeat.inc`, `Makefile.dc`, `tools/build_distribution_gui.sh`, the tests the commit changes,
and the builder's evidence in this folder. The builder's conclusions were not taken as given. The source paths
named here are unchanged from `0b5abffe` to the branch head `67d92a34`. Line numbers are at `0b5abffe`.

Nothing here was run on a console. No source was changed and no module was rebuilt.

## Findings

No high finding: no case was found in which the delivered K-UI gives a wrong digest or a wrong admission answer.

| # | Class | Where | Finding |
|---|---|---|---|
| 1 | medium | `Makefile.dc:355-364` | The switch is a make variable that no file records. A toggle on an existing build tree can link stale or mixed objects, and mixed objects disagree on the function's argument list |
| 2 | low | `src/core/vmu_native_heap.c:1455`, `include/kui/vmu_native_heap.h:191` | NULL or foreign marks refuse the row instead of falling back to a full hash. No current caller does this |
| 3 | low (evidence) | `tests/test_games_native_cache.c:587-592`; the host `build/games-retail` recipe | Apart from checks 4 and 5, no host test compiles the production call with the right marks |
| 4 | low (informational) | the delivery, `README.md` "The base" | The CONTROL K-UI differs from the S2 K-UI by more than S2 |

### 1. medium: the switch has no record file, so a toggled incremental build can mix objects

The switch `GUI_ZERO_TAIL_MARKS` is a make variable (`Makefile.dc:358`). No file prerequisite records its value.
The two objects depend on `Makefile.dc` (through `GUI_ZERO_TAIL_OBJECTS`, line 353), but a value given on the
command line or in the environment does not change that file. The same file already has a pattern for this case:
`KUI_SMASH_LAUNCH_TIMING` writes `build/dc/smash-launch-timing.config`, and the objects depend on it
(lines 204-210). The S2 switch has no such file. `tools/build_distribution_gui.sh` builds incrementally in the
checkout's `build/`.

- **Stale, both objects.** Suppose a tree builds once with `GUI_ZERO_TAIL_MARKS=0` (the switch-off check) and then
  builds with the default. That second build links the switch-off objects. It is a K-UI labelled S2 that does not
  have S2. The reverse also holds. On a console this looks like the spec's "no saving" row (section 9), which
  sends the owner to Diagnostics and a `launch-timing.txt` diagnosis.
- **Mixed, one object.** Suppose that after a toggle, a source change rebuilds only one of the two objects (for
  example an edit to `vmu_native_heap.c` alone). Then `games_retail.o` and `vmu_native_heap.o` disagree on
  `kui_vmu_native_heap_start_row_extent`: one has five arguments (marks), the other four. C linkage does not
  detect this.
  - **Caller with five arguments, definition with four.** On a zero-tail launch the callee takes `&image_marks` as
    `out`. It writes the row's prefix length (for example 3,755,200) over `image_marks.marks`. The caller's `cut`
    stays unwritten and becomes `program_bytes`. The builder then resumes from a bogus marks pointer, and
    `kui_sha256_prefix_free` at `games_native_cache.inc:966` frees it. The likely outcome is a wrong cut, a wrong
    record or a heap fault.
  - **Caller with four arguments, definition with five.** The callee reads `out` from an argument slot that the
    caller never set. It writes through it if a row matches.

**Why it is medium, not high.** The delivered K-UI `5e555cf70a86` does not have this defect. `gui.sh` built it in a
fresh worktree: 264 K-UI compile lines, with the flag on both `vmu_native_heap.c` and `games_retail.c`
(`outputs/gui/switch-reach.log`). `kui_build.sh` runs `rm -rf build` before each step-0 and check-1 build, and its
header says why. The hazard is for later builds from a working tree, for example S3, whose CONTROL is this K-UI and
whose spec also builds with the switch both ways.

**Possible fix (not made here; a compiled change needs its own commit).** Add a record file for the variable, as
`smash-launch-timing.config` does, and make both objects depend on it. Until then, build switch-off and switch-on
K-UIs only from a clean `build/`.

### 2. low: NULL or foreign marks refuse the row; they do not fall back to a full hash

`start_row_extent` returns false whenever `kui_sha256_prefix_digest` refuses (`vmu_native_heap.c:1455`). That
happens for a NULL `marks`, for marks made from another buffer, and for marks of fewer bytes than the prefix. The
allocation-failure form (marks present, state array NULL, `count` 0) does fall back correctly and hashes from byte
0. The spec's table lists only that form. The new test checks it in `row_extent`, and the independent check below
checks it too.

The spec says a wrong argument "can only refuse the row, never admit one" (3.2). For a zero-tail title, though, a
refusal is itself a wrong admission answer. The cut is skipped (`games_native_cache.inc:617-624`), so the program
stays the whole file and goes to the builder with `tail_row` false. That is the spec's "refused before launch" row.

No current call can reach this. The one production caller passes `&image_marks`. Those marks are made at
`games_native_cache.inc:433` from the same `boot` pointer over `map->boot_bytes`, and the cut runs only when
`program_bytes==map->boot_bytes`. Nothing frees or remakes `image_marks` before line 966. Any caller added later
should either pass the launch's own marks or use the switch-off form.

### 3. low (evidence): the S2 call with real marks is exercised only by checks 4 and 5

- `tests/test_games_native_cache.c:587-592`: in authored mode, the fixture's seam ignores `marks` (`(void)marks`).
  The launcher-cache test therefore shows that the argument compiles and passes through. It does not show that the
  launcher passes the right marks.
- The host `build/games-retail` recipe sets neither `KUI_NATIVE_ZERO_TAIL` nor `KUI_NATIVE_ZERO_TAIL_MARKS`. Check
  8's `make test-games-native-cdda-route` builds that recipe (`tests/test_games_native_cdda_route.py`, `build()`),
  so it never compiles the changed call.
- The production call with `&image_marks` runs only under the check 4 and check 5 harness (`route_run.sh` with
  `EXTRA_DEF=... -DKUI_NATIVE_ZERO_TAIL_MARKS=1`). That evidence is strong:
  - The six zero-tail rows keep their answers (check 4: 0 rows differ, READY 195).
  - Their SHA-256 byte counts fall by exactly the prefix less its part past the last 64 KiB mark
    (`outputs/check5-compare.txt`). For example, Dave Mirra US goes from 7,661,092 to 3,925,540 bytes:
    3,886,244 for the whole file plus 2 × 19,648, one resume for the cut and one for the builder.

  So the marks are used, and they give the row digests. This is a coverage note, not a defect.

### 4. low (informational): CONTROL and S2 differ by more than S2

CONTROL is `24e67e824a4c`. The S2 K-UI `5e555cf70a86` also carries Main `12bda8fa`'s merge: `browser_companion.c`,
and the VGA cable query's compiler guard in `games_retail.c`. It also has the crossed layout (+8,224 bytes,
`.init` at `8C220000`). The builder's README records this and says the launch does not use Main's changes. That
statement was not re-checked here. The spec's one control, F1 Racing Championship (C1), is the check on the moved
layout. If B differs from A by something other than M1 − M0, this is the first difference to rule out.

## Checked and found correct

- **The marks' offsets and bytes** (`sha256_prefix.h:31-47`).
  - `marks[k]` is saved only after a full 64 KiB stride, so it is the exact state after `k*65536` bytes, with no
    partial block pending.
  - `count = bytes/65536 + 1`, so the last full stride is always saved. When the file is an exact multiple of 64 KiB,
    that last saved state is the state after the whole file.
  - The state struct (`hash.h:5`, 104 bytes, no pointers) is copied by value, and `kui_sha256_digest` finishes a
    copy, so a resume never changes a saved mark.
- **The same file bytes.** The pass at `games_native_cache.inc:433` hashes `boot[0..boot_bytes)` after
  `kui_game_image_read` has filled the whole contiguous buffer (lines 423-430). The size of the disc reads
  therefore does not affect the marks: the hash strides 64 KiB over one finished buffer.
  - Between the pass and the cut, `boot` is only read: `native_repeat_read` and
    `native_cache_replay_program` take it `const`, `kui_vmu_native_program_extent` takes it `const`, and the
    row-image lookup does not read it.
  - The digest's guard `data!=p->source` ties the marks to that pointer.
- **Prefix lengths.**
  - Prefixes that are not a multiple of 64 bytes are handled: the resume starts at `k*65536` and the finishing step
    pads any remainder. Vigilante 8 US's 3,399,328 is 32 bytes past a block; Re-Volt's prefixes are group E, not S2
    rows, but the same property holds for any length.
  - A prefix on a 64 KiB mark rehashes 0 bytes from `marks[k]`. One just beside a mark rehashes 1 to 65,535 bytes.
  - A prefix at or past the file's length is refused before any hash (`row->bytes>=n`, `vmu_native_heap.c:1450`).
    The helper also refuses `prefix>bytes`.
  - Prefix 0 would give the empty digest from `marks[0]`; no row has it.
- **The fallback.** With no state array (failed `malloc` of about 6 KB), the digest hashes the prefix from byte 0
  and returns the same digest.
- **The switch.**
  - Off: the header and both files preprocess as at the base, and check 1 gives the merged base's bytes
    (`26a3454b…`).
  - On: the flag reaches only `vmu_native_heap.o` and `games_retail.o` (check 2, and the delivery build's log).
  - `games_native_cache.inc` is included only by `games_retail.c` in the Dreamcast build. No reader or stage calls
    `kui_vmu_native_heap_start_row_extent`.
  - The `#error` guard (`vmu_native_heap.c:8-11`) rejects the switch without `KUI_NATIVE_ZERO_TAIL`.
- **Reach on the console.**
  - The cut runs only where `zero_tail` holds: rows allowed, the data-word proof, Virtual VMU Off, and a reader
    with bit 26 (`games_native_cache.inc:364-376`).
  - Virtual VMU On (`allow_persistent_cache`, including the owner cache's path) and the CART lease reader
    (bit 26 clear) never reach it.
  - A program that is not a zero-tail file leaves `start_row_extent` at `row->whole!=n`, before any hash.
  - The repeat-record replay and the discovery builders already used the same marks for their prefix digests
    (`games_native_repeat.inc:164`). S2 does not change them, and no record format or key changes.
- **Memory.** S2 allocates nothing new. The marks already existed: one `malloc` of about 6.1 KB for a 3.9 MB file,
  made at line 433 and freed at line 966, both inside `native_cache_prepare_repeat`, and the cut at line 617 is
  between them. The stack use is about the same as the base's one SHA-256 state, digest and padding.
  - Code room: +224 bytes, `.text` ends `8C21E2C0`, 7,488 bytes below `8C220000`, with no second 8 KiB step
    (`outputs/check6-room.txt`; recorded, not re-measured here).
- **Timing record.** The resumed bytes are not added to `KUI_SMASH_UI_EXEC_SHA_BYTES` (`rehashed` NULL), and the
  base's fresh hash was not added either. The spec expects this, and the phase `mde_extent` shows the change.

## What was run for this read

In a separate worktree at `67d92a34` (scratch, not the delivered build):

1. `tests/test_vmu_native_heap_start_row.c` built with the `marks` state's flags from
   `tests/run_native_exit_rules.sh` (ASan and UBSan, `-Werror`), without originals: exit 0, 1,546 checks. The
   output includes "14 zero-tail prefixes pass and refuse a changed digest; 1066 prefix lengths equal one plain
   pass". The two Dave Mirra originals were not given here; the builder's check 3 ran them.
2. An independent property check of `kui_sha256_prefix_hash` and `kui_sha256_prefix_digest` against one
   streaming pass. It covered 10 file sizes: 0, 1, 63, 64, 65,535, 65,536, 65,537, 3 × 65,536, 3 × 65,536 + 31,
   and Vigilante 8 PAL's whole size 3,530,372. For each size it compared every prefix within 130 bytes of each
   64 KiB mark and the last 200 prefixes up to the file's end:
   - 17,001 digests were equal, each rehashing exactly `prefix % 65536` bytes;
   - `bytes+1` and a byte-equal copy of the buffer were refused;
   - the no-state-array form gave the whole file's digest.

Not done, by the owner's standing request of 5 December: no rebuild of the K-UI, no rerun of checks 4, 5 or 7,
and no build that demonstrates finding 1's mixed objects. Finding 1 follows from the makefile's rules as written.
