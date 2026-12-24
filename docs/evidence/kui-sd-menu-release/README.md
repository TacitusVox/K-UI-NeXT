# K-UI 7a8042b1d4e0: free the menu songs before an SD game's preparation

One K-UI change on `85eb1c0e71b1`, commit `7a8042b1`
(`src/dreamcast/main.c`, `tests/test_disc_handoff_gui.py`). Why: the
diagnosis in `docs/cdda-ab-r3-port.md`. Every reader is unchanged.

- `kui-boot-7a8042b1d4e0.kui` = `kui-runtime-7a8042b1d4e0.kui`:
  4,022,564 bytes, payload CRC32 `85B6C1E5`, SHA-256 `c311d475…adc9`.
  Built by `../cdda-group-e-round-1/kui_build.sh` in a clean worktree
  at `7a8042b1`.
- `outputs/check-gui-lines.txt`: PASS, every active line contained.
- `outputs/verify-gui.txt`: `stage_distribution.py --verify-gui`
  against the R3 port's stage, 1,556 checks passed [host].
- `outputs/test-disc-handoff-gui.txt`: the extended handoff test
  runs the shared release for disc and SD launches and pins the SD
  call before preparation. Removing the call fails it [host].
- `outputs/sci2-gui-link.txt`: the build's SCI2 link check.
- `package.py`, `README.template.txt`: the manual-copy archive;
  `package-README.txt`, `package-INVENTORY.json`,
  `package-SHA256SUMS.txt` are the delivered copies.

Not run: `make test-shared-game-launch` and the other broad suites
(the change touches no reader or launch rule), any review, and any
console run.
