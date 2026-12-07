<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Unreal Tournament round 1 on the console: the game's stack is at the top of RAM (diagnosis and fix spec)

7 December 2026. Round 1 ([study](cdda-unreal-round-1.md),
[delivery](cdda-unreal-round-1-delivery.md)) failed on the console. The owner
sent a video and asked: "Failure. Try to fix this. Max usage". This page is the
diagnosis and the spec of the fix. The fix is a CD music reader change only;
K-UI `f6210a1bc96f` stays.

Status: **built as CD music reader `0cdf4e4cd875` and delivered 6 December
2026, 21:24 CST (module only). On the console it matches the prediction:
the RETURN page at the second heap start (7 December 2026).**
[Delivery and checks](cdda-unreal-stack-delivery.md).

Tags: [video] the owner's recording, [code] this repository's source or
linked build, [program] the game's machine code (read privately; no game
bytes are in the repository), [inference].

Evidence: [docs/evidence/cdda-unreal-stack/](evidence/cdda-unreal-stack/README.md)
(the programs' digests and the reach scan).

## In short

- **The reader refused the game's first heap call because of where the
  game's stack was.** PAL UT's `main` moves its whole stack from the IP area
  (ending `8C00F400`) to the top of RAM (ending `8D000000`) before it starts
  the heap. The reader's heap hook admits a caller's stack only in the IP
  area, so it stopped with its low failure page, which shows only the reader's
  build [video, code, program].
- **The round 1 study was wrong on this point.** Its section 4 says the
  start-up call runs on the IP stack. It followed the calls from the entry and
  missed the routine `8C058800` that moves the stack.
- **The fix:** the CD music reader also admits a stack at the top of RAM,
  above everything the reader uses at that moment: physical
  `0CFF0100..0D000000`. It changes the SCI low reader's hook, the stage's two
  installer checks and the put-back. It is behind a new recipe switch,
  `TOY_TOP_STACK`, so every other reader builds the same bytes.
- **Reach:** the routine is in PAL UT and in the US `UTDC.BIN` (same bytes,
  same address), and in none of the other 425 programs of the corpus. Any
  other game reaches the change only if its start-up heap call runs on a stack
  at the top of RAM; today such a game stops with the same page.
- **Expected after the fix:** what round 1 expected. UT reaches its menu with
  CD music, and starting a match shows the RETURN page (the second heap start,
  for round 2).

## 1. What the console showed [video]

Round 1, PAL UT (T-15113D-50), Background loading New, CD music On:

1. The reader's cold pages: COLD 05, "USING VERIFIED NATIVE MAPPING CACHE",
   COLD 06 "NATIVE RESOLUTION VERIFIED", then "NATIVE DISCOVERY COMPLETE -
   ARMING HOOK". So K-UI admitted the game, and the stage accepted K-UI's
   record and armed the heap hook.
2. About 0.2 s later, a white screen for about 2 frames.
3. Then a blue page with one line, "BUILD B3FD7835B486", and no sound. It
   stays.

## 2. Which code draws that page [code]

- The page is `kui_vmu_observe_low_failure()`
  (`src/loader/vmu_native_background_resident.c`). In this build
  (`KUI_RETAIL_ASYNC` with `KUI_NATIVE_COOP_PUMP`), `retail_display_restore`
  prints only the BUILD line. It calls the worker's terminal page only once
  the reader is installed (`native_resident_terminal`); before that it shows
  this page and waits.
- Before the lease exists, it is reached from the low heap hook's refusal
  (`vmu_maple_observe_boot.S`: `.Lrepeat`, fault 11, or `.Lmissing`, fault 1)
  through `kui_vmu_observe_return_hook`.
- The other ways in do not fit:
  - the patched initializer entry and the exit hooks are set by the installer,
    which had not run;
  - the disc-read destination check refuses before the lease only a
    destination outside RAM;
  - a put-back that wrote anything would have shown "LOW AREA PUT BACK BEFORE
    HEAP HOOK" for a second first.

## 3. Why the hook refused

### UT moves its stack [program]

- The entry `8C010000` jumps to `8C0100C0`. That routine keeps the stack it
  was started with (call it E; the relay gives bootstrap 2 `8C00F400`
  [code: `retail_stage.S`, `.Lbootstack`]). It pushes 8 bytes, paints
  `8C00C000..8C00F400` with the word "SEGA", runs the section set-up, and
  calls `main` at `8C058E80`.
- `main` pushes eight registers and reserves `0x148` bytes. It sets its frame
  pointer r14 to the stack, then calls `8C058800` with r4 = `8D000000`.
- `8C058800` pushes r14 and copies every word from its stack up to
  `8C00F400` to the same distance below `8D000000`. It then switches r15 to
  the copy and returns.
- r14 still points into the old copy in the IP area. `main` goes on passing
  it as a buffer, so that area stays in use as well.
- `main` then calls `8C05B0C0` (system set-up) with arguments in registers
  only. It pushes 36 bytes and calls the heap initializer at `8C05B100`.
- The stack at that call is E + `0xFF0C00` − `0x194`: **`8CFFFE6C`** for
  E = `8C00F400`. Any E from `8C00E054` (the lowest boot stack the relay
  admits) to `8C00F400` gives `8CFFEAC0..8CFFFE6C`, inside the window
  below. (The routine needs E at or below `8C00F400`; above it, its copy
  count would wrap.)

### The hook's checks [code]

The low heap hook (`vmu_maple_observe_boot.S`) checks the first call before
it calls the original initializer:

| Check | Expected (the record) | UT's call | Result |
|---|---|---|---|
| status armed | 1 | 1 | passes |
| r4, the pool begin | `8C313760` | `8C313760` | passes |
| r5, the pool size | `00CC98A0` | `00CC98A0` | passes |
| PR | `8C05B104` | `8C05B104` | passes |
| caller's stack (physical) | `0C008100..0C00F400` | `0CFFFE6C` | **fault 11** |

The stage's installer checks the same window again (`native_report(5)`), so a
change to the hook alone would only move the stop to the next page.

### The same in the US program [program]

`UTDC.BIN` has the same routine at `8C058800`, byte for byte. A byte search of
all 992 `.BIN` files of the 426-program corpus finds it only in PAL UT's
`1ST_READ.BIN`. Other ways a game could move its stack were not searched.

## 4. Where this reader depends on the game's stack [code]

| Place | What it does with the stack | Change |
|---|---|---|
| Low heap hook, SCI reader (`resident-sci`) | Refuses the first call outside `0C008100..0C00F400` (fault 11) | Yes |
| Low heap hook, legacy reader (`resident-legacy`) | The same | No: 12 free bytes (see 5) |
| Stage installer, pool path (`kui_vmu_observe_stage_install`) | `native_report(5)` outside the window | Yes |
| Stage installer, arena path (`native_arena_install`) | The same | Yes |
| Put-back (`kui_native_hook_putback_run`) | Puts nothing back outside the window | Yes |
| Time Stalkers' pre-clear (`vmu_native_preclear_stage.inc`) | Its own exact plan | No |
| Exit page (`TOY_EXIT_STACK`), raw owner capture | Diagnostics; both bound their reads by RAM's end | No |
| Worker and resident at run time | Check only the reader's own private stacks | No |

The relay's high stack (below `8CFF0000`) is retired before the game runs.
The installer runs on its own stack in the stage's BSS (`8CE59780..8CE69780`
in `b3fd7835b486`). Nothing of the reader is above the stage's BSS end
(`8CED3728`) at the heap hook.

