Deep Fighter diag A build (docs/cdda-deep-fighter-diag-a-spec.md), worktree .claude/worktrees/dfdiag, branch dfdiag-build.
Host checks only. Nothing run on a console. Not pushed, not merged, not packaged.

Commits (on ba3aa8e2; remote Main fa292790 already contained, no merge needed):
  0dd4c97e  1   Diag A: switch KUI_NATIVE_STOP_STEP (STANDALONE_STOP_STEP=1), guards, STEP recording, counters
                left out, renderer conditions, STEP row, host tests
  521fa13c  1b  reader-inputs pin 09bb25b3... -> 8d89cc28564594e9530e4f674d304f62b8a738dc93a6f999183b7f7735fe405c
  a23c0014  2   tools/build_standalone_stop_step.py (label a23c0014c59d)

New module: retail-native-standalone-a23c0014c59d.kui (= h4/retail-native-standalone.kui)
  build a23c0014c59d, file 72,860 bytes, payload 72,796 bytes, payload CRC-32 F6E10287,
  SHA-256 765c265dfa396925e1e4eaf4954d0fa69a6b15ca567b33580604c4e3050b5da0
Base (fix A): 2397bf1951ca, 194f92e692fec899bd108212910ffb62c97eea40921e9c9e028527cf3d8be54b, payload 72,820, CRC 26862E0F
Installed: 5032d31d211d, 0b657f029ae7e95a0747eeee3c86748d4c9072b5cf804ba2c13881f0adfa8ffb

Room (h4/record.json): all pieces kept (P1-P4, R1a-c, R2), no drops (trial T1, trial-room.txt).
  image end 8C007014 -> 8C006FFC (growth -24 bytes); .bss 8C007020-8C007EA0 -> 8C007000-8C007E80 (size 0xE80 both);
  stack bottom 8C007EA0 (guarded stack 8C007EA0-8C008000, 352 bytes); .bss end to stack 32 bytes; further growth
  that still links 36 bytes.

Check -> file
  S0.1 Main head; check_gui_lines --installed-has 5032d31d...   s0.1-main-head.txt, s0.1-check-gui-lines.txt
  S0.2 fix A's tool at 2397bf19 gives 194f92e6... exactly        s0.2.txt, s0.2-tool.log
  S0.3 fix A's room 12 bytes                                     s0.3-room-fixa.txt
  S0.4 trials T0, T1, T1'                                        trial-room.txt; trials/ (diffs, logs)
  H1  CD music readers (14 + S), commits 1 and 2                 h1-c1-readers.txt, h1-c2-readers.txt (all 15 equal reader-builds-c3.txt)
  H2  installed non-CD readers, physical, 24 CE, base vs c1      h2-readers.txt (scripts/readers.sh); h2/readers-diag/
  H3  four touched C files preprocess as before                  h3-pp-compare.txt (scripts/h3_pp_compare.py; inputs h3-args.txt,
                                                                 dry-run logs h3-logs/, stub tree h3-stub/, h3-vc2-base-link.txt)
  H4  the tool at commit 2                                       h4/record.json, h4-tool.log, h4/{replay,fix-a,off,on}/, h4/replay-tree.diff;
                                                                 stage objects: h4-stage-objects.txt (scripts/h4_stage_objects.sh)
  H5  linked page on H4's resident, fix A control                h5-page.txt
  H6  harness (ubsan, asan), guards, page                        h6-harness.log
  H7  callers and readers                                        h7-callers.txt (scripts/h7_callers.py)
  H8  two named mutations                                        h8-mutations.txt, h8/ (scripts/h8_mutations.sh)
  H9  room                                                       h4/record.json (room_on, room_off, image_growth_bytes)
  H10 VGA                                                        h10-vga.txt
  H11 admission, K-UI 8132389774cc                               h11-admission-8132389774cc.txt
  H12 reader inputs at each commit; tests                        h12/
  H13 stack                                                      h13/stack-on.json (fix A: stack-off.json)
  existing host tests that compile a touched file, base vs c1    regress/base.txt, regress/c1.txt (scripts/regress.sh)
  pre-commit harness and page runs                               harness/

