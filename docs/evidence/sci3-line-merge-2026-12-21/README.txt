The SCI3/SCI4 line merged into the regular-games thread (21 December 2026, CST).
Host checks only. Nothing run on a console. Not pushed. No reader built new, no reader changed, no K-UI packaged.

Commits (worktree .claude/worktrees/sci3m, branch sci3-merge, on 2236bae7):
  088fd7bb  merge --no-ff of claude/project-thread-f3qmr9 at 814d9fb7 (PR #41); merge base fa292790 (Main)
  83de8469  reader-inputs pin after the SCI3 line merge: 8d89cc28... -> fced255e... (config/distribution.json only)

Conflicts (two files; AGENTS.md did not conflict and the merge does not change it):
  config/distribution.json  reader_inputs_sha256: this thread's 8d89cc28 kept in the merge commit (each line had pinned
                            its own tree's digest); the merged tree's printed digest fced255e pinned in 83de8469.
                            retail-physical.kui's file hash (3110e06f, SCI4 Standard 9209cc9e1e42) merged cleanly.
  docs/gui-lines.json       "installed": this thread's 8132389774cc kept, with its "previous" cc6766ddcea1. The SCI3 line's
                            "check_gui_lines" note kept under "installed"; its SCI4 test K-UI 90dc5a7618f5 (whose recipe
                            restores 8132389774cc afterwards) kept under a new top-level "test_builds" list. "lines" was
                            the same on both sides; the SCI3 line itself is not listed (left for a docs commit).
  docs/accepted-progress.md, Makefile: merged without conflict (26 and 19 lines added from the SCI3 line).

File -> what it shows
  merge.txt                  commit parents; pins on each side, in the merge commit, after; printed digest; the reader
                             inputs that moved (3 files added: Makefile.retail-physical-sci4-test, src/experimental/sci3/sci3.c,
                             tools/build_sci4_physical.py; no existing input changed)
  a-h1-merged-readers.txt    a. the 14 CD music readers (VPRIME=639839a7adba) plus S (build_s.sh, 08d46058a9ed), clean
                             worktree of 83de8469, empty build folders: all 15 equal
                             docs/evidence/cdda-looney-tunes-l1-build/reader-builds-c3.txt (scripts/h1.sh)
  a-h1.log                   a. the run's summary and time
  b/                         b. tools/build_standalone_stop_step.py --revision a23c0014c59d: 765c265d... (72,860 bytes,
                             switch off = fix A); tools/build_standalone_disc_header.py --revision 2397bf19...: 194f92e6...;
                             run from a clean worktree of 83de8469 (records, run logs, modules.sha256)
  c/                         c. tools/build_vga_sd.py --revision 5032d31d211d: the six SD readers identical to the merged
                             head's resources/distribution, retail-physical = the parent fa0ef218 as expected;
                             tools/build_sci4_physical.py --revision 9209cc9e1e42: retail-physical.kui identical (3110e06f);
                             compare.txt matches docs/evidence/sci4-off-delivered-accept/proof.txt line for line
  d/                         d. BEFORE 2236bae7 = AFTER 83de8469 (scripts/readers.sh, diag A's H2 with this worktree's
                             paths): CD music reader 2169b7ca8619 = packaged bytes both sides, installed dual f8807cb16561,
                             Test 84 dual, physical root (parent recipe) equal; 24 Windows CE recipes, 0 differ or failed
  e/                         e. host tests, base 2236bae7 and merged 83de8469: test_stage_distribution OK/OK,
                             test_nightly OK/OK; make test-sci3 (merged only; the target does not exist at the base):
                             14 PASS groups, 105 checks, 0 failures; the diag A harness (H6: make -B -f
                             Makefile.native-standalone-general BUILD=build/h6 BUILD_ID=a23c0014c59d STANDALONE_DISC_HEADER=1
                             STANDALONE_STOP_STEP=1 standalone-stop-step-test) rc 0 on both, the same result lines as diag A's
                             h6-harness.log (STOP_STEP cases 10, checks 16594 ubsan / 11222 asan; 19 PASS guards).
                             No failures at the base, so none to compare.
  f-check-gui-lines.txt      f. tools/check_gui_lines.py in the clean merged worktree: PASS, every listed line contained
  g/                         g. K-UI ELF of 2236bae7 and of 83de8469 built by scripts/kui_build_elf.sh (kui_build.sh of
                             cdda-group-e-round-1 stopped at the linked ELF: no package) with build ID 00000000c3e1;
                             objcmp.txt: 899 objects, lists equal, none differ without debug sections (with debug sections
                             293 differ, by the tree path only); elf-without-debug.sha256: the two ELFs identical without
                             debug sections (0bf5119b...); elf-sections.diff: only .debug_line_str (+6 bytes, the path).
                             native_vmu_standard.o is equal: its added lines are under KUI_NATIVE_STANDARD_TEST_BUILD /
                             _TEST_CONTROL_BUILD, which the tracked header never defines. The module bundle object is equal.
  scripts/                   h1.sh, readers.sh (diag A's with this worktree's paths), run_abcd.sh (a-d), run_g.sh,
                             kui_build_elf.sh

Limits:
- b and c replay recorded historical sources (bcbd183b, e79da8ce, ec04bb0b, 3f757bc2 plus recorded diffs) in temporary
  worktrees; they show the merged head's tools still give the delivered bytes, not that the merged head's own source
  gives them. a and d build the merged head's own source.
- g compares objects and the linked ELF only; no runtime.kui was packaged and no K-UI link test was run.
- Left out (scratch only, rebuildable): build logs, ELF files, built modules.