## 5. The fix (spec)

### The switch

- `TOY_TOP_STACK=1` in `Makefile.vmu-native-toy-suite` defines
  `KUI_NATIVE_TOP_STACK=1` for the stage's objects and for the SCI low
  reader's hook object only. It needs `TOY_HOOK_PUTBACK=1`.
- The legacy low reader's flags drop every `KUI_NATIVE_` flag
  (`Makefile.vmu-native-dual-readers`), and its hook object is a separate
  target. It stays as it is.
- With the switch off, every source builds today's bytes. Every other recipe
  is unchanged.

### The top window

- Physical `0CFF0100..0D000000`: `KUI_VMU_NATIVE_TOP_STACK_LOW` is the relay
  stack's top (`KUI_RETAIL_STAGE_STACK`) + `0x100`, and
  `KUI_VMU_NATIVE_TOP_STACK_HIGH` is the end of RAM.
- Nothing of the reader is in it at the heap hook (section 4).
- The 256 bytes above its lower bound keep the hook's 52-byte save frame above
  the relay stack. The IP window keeps the same 256 bytes.

### Low heap hook (SCI reader)

- A stack below the IP window, or above it, is tried against the top window.
- Inside it, the hook goes on as for the IP window. Outside both, it is still
  fault 11.
- Six instructions and two literals: 20 bytes, in the 24 free bytes before
  `resident-sci`'s BSS boundary (binary end `8C007DE8`, BSS at
  `8C007E00`). The BSS, the variables, the hook stack and the put-back's
  layout do not move.
