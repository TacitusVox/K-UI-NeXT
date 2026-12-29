<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Speed Devils Online (US), the build (host only)

For [section 9 of the study](../../cdda-speed-devils-online-study.md), commits 1 and 2. Nothing here ran on a console.
The programs are private: read in place, with no program bytes, listings or disc data here.

- **K-UI commits:** `a9712cc0` the direct start's row; `6807dea2` layout rule D19, number 15. Built on the 4 Wheel
  Thunder commits, `b2d6d427`.
- **Switch:** `GUI_SWAP_ROOT` in `Makefile.dc`, on by default. Without it K-UI refuses the disc with CD music On.
- **Reader:** none built. The disc uses the everyday reader, build `1897440c59f4`, payload CRC-32 `A06FCA2A`.
- **K-UI:** none built. One K-UI is to come from the merge of this and other fixes.
- **Before a console run:** the page wants the European disc's files read first (section 9.5). They tell whether the
  game's pictures fit beside the reader's block. This build does not answer that.

## Checks

| Check (section 9.7) | Result file | Answer |
|---|---|---|
| 2, readers | - | Not run here: it belongs to the merged tree. No reader recipe sets the switch. The reader-inputs hash moves (`Makefile.dc`, `vmu_native_layout.c`, `.h`) |
| 3, objects | `objects.txt` | With the switch out, the K-UI objects are the bytes of commit 1's tree |
| 4, 426 programs | - | Not run here: it belongs to the merged tree |
| 5, the two programs | `route.txt`, `route-before.jsonl`, `route-after.jsonl` | Launcher READY `ee39da9a...`. `SDO.BIN` refused before commit 2, READY `1cbe6c1a...` after, with "exit rule family 19", "layout rule D19" and "allocator syMalloc 2.01". Not stored: the repeat launch builds the check again. Looney Tunes' game program and three neighbor discs: every field as before |
| 5, the rule | `rule-gate.txt` | Found only with the bit of D1 and D2: call `8C0BBD80`, receive buffer `8C276430`, send buffer `8C26A410` |
| 5, the reader's start checks | `stage-check.txt` | The record passes them at both ends of the reader's block, with the study's values |
| 6, tests | `host-tests.txt` | All pass, with a new state, `swap`, in `tests/run_native_exit_rules.sh` |

Checks 1, 7 and 8 (`check_gui_lines.py`, `--verify-gui`, the independent read) belong to the merged tree and a built
K-UI.

## Run it again

```
git worktree add BEFORE a9712cc0          # with its toolchain, .deps
B2_CORPUS=<start-up bundle> LAUNCHER_FILES=<folder with sdo/ and lt/> \
  bash docs/evidence/cdda-speed-devils-online-build/checks.sh BEFORE WORK
make test-native-direct-start test-games-native-cache test-native-exit-rules test-gui-launch-preparation
make test-shared-game-launch
```

`checks.sh` takes a few minutes. `WORK` lies outside the repository. `SHA256SUMS` covers every other file in this
folder.

## Differences from the page

- The rule's number is 15, as the page now says. The study's trial used 10; the record is the same.
- The rule comes after D10's and D16's passes. D16 is new since the page was written.
- A D19 record is excluded from K-UI's stored records by name. The page relies on the 2.01 allocator for that, which
  holds for this disc; the exclusion covers a disc without it.

## Limits

- The reader's start checks ran compiled for the PC. The linked reader did not run.
- The European disc (T17713D 50) has no row. Its game program has not been read.
- Not established: anything on a console.
