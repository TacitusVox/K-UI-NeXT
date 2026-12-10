# MagForce Racing (E) on 9 December 2026: why it stopped with only the build line

Read-only diagnosis, 10 December 2026. Nothing was changed, built for
delivery, committed or pushed. Scratch files only (listed at the end).

The launch: MagForce Racing (E), T40207D 50, `1ST_READ.BIN` 537,376 bytes,
CRC A367AE01, program 697. It was admitted for the first time by exit rule i
(family 20, K-UI bit 0x100; commit 7b22fd20, stage pre-arm c129192a).
Setup: K-UI 1ea24df141e9, CD music reader 2169b7ca8619, Virtual VMU Off,
Background New, CD music On. The owner: "failed before it got out of
bootstrap 2 (just showed the build number at the top)". There is no photo
and no saved report. Slot 006 holds only the launch record: `SURVEY 83 BUILD
2169b7ca8619`, `EXECCRC A367AE01 EXECBYTES 00083320`, `CLEAR 8C093320
8CE00000`, "(no report saved)" [record: `docs/evidence/cdda-bd-round/console-2026-12-09/decoded.txt` 458-469].

Labels:
- [code]: reader or K-UI source at 2169b7ca (worktree `wtU`), or its linked binary.
- [count]: measured or read on the host from the actual files. This includes
  readings of the original program's bytes.
- [record]: the repository's documents and evidence.
- [inference]: a conclusion drawn from the above.
- [estimate]: a guess at cost.

## In short

- **The cause is in the program, not in rule i.** On its way to its first
  heap call, MagForce moves its whole stack into its own BSS. Its system
  set-up `8C021C0C` calls `8C048420` with r4 = `8C15BD68` before anything
  else. At the heap call (`8C021C52`) the stack is `8C15BD48`, physical
  `0C15BD48` [count]. The CD music reader's low heap hook admits a caller's
  stack only in the IP window `0C008100..0C00F400` or the top window
  `0CFF0100..0D000000`. It stops with fault 11, and the low failure draws a
  blue page with the one line "BUILD 2169B7CA8619" [code].
- This is the same thing as Unreal Tournament's round 1
  (`docs/cdda-unreal-stack.md`), but the stack goes into the game's BSS, not
  to the top of RAM. UT's search looked only for UT's routine. MagForce's
  routine has different bytes [count].
- **Rule i's stage pre-arm ran and passed** [inference: had it failed, the
  stage would have shown its own page 2/0x48]. **The worker's family-20
  install path was never reached** [inference]. It has still not run on a
  console.
- **Reach in families 19 and 20:** no program other than MagForce moves its
  stack before its first heap call. That covers Kao E and U, Conflict Zone E
  and U, Dragonriders E and U and MoHo E [count]. MagForce U (698, not
  admitted today) has the same routine and would stop the same way [count].
- **Fix:** admit a stack inside the game's own RAM between its image and its
  pool, in the same places UT's fix changed (Design 1). Until then, K-UI
  could refuse such programs, so the stop becomes a refusal with a reason
  (Design 2).

## Q1. Which code draws a page with only the build line

### The only such page is the low resident's failure page [code, count]

- `kui_vmu_observe_low_failure()`
  (`src/loader/vmu_native_background_resident.c:223-229`) calls the worker's
  terminal only if `native_resident_terminal()` holds (`:76`; it needs status
  INSTALLED). Otherwise it calls `retail_display_restore(&display)` and spins.
- `retail_display_restore()` (`src/loader/retail_display.c:253-283`) fills
  the frame with blue (0x0864) and prints a header from row 20. Built with
  `KUI_NATIVE_READER_DIAGNOSTIC`, `KUI_NATIVE_COOP_PUMP` and
  `KUI_RETAIL_ASYNC`, as the low resident is, the header is "BUILD <id>"
  alone. HYBRID and NATIVE are left out (`:268-283`).
- The stage and the worker are built without `KUI_RETAIL_ASYNC`. Their pages
  start with HYBRID, then BUILD, then NATIVE, and add the stop's own lines
  [code; count: strings of the built `native-worker.bin` and the stage].
  The build line is at the top only on the low resident's page.
- In the delivered reader, `resident-sci.bin` holds two strings: "BUILD
  2169b7ca8619" and the GD version string. Its only frame-filling code is
  inside the low failure function, at `8C005AD0` [count].
