# K-UI 05328bcd4355: free the menu songs only when the program does not fit

One K-UI change on `7a8042b1d4e0`, commit `05328bcd`. It replaces
7a8042b1's unconditional release, which stopped the menu music at the
start of every SD launch (the owner's 18 December run). Now an SD
launch (actions 58, 121, 122) hands the shared release to the
whole-program check; the check calls it at most once, only when the
program's allocation fails, and then allocates again. Files:
`src/apps/games_native_cache.inc`, `src/dreamcast/main.c`,
`tests/test_disc_handoff_gui.py`, `tests/test_games_native_cdda_route.{c,py}`.
`include/kui/games_retail.h` is a reader input and is unchanged; every
reader is unchanged (reader-inputs digest matches config).

- `kui-boot-05328bcd4355.kui` = `kui-runtime-05328bcd4355.kui`:
  4,022,628 bytes, payload CRC32 `02DF1DD2`, SHA-256 `81436b17…1d92`.
  Built by `../cdda-group-e-round-1/kui_build.sh` in a clean worktree
  at `05328bcd`.
- `outputs/check-gui-lines.txt`: PASS, every active line contained.
- `outputs/verify-gui.txt`: `--verify-gui` against the R3 port's
  stage, 1,556 checks passed [host].
- `outputs/test-disc-handoff-gui.txt`: the setter is called before SD
  preparation and cleared after it; disc launches still release first
  [host].
- `outputs/cdda-route.txt`: 144 cases, including "R7 program held after
  the memory release" (one refused allocation, one release, the family
  built from the whole program, no piece passes) [host].
- `outputs/mutant-no-retry.txt`: with the second allocation removed,
  that case fails (family 0, one piece pass) [host].
- `outputs/cache.txt` (150,093 checks), `outputs/witness.txt`,
  `outputs/sci2-gui-link.txt`: PASS [host].
- `package.py`, `README.template.txt`: the manual-copy archive
  `KUI-SD-menu-release-2-18DEC2026-1751-CST-05328bcd4355.zip`,
  5,915,841 bytes, SHA-256 `a9b21b2a…7eb5`, report file ID
  `535FCC48E464B6DB114AEAE2E8C9F1C5`; `package-*` are the delivered
  copies.

Not run: the broad launch suites, any review, and any console run.
Whether the release leaves a block large enough is shown on the
console only (7a8042b1d4e0 freed the songs earlier, before
preparation's other allocations).
