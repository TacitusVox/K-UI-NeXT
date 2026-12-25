# Independent read: Looney Tunes round A and the Viva stack (V′)

Written 19 December 2026 (CST). Branch `claude/hopeful-franklin-iw92h9`,
head `b00a8895`. Read only, plus a few small host checks. Nothing was
committed, built for delivery or packaged.

Verdict: ready to package.

No finding blocks packaging. Two notes belong in the ZIP's README (see 5).

## 1. Does each commit do what its spec says, and nothing more?

- **24cd9e0d (direct-start row).** It adds one row: `T15108D`, `V1.001`,
  `E`, IP CRC `E52F29A4`, launcher 108,344 bytes, target `SPACERACE.BIN`
  2,217,196 bytes, with the two `_Static_assert`s. I hashed the owner's
  files in place. Launcher SHA-256 `b1948018…fbc7`, target `9183b340…5c10`
  (CRC-32 `BDDED551`), and the IP's CRC-32 `E52F29A4` all equal the row.
  The IP fields are `T15108D`, `V1.001` and area `E`. `make
  test-native-direct-start` passes (200 checks). Nothing else changes.
  [host-checked]
- **8666bc40 (D13).** It matches spec 2.2:
  - `entered_at_entry` refuses BRA, BSR, BT, BF, BT/S and BF/S targets
    inside the function. It also refuses 4-aligned P1 or P2 words that
    name an address inside it, and needs one word that names the entry.
  - `uniform_hook_root` checks R6 at −8, R5 at −6, `4F22` at −4, the
    upper wrapper into R0..R3 at −2, then `JSR`, then `E400`. Its slot
    arithmetic equals the PC-relative rule.
  - Two roots refuse.
  - The pass runs only when nothing was found, under the D12 bit, after
    D9.
  - The `#error` guard, the log name, the store exclusion and the
    Makefile switch with `entry-root.config` are all there. The rule-key
    lists do not change.
  - One small redundancy: `SPACERACE.BIN`'s record has an allocator and a
    layout rule, so `!(allocator && layout_rule)` already keeps it from
    being stored. The D13 condition is harmless.

  [read-only]
- **bef95161 (E2).**
  - `crt_zero_bss` needs begin strictly inside the image, with every byte
    from begin to the end zero.
  - Only the relaxed (rules) call takes it, and the old line is kept in
    `#else`.
  - The helper picks entry 2 (family 19) or entry 3 (family 20). Both are
    the restart routine in `exit_discover`. It reads the literal at
    routine + `0x44`, which is the slot `crt_bootstrap` checks.
  - The disk cache already refuses exit-rule families and layout rules.
    So neither record can be stored on the card by any path.

  [read-only]
- **0342270b (Viva source, switches off).** It matches spec 4.1:
  - the header;
  - the memory-fit row `{0x0A15FE, 0x0D00, 0x0CFF}` keyed on `T-45003D50`,
    `V1.002`, `E`, 1,581,356 bytes and `148A42B9`;
  - the IP write;
  - the relay's one admitted address;
  - the probe-stage stop;
  - the start row's pool size and the record pin, each under `#if/#else`;
  - the `"viva top stack 1"` key text, only for Viva's image hash;
  - the two switches, both 0.

  The extra parts are guards only: an `#error` in the probe stage and
  `kui_native_viva_stack_image()`. Neither adds behaviour. [read-only]
- **639839a7 (V′ recipe).** It is V's line plus `TOY_VIVA_STACK=1`.
  Nothing else. [read-only]
- **9b8b6e62.** It sets `GUI_VIVA_STACK ?= 1` and gives `trial_v` V′'s
  pins: `639839a7adba`, 380,696 bytes, `7584908E`. With the switch at 0,
  `trial_v` keeps V's pins in `#else` (amendment 2). Only Viva's trial row
  uses `trial_v`, and nothing else in `src` names the V card path.
  [read-only]
- **190f0b61 and 352d266f (tests only).** No source or recipe changes.
  [read-only]
- **The re-pin in 352d266f is sound.** I diffed the pinned region at
  `190f0b61` and `352d266f`: the only change is the nine-line
  `#if KUI_STAGE_VIVA_STACK` block. That block:
  - reads only `viva_stack_ip_edited`, `mapping_cached` and the replayed
    record;
  - calls only pure inline predicates (`kui_native_viva_start` and
    `kui_native_viva_stack_image`);
  - otherwise only calls `relay_stopped`, which is declared `noreturn`.

  So it either falls through unchanged or stops the launch. The old
  region hashes to `def71651…`, as the old pin says. The new one hashes
  to `8eab6e17…`. The stage still cannot start a program the witness
  refuses. `tests/test_games_native_witness.py` passes at the head.
  [host-checked]
