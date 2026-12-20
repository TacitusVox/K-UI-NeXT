# Independent read: Deep Fighter fix A build (dfa-build, label 2397bf1951ca)

Read on 20 December 2026 (UTC), Opus, high effort, as
`docs/cdda-deep-fighter-fix-a-spec.md` section 8 requires. Read-only: no
source changed, no commit. One scratch rebuild (the replay tool, to confirm
Q4) in `scratchpad/dfa-read/h4-rerun/`. Host reads only; nothing here is a
console result. Fable was not used.

## Verdict

**Ready to package.** Nothing blocks it. There are three notes for the
packager and the README (end of this file). None of them changes the build.

## Q1. The hook, as linked in the new reader

I disassembled `kui_retail_menu_hook` from the switch-on `resident-sci.elf`
(`h4/on`). That resident is the one inside the new `.kui`: its bytes are in
the module, and H6 found no difference outside the label.

```
8c006da8 mov r4,r0 / cmp/eq #1,r0 / bt 8c006dd8 (stop)
8c006dae cmp/eq #2,r0 / bf 8c006dd0 (forward)
8c006db2 mov.l [8c008000],r1 ; mov.l @r1,r2 ; mov.l [41474553],r0
8c006db8 cmp/eq r0,r2 ; bf 8c006dcc
8c006dbc mov.l [8c008100],r2 ; mov #64,r3
8c006dc0 loop: mov.l @r1+,r0 ; mov.l r0,@r2 ; ocbwb @r2 ; dt r3 ; bf/s loop ; add #4,r2
8c006dcc rts ; mov #0,r0
8c006dd0 forward: mov.l [kui_retail_original_menu 8c007030],r0 ; mov.l @r0,r0 ; jmp @r0 ; nop
pool 8c006dec: 8c007030, 8c008000, 8c008100, 41474553, 100000f0, 8c007ff0, 8c0058a4
```

- **Function 2 answers 0**, as before (the `mov #0,r0` is in the `rts` delay slot).
- **It copies only if 8C008000 holds "SEGA".** It compares the whole word
  with `0x41474553`, which is "SEGA" little-endian. If the word differs,
  it branches straight to `rts`.
- **The copy:** 64 words, from 8C008000–80FF to 8C008100–81FF, through
  P1. The ranges do not overlap.
- **Write-back:** there is an `ocbwb` after every store. Each of the 8
  lines is therefore written back after its last word. That is 64 `ocbwb`
  for 8 lines: redundant, but correct and cheap.
- **Registers:** only R0–R3 and T change. It uses no stack, touches no
  resident state, and does not mask interrupts.
- **Functions 0, 3 and 4 (and any other number)** jump through
  `kui_retail_original_menu`, as before.
- **Function 1** reaches the same stop path. One byte-level difference
  turned up that the builder did not list. In the stop path,
  `stc sr,r0` and `mov.l .Lmenu_mask,r1` are now in swapped order (off
  build: stc first; on build: mov.l first). The swap comes from the SH
  linker's load alignment: the stop path now starts on a 4-byte boundary.
  The two instructions are independent, and both come before the `or` and
  `ldc` that mask interrupts. The stack switch (`mov.l .Lmenu_stack,r15`)
  still comes after `ldc`. The swap does not change what the code does.
  It is not blocking.
- **Literal pool:** the three new words sit between `.Lmenu_original` and
  `.Lmenu_mask`. All pool words are 4-byte aligned. Every PC-relative load
  resolves to the right word.
- **Rerun:** I ran H5 again on `h4/on/resident-sci.elf`. All 6 cases
  pass. H8's two mutations fail H5, as the record shows.

## Q2. Is the switch confined to the standalone?

- **One place sets the switch:** `Makefile.native-standalone-general`
  (`STANDALONE_DISC_HEADER ?= 0`; `=1` adds the flag; any other value is
  an error).
- **Three recipes include it:** foreground, ram-map and stream-report.
  They inherit the default 0.
- **The guards:** `retail_native_disc.h` is included unconditionally at
  line 7 of `retail_resident.S`. It is included only there.
  - The guard needs disc check, low resident and standalone reader, and
    refuses CE, session controls, Smash native menu, Smash CE child and
    VC2 late.
  - `KUI_NATIVE_STANDALONE_READER` is set to 1 only by the doa2/general
    recipes and by the VC2 helper and loan tests. The VC2 helper does not
    assemble `retail_resident.S` and has no disc check.
  - When the guard is read, an unset macro counts as 0.
    `native_sdk_sci_runtime.h` (included after it) defines the macro 0
    only later.
  - So the dual, the CD music readers, Smash and the CE readers would all
    stop at the `#error` if the switch were set. The guard test shows this
    for each excluded macro.
- **Reader-inputs move:** I took a scratch worktree at 8e21c9fe and
  changed only the three files from b3321ec9. `--print-reader-inputs` then
  gives `09bb25b3…`, the pinned value. The test file and the tool are not
  reader inputs. `git diff --stat 8e21c9fe 2397bf19` shows only the six
  expected files.