- The resident analysed is the delivered one. The worktree's
  `retail-toy-test-105.kui` has the delivered SHA-256 `a53928f7…b35b8da`, and
  its `resident-sci.bin` (15,868 bytes) sits whole inside the delivered
  `retail-native-cdda-2169b7ca8619.kui` at offset 284,904 [count].

### Ways into that page [code]

| # | Path | File:line | Reachable before the game runs? |
|---|---|---|---|
| a | The low heap hook's faults. 11 (`.Lrepeat`): status not armed, r4/r5/PR not the record's, or the caller's stack outside both windows. 1 (`.Lmissing`). Then `kui_vmu_observe_return_hook` sets the hook stack and jumps to the low failure | `src/loader/vmu_maple_observe_boot.S:29-31, 44-76, 154-174, 217-236` | **Yes: at the game's first heap call. Certain for MagForce (Q2)** |
| b | A pre-armed exit entry called before installation. The pre-arm patches family 20's `entries[3]` to `NATIVE_LOW_RETURN_HOOK`, and the terminal is refused until INSTALLED | `src/loader/vmu_native_crt_bootstrap_stage.inc` (pre-arm); `src/loader/vmu_native_heap_probe_stage.c:358, 1178` | Only if the game calls `8C0166F0` first. No word or encoded branch in the program names it [count] |
| c | The game's entry returns into the relay frame: `frame[5]` = the return hook | `src/loader/vmu_native_heap_probe_stage.c:931` (`:968` arena) | No. MagForce's crt0 leaves through its own exit `8C0769BE` after `main` [count] |
| d | A GD reader fault in the low resident (`report_fault` under `KUI_TOY_SUITE_ASYNC_DEMAND`) | `src/loader/retail_resident.c:893-899` | Only if the game issues a failing GD request before its heap call. None is on the traced path [count]. The stage itself holds the program, checked EXECCRC A367AE01 and patched its entry before bootstrap 2 [code: `src/loader/retail_stage.c` ~1786, 1846-1860; record: slot 006]. Bootstrap 2 does not load it again, or the relay would never run [inference] |
| e | `native_background_map` on a bad destination | `src/loader/vmu_native_background_resident.c:130-135` | No: background reads begin only after installation [inference] |

The put-back runs before path (a). With the stack outside the window it
restores the slot, records outcome STACK, puts nothing back, shows no page,
and jumps on to the low heap hook [code:
`src/loader/vmu_native_heap_probe_stage.c:503-527, 854-890`;
`include/kui/stage_hook_putback.h:47, 82`;
`include/kui/native_top_stack.h:32-36`].

## Q2. The record, and the pre-arm and worker paths on the real bytes

### K-UI's record for 697 [count]

From the round's harness (production `src/core` at commit 9,
`-DBD_UNALIGNED=1`), run on the original program. It is identical to the
round's `c9on-1ff.json` row.

- Exit family 20, count 4, thunk 0, data words 0, proof false. Rules true,
  proof rules true, exit-first false.
- Entries:
  - `8C077D84`: the ordinary pair
  - `8C077DB4`: pair + 48
  - `8C09180E`: the firmware check, 2 mod 4
  - **`8C0166F0`: the restart routine, entries[3]**
- Heap family 1 (plain). Initializer `8C07AE3C`, release `8C07AFEC`, call at
  `8C021C52`.
- Pool `8C600000`, `0xA00000` bytes (it ends at `8D000000`). SCI route
  (`sci` 1).
- Extent `0x83320`, layout rule 0. Digest `fed9f8cf…51f58f01`.

### MagForce's road to its first heap call [count]

E is the stack at the game's entry. The relay gives `8C00F400`, and it admits
anything down to `8C00E054` [record: `docs/cdda-unreal-stack.md` §3].

1. The entry `8C010000` sets CCR and jumps to crt0 `8C0700DC`.
2. crt0 pushes PR (E-4), paints `8C00C000..8C00F400` with "SEGA", clears the
   BSS `8C093320..8C284D78`, registers its library handles (`8C076966`) and
   calls `main` (`8C016934`).
3. `main` pushes 12 bytes (E-16). It calls `8C05C60C`, which returns 0, and
   the cable check `8C077D32`. Then it calls the system set-up `8C021C0C`
   with mode 49, 56 or 58. All three branches go there.
4. `8C021C0C` pushes 16 bytes (E-32). **Its first call is `8C048420` with
   r4 = `8C13BD88` + `0x1FFE0` = `8C15BD68`.**
