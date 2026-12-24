Deep Fighter fix A build (docs/cdda-deep-fighter-fix-a-spec.md), worktree .claude/worktrees/dfa, branch dfa-build.
Host checks only. Nothing run on a console. Not pushed, not merged, not packaged.

Commits (on 8e21c9fe; Main fa292790 already contained, no merge needed):
  b3321ec9  1   Fix A: switch KUI_RETAIL_NATIVE_DISC_HEADER, guards, hook, recipe flag, host tests
  c512b31e  1b  reader-inputs pin cee213c4... -> 09bb25b3ed7999719873db684e134e9a4d217c6e1d5253bed968e178db9007f9
  2397bf19  2   tools/build_standalone_disc_header.py (label 2397bf1951ca)

New module: retail-native-standalone-2397bf1951ca.kui (= h4/retail-native-standalone.kui)
  build 2397bf1951ca, file 72,884 bytes, payload 72,820 bytes, payload CRC-32 26862E0F,
  SHA-256 194f92e692fec899bd108212910ffb62c97eea40921e9c9e028527cf3d8be54b
Installed base: 5032d31d211d, 0b657f029ae7e95a0747eeee3c86748d4c9072b5cf804ba2c13881f0adfa8ffb, payload 72,784, CRC C3E5A00E

Check -> file
  S0.1 Main head, check_gui_lines --installed-has 5032d31d...  s0.1-main-head.txt, s0.1-check-gui-lines.txt
  S0.2 replay gives 0b657f02... exactly                         s0.2.txt (scripts/s0_2_replay.py; build in s0.2/)
  S0.3 spec rerun.sh: five outputs equal SHA256SUMS             s0.3-rerun.txt (scratch s0.3-rerun/); room arg = main checkout's 7 Dec build (read only)
  S0.4 room.py on the replay resident = room.txt layout          s0.4-room-replay.txt (line 2 differs as expected: replay resident = module bytes, no label difference)
  H1  CD music readers (14 + S) at commits 1 and 2              h1-c1-readers.txt, h1-c2-readers.txt (logs h1-c1-logs/, h1-c2-logs/) vs docs/evidence/cdda-looney-tunes-l1-build/reader-builds-c3.txt
  H2  installed non-CD readers + 24 CE recipes, base vs c1      h2-readers.txt (scripts/readers.sh = cdda-f1-round-1/readers.sh with paths pointed at the dfa worktree; logs h2/readers-fixa/logs, ce/)
  H3  retail_resident.S preprocessing, base vs c1               h3-pp-compare.txt (scripts/h3_pp_compare.py; dry-run logs h3-logs/)
  H4  the tool at commit 2                                       h4/record.json, h4-tool.log, h4/{replay,off,on}/, h4/replay-tree.diff
  H5  commit 1's linked test on H4's resident                    h5-hook-test.txt
  H6  room on H4's resident                                      h6-room.txt
  H7  model_fix_a.py rerun = outputs/model-fix-a.txt             s0.3-rerun.txt (model-fix-a.txt 63550945..., part of rerun.sh)
  H8  two mutations fail H5                                      h8-mutations.txt (scripts/h8_mutations.sh; h8/)
  H9  make test-game-vga; check_native_test_vga.py              h9-vga.txt (folders of links h9-vga-folder/, h9-vga-installed/)
  H10 admission, K-UI 8132389774cc                               h10-admission-8132389774cc.txt
  H11 reader inputs at each commit; tests                        h11-reader-inputs.txt, h11-*-test_*.txt
  trial build of the test target (pre-commit)                    trial-test.log

Copied into the repository on 19 December 2026 (CST). Left out (scratch only, rebuildable): h1-c1-logs/ and
h1-c2-logs/ (reader build logs; h1-c1/c2-readers.txt keep the results), h2/readers-fixa/logs/, ELF files, object
files and the host model executable s0.3-rerun/emu-fixa. independent-read-fix-a.md is the independent read;
independent-read-h4-rerun.log its rerun of the replay. No game bytes are in this folder.