- **H1 to H3 confirm it:**
  - H1: all 15 CD music readers equal `reader-builds-c3.txt`, at commits 1
    and 2.
  - H2: cdda, both duals and the physical root are BEFORE = AFTER, and 0
    of the 24 CE recipes differ.
  - H3: all 247 preprocessings are equal, and the sensitivity line
    differs.

## Q3. Space and layout

- **The numbers match:** the image grew 36 bytes (`binary_end`
  8C006FF0 → 8C007014). That is 26 bytes of code plus 12 of pool, less the
  2-byte padding `nop` the off build had before the pool. `.bss` moved 32
  bytes (32-byte alignment): 8C007020–8C007EA0. The stack's bottom is
  8C007EA0, so 0 bytes are free and 12 bytes of growth remain. 18 symbols
  moved.
- **No overlap:** `.bss` ends exactly where the stack starts, and the
  stack is 8C007EA0–8C008000. The linker's ASSERT (`bss_end <=
  stack_bottom`) held. The last `.bss` object is `_manifest` (8C0077A4,
  0x6FC bytes), which ends at 8C007EA0.
  - Effect: an overflow past the stack's guard word now lands in the
    manifest's tail. Before, it would have landed in a 32-byte gap.
  - The record says the map build that ran on the console had the same
    end. I did not check that myself.
- **Resident bytes:** I compared the off and on residents word by word,
  with the on build shifted 36 bytes after the hook. The only differences
  are:
  - relocated addresses (+0x20 for `.bss`, +0x24 for text, rodata and
    data);
  - the 12-character build label.
- **Stage bytes:** stage.bin differs only by:
  - the embedded resident;
  - +0x20 for its own `.bss` (the blob grew), from 8CE0FC60 on;
  - +0x20/+0x24 for resident symbols (8C00…, AC007020…);
  - three constants the linker computed from those symbols (-12268 →
    -12304, #52 → #48, 0xEB001C08 → 0xEB001C10);
  - the label.

  Nothing in the stage is hard-coded to the old addresses.
- **Entry block:** two words change, the stage copy length 0xFC50 →
  0xFC74. The header changes in its size, CRC and build fields.
- **No fixed addresses elsewhere:** I searched `src/apps`,
  `src/dreamcast`, `src/core`, `src/bootstage`, `src/loader`, `include`
  and `tools` for the moved addresses and their P2 aliases. Nothing refers
  to them.
  - The only low-area constants found are bounds:
    `native_sdk_sci_route.c` requires callbacks below 8C007BA0, and
    `kui_retail_sdk_sci_entry` is at 8C006E08.
  - Tests that name 8C007E80 belong to the VMU-observe and toy put-back
    readers, not this one.
- **Admission (H10):** I reran it. K-UI 8132389774cc admits the new file
  on the standalone route with the same answers as `0b657f02…`
  (`standalone=1 layout=1 map_slots=128 emulation_on=1`, the rest 0).
- **IP area after the call:** the linked resident names nothing in
  8C008000–8C00FFFF except the stack top and the two new pool words. After
  function 2, the reader itself never reads the IP's 0x100–0x1FF bytes
  again.

## Q4. Is the replay honest?

Yes.
- **Rerun:** I ran `tools/build_standalone_disc_header.py --revision
  2397bf19` again in scratch. Each pass compiled from clean (29 compile
  lines). It gave SHA-256 `194f92e6…` and a `record.json` identical to the
  builder's. Its internal checks passed: the replay equals the installed
  file, and switch off after the patch equals the installed file. Its
  temporary worktree was removed.
- **Off build = installed:** the off build's `resident-sci.bin`
  (`240fdcbd…`) and `stage.bin` are both inside the installed `.kui`.
- **On build = new file:** the on build's resident and stage are inside
  the new `.kui`. The entry block is otherwise identical (8,192 bytes, 2
  words differ). The tail is empty in both.
- **The only differences** are `resident-sci.bin`, `stage.bin` and the
  envelope, plus the 2-word stage length in the entry block. That is the
  same thing as the envelope build.
- **The tool log line** "Context reduced to (0/0) to apply fragment at
  429" comes from `build_vga_sd.source_update`'s existing `git apply
  -C0` (VGA lines), not from the fix A patch. That patch applied with git
  apply's default context. `replay-tree.diff` shows the hunks in the right
  places (hook at bcbd183b line 634, pool after `.Lmenu_original`).

## Q5. The builder's listed decisions

- **Guard form.** The builder wrote `!KUI_NATIVE_STANDALONE_READER`; the
  spec has `!defined(...)`. When the guard is read, the macro is either
  the recipe's `=1` or unset (it counts as 0), so both forms refuse every
  other reader. The builder's form also refuses an explicit `=0`. Confirmed
  harmless. It is also what the spec's note allows ("the form the file's
  existing guards use").
- **Stop-path test.** The test steps until the stop label, then checks the
  `mov.l <kui_retail_menu_return>,r0; jmp @r0` in the next 32 bytes. It
  does not run the masked or stack-switched report. That is adequate for
  "reaches the stop path, as today". The two-instruction swap (Q1) is
  outside what the test checks, and it does not change behaviour.
- **Size.** The spec estimated 38–40 bytes; the actual growth is 36, under
  48. Confirmed (the padding `nop` was removed).
- **The 14-line CE difference in `retail_resident.S`, bcbd183b vs HEAD.**
  These are two blocks under `KUI_RETAIL_CE_READAHEAD &&
  KUI_RETAIL_ASYNC` and `KUI_ARMADA_CE_STREAM_SMALL_STACK &&
  KUI_RETAIL_ASYNC` (commits 1a5f4677 and 0414c2d0).
  - The delivered reader is built from bcbd183b, so it **excludes** them.
  - The installed 5032d31d211d excludes them too (switch-off build =
    installed bytes).
  - The standalone's flags set neither macro, so even the HEAD source
    would preprocess them away.

  The hook, the header, the recipe, doa2 and `retail_resident_async_low.ld`
  are identical at bcbd183b and HEAD (`git diff --stat` is empty).
  Consistent. Not a console matter.
- **Extra switch-off build.** The tool rebuilds with the switch off after
  `git apply` and requires the installed bytes. That is the spec's H4
  "Switch off: 0b657f02…". Confirmed in the rerun.
- **H9 method.** This was a folder of links: `retail-maple-observe.kui`
  points to the new file, and the stage files come from the on build. That
  is the name `check_native_test_vga.py` reads, and it checks that the
  packaged stage is byte-equal to `stage.bin`. I reran it: PASS.
- **H2 method.** The F-1 `readers.sh`, pointed at the dfa worktree:
  BEFORE 8e21c9fe, AFTER b3321ec9. Valid.
- **H3 method.** `-E -P` with each build's own flags from its log, run on
  the base and commit 1 trees. The DOA2, general, Smash native menu, VC2
  CE and VC2 late compiles are included. Valid.
- **S0.3 room input.** `room.py` was given the main checkout's 7 December
  build (read only). All five outputs equal `SHA256SUMS`, so the input
  matched the spec's. S0.4 gives the same layout on the replay resident.
  Confirmed.
- **S0.1.** Main `fa292790` is still the remote head today, and it is an
  ancestor of 8e21c9fe.

None of these affects the console run.

## Q6. Could the console test mislead, or be unsafe?

- **Control: Speed Devils (US).** It is suitable. The only thing every
  standalone game meets is the moved layout, and this control exercises
  it. The control does not test function 2, and the spec says so. The run
  writes nothing to the card beyond what the installed standalone does
  (VMU Off).
- **The B1 map build in the same slot.** The tally lists V-Rally 2 EE as
  not yet read and Virtual-On as optional, so the card may still hold
  `51494846b661`, not `5032d31d211d`. The test stays valid only if the
  README makes the owner do two things:
  1. Back up whatever file is in the slot first.
  2. Check `launch-timing.txt`: `source_module_build: 2397bf1951ca` and
     `metric.module_crc32` 0x26862E0F.

  `RESTORE/` holds `5032d31d211d`. Put it back only once Part B is
  finished; otherwise put back the map build the owner set aside. A
  label check before anything is read already protects the result (spec
  9, "RET again: confirm the label").
- **VGA.** The installed VGA behaviour is kept. H9 passes, 158 VGA-named
  stage symbols are equal in content, and Main's VGA catalog is
  unchanged.
- **Safety of the write.** It goes only to 8C008100–81FF, the bytes a
  console's BIOS writes there itself (per the Flycast record; the ROM's
  own extent is not established). In the standalone, no K-UI code or data
  lives there.

## Notes for packaging (not blocking)

1. **README:** say "back up the file now in
   `KUI/apps/games/retail-native-standalone.kui`" (it may be the map
   build) and how to restore it. Name both the label `2397bf1951ca` and
   the CRC `26862E0F` that `launch-timing.txt` must show. Give K-UI
   `8132389774cc` as the Diagnostics first line.
2. **Delivery record:** note the linker's two-instruction swap in the
   function 1 stop path. It is equivalent code, but it is a byte change
   outside the hook's own lines.
3. **Delivery record:** note that `.bss` now ends at the stack's bottom
   (0 bytes free, 12 bytes of image growth left). Any later addition to
   this resident needs the room re-measured.

## Inputs read

- **Spec:** `docs/cdda-deep-fighter-fix-a-spec.md`.
- **Commits:** b3321ec9, c512b31e, 2397bf19 (worktree `.claude/worktrees/dfa`,
  clean).
- **Builder's evidence:** `scratchpad/dfa-build/` (S0.1–S0.4, H1–H11,
  trial log).
- **Reruns by this read:** H4 tool (`scratchpad/dfa-read/h4-rerun/`), H5
  hook, H9 check, H10 admission, the reader-inputs isolation (in a scratch
  worktree, since removed), and word-level comparisons of the resident,
  stage and envelope.
- **Game files:** none opened.
