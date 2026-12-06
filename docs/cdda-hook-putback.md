# CD music reader: the low reader put back at the heap hook (spec)

5 December 2026. **Built at the owner's word as reader `a33a7ad36e7e`;
see "As built" and "Console result" at the end.** The owner chose this direction ("option 1 as you suggest. It has a
better chance of being applicable to more games") and asked: "This won't
break other games running on the CD music reader will it?"

The cause it answers is in
[cdda-kanon-monaco-diagnosis.md](cdda-kanon-monaco-diagnosis.md), "The
low-area check's result, Monaco". Monaco's step 5 uses `8C0073E0`–`8C00B3DF`
as its system-settings work buffer and fills it with 0xFF. That covers the
reader's heap hook and everything above it, and it happens before Monaco
calls the hook.

Tags as on that page: [code] this repository's source or linked build,
[program] Monaco's machine code, [inference], [estimate].

## The owner's question, answered first

- **Launches that never arm the reader's heap hook never meet the change.**
  These are CD music Off, Standard, the plain New reader, the control mode,
  and any game the CD music reader refuses before arming
  [code: `kui_retail_stage_relay` returns or stops first].
- **A game whose low area is untouched at the hook passes through unchanged.**
  That should be every game that runs on this reader today [inference: from
  the hook on, the reader uses its code, variables and guard]. The new entry
  compares, finds nothing to put back and writes nothing in the low area. It
  shows nothing and holds nothing. The reader's hook then starts with the
  same memory, the same slot word and the same registers as today. Only four
  scratch registers differ, and the hook writes each of them before it reads
  it [code]. The cost is a checksum and a comparison of a few milliseconds per
  launch [estimate, not measured].
- **Three guards stop it from making a launch worse:**
  - Nothing is put back while the game's stack pointer is outside the window
    the reader's own hook requires. So a live game stack in that area is never
    written over.
  - Nothing is put back if the stage's copy fails its checksum.
  - The reader's variables are put back only when the values the stage armed
    have themselves been overwritten. Disc calls before the hook legitimately
    change the other variables.
- **Two places in today's code need care, and this spec covers both:**
  - **Time Stalkers (US MK-51011):** before the game starts, the stage checks
    that the slot holds the reader's hook. Under the switch the check accepts
    the entry instead; otherwise that launch would stop on a refusal page.
  - **The two reviewed fixed-call games** (Crazy Taxi 2 US MK-51136 V1.004,
    The House of the Dead 2 US MK-51002) keep their trampoline. It now calls
    the entry instead of the hook.
  - The stage grows by about 17 KiB. Crazy Taxi 2's arena still begins about
    179 KiB above the stage's end [estimate].
- **One way it could still change a working game** [inference; none known]:
  - The game, before its heap set-up, writes over reader bytes that are never
    used again, so it runs today.
  - It also still uses that data of its own afterwards.

  The entry would put the reader's bytes back and show its line for 1 s. If
  that line ever shows on a game that worked before, this is the sign.
- **The console test includes two games** that work on this reader today, to
  see that nothing changes for them.

## What it covers and what it does not

**Covers:** any write into the low reader's area (`8C004000`–`8C007E8F`) by a
lease game before it calls the reader's heap hook, whoever wrote it. Monaco's
step 5 is the known case.

**Does not cover:**

- writes during play, after the hook (Monaco's later deep frames and its
  flash library's kept pointer, under "Not established");
- readers without a hook (Standard and the plain New reader);
- Monaco's 50 Hz picture on a television cable.

## Base and switch

- **Base:** the leftover-clear reader `da41b0f76480`, with its source and
  recipe: round 1's switches plus `TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1`, and
  `TOY_LOW_CHECK=0 TOY_LOW_REPAIR=0`. K-UI `f178e0bc09d5` is unchanged.
- **New switch:** `TOY_HOOK_PUTBACK=1`. It defines `KUI_STAGE_HOOK_PUTBACK=1`
  for the stage's objects only, as `TOY_LEFTOVER_CLEAR` does, and is named in
  the build's switch record.
- **The Makefile refuses it** without `TOY_LEFTOVER_CLEAR=1`, together with
  `TOY_LOW_CHECK=1`, or with any value but 0 or 1.
- **The source refuses it** (`#error`) outside the native CD music reader's
  stage. That stage has dual low readers, the passive and persistent probes
  and the low resident, and is neither Windows CE nor a physical disc.
- **Nothing else sees it.** The worker, the auxiliary, both low readers and the
  maple worker stay the same bytes as without it.

## The change, in the order of a launch

### 1. The copy, at the end of the relay

The copy is the last statement of `kui_retail_stage_relay`
(`vmu_native_heap_probe_stage.c`). It runs after the arming call,
`native_preclear_arm()` and `native_crt_bootstrap_prearm()`. The relay runs
with the operand cache off (CCR `0x908`), so the copy reads what RAM holds
[code: `retail_stage.S`].

**What it copies.** `8C004000`–`8C007E8F`, 16,016 bytes, into a static buffer
in the stage's memory. That range holds:

- the selected low reader's code, constants and padding;
- its variables as just armed, including the control block and the heap
  original;
- the four guard words at `8C007E80`.

Both readers fit: the SDK-route reader's variables end at `8C007E80`, the
other's at `8C007BA0` [code: the linked ELFs]. The hook stack above the
guard, `8C007E90`–`8C007FDF`, is scratch at the hook because no disc call is
in progress. It is not copied.

**What it records.** A parameter block in the stage's memory holds:

- the copy's CRC-32 (the stage's `kui_crc32`);
- the selected reader's variables' start, from its
  `__retail_resident_bss_begin`: `8C007E00` for the SDK-route reader,
  `8C007B20` for the other;
- its control block and heap original, from `native_low_bindings()`;
- its heap hook;
- the game's slot (`native_heap.initializer_slot`);
- the entry's stack: the top of `native_installer_stack` less 32, the
  installer's own;
- a mark that it is armed.

**Where the readers' variables' starts come from.** A header generated from
both linked low readers at build time. That is a new small tool, or an opt-in
flag on `tools/vmu_maple_observe_symbols.py` that changes nothing when it is
absent. The build stops if, for either reader:

- its control block or heap original lies outside its variables' start to
  `8C007E80`;
- its linked bytes end above its variables' start;
- anything of it lies at or above `8C007E80`.

**Nothing else writes the low area afterwards.** After the copy, the stage
writes nothing there before the game starts. `kui_retail_game_resume` only
calls `kui_native_vga_handoff`, which patches the executable, and sets CCR
[code].

### 2. Arming

- **SDK allocator slot** (`native_arm_heap_hook`): as today, except that the
  slot receives the entry's address instead of the reader's heap hook. The
  read-back through P2 checks for the entry's address. The control block, the
  heap original, the installer, the stage stack, ARMED, and the return hook in
  the frame are as today.
- **Time Stalkers' deferred clear** (`native_preclear_arm`): its check that
  the slot holds the reader's heap hook compares with the entry's address
  instead, which is the armed value. Nothing else in it changes.
- **Reviewed fixed calls** (`native_arm_fixed_call`): the borrowed literal
  still receives the trampoline, and the trampoline still writes the reader's
  heap hook into it first. A sixth word of `native_fixed_call` holds the
  entry. The trampoline's second call loads its target from offset 20 instead
  of offset 0. This applies only under the switch.

### 3. The entry

`_kui_native_hook_putback` is assembly in the stage's code, next to the
fixed-call trampoline (`.text.native_fixed_call`). The game calls it as its
heap initializer, or the trampoline calls it. On entry, r4 and r5 hold the
arena, PR holds the return address, and the stack pointer is the caller's.

1. Copy SR to r1. Set BL and IMASK 15 (`0x100000F0`, the reader's hook's own
   mask) before any store.
2. Store the caller's SP and SR in the block through P2, and load the block's
   stack.
3. Push r4–r14, PR, GBR, MACH and MACL on that stack. Call the C part, then
   pop them.
4. Reload the caller's SP and the reader's heap hook from the block through
   P2. Restore SR, then `jmp` to the reader's heap hook with PR unchanged.

**What the reader's hook receives.** r4–r15, PR, GBR, MACH, MACL, SR and the
FPU are exactly as the caller left them. Only r0–r3 differ, and the hook
writes each of them before it reads it [code: `vmu_maple_observe_boot.S`,
lines 20–47].

**Limits on the entry.** Nothing is written on the game's stack. The C part
and everything it calls use no FPU instruction.

### 4. The C part

The C part is stage code. It runs on the installer stack with BL held, in
this order:

1. **A second entry.** If the block says it already ran, do nothing and go
   back to the entry. This is not expected, since the slot no longer leads
   here.
2. **The slot.** Write the reader's heap hook into the slot through P1, write
   it back (`ocbp`), and read it through P2. A mismatch stops on the arming
   page, as today. From here on the slot holds what today's build has at this
   moment, so the installer and the worker's witness find it as today. For a
   fixed call the literal already holds this value, so the write changes
   nothing.
3. **The stack window.** The caller's SP must be word-aligned and inside
   `0C008100`–`0C00F400`. That is the window the reader's hook checks, on the
   same value [code]. Otherwise nothing is put back (outcome STACK), and the
   reader's hook then refuses on its own page, as today. With the stack
   pointer at or above `8C008100`, everything in the low area lies below it
   and is dead.
4. **The copy.** Compute its CRC-32 again. On a mismatch nothing is put back
   (outcome COPY).
5. **Compare and put back.** Go word by word over `8C004000`–`8C007E8F`,
   reading what RAM holds (P2) and then what the CPU sees (P1), the order the
   e224d4a review fixed. Writes go through P1.
   - **Code, constants and padding** (`8C004000` up to the variables' start):
     every word that differs in either view is written back.
   - **The guard** (`8C007E80`–`8C007E8F`): the same.
   - **The variables** (from their start up to `8C007E80`): only if a word of
     the control block or the heap original differs in either view.
     **Corrected in the build:** the heap original's first four words only;
     its words 4–7 are Time Stalkers' deferred clear, written before the
     hook (see "As built"). Those
     words are set at arming and change only in the reader's hook [code].
     Then every differing word there is written back. Otherwise the variables
     stay as they are, because disc calls before the hook legitimately change
     the hook's source, active flag, row and poll frame [code].
6. **Nothing written:** outcome INTACT. No publish, no line, no hold.
7. **Something written:**
   1. Publish `8C004000`–`8C007E90` with `kui_native_passive_publish`. This
      writes the span back from the operand cache and resets the instruction
      cache from uncached code, keeping the game's CCR.
   2. Compare again, in both views, over every region written. Anything left
      stops on "LOW AREA PUT BACK FAILED - PHOTO THEN POWER OFF".
   3. Otherwise the outcome is RESTORED. The stage's page gets two lines:
      - `LOW AREA PUT BACK BEFORE HEAP HOOK`
      - `WORDS  FIRST  LAST  VARIABLES`: the words written, the lowest and
        highest address, and how many of the words were variables.
   4. Hold them 60 frames with `retail_display_pause(60)`, about 1 s. It polls
      the scan line with a bounded budget and uses no interrupt or timer.
   5. There is no `retail_display_restore`: the lines go where the stage's
      page left off.

The decision rules (step 5 and the outcomes) live in a header shared with
the host test: `include/kui/stage_hook_putback.h`, beside
`stage_low_check.h`.

### 5. What the reader's hook then finds

As today:

- its code;
- its control block, ARMED;
- its heap original and its guard;
- the slot holding its own address;
- the registers it reads;
- the caller's stack pointer and PR.

It runs on unchanged.

**Predicted for Monaco** [inference, from the static reading]: outcome
RESTORED, with:

| Value | Predicted | Where it comes from |
|---|---|---|
| WORDS | about 700 to 745 | the flash calls' frames, then the header and the 0xFF up to the guard's end |
| FIRST | about `8C0072EC`–`8C007340` | the deepest frame [estimate] |
| LAST | `8C007E8C` | the last guard word |
| VARIABLES | 32 | the SDK-route reader, READER 1 in Monaco's launch record |

Then the reader's hook, Monaco's initializer and the installer run as for any
lease game.

## Commits

1. **One code commit:** the switch, the generated reader header,
   `stage_hook_putback.h`, the copy, the entry, the arming changes and
   `tests/test_stage_hook_putback.py`. It makes one behavior change: the
   put-back.
2. **Separate documentation and evidence commits:** the as-built record, and
   the package with its evidence.

## The build's checks (nothing more without asking)

1. **Switch off.** At label `da41b0f76480` the source gives the delivered
   reader byte for byte (SHA-256 `b2bd8ea7…`, payload CRC `307800fa`).
2. **Switch on, at the new label.** The worker, the auxiliary, both low
   readers and the maple worker are the same bytes as the switch-off build at
   that label. Only the stage differs.
3. **Host:** `tests/test_stage_hook_putback.py`, compiling the header's own
   C.

   | Case | Must put back |
   |---|---|
   | Intact | nothing |
   | Changeable variables changed, armed words intact | nothing |
   | One code word changed: cached view only, RAM only, both | that word only |
   | The guard changed | the guard only |
   | One control-block word changed | every differing variable word, and no intact code word |
   | Monaco's pattern, for each reader's variables' start | all of it, with the counts above |
   | Stack pointer below `0C008100`, above `0C00F400`, or unaligned | nothing |
   | Copy checksum wrong | nothing |
   | A second entry | nothing |
   | The span's first and last words | each, correctly |

   Mutations, each of which must fail a case:
   - the variables put back without an armed word changed;
   - the guard left out;
   - the RAM view ignored;
   - the cached view ignored;
   - each window bound moved by 4.
4. **Linked:** the built stage and both low readers.
   - The copy is the relay's last call, after the arming call, the preclear
     arm and the CRT prearm. Between it and the jump into the game, nothing
     stores into `8C004000`–`8C007FFF`.
   - The copy and the block are stage BSS between `8CE00000` and
     `__retail_stage_bss_end`, which stays below `8CF00000` (Crazy Taxi 2's
     arena).
   - Arming stores the entry into the slot and reads it back.
     `native_preclear_arm` compares the slot with the entry. The trampoline
     loads its call target from offset 20, which `native_arm_fixed_call` sets
     to the entry.
   - The entry sets BL and IMASK before its first store. It stores only to
     the block (through P2) and its own stack. It restores r4–r14, PR, GBR,
     MACH, MACL and SR, and ends in a `jmp` to the block's hook word.
   - There is no FPU instruction in the entry, the C part, or anything they
     call.
   - The C part's order is: second entry, slot, window, checksum, compare and
     put back, publish, compare again.
   - The publish call's arguments are `8C004000` and `8C007E90`. This closes
     the last reviewer's open item for the earlier check.
   - Per reader: the variables' start comes from its ELF; its control block
     and heap original lie between its variables' start and `8C007E80`; and
     nothing of it lies at or above `8C007E80`.
5. **VGA:** `make test-game-vga` and the recipe's VGA check.
6. **K-UI lines:** `python3 tools/check_gui_lines.py --installed-has f7ebaa8e
   --installed-has 37157824` must pass (K-UI `f178e0bc09d5` installed).
7. **Review:** one independent read of the diff.

## Delivery

A module-only manual-copy ZIP against K-UI `f178e0bc09d5`:

- `KUI/apps/games/retail-native-cdda.kui`: the put-back reader;
- `CONTROL/KUI/apps/games/retail-native-cdda.kui`: `da41b0f76480`, the reader
  that fixed Kanon, to put back after the test.

The ZIP is named `KUI-CD-Music-Hook-Putback-<date>-<time>-CST-<label>.zip`.
The README's first lines say:

- what to send back (below);
- to cold-start the console (power off and on, not Restart K-UI) before the
  first launch;
- that Diagnostics' first line must name `f178e0bc09d5`.

## The console test

Every launch uses CD music On and Background loading "On - New (X)". That
setting selects the low reader with the SDK serial route, READER 1 in the
launch record.

1. **Monaco Grand Prix Racing Simulation 2 On-line, T-45006D50, V1.002
   (PAL).** Film from the launch: the stage's lines, any "LOW AREA PUT BACK"
   lines, and then the next 30 s or the first race. Under the other readers
   Monaco's picture distorted and went black on this set (its 50 Hz picture),
   so also listen for music or menu sounds.
2. **Kanon, T20105M, V1.005:** to the title, plus a little play.
3. **Toy Commander PAL, MK-5102050:** the first level, with the music.

Then put the `CONTROL/` file back.

**Send back:**

- the video of Monaco, or what showed, with the numbers;
- whether the line showed on Kanon or Toy Commander, and whether they played
  as before;
- `KUI/SURVEY/STREAM.TXT`;
- a photo of Diagnostics' first line.

## Reading the result

| What shows | Reading | Next (each asked first) |
|---|---|---|
| Monaco: the line (about 700–745 words, LAST `8C007E8C`), then no restart: a picture, or a distorted or black one with sound | The fill caused the restart; the put-back carries Monaco past the hook | A race, to look for later writes; then the 50 Hz picture |
| Monaco: the line, then a reader page | The put-back ran; the reader's later checks refused; the page says what | Read the page |
| Monaco: the line, then the same restart | The put-back ran; something later still fails (a later write into the area, such as through the flash library's kept pointer, or another cause) | A study of Monaco after the hook |
| Monaco: the line, with very different numbers | The writes differ from the static reading | A study of those addresses |
| Monaco: "LOW AREA PUT BACK FAILED" | The writes did not hold | A study |
| Monaco: no line, the same restart | The entry put nothing back, did not run, or the restart comes before the hook | Check the launch record (READER, build) first |
| Kanon or Toy Commander: the line | That game also writes into the area before its hook; the numbers say where | Record it; a study before this reader is kept |
| Kanon and Toy Commander: no line, they play as before | Nothing changed for them | None |

## Cost

- **The build step:** the code from this spec, the checks above, one
  independent read, and packaging.
- **The console:** three launches and one video.
- **Each launch of a lease game:**
  - the copy and its checksum at the end of the relay, with the operand cache
    off;
  - the checksum and the comparison at the hook.

  Together these take a few milliseconds [estimate, not measured]; for
  comparison, the leftover clear takes about 170 ms.
- **Stage memory:** about 17 KiB more (the 16,016-byte copy and the block).

## Not established

- **Monaco during play.** Its flash library keeps the work pointer
  `8C0073E0` after step 5 [program: `8C1C1B32`]. Whether any later call uses
  it without opening again was not traced. Its other large frames (11,660,
  6,288 and 6,028 bytes) were not traced to depth. A write into the area
  during play, after the hook, is not covered and would stop the reader at
  that point.
- **The other low reader** (READER 2, "more work") gets host and linked checks
  only. The console launches use READER 1.
- **Other games.** Whether any other program writes into the area before its
  hook is not known. The put-back covers such a write if one happens. A host
  sweep needs the programs uploaded again.
- **The intact case leaves no mark on the console.** That the entry ran on
  Kanon and Toy Commander rests on the linked checks (every armed launch goes
  through it), not on the console.
- **The costs above are estimates.**

## As built, 5 December 2026 (CST)

Built from this spec at the owner's word ("Build from spec"). Not yet run
on a console.

**Source:** `63fd1c547a91`, the code commit: the switch
`TOY_HOOK_PUTBACK=1`, `include/kui/stage_hook_putback.h`,
`tools/hook_putback_symbols.py` (the generated reader header), the copy,
the entry, the arming changes and `tests/test_stage_hook_putback.py`.
Then `a33a7ad36e7e`, the review's fix (below): only the heap original's
first four words count as armed. Record and evidence are separate commits.

**Recipe:** `make -f Makefile.vmu-native-toy-suite $(cat
docs/evidence/cdda-edc-study-2026-12-05/switches.txt) TOY_WIRE_SHUT=1
TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1
TOY_HOOK_PUTBACK=1 BUILD_ID=a33a7ad36e7e BUILD=build/hp-a33a7ad36e7e
build/hp-a33a7ad36e7e/retail-toy-test-105.kui`.

**As linked** [code: `build/hp-a33a7ad36e7e/stage.elf`]:
- The copy (16,016 bytes) and the block (76 bytes) are stage BSS; the
  stage's memory now ends at `8CED3448` (was `8CECEFE8`), below Crazy
  Taxi 2's arena at `8CF00000`.
- Both readers' layouts, from their ELFs: SDK-route reader variables
  `8C007E00`, control block `8C007E20` (56 bytes), heap original
  `8C007E60` (32 bytes, of which the first 16 are armed); the other reader `8C007B20`, `8C007B40`,
  `8C007B80`. Neither has a `.data` section: everything below the
  variables is code or read-only. The other reader's hook stack
  (`8C007BA0`–`8C007D00`) lies inside its variables, so it is put back
  only with them.
- The relay's straight-line tail is: arming (fixed or heap), the preclear
  arm, the CRT prearm, the copy, then the epilogue. After the relay only
  the VGA handoff runs; nothing it reaches addresses the low area.
- The compiler kept `kui_putback_layout_valid` and
  `kui_putback_range_differs` out of line; the C part calls them. The
  stage is built with the FPU registers fixed and integer division by
  call, so no FPU instruction is reachable from the entry.

**The file:** `KUI/apps/games/retail-native-cdda.kui`, 356,508 bytes,
SHA-256 `68f1b7068f675cd692adf8f9a12ad0f61682dad928ae76de14aac06e8449e604`,
build `a33a7ad36e7e`, payload 356,444 bytes, CRC `66909380`. Copy in
`docs/evidence/cdda-hook-putback/retail-native-cdda-a33a7ad36e7e.kui`.
Superseded and never delivered: `63fd1c547a91` (SHA-256 `0e667226…`, CRC
`10642997`, ZIP `…-1953-CST-63fd1c5.zip`); its file stays in the same
folder as the record of what the review read.

**The ZIP:** `KUI-CD-Music-Hook-Putback-05DEC2026-1959-CST-a33a7ad.zip`,
422,364 bytes, SHA-256
`f4cac83384b0375ea10d3a680759792f752345ca4c278cecacddb2d54d2da5e2`.
`CONTROL/` holds `da41b0f76480` (SHA-256 `b2bd8ea7…`, CRC `307800fa`).
README, inventory and sums in `docs/evidence/cdda-hook-putback/package-*`;
the packager is `docs/evidence/cdda-hook-putback/package.py`.

**The build's checks, all PASS at `a33a7ad36e7e`** (checks 1–6 were run at
`63fd1c547a91` too, also PASS):
1. Switch off at label `da41b0f76480`: `b2bd8ea7…`, the delivered reader
   byte for byte.
2. Switch on and off at `a33a7ad36e7e`: `native-worker.bin`,
   `native-ra-aux.bin`, `resident-sci.bin`, `resident-legacy.bin`,
   `worker.bin` (the maple worker) and `vmu-sd-profile.bin` identical;
   only `stage.bin` differs.
3. Host: 23 cases (the spec's table, plus each window edge, a P2 stack
   pointer, an invalid layout, the heap original's cached view alone, the
   other reader's control block in RAM alone, and Time Stalkers' deferred
   record under each reader, which must put back nothing). Monaco's pattern puts
   back 745 words, `8C0072EC` to `8C007E8C`, with 32 variable words for
   the SDK-route reader and 216 for the other. All eight mutations fail
   at least one case.
4. Linked (`--build build/hp-a33a7ad36e7e`): every item of the spec's
   list, including the publish call's arguments `8C004000` and
   `8C007E90`, and the recorded sizes (control block 56, heap original 16).
5. `make test-game-vga` and `tools/check_native_test_vga.py`.
6. `tools/check_gui_lines.py --installed-has f7ebaa8e --installed-has
   37157824` (K-UI `f178e0bc09d5` installed).
7. One independent read, of `63fd1c547a91`. Its findings:
   - **Time Stalkers would stop (confirmed, fixed in `a33a7ad36e7e`).**
     Its preclear hook writes the deferred record into the heap original's
     words 4–7 before the heap hook, while the status is ARMED
     (`vmu_native_preclear_stage.inc`). Counting all 32 bytes as armed
     words, the put-back would have put the variables back, cleared the
     record, and `kui_native_preclear_finish` would have stopped at `0x57`.
     The spec's "those words change only in the reader's hook" was wrong
     for this route. Now only words 0–3 count; host cases and a linked
     check added. Not read again by a reviewer after the fix.
   - **The guard words are the SDK-route reader's.** The other reader's
     own guard and hook stack (`8C007BA0`–`8C007CFF`) lie inside its
     variables, put back only with them; `8C007E80`–`8C007E8F` are not its
     guard. A game that wrote over only that reader's guard is not repaired,
     and the reader refuses as today. No working game is affected unless one
     legitimately writes `8C007E80`–`8C007E8F` on that route. Not changed.
   - **Cache (low confidence, not shown to fail).** In the intact case the
     compare leaves the low area's lines cached (clean) under the game's
     CCR. A later P2 write followed by a P1 read of the same reader word
     would see a stale line; the reviewer found no such pair (the control
     block and heap original are reached through P2 only). Not changed.

**Not established:** anything on a console. The predicted Monaco numbers
are the spec's static estimate; the host's 745 words is the spec's upper
end by construction, not a measurement.

## Console result, 5 December 2026

The owner ran reader `a33a7ad36e7e` on Monaco, Kanon and Toy Commander
(CD music On, New (X)); `STREAM.TXT` names that build and READER 1 for
all three. Evidence: `evidence/cdda-hook-putback/console-2026-12-05/`.

- **Monaco Grand Prix Racing Simulation 2 On-line, T-45006D50, V1.002
  (PAL): fixed.** The put-back line showed `2D5 8C007338 8C007E8C 20`:
  725 words, first `8C007338`, last `8C007E8C`, 32 variable words, all
  within the prediction. Then the worker's page, Monaco's start and its
  Sofdec logo; the owner: "Monaco actually played". It wrote a full
  report with CD music activity, where the previous reader restarted
  before the hook. The table's first row: the fill caused the restart,
  and the put-back carries Monaco past it.
- **Monaco's picture sits about a third low**, as Giga Wing PAL's does
  (closed there as the game's own 50/60 Hz choice). Not studied for
  Monaco.
- **Kanon (T20105M, V1.005) and Toy Commander PAL (MK-5102050, V1.021):
  played as before** (the owner), and their reports have the same shape as
  on `da41b0f76480`.

Not established: whether the put-back ran a non-empty pass on Kanon or Toy
Commander (the intact case shows nothing); the Diagnostics line (no photo).
