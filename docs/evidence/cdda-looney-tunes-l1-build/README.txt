Looney Tunes fix L1 (trial reader S) build, 20 December 2026 (CST). Host checks only; nothing packaged; no console run.
Branch lts-build (worktree .claude/worktrees/lts):
  379c1c31 merge origin/main fa292790 (tree unchanged, 246f1bb4)   c04a6a31 commit 1   f70b3b77 commit 1b
  08d46058 commit 2 (S's recipe; S = 08d46058a9ed)                81323897 commit 3 (K-UI 8132389774cc)
out/                 retail-native-cdda-s-08d46058a9ed.kui, kui-runtime-8132389774cc.kui, kui-boot-8132389774cc.kui
identities.txt       K-UI and S identities, reader-inputs fingerprint
main-head.txt, check-gui-lines-{base,merge,c3}.txt   Main head and the K-UI lines check (FAIL before the no-op merge, PASS after and at c3)
reader-builds-c1.txt, -c3.txt, logs-c1/, logs-c3/     H1 (14 readers, plus S at c3)
h2-pp-compare.txt    H2;  h3-s-vs-std.txt H3;  h4-stage-memory-fit.txt H4;  h5-game-memory-fit.txt H5
h7/                  H6 (wire bytes 24-27) and H7 (record windows), std and S
h8-rerun.txt, h8-rerun/  H8 and H13 (the spec's rerun.sh; catalogs.txt differs as expected: commit 1 adds the row)
model-s.txt, model-s/    the model on S's linked edit, and two mutations
mutations-host.txt   catalog mutations against test_game_memory_fit --space-race with the originals
h9-vga.txt           H9;  h10-trial-compare.txt, h10/ H10;  h11/ H11;  h12-routes.txt, h12/ H12
h14-kui-objects.txt  H14; kui-new/ (commit 3 K-UI: make.log, package, ELF), kui-base/ (cc6766dd at the same ID)
h15-b1-admission-*.txt  H15;  h16-*.txt/.log H16 (make targets, witness, verify-gui)
scripts/             every script and scratch patch written for these checks
stage-out/           tools/stage_distribution.py --output at commit 3 (the --stage for verify-gui)

Copied into the repository on 20 December 2026. Left out (scratch only, rebuildable): kui-base/ and kui-new/
(K-UI builds, ELF and make logs; kui-new's make.log kept as kui-new-make.log), stage-out/ (stage_distribution
output), logs-c1/ and logs-c3/ (reader build logs; reader-builds-c1/c3.txt keep the results), h12/*.jsonl (the
426-program route rows; h12-routes.txt keeps the comparison) and the two host model executables in h8-rerun/model/.
out/ is flattened: the three .kui files sit in this folder. build_s.sh is the committed recipe (commit 08d46058).
No game or launcher bytes are in this folder: the owner's files were read in place only.
