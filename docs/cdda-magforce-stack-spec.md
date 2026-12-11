<!-- SPDX-License-Identifier: GPL-3.0-only -->
# MagForce Racing: the game's stack is in its own RAM (diagnosis confirmed, and the spec of the fix)

11 December 2026 (CST). Documentation only. The owner approved this step
on the strongest model at max effort. Nothing was built, no source file
was changed, and nothing ran on a console.

- **The problem.** MagForce Racing (PAL) stops with the CD music reader
  before the game appears (round 3, 9 December;
  [cdda-bd-round.md](cdda-bd-round.md)).
- **The base.** The accepted CD music reader `f44a296bc308`
  ([delivery and console result](cdda-wait-all-round-1-delivery.md);
  [accepted-progress.md](accepted-progress.md)). Its recipe is
  `e6a7c70c3103`'s plus `TOY_CDDA_WAIT_ALL=1`. K-UI stays `70cec325e38a`.
- **The earlier diagnosis.**
  [evidence/cdda-bd-round/diagnoses/magforce.md](evidence/cdda-bd-round/diagnoses/magforce.md)
  (10 December). Section 1 confirms it and corrects its fix sketch.
- **Evidence.**
  [evidence/cdda-magforce-stack-2026-12-11/](evidence/cdda-magforce-stack-2026-12-11/README.md):
  five scripts, their outputs, and the inputs by size and SHA-256.

Tags, one or more on every statement:
- [program]: the game's machine code, read privately from the owner's
  file. No game bytes are in the repository beyond one 20-instruction
  excerpt.
- [code]: this repository's source, or the accepted reader's linked files.
- [record]: the repository's documents and console evidence.
- [count]: measured on the host for this spec. The output file is named.
- [inference]: a conclusion drawn from the above.
- [design]: what this spec decides.
- [estimate]: a guess at size or cost.

## In short

- **The cause is confirmed.** MagForce's system set-up copies the stack
  into a 128 KiB array in the game's own cleared data and switches to it.
  It does this before the game's first heap call. At that call the stack
  pointer is `8C15BD48`. The reader's low heap hook admits a caller's
  stack only in two fixed ranges. It refuses this one with fault 11, and
  the page with only the build line follows. [program, code, count]
- **The fix is in the stage only.** [design]
  - Each launch gets a third range, the **game window**: from `0x100`
    above the loaded file's end up to the pool's start (or the stage's
    start, if that is lower). MagForce: `0C093420..0C600000`.
  - The hook's second check loads its range from two words. At the
    game's call, the stage's entry before the hook writes the game window
    into those two words. It does so only when the caller's stack pointer
    is inside the window and the low area has just been shown to be as
    armed. The hook then admits the stack with its own, unchanged code.
  - The stage's installer checks the stack against the same window, then
    puts the two linked words back.
- **Not changed:** both low readers (byte for byte, apart from the build
  label), the worker, the auxiliary, the lease, and K-UI. No new record
  field. [design]
- **Reach:** of the 426 programs, the stored start-up model puts two in a
  game window: MagForce E and MagForce U. No launch that passes the stack
  check today changes. [count]
- **Cost:** one code commit behind a new recipe switch, on the session's
  standard model at high effort. One console round of three discs.
  [estimate]
- **Open:** everything past the hook is new for MagForce on a console.
  See [Not established](#not-established).

## 1. The diagnosis, confirmed

### 1.1 What the console showed

- 9 December 2026: K-UI `1ea24df141e9`, CD music reader `2169b7ca8619`,
  Virtual VMU Off, Background loading New, CD music On. [record]
- The owner: "failed before it got out of bootstrap 2 (just showed the
  build number at the top)". There is no photo and no saved report.
  [record]
- Slot 006 holds only the launch record: `SURVEY 83 BUILD 2169b7ca8619`,
  `EXECCRC A367AE01 EXECBYTES 00083320`, `CLEAR 8C093320 8CE00000`,
  "(no report saved)". [record:
  `evidence/cdda-bd-round/console-2026-12-09/decoded.txt` 458-469]
- That record shows two things:
  - The stage loaded the owner's program whole. The file here has the
    same size and CRC32. [count: `program_facts.txt`]
  - The stage's leftover clear ran from the file's end, `8C093320`, to
    the stage's start, `8CE00000`. [record]
- Only the low reader's failure page shows the build line alone. The
  stage's and the worker's pages start with another line. [record: the
  10 December diagnosis, Q1]
- The hook that refused on 9 December is the accepted reader's hook byte
  for byte. Both later builds changed the low readers in the build label
  only. [record: `cdda-sci-route-rebind-round-1-delivery.md`; count:
  `literal_refs.txt`]

### 1.2 Where MagForce puts its stack, and when

All from the owner's `1ST_READ.BIN`: 537,376 bytes, CRC32 `A367AE01`,
loaded at `8C010000`, ending at `8C093320`. [program; count:
`program_facts.txt`]

1. The start-up code pushes PR (4 bytes). It clears `8C093320..8C273230`
   and `8C273230..8C284D78`. Its two copy loops are empty. It calls
   `main` at `8C016934`.
2. `main` pushes 12 bytes. It has three branches. Each one calls the
   system set-up at `8C021C0C`.
3. The set-up pushes 16 bytes. Its first call is the routine at
   `8C048420`, with r4 = `8C13BD88` + `1FFE0` = `8C15BD68`. At that call
   32 bytes are on the stack.
4. The routine is 20 instructions long:
   - It pushes three registers.
   - It copies every word from its stack pointer up to `8C00F400` (its
     one literal) to the same distance below r4.
   - It sets r15 to the copy, pops the three registers and returns.
5. The stack is now inside the array `8C13BD88..8C15BD88` (128 KiB). The
   array lies in the first range the start-up code cleared, above the
   file's end. Its end is `4A4278` bytes below the pool's start.
6. Back in the set-up, up to the heap call:
   - It sets SR's interrupt mask to 15.
   - It calls one routine that returns (`8C07A114`).
   - It calls the heap initializer: `jsr` at `8C021C52`, through the one
     word that names it (`8C021D18` = `8C07AE3C`).
   - No instruction on the way writes r15, and none branches.
7. At the heap call: r4 = `8C600000`, r5 = `00A00000` (the pool ends at
   `8D000000`), PR = `8C021C56`, and the stack pointer is **`8C15BD48`**.
   - That is for the entry stack `8C00F400`, which the relay gives.
   - For the lowest entry stack the relay admits, `8C00E054`, it is
     `8C15A99C`. [record for the relay's range:
     `cdda-unreal-stack.md`, section 3]
8. The F-1 study's stored start-up model ran this start-up code on the
   host. It reaches the initializer with the same r4, r5, PR and stack
   pointer, and with SR's interrupt mask at 15. [count:
   `model_stacks.txt`]

