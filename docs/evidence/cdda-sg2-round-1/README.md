# Star Gladiator 2 and Plasma Sword (US): round 1 build (evidence)

Design M of [docs/cdda-sg2-plasma-study.md](../../cdda-sg2-plasma-study.md),
built by its section 7 on 19 December 2026 (CST). The build's amendments are
in that study's section 12. Host checks only: nothing has run on a console,
and nothing here is packaged yet.

Round 1 covers three discs:

| Disc | Region | Serial | `1ST_READ.BIN` CRC-32 |
|---|---|---|---|
| Star Gladiator 2 trial | J | 6107181 | `780DCABA` |
| Star Gladiator 2 | J | T1204M | `3235BBF6` |
| Plasma Sword | US | T1207N | `0B9BD71C` |

Plasma Sword (E), T7005D-50, is not in this round. N1 has no row for it.

## Commits

| Commit | What |
|---|---|
| `e451460d` | Trial reader M: the memory-fit rows and extension bit 2. The switch `TOY_SG2` is off. |
| `c276be10` | Reader-inputs pin |
| `914a28b4` | `build_m.sh`, M's recipe. M's build ID is this commit. |
| `9a07b12f` | K-UI N1: reviewed records for programs read in pieces. `GUI_LARGE_ROWS` is off. Adds the tool, the rows and the test. |
| `11c2144f` | Reader-inputs pin |
| `c32612fe` | N1 on. The three pressings take `trial_m`. |
| `6e6ba115` | Reader-inputs pin. The K-UI build. |
| `9d45ffeb` | The study's amendments (docs) |

Identities: `outputs/identities.txt`. Reader M is `914a28b493c2`,
SHA-256 `f64a4fc7…cadcdb`, payload CRC-32 `53B8770E`. The K-UI is
`6e6ba115ca11`, SHA-256 `2280a871…235c`, payload CRC-32 `0cd72d74`.

## Files