5. `8C048420` does the move:
   - It pushes r5 to r7.
   - It copies every word from its stack up to `8C00F400` to the same
     distance below r4.
   - It sets r15 to the copy (`mov r7,r15`), pops and returns.
   - The stack is now a 128 KiB array in the game's own BSS
     (`8C13BD88..8C15BD88`). Every saved word was copied, so nothing goes
     back to the IP area.
6. `8C021C0C` raises SR's mask to 15 and calls the hardware set-up
   `8C07A114`. It then calls the heap initializer at `8C021C52`:
   - r4 = (`@8C091884` = `8C284D78` & `E0000000`) | `0D000000` - `0xA00000`
     = `8C600000`
   - r5 = `0xA00000`
   - PR = `8C021C56`
   - **the stack is `8C15BD68` - (`8C00F400` - E) - `0x20`**. That is
     `8C15BD48` for E = `8C00F400`, and `8C15A99C..8C15BD48` over the relay's
     whole range of E.

### The heap call on today's reader [code + count]

| Check (`vmu_maple_observe_boot.S`) | The record expects | MagForce's call | Result |
|---|---|---|---|
| status armed | 1 | 1 (armed at `vmu_native_heap_probe_stage.c:1146`) | passes |
| r4, the pool's start | `8C600000` | `8C600000` | passes |
| r5, the pool's size | `00A00000` | `00A00000` | passes |
| PR | `0C021C56` | `8C021C56` | passes |
| stack in IP window `0C008100..0C00F400` | | `0C15BD48` | no: tried against the top window |
| stack in top window `0CFF0100..0D000000` | | `0C15BD48` | no: **fault 11** |

- The window values are the linked literals in the delivered resident:
  `0C008100`, `0C00F400`, `0CFF0100` and `0D000000` [count].
- After the fault, status = 5 and error = 11. The return hook leads to the
  low failure. The terminal is refused (status is not INSTALLED). The result
  is the BUILD-only page [code].
- Even if the hook had admitted the stack, the stage installer checks it
  again. Both checks (`vmu_native_heap_probe_stage.c:659, 786`,
  `kui_native_owner_stack_ok`) would stop with `native_report(5)` [code].

### The stage pre-arm for family 20 (c129192a) [code + count]

- Index 3 → `8C0166F0`.
- The routine is 4-aligned and follows `rts` at `8C0166EC`, so nothing
  falls into it. It sets FPSCR, sets r15 = `8C273228`, clears
  `8C093320..8C273230`, then calls `8C015E90`, `8C008300` and `8C016434`
  [count].
- No aligned or unaligned word holds `8C0166F0` (or its 0C/AC aliases), and
  no BSR, BRA or Bcc reaches it. The same holds for `8C09180E` and
  `8C077DB4`. `8C077D84` is loaded only at `8C016C38`, `8C021D50` and
  `8C05C7A0`: exit paths, none on the road above [count].
- The pre-arm checks four things: the shape row, the entry window (inside
  the image with 12 bytes to spare), the encoding, and a byte compare
  against the window captured at discovery. Then it writes the 12-byte veneer
  and compares again [code:
  `vmu_native_crt_bootstrap_stage.inc`; `vmu_native_passive_stage.inc:186-203, 216-221`].
- It is straight-line code. It cannot hang; it can only return false, which
  becomes stage page 2/0x48 (`vmu_native_heap_probe_stage.c:1178`) [code].
- On the console it passed [inference: the page had only the build line and
  no 2/0x48].

### The worker's family-20 path [code + count]

- At installation (`vmu_native_passive_stage.inc:613-617`), all four entries
  are compared against their windows (9/7 on a mismatch) and patched to the
  low return hook (9/8 on encoding, 9/6 on readback).
- On the real bytes, the four 12-byte windows are disjoint and inside the
  image [count: arithmetic on the record].
- All four addresses are even, and the target `8C00750C` is an even P1 RAM
  address. So the encoder accepts them: the literal goes at halfword 4 for
  the three 4-aligned entries and at halfword 3 for `8C09180E` [code:
  `src/core/vmu_native_patch.c:334-345`; count].
- The pre-armed entry compares equal to its window, because the pre-arm
  copies its veneer into that window [code]. No compiled host run of this
  install path was made.