- Source at `b00a8895` equals `6cb08771` except
  `tests/test_games_native_witness.py`. [host-checked]

## 2. Viva: the relay, the record check, the two words

- **The bootstrap 2 word.** I read the owner's `IP.BIN` in place:
  - offset `0x60BC` holds `8C00F400`;
  - `8C00E09E` is `D007`, a `MOV.L` that loads `8C00E0BC` into R0;
  - `8C00E0A0` is `6F03` (`MOV R0,R15`).

  So this word sets r15. VBR's own literal is at `8C00E0C8` and stays
  unchanged. Only these two words in the IP hold `8C00F400`.
  [host-checked]
- **The pool halfword.** Offset `0x0A15FE` of `1ST_READ.BIN` reads
  `0x0D00`. The word at `0x0A15FC` is `0D000000`, so the edit gives
  `0CFF0000` at `8C0B15FC`. The image's SHA-256 prefix, size and CRC-32
  (`148A42B9`) equal the row. [host-checked]
- **When the IP write happens.** Only when the memory-fit profile pointer
  is Viva's row. That pointer is set only when the identity and every
  expected halfword match. The write also needs the IP word to read
  `8C00F400`. It runs after K-UI's IP CRC check and after
  `native_memory_fit_identify`, which is at line 1811, before the write
  at line 1880. [read-only]
- **The relay check.** It admits `8CFFFFAC` only when
  `viva_stack_ip_edited` is set. The address is first brought to P1. The
  VBR check on frame word 3 still applies. `kui_retail_game_resume`
  restores r15 from the frame, so it holds no fixed stack range. [read-only]