| File | What |
|---|---|
| `build_m.sh` | Reader M's recipe (commit `914a28b4`) |
| `build_readers.sh` | Rebuilds every reader K-UI binds, plus M, in the clean worktree `$MBUILD/wt` |
| `real_route_limit.sh`, `make_limit_route.py` | `../cdda-cl-batch2-failure/real_route_prod.sh` at the console's room (amendment 9). K-UI's whole-program allocation is refused above `BOOT_LIMIT`, and each launch prints its source proof and its "Native" lines. |
| `routes.sh` | The production route over the 426: <ul><li>without a limit, on the new tree;</li><li>at 7,704,576 and 4,730,880 bytes, on the combined round's tree and make log (base) and on this one (new);</li><li>each with the standard reader `78b9fec622e6` and with reader M.</li></ul> |
| `route_compare.py` | Compares those runs, and each N1 seed with its row's wire |
| `linked_catalog.py` | Reads M's linked VGA and memory-fit catalogs from the stage, and checks that no memory-fit halfword meets a VGA edit or span |
| `trial/`, `trial-override.patch` | `../cdda-cl-batch2-failure/trial_route.py`, unchanged, with `b2diag_route.c`, whose mock pool moves past a program longer than 7.3 MB (amendment 10). The patch is applied only in a scratch tree, then reverted. |
| `outputs/reader-builds-c1.txt`, `-c3.txt`, `-c4.txt` | The twelve accepted readers and M, rebuilt after commits 1, 3 and 4. Every hash equals the delivered one. |
| `outputs/reader-inputs.txt` | The reader-inputs fingerprint at each commit |
| `outputs/make-n-compare.txt` | `make -n -B`, standard vs M: only `-DKUI_NATIVE_SG2=1` on the stage objects, plus the `TOY_SG2=1` line |
| `outputs/memory-fit.txt` | `tests/test_game_memory_fit.py`: synthetic, `--sg2` synthetic, and `--sg2` on the six original programs, read in place. PASS. |
| `outputs/stage-memory-fit.txt` | `tests/test_stage_memory_fit.py` on M (6 entries, 23 edits, bits 4) and on the standard reader (3 entries). PASS. |
| `outputs/extension-word.txt` | `tests/test_native_extension_word.py`: M has bits `0x4`, J has `0x1` as delivered, and the 11 others have no word. PASS. |
| `outputs/other-catalogs.txt` | No TV60, low-keep or port-split entry for these programs |
| `outputs/test-game-vga.txt`, `outputs/reader-vga.txt`, `outputs/linked-catalog.txt` | `make test-game-vga` (64 profiles), `check_native_test_vga.py` on M, and the linked catalogs. The four programs' VGA profiles are present, and no memory-fit halfword meets a VGA edit. PASS. |
| `outputs/large-rows-test.txt` | `tests/test_games_native_large_rows.py` with the delivery make log, M, and the four originals read in place. The rows equal `src/apps/games_native_large_rows.inc`. A is POOL_OVERLAP and B is READY. The replay passes on the unedited program and fails on the edited copy. 890 has no row. PASS. |
| `outputs/witness.txt` | `tests/test_games_native_witness.py`: PASS |
| `outputs/kui-build.txt` | The K-UI build: boot = runtime, and its identity |
| `outputs/kui-objects-compare.txt` | The base, commit 3, head with the switch off, and head builds, all at one path (amendment 11). Commit 3's `runtime.kui` equals the base. The switch changes only `games_retail.o`. |
| `outputs/check-gui-lines.txt` | `tools/check_gui_lines.py` at `6e6ba115`, clean checkout: PASS. It warns that eight docs-only commits of the parent branch are missing. |
| `outputs/verify-gui.txt` | `stage_distribution.py --verify-gui` on the K-UI: 1,556 checks, exit 0 |
| `outputs/route-unlimited.txt` | The standard reader over the 426 with no limit, new vs the combined round: 0 rows differ (READY 203). The file is byte-identical to `../cdda-combined-19dec/outputs/sdk/std-426.jsonl`. |
| `outputs/route-limits.txt`, `outputs/route-limits-results.txt` | At both limits: <ul><li>standard reader, base vs new: 0 rows differ;</li><li>M, base vs new: only 1230, 1231 and 891 differ, UNSUPPORTED to READY on the first and the repeat launch;</li><li>new K-UI, standard vs M: the same three;</li><li>each seed equals its row's wire;</li><li>890 stays UNSUPPORTED.</li></ul> |
| `outputs/sdk/*-rows.jsonl`, `outputs/sdk/full-files.txt` | Those runs' rows for 1230, 1231, 891 and 890, and the SHA-256 and line count of each full run (not stored) |
| `outputs/trial-route.jsonl`, `outputs/trial-route-defines.txt`, `outputs/trial-compare.txt` | The trial routing, 18 rows. The 15 earlier rows equal the combined round's in every field. For the three M rows: <ul><li>the pins hold;</li><li>A: "checksum mismatch";</li><li>B stages `914a28b493c2` with no changes;</li><li>C: "reader mismatch".</li></ul> |

The launch-check fixtures were also run, and their outputs are not stored.
All pass:

- `make test-games-native-cache` and its K2 build;
- the fixture built with `-DKUI_NATIVE_LARGE_ROWS=1`;
- `test_games_native_alias_crc`, `test_native_service_inventory`,
  `test_smash_launch_timing` and `test_games_native_route`.

## Commands

From the repository root, with `MBUILD` a scratch folder:

1. `git worktree add --detach $MBUILD/wt 6e6ba115`, and `$MBUILD/kwt` for the
   K-UI build.
2. `MBUILD=... bash build_readers.sh`.
3. `SCRATCH=$MBUILD bash docs/evidence/cdda-group-e-round-1/kui_build.sh
   $MBUILD/kwt 6e6ba115ca11 $MBUILD/kui-on`.
4. `python3 tools/check_gui_lines.py` in `kwt`.
5. `python3 tests/test_games_native_large_rows.py --makelog
   $MBUILD/kui-on/make.log --module M.kui PROGRAM...`. The programs are
   read in place, and the tool runs under `python3 -I`.
6. `MBUILD=... COMBSCRATCH=... B2_CORPUS=... bash routes.sh`, then
   `python3 -I route_compare.py`.
7. `git apply trial-override.patch` in `wt`, then `python3 -I
   trial/trial_route.py`. Afterwards, `git checkout
   src/apps/games_cdda_trials.inc`.

No private game data is stored here: the programs are read in place, and
paths are written `$CORPUS` and `$M`. Neither the make log nor the built
files are stored.

## Not measured

- Any console run.
- The stage's own load, SHA-256 and replay of the 9.5 MB program on
  hardware, and its stack depth and pool use there.
- The trial gate end to end on the host with a program read in pieces. Only
  the route harness and code reading cover it.
- `tests/test_native_standard_manifest.py`, which section 7 does not name.
- Plasma Sword (E).