- At run time, an exit through any of the four reaches the low failure. With
  status INSTALLED, it calls the worker's terminal [code: `:223-228`].
- **None of this ran on the console.** The stop came first [inference]. The
  study's open point, "the stage and worker paths were not run on the host
  for it", is still open past the pre-arm [record:
  `docs/cdda-groups-b-d-after-e1-study.md`].

### Compared with family 19 (Kao) and family 6

| | Family 6 | Family 19, Kao E (629) | Family 20, MagForce E (697) |
|---|---|---|---|
| Pre-arm | same function, `entries[3]` | `entries[2]` = `8C011FA4` | `entries[3]` = `8C0166F0` |
| Restart routine's own stack | witness: 32 below the cleared end | its own literal (`8C011FAC` loads r15), an exit path | its own literal (`8C0166F8` loads r15), an exit path |
| Stack at the first heap call | IP window (it runs: the caller) | E - `0x174`, IP window [count] | **`8C15BD48`, game BSS** [count] |
| Heap family | (not in this corpus) | 5 (syMalloc 2.01) | 1 (plain) |
| Console | runs [the caller] | played 102.4 s, 0 dry (slot 009) [record: `docs/cdda-bd-round.md`] | BUILD-only page |

- The family-specific code ran for both 19 and 20: the same function, a
  different index [code].
- What differs for MagForce is the stack at its heap call, which the program
  sets [count].
- No family-6 program is in this corpus's run (`c9on-1ff.json`) [count].

## Q3. Cause

**Something in the program unrelated to the rule: its stack move before its
first heap call.** It is decided on the host [code + count]:

- The hook's r4, r5 and PR checks pass on MagForce's call, and its stack
  check fails both windows. That is deterministic once the game reaches
  `8C021C52`, and nothing on the road can stop it earlier (Q1 table).
- Rule i is cleared as follows:
  - The record matches the program (family 20, 4 entries, the right pool,
    PR and call) [count].
  - A shape-row or pre-arm failure would have shown stage page 2/0x48 with
    its HYBRID header, not a build-only page [code].
  - The record form only governs admission. Without rule i, MagForce was not
    admitted at all [record: `docs/cdda-group-b-exit-study.md`, "The 7
    games with exit code of their own"; the caller].
- The other causes the caller named are not involved:
  - **Low-area write:** the low-area sweep classes 697 as "calls AC004000
    only in skipped or dead stubs" and finds it reads `8C004020` [record:
    `docs/evidence/low-area-sweep-2026-12-09/sweep.json`]. The low failure
    and its display code ran intact [inference].
  - **TV 60 Hz:** no VGA, TV60, memory-fit or low-keep catalog entry has
    537,376 bytes or T40207D [code: `include/kui/game_*catalog*.inc`,
    `src/loader/native_game_vga_stage.inc`].
- What the host cannot see: the owner's words do not separate a one-line
  BUILD page from the stage's three-line header. "The build number at the
  top" fits only the low resident's page; on stage pages HYBRID is the top
  line [code]. A photo is not needed to act: the stop at the heap call is
  certain whatever came before it.

## Q4. What would fix it, and who else it touches

### Design 1 (the fix): admit a stack inside the game's own RAM between its image and its pool

A third window. This is UT's change (`0cdf4e4c`, `TOY_TOP_STACK`), widened
to stacks below the pool [record: `docs/cdda-unreal-stack.md` §4-5,
`docs/cdda-unreal-stack-delivery.md`].

- **Window** (physical, per launch, from values the stage already verifies
  in K-UI's record):
  - from the image's end + `0x100` (MagForce: `0C093420`);
  - up to the lower of the pool's start and the stage window's start
    (`0CE00000`) (MagForce: `0C600000`).
  - `0C15BD48` is inside.
  - At the heap hook, nothing of the reader is there: the low resident is
    at `0C004000..0C007E80`, the stage and its installer stack at
    `0CE00000+`, and the lease at the pool's bottom [code: resident map;
    inference]. This needs UT's §4-style audit to be written down.
