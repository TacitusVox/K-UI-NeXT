<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the pd 2.02 CD music reader for Cleopatra Fortune (Japan), the build (host only)

For [section 4 of the study](../../cdda-cleopatra-study.md). Nothing here ran on a console. The owner's programs are
private: read in place, with no program bytes, listings or disc data here.

- **Reader:** `retail-native-cdda-pd202-2109d2a0ef78.kui`, on the card `KUI/apps/games/retail-native-cdda-pd202.kui`.
  376,392 bytes, payload 376,328, CRC-32 `AAB37CDC`. SHA-256
  `6681ed9e9cfd5ac976920d38c657257c72e63b9934aa40558e53547c8e73c75a`. Built by `build.sh pd202 DIR`; the same bytes
  twice, in new folders.
- **K-UI:** none was built. One K-UI is to come from the merge of this and other fixes.
- **Reader commits:** `df4c4710` the record; `dca5350f` the submit hook; `a50994a2` the lock gate; `2109d2a0` the
  recipe, the reader's label.
- **K-UI commits:** `b1582ae8` driver and layout; `3c64d70c` exit rule 26; `a2eb65f4` start-up row, route, trial row and
  log line.
- **Reader inputs:** `60eafdb1`, from `c0267822...` to `0639adaf...`.
- The checks ran at `a2eb65f4`. `60eafdb1` changes the hash only; the suites marked + ran on it.

| Check (study 4.5) | Result file | What ran | Answer |
|---|---|---|---|
| 1 | `accepted-runs-readers.txt`, `delivered-readers.txt`, `more-readers.txt` | `../cdda-run-fix/check-run-fix-readers.sh`, `../cdda-b1-build/readers15.sh`, `../cdda-yamazaki-build/three_more.sh`, reader Y by its recipe | 31 readers rebuilt, all the same bytes: 12 with runs, 15 without, round B1's, the everyday stand-alone, Deep Fighter's and Yamazaki's |
| 1, Windows CE | `wince-inputs.txt`, `wince-readers.txt` | `../cdda-yamazaki-build/wince_inputs.py`, then `../cdda-s1-zero-tail-cache/check7_ce.py` | All 24 recipes read `Makefile.dc`, which changed, so all 24 were built before and after: 0 payloads differ |
| 2 | `room.txt` | `stage_stack.py` against the standard reader `1897440c59f4` | Worker 54,528 to 54,720 bytes (+192), 1,664 left below its stack; stage 367,152 to 368,136 (+984). It links in its span |
| 3 | `launch-path.txt` | `record.sh`, `launch_path.sh` on program 156 and the start-up model's memory | K-UI's record replays in the stage; every entry check holds; the game's own allocator gives the lease at `8C18C940`, 0x47000 bytes; the live windows match before and after it |
| 4 | `models-and-hosts.txt`, `reader-host-suites.txt` + | `tests/test_native_pd202_hook_tail.py`, `test_native_pd202_lock_gate.py` on the linked worker; the suites of commits 1 to 3 | The hook and the gate equal the driver's own instructions. The gate's shapes hold on program 156, and 894 changed words are refused before any write |
| 5 | `routes-426.txt` | `routes_all.sh` on `8f2bfe5d` and on this tree, `routes_compare.py` | On the standard reader every program keeps its result. On its own reader Cleopatra Fortune is READY, also from the stored record. The other 14 pd 2.02 programs stay refused, with the same text |
| 6 | `trial-route.jsonl` | `trial_routes.py` with the packaged files | Cleopatra Fortune takes `2109d2a0ef78`. A wrong or missing file is refused with its text and nothing is started |
| 7 | `vga.txt` | `make test-game-vga`, `tools/check_native_test_vga.py` | Pass, for the standard reader and this one |
| 8 | `kui-host-tests.txt` +, `models-and-hosts.txt` | `make test-shared-game-launch`, `tests/test_games_native_witness.py`, `tests/test_games_native_pd202_route.py` | Pass |

Result files are in `results/`. `SHA256SUMS` covers every other file in this folder.

## What the study did not say

- **Rounding.** This game rounds its two raw buffers down to 32 bytes. The reader's layout bind rounded up. Under the
  switch it follows the record.
- **No capability bit for exit rule 26.** Its bit is Lake Masters' in a module's capability word. K-UI admits driver
  family 6 with exit family 26 on this trial route alone.
- **The third lock gate takes the variable gate's slot.** This reader refuses the variable layout form. It runs one
  program, which does not have it.

## Limits

- **Check 1, Windows CE:** "before" is a separate worktree at `8f2bfe5d`. Two earlier tries failed because the first
  "before" tree was an incomplete copy without git; they compared nothing. The 24 digests are also those of
  `../cdda-b1-build/results/wince-readers.txt`.
- **Check 2:** `tools/check_vmu_native_stage_stack.py` refuses the standard reader and this one with the same message, so
  it proves nothing about either. The frames in `room.txt` are not a bound on the deepest call chain.
- **Check 3:** the reader's C code runs compiled for the host with the stage's switches, on memory the emulator made. The
  game's own code runs in the emulator, without interrupts or a drive. The linked stage did not run.
- **Check 4:** the hook test's visitor is a stub. Cache and P2 fetches are modelled, not measured. One case of
  `tests/test_sh4_delay_slots.py` is skipped, as before this round.
- **Check 5:** on the standard reader Cleopatra Fortune's launch looks up other stored-record keys than before (6, not
  13), because it now has a start-up row. Its answer is the same. Star Gladiator 2 (two pressings) and Plasma Sword
  answer POOL_OVERLAP on their reader in this harness, before and after.
- **Check 6:** the programs are authored ones of each row's size and CRC-32. The run that reaches staging replaces the
  row's two pins and the SDK's answer. The real program's record is check 5's.
- **Check 8:** no K-UI was built, so `check_gui_lines.py`, the K-UI verify step and the comparison of boot.kui with
  runtime.kui did not run. They belong to the merged K-UI. `GUI_PD202` 0 and 1 both compile the seven K-UI objects that
  take it; the whole K-UI was not linked. In those objects K-UI grows by about 12 KB.
- `tests/test_native_early_sdk_hook_tails.py` expects the two-tail hook and fails on this reader's worker; it was not
  written for it. `test_native_pd202_hook_tail.py` covers all three tails.

## Not established

Anything on a console: the start, the controller, the music, saving a report. Also: how much of its pool the game uses in
play, whether it leaves the last two stream ports free, how it asks for its CD tracks, and the driver's own recovery after
more than 60 failed starts. The study's section 6 has the list. The independent read has not been done.