- As built (`0cdf4e4c`): the IP window's two branches go to the top check
  instead of the fault. The check itself sits out of line, after the hook's
  return and just before the fault 11 code, so every instruction up to the
  installer's resume point keeps its offset, `0xA4`. Time Stalkers'
  pre-clear needs that offset to be the same in both low readers, and an
  in-line check would have moved it. The binary now ends at `8C007DFC`.
  Two entries after the hook move by 20 bytes, the return hook and the SD
  lease. The stage's table of resident entries holds their new addresses.
- `resident-legacy` has 12 free bytes (`8C007B14` to `8C007B20`), so it is not
  changed. A game on the legacy route with a stack at the top of RAM still
  stops with fault 11. UT uses the SCI route.
- The hook object exports `__kui_native_owner_stack_top_hook` = 1.

### Stage installer (both checks)

- It admits the IP window as today.
- It also admits the top window, but only if the recorded pool ends at or
  below `0CFF0000`. UT's pool ends at `0CFDD000`. Then the pool, the lease,
  the stage and the low reader all lie below the game's stack.
- Otherwise it is still `native_report(5)`.
- The stage exports `__kui_native_owner_stack_top_stage` = 1.
- A static check holds the window above the relay stack and the stage's
  memory end.

### Put-back

- It uses the window that holds the caller's stack: the top window if the
  stack is there, otherwise the IP window. Both are far from the low area it
  writes.
- The put-back's own rules (`include/kui/stage_hook_putback.h`) are
  unchanged.

## 6. Checks for the build

1. **The linked hook, on the built `resident-sci`:** the real hook in the
   existing SH model (`HeapHook` of `tools/check_vmu_native_stage_stack.py`).
   It must admit:
   - the IP window's ends;
   - UT's `0CFFFE6C`;
   - `0CFF0100` and `0D000000`;
   in each of the three address aliases. It must refuse with fault 11:
   - just outside the IP window and just outside the top window;
   - a stack inside the pool;
   - the relay stack's area.

   The same test on `b3fd7835b486`'s `resident-sci` must refuse `0CFFFE6C`
   with fault 11, which is the console's result. On the new `resident-legacy`
   the top window must still be refused.
2. **The stage's two predicates** (installer and put-back windows) in a host
   test, at every bound and with UT's values. The pool-end rule is tested
   too.
3. **The markers:** the SCI hook and the stage carry the pair; the legacy
   hook does not.
4. **Bytes:**
   - the CD music recipe without the switch gives `b3fd7835b486`'s delivered
     file;
   - the installed New `f8807cb16561`, Test 84's `4abc63b0cc58`, the
     Standard physical reader and the 24 Windows CE recipes are the same
     before and after;
   - the new reader differs from `b3fd7835b486` only in the low hook, the
     stage's checks and the build ID.
5. **The record:** the reader-inputs hash, in its own commit.
6. **K-UI:** `python3 tools/check_gui_lines.py --installed-has 431ea8de`
   (UT's K-UI change). The delivery is the reader alone.
7. **If it can be run on the host:** UT's own allocator through the stage's
   lease steps (`tools/prove_vmu_native_bottom_corpus_heap.py`). The round 1
   study left those steps for the console. If it cannot be run, the record
   says so.

   As run: the tool's structural audit refuses PAL UT at its heap gate (two
   heap starts), so it cannot select UT. `lease_ut.py` runs the tool's own
   per-owner steps for UT alone, with the production budget step added.
   All pass ([delivery](cdda-unreal-stack-delivery.md)).

## 7. Expected on the console

- The Diagnostics first line names `f6210a1bc96f`.
- PAL UT, Background loading New, CD music On, Virtual VMU Off:
  - no BUILD-only page;
  - it reaches its menu and the CD music plays;
  - starting a match shows the RETURN page (expected; round 2).
- No change: POD SpeedZone with CD music On, and one game from round 2 that
  played with CD music.

## Not measured

- Not run on a console.
- Whether the stage's lease, budget and hook steps pass on UT on the
  console. On the host, UT's own allocator passes the fresh check, the
  budget step and the lease transaction (`lease_ut.py`); the hook
  publication and the passive run were not modelled. The round 1 questions
  stay open.
- Other ways a game could move its stack (only the exact routine was
  searched).
- The white frames at 0.2 s are not explained. Something in UT's start-up
  before the heap call changes the screen [inference]. The reader's page
  follows.