- **The record check.** After the replay, `viva_stack_ip_edited` with no
  replayed record, or with any record other than Viva's (start row,
  1,581,356 bytes, SHA-256 `de2e…884c`), stops with "VIVA STACK WITHOUT
  ITS RECORD".
  - The one early return before that point is the matched-control mode.
    V′ is built with `KUI_VMU_NATIVE_BACKGROUND=1`, so that mode stops
    with its own page first.
  - K-UI never writes the control mode.

  [read-only, plus V′'s build log]
- **Nothing else can reach the widened range.**
  - `viva_stack_ip_edited` is set in one place and read in two.
  - `KUI_NATIVE_VIVA_STACK` reaches a reader only through
    `TOY_VIVA_STACK`, which only `build_v2.sh` sets.
  - In V′, only `vmu_native_heap_probe_stage.c` includes
    `retail_stage.c`, and it carries the `#error` guard.
  - In K-UI the define reaches four objects. None of them is stage code.
  - `retail_gd.c` and `gd_service.c` `guest()` are not changed by any
    commit in this round.

  [host-checked: V′'s build log and K-UI's make log]
- **The new record pin.** I ran Viva's record through
  `build/test-native-viva-stack-cache-{off,on}`, with
  `KUI_TEST_VIVA=<original>` read in place. With the switch off it
  replays under `696c99f4…567b` with pool size `00DF4B20`. With it on it
  replays under `87053480…0f32` with `00DE4B20`. In each build the other
  pool size is refused. [host-checked]

## 3. Looney Tunes: are D13 and E2 confined to `SPACERACE.BIN`?

- **D13 and E2 are general rules, not keyed to one title.** Their
  confinement rests on the builder's corpus runs. `routes.txt` shows the
  426 programs identical in the on, hook, crt and off states, at both
  limits, and kits C to V identical. The row fields include `record`,
  `stored_key` and the asked keys. I read that evidence. I did not rerun
  it. [read-only of host evidence]
- **The direct-start row binds only that disc's boot sectors.** The
  candidate is found by product, version, area and launcher size. The
  launcher check then needs IP CRC `E52F29A4` and the launcher's SHA-256.
  With any other IP CRC the launcher starts as it is. That is the
  existing Unreal Tournament code path, unchanged. [read-only]
- **E2 on the real program.** The clear begins at `8C1C0AC8`, and zeros
  run 444,964 bytes to the image end at `8C22D4EC`. The exit entries and
  the cleanup (`8C1B7254`) lie below begin. D13's RX buffer `8C1C4F48`
  and TX buffer `8C1D0F68` lie in that zero range, which is the game's own
  BSS. [host-checked, read in place]

## 4. Do the switches at 0 give the base bytes?

- **Looney Tunes.** Each LT switch is wired to 0 or 1 with an error
  otherwise, and every code change is under `#if` (read). The builder's
  `kui-objects.txt` shows the 0 build differs from `7ad39aa8` only in
  `native_direct_start.o`, which is commit 1's unswitched row, as the spec
  intends. [read-only of host evidence]
- **Viva.** The builder's `kui-objects.txt` shows `GUI_VIVA_STACK=0` is
  byte-identical to round A (`190f0b61`) at the same build ID. The 0 build
  keeps reader V's `trial_v` pins. [read-only of host evidence]
- **What `6cb08771e479`'s make log shows** [host-checked]:
  - `KUI_NATIVE_VIVA_STACK=1` on exactly `games_retail.o`,
    `vmu_native_heap.o`, `vmu_native_patch.o` and
    `vmu_native_resolution_cache.o`;
  - `HOOK_ENTRY_ROOT` on the four entry-root objects;
  - `CRT_ZERO_BSS` on the five exit-rule objects;
  - no other compile of the changed files;
  - `main.c` names `games_native_cache.inc` only in a comment.

## 5. Anything that would waste a console round

- **Note for the README (not a blocker).** V′ replaces V at the same card
  path. Any K-UI other than `6cb08771e479`, including the installed
  `3b9385f0698b`, still pins V. On such a K-UI, Viva is refused at the
  trial reader's checks. The README's Diagnostics line check covers this.
  The test list should still name `6cb08771e479`. [read-only]
- **Note for the README (not a blocker).** `kui_native_vga_handoff`
  ignores the result of the memory-fit apply. If the apply failed, the
  stack would be at the top while the pool still ended at `0D000000`.
  The heap hook would then stop on R5: the pool size the game computes
  would not equal the record's. That is the spec's "a page at the start,
  heap hook" row, so it would not be silent. Speed Devils 5b and design M
  use the same apply at the same point, and it was accepted. [read-only]
- **Viva's stop pages and records.**
  - "VIVA STACK AT RAM TOP" appears only after the write.
  - "MEMORY FIT: NOT APPLIED" shows when the halfword differs, and then
    no IP write happens.
  - "VIVA STACK WITHOUT ITS RECORD" names the real condition.
  - Viva's record goes under its own key: "viva top stack 1" plus V′'s
    build, size and CRC. No other program's key changes.

  [read-only]
- **Looney Tunes' records.** Neither the D13 record nor the E2 record is
  stored, on the repeat-launch path or on the Virtual VMU disk path.
  [read-only]
- **Minor, not a blocker.** The new target `make test-native-viva-stack`
  is in no aggregate target, so a later full test run will not run it.
  The spec did not ask for that wiring. [read-only]

## 6. Do the built files match the recipes and logs?

Every value below is host-checked.

- **K-UI.** `kui-final/runtime.kui` and `boot.kui` are identical:
  - 4,047,040 bytes;
  - SHA-256 `d8e71f0a71acb685d2ec7b654c79b741c44e08694536a27cc2dec74dd2d62ddf`;
  - they carry `6cb08771e479`;
  - `package.log` gives payload CRC-32 `ad9315a4`.

  `make.log`'s SHA-256 is `530b925d…f531d`. All of these equal the
  builder's `identities.txt`.
- **V′.** `vprime/retail-native-cdda-v-639839a7adba.kui`:
  - 380,760 bytes;
  - SHA-256 `ece1b1482a1c53408520535879179b4039bf7dad2bc71751f11d9724d1bf1da3`;
  - header payload 380,696 bytes, CRC-32 `7584908E`, label `639839a7adba`.

  These equal the `trial_v` pins, `identities.txt` and
  `reader-builds-c3.txt` (V2).

## Host checks run here

- `make test-native-direct-start`: PASS.
- `python3 tests/test_games_native_witness.py`: PASS.
- `make test-native-viva-stack`: PASS, then both cache builds again with
  Viva's original read in place: PASS.
- Hashes and fields of the owner's files, read in place with `python3 -I`.
  Only addresses, hashes and short words were printed; nothing was
  copied.
- A diff of the witness's pinned relay region between the two commits.

## Not checked

- I did not rebuild K-UI or any reader. Byte equality with the switches
  at 0 and reader reproducibility rest on the builder's logs.
- I did not rerun the 426-program route runs, the kit runs, the trial
  routing, VGA, the top-symbol scan or `check_gui_lines.py`.
- I did not execute the stage. The IP write, the relay at `8CFFFFAC`,
  the stop page and the handoff's memory-fit apply are read in code only.
- I did not trace the D13 or E2 matches on `SPACERACE.BIN` instruction by
  instruction. I took the probe addresses from the step 0 evidence.
- Nothing here has run on a console.