This happens on every start. One word names the routine, one instruction
loads that word, and no branch reaches the routine. The same holds for
the set-up (one word, loaded in `main`'s three branches) and for the
initializer's word. [program]

### 1.3 Which check refuses it

The low heap hook (`src/loader/vmu_maple_observe_boot.S`) checks the
first call before it calls the game's initializer. [code]

| Check | The record expects | MagForce's call | Result |
|---|---|---|---|
| Status armed | 1 | 1: armed in the relay, and this is the first call [inference] | Passes |
| r4, the pool's start | `8C600000` | `8C600000` | Passes |
| r5, the pool's size | `00A00000` | `00A00000` | Passes |
| PR | `0C021C56` | `8C021C56` | Passes |
| Stack in the IP window `0C008100..0C00F400` | | `0C15BD48` | No: the second check is tried |
| Stack in the second window `0CFF0100..0D000000` (the top of RAM) | | `0C15BD48` | No: **fault 11** |

- **Every refusal of the hook ends the same way:** status 5, error 11,
  then the low reader's failure routine. The page does not say which
  check refused. That it was the stack check follows from the program:
  the call's r4, r5 and PR are the record's, so the stack is the one
  check left. [code, program]
- The accepted reader's linked hook was run in the repository's SH model
  at `0C15BD48` and `0C15A99C`: 18 runs each (two register seeds, three
  interrupt masks, three address aliases). Every run ends with status 5
  and error 11, and nothing is called. With the same call, the model
  admits the IP window's two ends and Unreal Tournament's stack. [count:
  `hook_model.txt`, part A]
- Before the hook, the stage's put-back entry runs. With the stack
  outside both windows it restores the hooked slot, records the outcome
  STACK, puts nothing back and jumps to the hook. [code:
  `include/kui/stage_hook_putback.h`, `kui_native_hook_putback_run`]
- After fault 11 the hook jumps to the low reader's failure routine.
  Nothing is installed, so that routine draws the blue page with the
  build line alone. [code; record: the 10 December diagnosis, Q1]

### 1.4 What else stands in the way

- **The installer's own check.** If the hook had admitted the stack, the
  stage's installer would have stopped with its page 5. It tests the
  same two windows (`kui_native_owner_stack_ok`). [code]
- **Nothing else at the call.** The record's pool and return address
  match the call. Across all 221 programs that K-UI gives a record, the
  stored model finds no call with another pool or return address.
  [count: `model_stacks.txt`]
- **Rule i is not the cause.** Its stage pre-arm ran and passed: a
  failure there shows the stage's page 2 with detail `0x48`, not the
  build line alone. [inference; record: the 10 December diagnosis]
- **The worker's check at a second heap start** applies to eight
  reviewed images. None has MagForce's size. [code:
  `include/kui/native_heap_restart.h`; count: `model_stacks.txt`]

### 1.5 The 10 December diagnosis: what holds, what is corrected

It holds on every point of cause: the routine, the stack's address and
range, the hook's checks, the page, and the reach inside exit families 19
and 20. [program, code, count]

Its fix sketch ("Design 1") is corrected here:

| The sketch said | This spec |
|---|---|
| Change the SCI low hook: load the second range from the control block's 8 spare bytes | **No low reader change.** The stage sets the hook's two existing words for the one call ([2.3](#23-at-the-games-call)). The low readers keep their bytes |
| "The stage writes the top window or the BSS window at arming" | It cannot be chosen at arming. The caller's stack pointer is known only at the call, and one pair of words cannot hold both ranges. The choice is made at the call, by the stage's entry before the hook |
| Change both stage installer checks | Only the pool installer, and only for a launch hooked through the game's own initializer slot. The two reviewed plans, one of which uses the arena installer, are left as they are ([2.4](#24-the-installer)) |
| Change the worker's check at a second heap start | Not needed: no reviewed row is a game-window program. The worker has 4 bytes free and is not touched |
| Bounds from K-UI's record (image extent, pool) | The low bound comes from the stage's own leftover clear: the loaded file's end. The pool comes from the record. No new record field |
| Six programs with the routine's ending "were not followed" | Followed in the stored model: all six make their first heap call in the IP window ([3.1](#31-the-426-programs)) |
| "428 program folders" | The bundle and the stored model hold 426 [count] |
| Read on reader `2169b7ca8619` | Read again on the accepted `f44a296bc308`: the same hook bytes |

## 2. The design

### 2.1 The idea

- A stack inside the game's own RAM is safe for the reader when it lies
  where nothing of K-UI's is: above the loaded file, and below the pool
  and the stage. [inference]
- The stage already holds every fact that range needs. [code]
- The hook's second check already compares the stack pointer with two
  words. Today they hold the top window, for every launch. [code]
- So, for the one armed call, the stage sets those two words to this
  launch's game window, when and only when the caller's stack pointer
  lies in it. The hook's own compare then does the admitting. [design]

### 2.2 The game window

Physical addresses. A stack pointer may be in any address alias.

| | Value | From |
|---|---|---|
| Low end | The loaded file's end + `0x100`, rounded up to 4 | `leftover_clear_begin`: what this launch's leftover clear wrote down as its start (`KUI_RETAIL_EXEC_ADDRESS` + the loaded bytes) [code: `src/loader/retail_stage.c`] |
| High end | The lower of the pool's start and the stage's start | `native_call.entry_begin` (K-UI's record, checked by the stage); `leftover_clear_end`, which must equal `KUI_RETAIL_STAGE_ADDRESS` (`0CE00000`) |

A launch has **no game window** when any of these holds: [design]
- the leftover clear's recorded start is not above the program's load
  address, or is not below its recorded end;
- its recorded end is not the stage's start;
- the record's pool does not lie inside RAM (start, and start + size);
- the low end would be above the high end;
- the launch uses the other low reader (not the SCI route);
- the launch is bound to one of the two reviewed plans
  (`native_fixed`). There the hooked call is a borrowed start-up call,
  and the recorded range is a reviewed arena, not a pool the game's own
  call names:
  - the fixed-call plan (Crazy Taxi 2 US): the game's unused allocator
    is initialized in the arena;
  - the arena plan (The House of the Dead 2 US): the arena is the whole
    lease.

  [code: `src/core/vmu_native_heap.c`, `fixed_plans` and `arena_plans`;
  `vmu_native_heap_probe_stage.c`, `native_fixed`]

A stack pointer is **in the window** when it is 4-aligned and lies from
the low end to the high end, both included. That is the existing test,
`kui_native_stack_in`. [code, design]

Why these bounds: [inference from code]
- **Low end.** The hook pushes SR (4 bytes) below the caller's stack
  pointer, and later a 52-byte frame. `0x100` keeps both above the loaded
  file. The IP window and the top window keep the same `0x100`.
- **The loaded file's end, not the record's extent.** The stage may
  later count a shorter program ("VERIFIED RECLAIMED EXECUTABLE SUFFIX").
  The clear's start stays at the full loaded end, which is the higher and
  safer bound.
- **High end.** The lease is taken from the pool's bottom, and the stage
  starts at `0CE00000`. A stack pointer at or below both has the lease,
  the worker, the auxiliary, the stage and the installer's stack above
  it. The stack grows down, away from them.
- **No pool-end rule.** The top window needs the pool to end below the
  stack. A game window lies below the pool's start, wherever the pool
  ends.
- **What lies inside the window.** Only memory that the relay cleared
  and that K-UI then left alone: the game's own data and work memory.
  The low reader ends at `0C007E90` and the IP window at `0C00F400`,
  both below the program's load address `0C010000`.

Worked values: [count: `window_rule.txt`, `program_facts.txt`]

| Launch | File's end | Pool | Game window | Stack at the heap call |
|---|---|---|---|---|
| MagForce E (697) | `0C093320` | `0C600000` + `A00000` | `0C093420..0C600000` | `0C15BD48`: `C8928` above the low end, `4A42B8` below the high end |
| MagForce U (698) | `0C092D48` | `0C600000` + `A00000` | `0C092E48..0C600000` | `0C15B768` |
| A pool that starts `0xFC` above the file | | | None | |
| A pool inside the loaded file (Centipede U) | `0C33D944` | `0C31D960` | None | |

The reference model of this rule is
`evidence/cdda-magforce-stack-2026-12-11/window_rule.py`. The
implementer's host test must agree with it. [design]

### 2.3 At the game's call

The hooked slot leads first to the stage's put-back entry
(`kui_native_hook_putback`), then to the low hook. The entry blocks
interrupts, stores the caller's stack pointer, switches to the
installer's stack and calls its C part. It writes nothing on the
caller's stack. [code]

The C part, `kui_native_hook_putback_run`, with the switch on: [design]

1. **As today:** it restores the hooked slot and reads it back.
2. **The window choice.** If the caller's stack pointer is in this
   launch's game window, the put-back runs with that window. Otherwise
   it runs with today's choice (the top window if it holds the stack
   pointer, else the IP window).
3. **As today:** the put-back's own rules run
   (`include/kui/stage_hook_putback.h`, unchanged). They compare the low
   area with the copy taken at the end of the relay, in RAM and in the
   CPU's view, and put back what differs.
4. **New, only for a stack pointer in the game window,** in a separate
   function (working name `native_game_stack_set`):
   - The put-back's outcome must be INTACT or RESTORED. Either one means
     every code word of the low reader equals the copy, and the copy
     passed its checksum. Any other outcome stops the launch on the
     stage's page.
   - The hook's two words must hold their linked values, the top window
     (`0CFF0100`, `0D000000`), in RAM and in the CPU's view. If not, the
     launch stops.
   - It writes the game window's low and high end into the two words,
     through the cached address the hook reads them by.
   - It publishes each word's cache line (`native_publish`: an `ocbp`,
     as the stage does for the slot).
   - It reads both words back, in RAM and in the CPU's view. If either
     differs, the launch stops.
5. **As today:** the entry restores the registers and SR and jumps into
   the low hook.

The low hook then runs as linked. Its second check loads the two words
and finds the stack pointer between them. It goes on exactly as for the
top window: the game's initializer on the game's stack, the 52-byte
frame, the installer. [code]

Why the order matters: [code, inference]
- The hook loads the two words as data, through the operand cache. No
  instruction changes, so the instruction cache plays no part.
- The put-back has just compared every code word of the low area, in
  RAM and in the CPU's view. The pair's whole cache line is code and
  literals (`8C0074E0..8C0074FF`), so it is among them. That line is
  therefore not stale when the two words are written, and publishing it
  writes back only what RAM already holds, plus the two words. [code:
  `kui_putback_run`; count: `literal_refs.txt`]
- The game window and the two fixed windows do not overlap: the window
  lies above the program's load address `0C010000` and at or below the
  stage's start `0CE00000`. So a stack pointer in the game window can
  pass the hook only through the two words as set here.

In the SH model, the accepted reader's linked hook with the two words
holding MagForce E's window: [count: `hook_model.txt`, parts B and C]
- admits `0C15BD48`, `0C15A99C` and both ends of the window, in three
  aliases;
- still admits the IP window's two ends;
- refuses with fault 11: 4 bytes outside either end, a pointer in the
  loaded file, in the lease, in the stage and at the top of RAM.

The stops of step 4 are `native_report(2, detail)` on the stage's own
page. Working values for the detail: [design]

| Detail | Meaning |
|---|---|
| `4753000n` | The put-back's outcome was n, not INTACT (1) or RESTORED (2): 4 the copy failed its checksum, 5 a second entry |
| `47530010` | The hook's two words did not hold their linked values |
| `47530011` | The game window did not read back after the write |
| `47530012` | (installer) the two words did not hold the game window |
| `47530013` | (installer) the linked values did not read back |

### 2.4 The installer

`kui_vmu_observe_stage_install`, the pool installer: [design]

- Before its page-5 condition it asks one new question: is the recorded
  entry stack pointer in this launch's game window? The answer comes
  from the same stage facts as in 2.3, computed again.
- Its page-5 condition becomes: the return address is the hooked one,
  **and** (the stack pointer is in the game window **or**
  `kui_native_owner_stack_ok` holds, as today), **and** the
  pre-allocation passes. The call of `kui_native_owner_stack_ok` and its
  refusal block stay as they are.
- After that condition, for a game-window stack only (working name
  `native_game_stack_unset`): the two words must hold the game window;
  it writes the linked values back, publishes and reads back. A failure
  stops with the details above.
- So the hook's two words hold a game window only from the entry before
  the hook until the installer has checked the stack. Nothing reads them
  later in any case: the hook's status is armed once, in the relay, and
  a later entry fails its status check first. [code]

The two reviewed plans keep today's behaviour for every stack pointer:
[code; count: `model_stacks.txt`]
- `native_arena_install`, the arena installer, is not changed. It serves
  the arena plan's one image.
- The fixed-call plan's one image uses the pool installer. It has no
  game window, so the installer's new question is always answered no.
- Neither image is in the bundle.

Time Stalkers' deferred clear wraps the same installer. Its own check
admits the IP window only, for one exact image, before the hook. It is
not changed. [code: `src/loader/vmu_native_preclear_stage.inc`]

### 2.5 What is proved before it is trusted

| When | What | By |
|---|---|---|
| At the build | The two words: one aligned word of each top-window value inside the hook, adjacent; each loaded by exactly one instruction of the whole reader (every halfword read as code), both in the hook's second check | A new generator, from the linked `resident-sci.elf` ([2.8](#28-the-switch-and-the-files)). It refuses otherwise, and the build fails |
| At the build | The values the generator found are the header's top-window constants | A static check in the stage |
| At the build | The window's layout facts: the program's load address is above the IP window; the `0x100` covers the hook's 4 and 52 bytes; the stage's start is below the top window | Static checks in the stage |
| On the linked files | All of [4.3](#43-linked-checks) | The new test, the put-back test as it is, and the top-stack test's linked checks through the new test |
| In the relay | The low area as armed | The stage's copy and its checksum (today's put-back) |
| At the call | The leftover clear ran with the expected bounds; the record's pool is in RAM; the route is SCI; no reviewed plan | The window's own conditions |
| At the call | The caller's stack pointer is aligned and inside the window | `kui_native_stack_in` |
| At the call | The low area is as armed, now | The put-back's outcome |
| At the call | The two words hold the linked values, then the window | The pre-check and the read-back, each in RAM and in the CPU's view |
| By the hook | r4, r5 and PR are the record's | The hook's unchanged checks. So the pool the window was made from is the pool of the call |
| In the installer | The stack pointer again; the two words; the linked values back | 2.4 |

For the accepted reader the facts of the first row hold today: [count:
`literal_refs.txt`]
- the pair is at `8C0074E4` and `8C0074E8`, in one cache line;
- it is loaded at `8C0074AC` and `8C0074B2` only;
- no word load and no `mova` in the reader reaches it;
- no word in either low reader, the worker, the auxiliary or the stage
  names either address.

### 2.6 What is never done

[design]
- **No bound comes from the game at run time.** The game supplies only
  its stack pointer, and that is compared, never used as a bound.
- **No window covers** the loaded file, the pool or the lease, the
  stage, the relay stack or the low area.
- **The two words are never written** without the put-back's proof, the
  pre-check and the read-back. No other word of the low reader is
  written, beyond what the put-back restores today.
- **The game's stack is never moved,** and nothing but the hook's own
  4-byte push and 52-byte frame is written on it.
- **No title is named.** There is no table entry, no image hash and no
  K-UI flag for MagForce.
- **The other low reader's route** gets no window: its hook has no
  second check.
- **The two reviewed plans** get no window.
- **An unaligned stack pointer** is never admitted. The hook itself does
  not test alignment; the stage's two tests do, before and after it.

### 2.7 Where the reader depends on the game's stack

At the first heap call, in the accepted reader. [code]

| Place | What it does with the stack | Change |
|---|---|---|
| Put-back entry (stage) | Stores the caller's stack pointer; writes nothing on that stack | No |
| Put-back C part (stage) | Chooses the window that holds the stack pointer; outside it, puts nothing back | Yes: 2.3 |
| Low heap hook, SCI reader | Pushes SR below the stack pointer; refuses outside the IP window and the two-word window; later pushes and publishes 52 bytes | No source or byte change. The stage sets its two words for the one call |
| Low heap hook, other low reader | IP window only | No |
| Pool installer (stage) | Page 5 outside the IP window, or the top window with its pool rule | Yes: 2.4 |
| Arena installer (stage) | The same, for the arena plan's one image | No |
| Fixed-call trampoline (stage), for the two reviewed plans | Pushes PR, r0 and r1 on the caller's stack around the borrowed call | No |
| Time Stalkers' deferred clear (stage) | Its own IP-only check, one exact image | No |
| Worker, a second heap start (eight reviewed images) | `kui_native_owner_stack_ok`; its own stop | No |
| Exit page's stack capture (worker) | Diagnostic reads, bounded by RAM | No |
| Worker, auxiliary and low reader at run time | No other test of the game's stack pointer against a window | No |

These are all the uses of the two windows in the sources.

### 2.8 The switch and the files

A new recipe switch, working name `TOY_GAME_STACK`, in
`Makefile.vmu-native-toy-suite`. [design]
- `TOY_GAME_STACK=1` defines `KUI_NATIVE_GAME_STACK=1` for the stage's
  objects only. Not for the SCI hook's object, not for the worker, not
  for the auxiliary.
- It needs `TOY_TOP_STACK=1`: the second check exists only there.
  [code: the Makefile's chain of requirements]
  - That switch needs `TOY_HOOK_PUTBACK=1`, which needs
    `TOY_LEFTOVER_CLEAR=1`. So the put-back and the clear's two recorded
    bounds are in every build that has the new switch.
  - `TOY_HOOK_PUTBACK=1` cannot be built with `TOY_LOW_CHECK=1`. So the
    one other code that compares the low area inside the installer is
    never in the same build.
- With it off, every source builds today's bytes. `toy-suite-config`
  gets its line only when the switch is 1, as `TOY_WIRE_TICK` does.
- The new recipe is the accepted one plus `TOY_GAME_STACK=1`.

A sketch of the Makefile block, on the pattern of `TOY_TOP_STACK`'s:

    ifeq ($(TOY_GAME_STACK),1)
    ifneq ($(TOY_TOP_STACK),1)
    $(error TOY_GAME_STACK is built on the top-stack reader: it needs TOY_TOP_STACK=1)
    endif
    $(STAGE_OBJ): private FLAGS += -DKUI_NATIVE_GAME_STACK=1
    $(BUILD)/game_stack_symbols.h: $(BUILD)/resident-sci.elf tools/game_stack_symbols.py
    	python3 tools/game_stack_symbols.py $(BUILD)/resident-sci.elf $@
    $(BUILD)/stage/src/loader/vmu_native_heap_probe_stage.o: include/kui/native_game_stack.h $(BUILD)/game_stack_symbols.h
    else ifneq ($(TOY_GAME_STACK),0)
    $(error TOY_GAME_STACK must be 0 or 1)
    endif

| File | Change |
|---|---|
| `Makefile.vmu-native-toy-suite` | The switch, its two requirements, the generated header's rule |
| `include/kui/native_game_stack.h` (new, working name) | The window's two ends as two pure functions, the two "none" cases and the put-back's choice, shared with the host test. `include/kui/native_top_stack.h` is not changed |
| `tools/game_stack_symbols.py` (new, working name) | The generator of 2.5: reads `resident-sci.elf`, proves the pair, writes its address and the two values it found into `game_stack_symbols.h` in the build folder. `tools/hook_putback_symbols.py` is not changed |
| `src/loader/vmu_native_heap_probe_stage.c` | Under `#if KUI_NATIVE_GAME_STACK` only: the window from the stage's facts, the put-back's choice, the set and unset functions, the installer's question, the static checks, the marker `__kui_native_owner_stack_game_stage` |
| `tests/test_native_game_stack.py` (new, working name) | [4.2](#42-host-tests) and [4.3](#43-linked-checks) |

Not changed: `src/loader/vmu_maple_observe_boot.S`,
`include/kui/stage_hook_putback.h`, `include/kui/native_top_stack.h`,
`src/loader/native_heap_restart_worker.inc`, every worker and auxiliary
source, every K-UI source, and the two existing tests.

The generator refuses, and so the build fails, unless all of these hold
in the linked `resident-sci.elf`: [design]
- The reader carries the SCI hook's top-window marker,
  `__kui_native_owner_stack_top_hook`.
- Inside `kui_vmu_observe_heap_hook` there is exactly one run of six
  instructions of this shape: a PC-relative long load, `cmp/hs`, `bf`,
  a PC-relative long load, `cmp/hi`, `bf`. Its first branch leads to
  `mov #11,r1`. That is the second check. (The IP check differs: its
  second branch is `bt`.)
- The two loads name two adjacent, 4-aligned words inside the hook.
- In the whole reader, with every halfword read as an instruction, no
  other PC-relative load (long or word) and no `mova` names either
  word.
- No word of the reader holds either word's address, in any of the three
  address aliases.

It then writes the first word's address and the two values it found.
The stage checks the two values against `KUI_VMU_NATIVE_TOP_STACK_LOW`
and `KUI_VMU_NATIVE_TOP_STACK_HIGH` with `_Static_assert`.

A sketch of the header. The implementer may shape it otherwise, as long
as the host test agrees with the reference model: [design]

    #define KUI_NATIVE_GAME_STACK_MARGIN UINT32_C(0x100)
    /* The window's low end, or 0xffffffff: no stack pointer is above it. */
    static inline uint32_t kui_native_game_stack_low(uint32_t clear_begin,uint32_t clear_end) {
        uint32_t c=clear_begin&UINT32_C(0x1fffffff),e=clear_end&UINT32_C(0x1fffffff);
        if(c<=(KUI_RETAIL_EXEC_ADDRESS&0x1fffffffu) || c>=e ||
           e!=(KUI_RETAIL_STAGE_ADDRESS&0x1fffffffu)) return UINT32_C(0xffffffff);
        return (c+KUI_NATIVE_GAME_STACK_MARGIN+3u)&~UINT32_C(3);
    }
    /* The window's high end, or 0: no stack pointer is below it. */
    static inline uint32_t kui_native_game_stack_high(uint32_t clear_end,uint32_t pool,uint32_t bytes) {
        uint32_t e=clear_end&UINT32_C(0x1fffffff),b=pool&UINT32_C(0x1fffffff);
        if(e!=(KUI_RETAIL_STAGE_ADDRESS&0x1fffffffu) || b<UINT32_C(0x0c000000) ||
           b>=UINT32_C(0x0d000000) || bytes>UINT32_C(0x0d000000)-b) return 0u;
        return b<e?b:e;
    }

In the stage: [design]
- One function gives this launch's window. It returns "none" for a
  launch bound to a reviewed plan (`native_fixed` is set) and for the
  other low reader (`kui_native_reader_uses_sdk(manifest.reader)` is
  false). Otherwise it calls the two functions above with
  `leftover_clear_begin`, `leftover_clear_end`,
  `native_call.entry_begin` and `native_call.entry_bytes`. These are
  plain stage variables, set before the relay ended. The installer reads
  the record the same way today.
- The two "none" cases belong in the shared header as well, so that the
  host test covers them as the reference model does (`sci`, `plan`).
- So does the put-back's choice, as one more inline function: the game
  window when it holds the stack pointer, else what
  `kui_native_putback_window` gives today. Then the host cases of
  [4.2](#42-host-tests) run the stage's own rule, not a copy of it.
- The two header functions should also exist out of line in the stage
  (`noipa`), with register arguments only. Then the linked test can run
  their bodies in the SH model, as `tests/test_native_top_stack.py` does
  for the two existing predicates.
- The set and unset functions are `noipa`, each called from one place.
- In the installer, ask the game question first and keep today's call
  second:

      if((c->original_pr&1u) || pr!=native_hook_return() ||
         (!in_game && !kui_native_owner_stack_ok(c->entry_sp,c->heap_begin,c->heap_bytes)) ||
         !kui_vmu_native_heap_preallocate(&lease,native_read,NULL,1u))
          native_report(5u,c->entry_sp);
      if(in_game) native_game_stack_unset(...);

  `in_game` is worked out before the `if`. In that order the compiled
  call most likely keeps the shape the existing linked test looks for:
  the predicate's one load, its three arguments, the call, the test of
  its result, and the refusal straight after. [inference]
- In `kui_native_hook_putback_run`, keep today's statement order. Add
  the window choice where `kui_native_putback_window` is called today,
  after the slot's restore. Add the call of the set function at the two
  ways out: where the function returns for an outcome other than
  RESTORED, and after the RESTORED path's last statement. The RESTORED
  path's own compare (`kui_putback_left`) must come before the write.
- The put-back block stays 76 bytes and the copy 4,004 words. Nothing is
  added at arming or in the relay.

### 2.9 Room

| Where | Today | The change |
|---|---|---|
| SCI low reader | 4 bytes free: linked bytes end `8C007DFC`, variables start `8C007E00` [count: `literal_refs.txt`] | 0 bytes. The same file apart from the label |
| Other low reader | 12 bytes free [count] | 0 |
| The hook's resume offset | `0xA4` in both low readers [count] | The same |
| Control block and heap original | 56 and 32 bytes, 8 bytes of padding between [count] | 0. The padding is not used |
| Worker | 4 bytes free [record: `cdda-f1-pool-table.md`] | 0 |
| Auxiliary | Image 30,656 bytes, record 2,688 [record: `cdda-wait-all-round-1-delivery.md`]. Its front page used `0x77C` of `0x1000` on `e6a7c70c3103` [record: `cdda-sci-route-rebind-round-1-delivery.md`]; not measured again on the accepted reader | 0 |
| Put-back block and copy | 76 bytes; 16,016 bytes [count] | 0 |
| Lease | `0x47000` [code: `include/kui/vmu_native_background.h`] | 0 |
| Stage | Binary ends `8CE56BAC` (limit `8CF00000`); memory ends `8CED4FA8` (limit `8CFE0000`) [count; code: `src/loader/retail_stage.ld`] | About 400 to 550 bytes of code [estimate]. **The stage's end moves** |

- The stage has room to spare. What its growth costs is one comparison:
  K-UI places games by the stage's end, so the placement of the 426
  programs is run at the old and the new end
  ([4.5](#45-k-ui-vga-placement-and-the-standing-tests)). [record: the
  same step in the two rounds before]
- Nothing was compiled. The sizes are estimates.

### 2.10 The lease, and the memory the game can reach

MagForce E at its first heap call: [program, code, count]

| Range | What |
|---|---|
| `8C004000..8C007E90` | The low reader, its variables and guard |
| `8C008100..8C00F400` | The IP window. The game has left this stack |
| `8C010000..8C093320` | The loaded file |
| `8C093320..8C284D78` | The game's cleared data. The stack array is `8C13BD88..8C15BD88` |
| `8C093420..8C600000` | The game window |
| `8C15BD14..8C15BD48` | The hook's 52-byte frame. Its SR push is at `8C15BD44` |
| `8C600000..8D000000` | The game's pool, 10 MiB |
| `8C600000` upward | The lease: `0x47000` bytes and its headers, from the pool's bottom |
| `8CE00000..8CED4FA8` | The stage, used until the installer returns. The installer's stack is `8CE5B000..8CE6B000` |

- **The stack and the lease cannot meet.** The stack array ends `4A4278`
  bytes below the pool's start, and the stack grows down. [program]
- **A stack that runs out** runs into the game's own data below the
  array, as it would without the reader. [inference]
- **What the reader adds on the game's stack:** 4 bytes during the
  hook's checks, then 52 bytes after the game's initializer has
  returned. Both lie below the stack pointer. [code]
- **Later,** no reader code tests the game's stack pointer, except the
  worker's check for the eight reviewed images. [code:
  [2.7](#27-where-the-reader-depends-on-the-games-stack)]
- **The lease.** It is 2.8% of MagForce's pool. K-UI's three pool
  checks pass: the pool does not overlap the program, it is not too
  small for the lease, and it does not meet the reader's memory. The
  stage's placement check passes on the host. [count: the corpus row]
- **Not known:** how much of its pool MagForce asks for in play. A game
  that fills its pool can hang later with no reader page
  ([lease-starves-pool.md](lease-starves-pool.md)). [record]

### 2.11 K-UI does not change

- Every input is in the stage already: the loaded file's end, the
  stage's start, the record's pool, the route and the plan flag. There
  is no new record field. [code, design]
- K-UI `70cec325e38a` gives MagForce E its record through rule i
  (`7b22fd20`). `python3 tools/check_gui_lines.py --installed-has
  7b22fd20` passes. [count: run 11 December with `--no-fetch`]
- So the delivery is the reader alone. `docs/gui-lines.json` is not
  changed. [design; record: AGENTS.md, "One K-UI for every thread"]

### 2.12 Considered and not chosen

[design]
- **A hook that reads its second range from the control block** (the 10
  December sketch). It changes the SCI low reader's code, which has 4
  bytes free; the control block's layout, which every native reader
  shares; and the resident entries the stage tabulates. The stage would
  still have to choose the range at the call. The chosen design gets the
  same result with no low reader change.
- **Entering the hook past its stack check.** The stage would have to
  repeat the hook's first half (its stores and its SR push) and jump
  into the middle of it. The chosen design lets the hook's own code do
  the admitting.
- **A wider fixed range for every launch.** One range from above the
  file to the end of RAM would cover the pool, the lease and the stage.
- **A K-UI record field naming a title's stack.** It is a title entry
  and a K-UI change, and the stage needs neither.
- **K-UI refusing such programs** (the 10 December "Design 2"). It makes
  nothing playable.
- **Leaving the game window in the two words.** Nothing would read them
  again. Putting the linked values back costs one small function and
  leaves the low reader as linked for anything that compares it later.
- **A zero-size symbol in the hook's source for the pair's place.** It
  touches a source every native reader builds. The generator reads the
  linked reader and touches none.

### 2.13 Limits

[design, inference]
- **The stack pointer is checked, not the stack's top.** That is so for
  the two windows of today as well. A game whose live frames reached
  above its pool's start would have its own initializer write into them.
- **A stack above the pool** (but below the stage) stays refused, with
  the build-line page as today. No program of the bundle has one.
  [count: `model_stacks.txt`]
- **A stack inside the loaded file** stays refused. Centipede U is the
  one such program in the bundle. Its pool starts inside its file, and
  K-UI refuses that before any reader runs. [count; code:
  `src/apps/games_native_cache.inc`]
- **The other low reader's route** stays as it is. The corpus rows put
  17 programs on that route, none with a K-UI record. For 46 programs
  the rows name no route; five of those have a record (Soul Reaver's
  five programs), and their first heap call is in the IP window.
  [count: the corpus rows, the stored model]
- **A second heap start on a game-window stack** stays the worker's
  stop. A future reviewed row for such a program would need the window
  in the worker, which has 4 bytes free.
- **Page 5 has three causes** (return address, stack, pre-allocation)
  and shows one detail, the stack pointer. That is today's page; this
  spec does not split it.

## 3. Reach

### 3.1 The 426 programs

No count was run for this spec, and the design does not depend on one:
the stored start-up model already holds each program's stack pointer at
its first heap call. `model_stacks.py` reads that model and K-UI's stored
corpus rows. [count: `model_stacks.txt`]

| Stack at the first heap call | Programs | With a K-UI record | Under the design |
|---|---|---|---|
| IP window | 341 | 207 | As today |
| Top window | 10 | 4 | As today |
| Game window | 2 | 1 | **Changed: admitted** |
| Inside the loaded file | 1 | 1 | As today: refused |
| The model did not reach the call | 42 | 8 | See below |
| No allocator initializer found | 30 | 0 | |

- **A record is not yet an admission.** K-UI also refuses a pool that
  overlaps the program, is too small for the lease, or meets the
  reader's memory. MagForce E passes all three. [code; count]
- **The two that change** are MagForce E (697, with a record) and
  MagForce U (698, no record).
- **The ten in the top window** keep their outcome. The four with a
  record go on: Sega Extreme Sports E and J, Xtreme Sports U and Unreal
  Tournament E. Of the six without one, Pia Carrot 2.5 would go on;
  Star Wars Demolition E and U and the three Vigilante 8 programs would
  stop at page 5, because their pools end at `8CFFC000`, above the
  relay stack. [count]
- **The six programs with the routine's ten-byte ending** (The Nomad
  Soul, five Ready 2 Rumble programs) make their first heap call in the
  IP window. [count]
- **The reader's reviewed exact images.** Seven of the eight
  second-heap-start images are in the bundle: six make their first call
  in the IP window and one, Unreal Tournament E, in the top window. The
  eighth and the two plans' images are not in the bundle. None of the
  three tables has MagForce's size. [count]
- **The eight with a record that the model did not follow** are The
  Grinch E and U, MTV Sports Skateboarding E and U, Toy Ranger J, Toy
  Commander E and U and Toy Racer E. Where their stacks are is not
  known from the model.
- **What holds without the model:** for every stack pointer that is not
  in a launch's game window, the designed reader does what today's does.
  Inside a game window, today's outcome is always the stop at the hook.
  The reference model checks this over about 100,000 stack pointers for
  each of 12 pools: 0 exceptions. [count: `window_rule.txt`]
- So the design can turn a stop at the hook into a launch that goes on.
  It cannot change a launch that passes the stack check today.
  [inference]

All 13 programs outside the IP window are on the SCI route. [count]

### 3.2 The US disc

- MagForce Racing (US, T40208N, program 698): 535,880 bytes, CRC32
  `FF1143D5`. It has the same routine at `8C048180` and the same set-up.
  Its stack pointer at the heap call is `8C15B768`, and its pool is the
  same. [program; count: `program_facts.txt`]
- K-UI gives it no record today: its exit shape is not rule i's.
  [count: the corpus row]
- If K-UI ever admits it, its stack will be inside its game window
  `0C092E48..0C600000`, and the linked hook admits it there in the
  model. [count: `hook_model.txt`, part C]
- Nothing else about it is established.

### 3.3 Every other reader's bytes

- The change sits behind a switch that only the CD music recipe can
  set, and behind one macro in a stage source other readers also build.
  With the macro undefined the source is today's. [design]
- The proof is the byte comparison of
  [4.4](#44-bytes): the control, the installed New `f8807cb16561`, Test
  84's `4abc63b0cc58`, the physical root and the 24 Windows CE recipes,
  before and after the code commit.
- Inside the new CD music reader, both low readers, the worker and the
  auxiliary must differ from the accepted reader's in the label only.

## 4. The implementer's checks

By the owner's standing request of 5 December: these checks and one
independent read. Anything more is asked for first. **No mutation
testing** (the owner's word of 8 December).

### 4.1 Commits

1. **The game window:** the switch, the header, the generator, the
   stage's code, the new test. One behaviour change.
2. **The reader-inputs record:** `reader_inputs_sha256` in
   `config/distribution.json`
   (`python3 tools/stage_distribution.py --print-reader-inputs`), in its
   own commit as before.
3. **Evidence and the delivery record:** documentation only.

Before commit 1, verify Main's head and merge it if it moved (AGENTS.md,
"VGA in native reader tests").

### 4.2 Host tests

Authored models. They are not console runs.

- **The rule.** The header's two functions, compiled for the host,
  against the reference model's rule
  (`evidence/cdda-magforce-stack-2026-12-11/window_rule.py`): its 12
  cases, the no-window cases, and its sweep with the one property of
  [3.1](#31-the-426-programs). Each stack pointer in three aliases, with
  an unaligned neighbour.
- **The put-back's choice,** on the pattern of the existing `PUTBACK`
  cases in `tests/test_native_top_stack.py`:
  - MagForce's stack pointer with its window, low area intact: INTACT;
  - the same with a damaged code word: RESTORED, and the word is back;
  - the same stack pointer when the launch has no window: STACK, as
    today;
  - a stack pointer in the IP window and one in the top window: as
    today.
- **The existing host cases** test `include/kui/native_top_stack.h`
  and `include/kui/stage_hook_putback.h`. Neither header changes, so
  those cases are no check of this change. The put-back test's host
  part still runs, with its linked part ([4.3](#43-linked-checks)).

### 4.3 Linked checks

On the new build (`--build`). The new test:

- **Markers.** The stage carries `__kui_native_owner_stack_game_stage`.
  The SCI hook's and the other low reader's markers are as today.
- **The pair.** The address in the generated header is the one the
  linked `resident-sci.elf` shows: two adjacent words in the hook with
  the top window's values, each loaded once in the whole reader, by the
  second check.
- **The hook, as linked, in the SH model** (`HeapHook` of
  `tools/check_vmu_native_stage_stack.py`), in three aliases:
  - it refuses `0C15BD48` with fault 11 (the console's result);
  - with the two words set to MagForce E's window, as the stage sets
    them, it admits `0C15BD48`, `0C15A99C` and both ends, and refuses 4
    bytes outside either end, the lease, the stage, the loaded file and
    the top of RAM;
  - the IP window's ends are admitted in both states.
- **The stage's window functions:** their linked bodies give the
  reference model's values for its cases.
- **The set and unset functions,** by their linked shape:
  - each holds the pair's address in its cached and its uncached form
    and the top window's two values;
  - the order is compare, two stores, `ocbp`, compare;
  - neither stores to any other low address;
  - the set function is called only from `kui_native_hook_putback_run`,
    the unset function only from `kui_vmu_observe_stage_install`.
- **The installer:** it asks the game question once, and
  `native_arena_install` does not ask it.

Existing checks on the new build. No test file is changed.

- `python3 tests/test_stage_hook_putback.py --build NEW`, run as the
  accepted round ran it [record: `round3-standing.txt`]: the block is
  76 bytes, the copy is the relay's last call, the C part's order. The
  file's host part carries eight header cases of its own that change
  the header and expect a failure [code]. They came with the run on
  11 December and come with this one. Nothing is added to them.
- **The top-stack test's linked checks, without its mutation cases.**
  `tests/test_native_top_stack.py` tests the code this change touches.
  It last ran in the H1 round on 8 December [record:
  `docs/evidence/cdda-h1/checks.txt`]. A run of the file carries 13
  host and 7 linked mutation cases [code], so it is not run by itself.
  The new test imports its functions, as
  `evidence/cdda-magforce-stack-2026-12-11/hook_model.py` does, and
  makes its other linked checks on the new build:
  - the markers of the stage and of both low readers; the SCI reader's
    fit before its variables; both resume offsets (`0xA4`);
  - the hook's runs (`hook_runs`): the IP window's ends, Unreal
    Tournament's `0CFFFE6C` and the top window's ends admitted, its
    listed values outside both windows refused with fault 11, the
    other low reader still refusing the top window;
  - the stage's two linked predicates on every installer case
    (`predicate_model`, `predicate_failures`);
  - `installer_call` for both installers;
  - the put-back's C part still carries both windows.
- Running that file whole instead would save those lines in the new
  test. It is the owner's choice, not the implementer's: ask first.
- If one of these fails only because the compiler ordered the new code
  differently, say so in the record and ask before changing a test
  file.
- `python3 docs/evidence/cdda-magforce-stack-2026-12-11/literal_refs.py NEW build/wait-all-new`:
  the pair, its two loads and the free bytes as in `literal_refs.txt`;
  both low readers differ from the accepted build's in the label only.
- `python3 docs/evidence/cdda-magforce-stack-2026-12-11/hook_model.py NEW`:
  the same lines as `hook_model.txt`.

### 4.4 Bytes

- **Switch off.** The accepted recipe at label `f44a296bc308` gives the
  accepted bytes (`dc731955…466d60db`), before and after commit 1.
- **The other readers.**
  `SCRATCH=… bash docs/evidence/cdda-f1-round-1/readers.sh BEFORE AFTER magforce`
  rebuilds, before and after: the control at label `2169b7ca8619`, the
  installed dual `f8807cb16561`, Test 84's dual `4abc63b0cc58`, the
  physical root and the 24 Windows CE recipes. Each must give the same
  bytes. [record: the script]
- **The new file against the accepted one, part by part:**

      python3 docs/evidence/cdda-sci-route-rebind-2026-12-11/parts_in_module.py NEW.kui \
        f44a296bc308 NEW_LABEL build/wait-all-new/resident-sci.bin build/wait-all-new/resident-legacy.bin \
        build/wait-all-new/native-worker.bin build/wait-all-new/native-worker.reloc \
        build/wait-all-new/native-ra-aux.bin build/wait-all-new/native-ra-aux.reloc

  Expected: both low readers (five copies in the file), the worker's
  image and the auxiliary's image differ in the label only, if at all.
  The two records differ in their hash words only. Anything else is a
  finding.

### 4.5 K-UI, VGA, placement and the standing tests

- **K-UI:** `python3 tools/check_gui_lines.py --installed-has 7b22fd20`.
- **K-UI's production admission of the new file's bytes:**
  `make test-games-native-cdda-route CDDA_READER_MODULE=NEW.kui` with
  K-UI's source at `70cec325e38a`, and `tools/runtime_package.py
  verify`.
- **VGA:** `python3 tools/check_native_test_vga.py BUILD` and
  `make test-game-vga` on the new build.
- **Placement.** The stage's end moves. Run round 3's placement of the
  426 programs once at each end and compare:

      python3 -I docs/evidence/cdda-groups-b-d-after-e1/run_all.py REPO BUNDLE HARNESS old.json 1ff 8ced4fa8
      python3 -I docs/evidence/cdda-groups-b-d-after-e1/run_all.py REPO BUNDLE HARNESS new.json 1ff NEW_END
      python3 -I -B docs/evidence/cdda-bd-round/same.py old.json new.json "stage end NEW_END vs 8ced4fa8:"

  They must be identical. If a program's placement differs, stop and
  report: that is a finding, not something to bend the code around.
- **The standing tests on the new build,** as in the accepted round's
  `round3-standing.txt`: `tests/test_stage_memory_fit.py`,
  `tests/test_stage_low_keep.py`, `tests/test_stage_tv60.py`,
  `tests/test_stage_distribution.py`,
  `docs/evidence/cdda-unreal-round-2/stack_depth.py`,
  `toy-wire-linked-check`, and `test_toy_route_rebind_linked.py` given
  the sizes 30,656, 2,688 and the new stage end.
- **Known failures, expected with the same text** [record:
  `cdda-wait-all-round-1-delivery.md`]:
  - `test_toy_wire_report.c:423`; the report tool's slot rows;
    `toy-wire-linked-check` at `test_toy_cdda_page_relocate.c:135` (its
    remaining steps pass by hand).
  - `tests/test_stage_tv60.py` ("stage main does not read PDTRA") and
    `tests/test_stage_low_keep.py` each fail falsely at some positions
    of the stage's code and pass at others. Whichever shows, also show
    that `_kui_retail_stage_main` is the control's apart from
    addresses, as the accepted round's `stage-tests-check.txt` did.
  - Anything else is a finding.

### 4.6 MagForce's own allocator on the host

If it can be run. It is the one original-backed run this spec asks for.
[design; record: `cdda-unreal-stack.md`, check 7]

- **What:** the game's initializer run on the game's own stack
  (`8C15BD48`), then the stage's steps on the game's allocator: the
  fresh check, the lease transaction, the budget step.
- **How:** `tools/prove_vmu_native_bottom_corpus_heap.py` if its audit
  selects program 697. Otherwise its per-owner steps for 697 alone, as
  `docs/evidence/cdda-unreal-stack/lease_ut.py` did for Unreal
  Tournament.
- **What it answers:** whether page 4, 5 or 6 would stop MagForce for a
  reason the host can see, before a console round is spent.
- **What it costs:** one adapted script and a run of minutes.
  [estimate]
- **If it cannot be run,** the delivery record says so, and why.

### 4.7 The independent read

One read, by a fresh agent on the session's standard model at high
effort, of commit 1 against [section 2](#2-the-design):
- the window's two ends and where each value comes from;
- the order in the put-back's C part: the put-back, its outcome, the
  pre-check, the two stores, the publish, the read-back;
- the installer's condition and the unset;
- what is never written;
- that no low reader, worker, auxiliary or K-UI source changed.

Its findings go into the delivery record. No second pass without
asking.

## 5. Delivery and the console round

### 5.1 The ZIP

[design; record: AGENTS.md, "Required delivery path"]
- **A manual-copy ZIP with the reader only.** Name:
  `KUI-CD-Music-MagForce-Stack-Round-1-<DDMMMYYYY>-<HHMM>-CST-<reader build>.zip`,
  in America/Chicago time. The reader build is commit 1's first 12 hex
  digits.
- **Contents:**
  - `KUI/apps/games/retail-native-cdda.kui`, the new reader;
  - `KUI/SURVEY/STREAM.TXT`, blank (`tools/toy_survey.py blank`);
  - `CONTROL/KUI/apps/games/retail-native-cdda.kui`, `f44a296bc308`, to
    go back;
  - a README, an inventory of what changed and what stays, and the
    sums, on the pattern of
    `evidence/cdda-wait-all-round-1/README.template.txt`.
- **Not in it:** K-UI, a KUP, a bank, a selection record, settings,
  saves, game data. The CD music reader stays manual-copy only.
- **The README's first step:** the owner confirms, as always, that the
  Diagnostics page's first line reads
  `Running K-UI 3.0 RC1 SD runtime build 70cec325e38a`. **No photo of
  that line is asked for.** Each report slot then names the reader that
  ran.
- **Cold boot** the K-UI CD every time. Never Restart K-UI from the
  menu.

### 5.2 What to run

Settings: Background loading New, CD music On, Virtual VMU Off. A cold
boot before each disc. End each run by saving the report (both triggers
and A+B+X+Y).

| Run | Disc | What to do | Why |
|---|---|---|---|
| 1 | KOF Dream Match 1999 (US) | A match, as on 11 December | Control: a stack in the IP window |
| 2 | Sega Extreme Sports (PAL) | Into play, as on 9 December | Control: a stack at the top of RAM. It goes through the changed stage code. It played 153.1 s of music on 9 December [record] |
| 3 | MagForce Racing (PAL) | To the menu; a race for a few minutes; save the report | The game of the finding |
| 4 | MagForce Racing (PAL) again | A second cold boot, to the menu | A repeat launch |

- The TV 60 Hz catalogue has no entry for MagForce (PAL). [code:
  `include/kui/game_tv60_catalog.inc`] Its picture may roll or sit low
  on the owner's TV, as on other PAL discs. That is the TV's 50/60 Hz,
  not the reader. [record: the 11 December result]
- What is asked back: `KUI/SURVEY/STREAM.TXT`, and one line for each
  run. For a stop page: a photo of that page, or its PHASE and DETAIL
  lines copied by hand.

### 5.3 What each result would mean

For runs 3 and 4. The stage's page is headed "AUTOMATIC NATIVE
ALLOCATOR PROBE" and shows PHASE and DETAIL. [code: `native_report`]

| What is seen | What it means | Then |
|---|---|---|
| The menu with music, a race, a saved report whose slot names the new build | The fix works. It is also the first console run of family 20's exit patches, of the lease from MagForce's pool, and of background reads and music in this game | Record it. The owner decides on acceptance |
| The blue page with only the build line, naming the new build | The hook still refused. The stack pointer was not in the window at the call, or the launch had no window, or the call was not the record's | Read the slot's launch record on the host: its CLEAR line gives the window's low end. No second console run before that |
| The same page naming `f44a296bc308` | The old reader ran: the copy did not reach the card | Copy again |
| Stage page, PHASE 2, DETAIL `47530004` or `47530005` | The low area was not shown as armed at the call: the stage's copy failed its checksum, or the entry ran twice | A host study; the game may write the stage's memory during its start-up |
| PHASE 2, DETAIL `47530010` to `47530013` | The hook's two words were not what the stage expected, or a write did not read back | A host study of the low area at the call |
| PHASE 2, any other DETAIL | One of today's arming or put-back stops, not this change | Read it against the stage's source |
| "LOW AREA PUT BACK BEFORE HEAP HOOK" for about a second, then the game | The game had changed the low area before its heap call, and the put-back restored it. Not a fault | Note it |
| PHASE 3 | The installer's first checks: SR's mask, the status, or the allocator's code changed | Host study |
| PHASE 4, DETAIL the pool's start | The pool is not as recorded, cannot be placed, or is not fresh after the game's own initializer | Host study; [4.6](#46-magforces-own-allocator-on-the-host) answers part of it beforehand |
| PHASE 5, DETAIL `8C15BD48` | The installer refused: the return address, the stack or the pre-allocation. The designed stack test passes for that value [count], so suspect the other two first | Host study |
| PHASE 5, another DETAIL | The stack pointer at the call is not what the host reading gave | Host study with that value |
| PHASE 6 | The lease transaction | Host study |
| PHASE 9, DETAIL 6, 7 or 8 | Family 20's exit patches: first run on a console | Host study against the 10 December diagnosis, Q2 |
| PHASE 8, or PHASE 9 with another DETAIL | The lease was taken, so the stack fix did its part. A later step of installing the worker stopped | Host study against that step's source [code: `vmu_native_passive_stage.inc`] |
| PHASE 0xA | The CD music route's bind, as F1 Racing Championship on 9 December | [cdda-bd-round.md](cdda-bd-round.md) |
| The game starts, then hangs or goes black later, with no page | Read [lease-starves-pool.md](lease-starves-pool.md) before any other study | |
| The game runs with no music | The saved report says which part is silent | Decode the report |
| K-UI refuses the game | Not this change | Y on the Diagnostics page saves the log |
| Run 1 or 2 differs from last time | A regression in the changed stage code | Stop, go back to `CONTROL/`, report |

A console result is read against the K-UI the owner's check names and
the reader build each slot names. [record: AGENTS.md]

## 6. Cost

[estimate]
- **The build** (section 4): the session's standard model at high
  effort. It is implementation from a written spec. It does not need
  the strongest model. Ultracode off.
- **The independent read:** a fresh agent on the same standard model, at
  high effort.
- **Packaging and records:** medium effort.
- **Size:** one code commit over five files (two changed, three new):
  - about 120 to 160 lines of C and Make;
  - about 100 lines of generator;
  - about 350 to 450 lines of test.
- **Machine work:** the new reader and the switch-off control;
  `readers.sh` (four readers and 24 Windows CE recipes, twice); two
  placement runs over the 426 programs; K-UI's admission test; the
  optional host run of 4.6.
- **The owner:** one console round of three discs, four runs.
- **Afterwards:** if the console shows a stop that is not in the table
  of 5.3, its diagnosis is the kind of step the owner keeps the
  strongest model for. That needs the owner's go-ahead first.

## Not established

- **Nothing ran on a console.** No reader was built. The stage's new
  code does not exist yet.
- **The hook model** ran the accepted reader's linked hook with the two
  words set by hand in the model. The stage code that sets them on a
  console was not run anywhere.
- **Whether the existing linked checks pass** on the new build: the
  put-back test's order check and the top-stack test's `installer_call`
  ([4.3](#43-linked-checks)). They check compiled shapes, and nothing
  was compiled.
- **The stage's new end,** and so the placement comparison's result.
- **Past the hook, for MagForce:** family 20's exit patches, the lease
  from its plain 10 MiB pool, background reads and CD music. None has
  run on a console. The host run of 4.6 was not made.
- **What MagForce asks of its pool in play.**
- **Whether MagForce's start-up writes the low reader's area or the
  stage's memory** before its heap call. The stored start-up model
  records no write to either, and none to the low reader's area in the
  20 million steps after the call. [count: `model_stacks.txt`] A model
  is not a console.
- **The routine MagForce calls between its stack move and its heap
  call** (`8C07A114`) was not followed. The stored model reaches the
  heap call with the stack pointer the reading gives. [count]
- **The stack's top.** Only the stack pointer is checked
  ([2.13](#213-limits)).
- **The 72 programs the stored model did not follow** to a first heap
  call, eight of them with a K-UI record ([3.1](#31-the-426-programs)).
- **The US disc** beyond its stack ([3.2](#32-the-us-disc)).
- **The two reviewed plans' images and the other low reader's route:**
  left as they are, and not exercised.
- **Whether the page of 9 December was exactly the build-line page.**
  The owner's words fit only that page; there is no photo. The stop at
  the heap call is certain either way. [inference]
- **MagForce's picture** on the owner's TV at 50 Hz.