- **Where it must change.** These are the same places UT's fix touched, plus
  one:
  1. The SCI low heap hook (`vmu_maple_observe_boot.S:61-76, 154-162`).
     - The delivered resident has **4 free bytes** (binary end `8C007DFC`,
       BSS at `8C007E00`) [count: `resident-sci.map`]. So the check cannot
       simply grow.
     - A way that does not grow it: the out-of-line second-window check
       loads its two bounds from the control block instead of two fixed
       literals. That is the same instruction size and frees 8 literal
       bytes. The stage writes the top window or the BSS window at arming.
     - The control block is 56 bytes at `8C007E20`, and the next object
       starts at `8C007E60`, so 8 bytes appear free there [count: map;
       inference: not checked against every user of the layout].
     - The installer's resume offset (`0xA4`) must not move [record: UT
       spec].
  2. Both stage installer checks: `kui_native_owner_stack_ok`, at
     `vmu_native_heap_probe_stage.c:659, 786`.
  3. The put-back window: `kui_native_putback_window`,
     `include/kui/native_top_stack.h:32`.
  4. The heap-restart worker's check, for a second heap start:
     `native_heap_restart_worker.inc:73`.
  - The legacy low reader has 12 free bytes and stays as it is. MagForce
    uses the SCI route [count: record `sci` 1].
- **Cost** [estimate]: about UT's size.
  - One code commit behind a recipe switch, so every other reader keeps its
    bytes.
  - One record commit.
  - Host tests extending `tests/test_native_top_stack.py`.
  - A byte-for-byte check of the other recipes, one CD music reader build,
    and a manual-copy ZIP.
  - K-UI is not changed (`--installed-has` against the running K-UI).
  - One console run.
- **Risk** [inference]:
  - The control-block route rests on those 8 bytes being free. If they are
    not, the hook grows past its 4 free bytes and the BSS has to move. That
    moves the resident entries the stage tabulates and the put-back's
    layout, a larger change.
  - A wrong window bound would admit a stack that overlaps reader memory.
    The bounds must come from the verified record (image extent, pool) and
    the fixed stage window, never from the game at run time.
  - **Once past the hook, MagForce runs code that has never run on a
    console:**
    - family 20's four exit patches;
    - the lease from a plain-family 10 MiB pool (`docs/lease-starves-pool.md`
      applies);
    - background reads and CD music.
    Each could be the next stop. Each would show its own page.

### Design 2 (a guard, not a fix): K-UI refuses a first heap call on a moved stack

- K-UI's record path would recognise, on the heap call's chain, a call to a
  routine that writes r15 and returns without restoring it. That covers
  MagForce's shape and UT's. Unless the reader admits that stack (UT's top
  window), K-UI refuses with a reason line instead of the BUILD-only page.
- **Cost** [estimate]: a K-UI change (game compatibility scope), a GUI
  build, `check_gui_lines.py`, a corpus run showing which programs change,
  and a delivery.
- **Risk:**
  - It makes nothing playable. MagForce E becomes refused again, and rule i
    is left with no admitted program in this corpus [count: only 697 is
    family 20].
  - A shape match can miss other ways of moving the stack [inference].

### Reach [count]

The scratch tracer `chain2.py` walks from each record's heap call back to
the entry through encoded calls. It scans every call made before the call
site, two levels deep, for writes to r15 other than push, pop and frame
moves. Every flag it raised outside MagForce was a literal-pool word,
checked by disassembly.

| Program | Heap call | Stack at the heap call | Window |
|---|---|---|---|
| 629 Kao E | `8C017C44` | E - `0x174` | IP (it played) |
| 630 Kao U | `8C017C44` | E - `0x174` | IP |
| 167 Conflict Zone E | `8C0AD80C` | E - `0x274` | IP |
| 168 Conflict Zone U | `8C0AD460` | E - `0x274` | IP |
| 283 Dragonriders E | `8C0874A4` | E - `0x64` | IP |
| 284 Dragonriders U | `8C0877E4` | E - `0x64` | IP |
| 748 MoHo E | `8C08BBCA` | E - `0x40` | IP |
| 697 MagForce E | `8C021C52` | `8C15BD48` (moved at depth `0x20`) | none: fault 11 |
| 698 MagForce U (no record today) | `8C021B46` | moved by the same routine at `8C048180`, called at `8C021B16` | none: would stop the same way |

- So the risk is not rule h's or rule i's. It is a property of one program
  pair. The stack check applies to every native launch whatever its exit
  family [code: `include/kui/native_top_stack.h:7-9`; the hook is shared].