Deviations and limits (also in the build report):
- Harness flags: the standalone's full -D flags do not link the harness (KUI_RETAIL_MANIFEST_SLOTS=128 leaves out the
  manifest encode/validate the model uses; MAP128's static assert needs 128 slots). As the spec allows, the harness uses
  the recipe's resident -D flags minus KUI_NATIVE_STANDALONE_MAP128 and KUI_RETAIL_MANIFEST_SLOTS=128, plus
  KUI_RETAIL_ASYNC_TEST/KUI_SCI_STREAM_TEST (the guard admits it). It is built on tests/test_retail_async_standalone.c
  (itself a variant of tests/test_retail_async.c), which gained a KUI_STANDALONE_SUITE_MAIN hook.
- Linked page test: a sibling tool, tools/check_native_stop_step_page.py, not an extension of
  tools/check_native_stream_report.py. Makefile.native-standalone-stream-report does not link at the base or at commit 1
  ("retail resident overlaps its guarded service stack"; regress/), so the sibling takes its layout from the general
  recipe with the switch. The shared-row comparison re-runs the new resident with fix A's label patched into its BUILD
  string; rows 0-217 are pixel-equal to fix A's resident.
- H3: the new header does not exist at the base; it is reached only through the four C files. The two VC2 CE recipes'
  retail_resident.c compile includes symbol headers generated from their own resident link, which fails at the base;
  for those two logs empty stub headers were used (the same input both sides). Sensitivity uses each file's standalone
  resident compile plus the switch as the recipe applies it (-DKUI_NATIVE_STOP_STEP=1 -DKUI_NATIVE_STREAM_REPORT=1).
- H4 "stage objects equal": not byte-equal. With the same label, every stage object is equal except retail_stage.o
  (it includes the generated standalone_symbols.h: the resident's region, region pointer, exports, callback and .bss
  end addresses moved with the 24-byte shrink) and stage_asm.o / entry_asm.o (they carry resident-sci.bin / stage.bin).
  retail_stage.o compiled with the off build's symbols header equals the off build's. The tool's record, built with two
  labels, also lists stage retail_display.o, which differs by the label only.
- The region moved: kui_retail_async_region_storage 8C007010 -> 8C006FF8, region 8C007040 -> 8C007020. STEP stays at
  region offset 0x3C4 (diag.rejected); its absolute address is now 8C0073E4.
- tests/test_toy_test_switches.py fails at the base; commit 1 updated the fingerprints of retail_display.c and
  retail_resident.c in tests/fixtures/toy-switch-production-text.json so that it fails with the same list (regress/).
- H13 uses the tool's default available stack (352 - 48 = 304 bytes).
- test_stage_distribution.py fails at commit 1 (reader inputs moved, not yet pinned), as at fix A's commit 1; passes at 1b, 2.

Left out (scratch only, rebuildable): H1's and H2's reader build logs, ELF files, object files. No game bytes are in
this folder.

Added after the build (20 December 2026, CST)
  Merged into claude/hopeful-franklin-iw92h9 by fast-forward to a23c0014.
  independent-read-diag-a.md   the one independent read: go, no code fix; two README additions taken.
  retail-native-standalone-2397bf1951ca.kui   fix A, carried under RESTORE/ (194f92e6...).
  package.py, README.template.txt   the packager (run from the repository root: package.py OUTDIR).
  package-README.txt, package-INVENTORY.json, package-SHA256SUMS.txt   the packaged texts.
  ZIP: KUI-Deep-Fighter-Diag-A-20DEC2026-0324-CST-a23c0014c59d.zip, 92,202 bytes,
       SHA-256 5298c8278187f0842e5ad4710caf824627f8638cedf7edd5343eb8972c25665c.
  SHA256SUMS regenerated over every file in this folder.
