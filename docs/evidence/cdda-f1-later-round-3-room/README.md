# F-1 later kinds round 3: the room study's evidence

Record: `docs/cdda-f1-later-round-3-room.md`. Nothing here is a delivery.
The padded K-UI was built only to measure the layout; it was never committed.

How it was run (one scratch worktree at `8eec1e9b3db7` under `/dev/shm`, removed afterwards):

1. `bash tools/build_distribution_gui.sh --candidate` (gui.sh's recipe).
2. `measure.sh <worktree>` → `outputs/base-layout.txt` (packages `runtime.kui` with
   `--build-id 8eec1e9b3db7`, copies it to `boot.kui`, prints the layout and the room
   under `tools/runtime_package.py`'s limits). The rebuilt `runtime.kui` is
   byte-identical to the delivered one (`52ca41c5…`, `../cdda-f1-later-round-1b/kui-runtime-8eec1e9b3db7.kui`).
3. `checks.sh <worktree> <logs>` → `outputs/base-checks.txt`, `outputs/checks-base/`.
4. `git apply pad.patch` (2,560 bytes of never-called code in `.text`, from
   `src/dreamcast/main.c`), the same build command (an incremental relink), then
   `measure.sh` → `outputs/pad-layout.txt` and `checks.sh` → `outputs/pad-checks.txt`,
   `outputs/checks-pad/` (only the logs that differ from the base's are kept; the
   SHA-256 of every log of both runs is in `outputs/checks-sha256.txt`).
5. `git checkout -- src/dreamcast/main.c`; the worktree was then removed.

Other files:
- `outputs/layout-diff.txt`: `diff base-layout.txt pad-layout.txt`.
- `outputs/linker-verbose.txt`: `kos-cc -Wl,--verbose` on a trivial program: the
  linker script K-UI links with and its `.subN` lines.