- MagForce's exact routine (literal byte masked) is in 697 and 698 only,
  across the corpus's 428 program folders. Its 10-byte tail (`mov r7,r15`,
  three pops, `rts`) also appears in six other programs, which were **not
  followed**: The Nomad Soul (833) and Ready 2 Rumble Boxing (965, 966, 968,
  969, 973) [count]. Following them would show whether any admitted game
  outside families 19 and 20 stops the same way. Not done: it is outside
  this step.

## The console run that would settle what the host cannot

- None is needed for the cause.
- MagForce with CD music Off cannot isolate it. Every native reader's low
  hook applies the IP-window check [code]. So MagForce either stops the same
  way, if another reader admits it, or is refused, as before rule i [record].
- The run that settles the open questions is Design 1's reader: MagForce E
  with the same K-UI, Background New, CD music On and VMU Off.
  - Expected: the heap hook passes ("COLD 21 HEAP ALLOCATION BEGIN"), and
    the game reaches its menu with music.
  - Any later stop shows a page with its own code.
  - This run would also be the first console run of family 20's install
    path.

## Not measured

- The tracer does not emulate. It does not cover calls deeper than two
  levels or computed calls. Push counts are linear from each function's
  start to its call site.
- MagForce's hardware set-up `8C07A114` and its callees were not followed
  for GD requests or video changes. Neither matters to the conclusion.
- The control block's spare 8 bytes were read from the map only.
- No host run of `kui_native_owner_stack_ok` was made on `0C15BD48`. The
  predicate is plain from the source and the linked literals.
- The six programs with the routine's tail were not followed.

## Inputs [count]

| Program | Bytes | CRC32 | SHA-256 |
|---|---|---|---|
| 697 MagForce E | 537,376 | A367AE01 | afaae83a2631ee61fa0b157373d8094eeeb3f9dfe99fcf661edb7c325c6f3a0c |
| 698 MagForce U | 535,880 | FF1143D5 | 8daa659f15e1ad90bee424211cefc47bb7e4eda710ab7b74a4ab8f590e391ea3 |
| 629 Kao E | 841,440 | 34DF44D3 | d8fc7c2a2f1f77c87f604e0b2d570f614daeb34fa122ca6ab4df0f39f79250ef |
| 630 Kao U | 840,320 | BE7612A8 | e003ae47026181e8402c8e0a47a98032c19c6c8b8659d7b13ec277af6bbf9b6b |
| 167 Conflict Zone E | 2,471,228 | 4D50BD7C | ed93097a6708c77f78e69d22502c4af6f8e2cb420c408bdab674002ea5ea4a96 |
| 168 Conflict Zone U | 2,457,916 | CD25772F | 5faa0abac65de77c28b7aa12835ffecb31adc1b6191d3afbffe464f4671fd38c |
| 283 Dragonriders E | 1,138,972 | D46A8F32 | daedd7ecb72b6a07ca8ee04b197d62925d2fe5186afed22d32984e2a06828643 |
| 284 Dragonriders U | 1,140,092 | 87A4164C | b409c277321ac6da9957f1446f5b6999f4c278b1d93f5be0c5eb62e863df177c |
| 748 MoHo E | 1,144,604 | DBCC47E7 | b92844c015593dd13770737f602a133cc59f20bf860706e9577ae70405f7de7f |
| Reader `retail-native-cdda-2169b7ca8619.kui` | 363,500 | (payload A1C08D08) | a53928f78c318180afb0e0f546433140217465f7c7aa0620e9464c938b35b8da |
| Its `resident-sci.bin` | 15,868 | | 0aa15869f35647945246e53902c2894f95130d586a214cc1799fdf653c5b3c3d |

- These are original-backed host readings. No program ran on a Dreamcast
  for this diagnosis.
- Program bytes and disassembly stay in the scratchpad only.

## Scratch files (not in the repository)

The scratchpad root is
`/tmp/claude-0/-home-user-K-UI-NeXT/ab916df9-0d73-5544-8f98-7ed71687a0dd/scratchpad`.
Under it:

- `bdr/diag697/prog.dis`: the 697 program.
- `bdr/diag697/cz167.dis` and `cz168.dis`: Conflict Zone E and U.
- `bdr/diag697/resident-sci.dis`: the delivered SCI resident.
- `bdr/diag697/chain-*.txt`: the tracer's output, one per program.
- `bdr/diag697/tools/`: `scan_move.py`, `chain2.py`, `depth.py`,
  `r15w.py`.
- The record harness: `bdr/h/g3_c9_on`. Its corpus output is
  `bdr/runs/c9on-1ff.json`.
