<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: CD music per-game triage

For [cdda-per-game-triage.md](../../cdda-per-game-triage.md). Run 19
December 2026 (CST) on the host. Docs and host analysis only. Nothing was
built for delivery. **No console run.**

No program bytes are in this folder: only ids, titles, products, sizes,
CRC-32s, answers, addresses and flags. The scripts read the programs in
place from the owner's corpus (`B2_CORPUS`) with `python3 -I`. The CRC-32
column is computed from each disc's boot program, read in place.

## Inputs

| Input | Identity |
|---|---|
| K-UI source | commit `a93e466e` (branch head: `0bc8f83d` plus kit L's fix L1 and docs), a clean detached worktree |
| K-UI make log | the kit L fix's own K-UI test build `63c4f716333c` (the same source under `src`, `include` and the Makefiles as `a93e466e`): `make.log` SHA-256 `3021d1bd3991e3f4af74255ee5fa5dbac161f957f31c29b23ff8c0209a4fc281` (not stored) |
| Standard CD music reader | `../cdda-r3-merge/retail-native-cdda-78b9fec622e6.kui`, SHA-256 `3d55f24fea397bf61829ac41559373767ed1a0f2e7c14fe276e6440cfcf84ec4` |
| Kit readers C, D, F, G, H, I, J | the delivered files, SHA-256 `1eb44b16…156f`, `41932b1e…b12e`, `d77d97b3…87bc`, `9214cc50…b1b3`, `9984385c…8637`, `02421a43…ffde`, `54f8a8c7…32b6` |
| Kit reader L (fix L1, in flight) | `c40c5bbee67a`, built at the fix's commit, SHA-256 `bb2f39ebb173f079d8fa7ec1ad6380daec7d283093158b53084c7163e14e3470` (not stored) |
| Corpus record | `../cd-audio-corpus-2026-11-20/games.json`, SHA-256 `61b58177ff2ed6c94e4b55c7abf9db795b0399d1b44784d34681c3542dfe3617` |
| Corpus loader | `../cdda-b2-study-2026-12-05/corpus.py`, SHA-256 `0efdb4aa…e16d` |
| Harnesses reused | `../cdda-cl-batch2-failure/real_route_prod.sh` (`639bdfa3…ceada`) and `make_real_route.py` (`35da27ae…a46a0`); `../cdda-group-e-round-3/routed.py` (`4f5b93a6…c278`) and `build_gates.sh` (`f1f62591…38dc`); `../cdda-group-e-study/ge_gates.c` (`41184f47…31a9bb`), `run_gates.py` (`44366e15…d461`), `groups_today.py` (`c5cbc563…23ef1`) |

## Files

| File | What |
|---|---|
| `run.sh` | The commands, as run, with the paths as variables |
| `table.py` | One row per soundtrack disc (4 or more HD audio tracks): K-UI's routed answer, reader, log, group and the boot program's CRC-32 |
| `standing.py` | The standing from the records, by id: heard (86), copies by evidence (17), asked for no track (5). Hand-entered; the sources are in the triage doc's "Inputs" |
| `triage.py` | Sorts each remaining disc into a category and a fix group |
| `outputs/soundtrack.tsv` | The 183 soundtrack discs |
| `outputs/triage.tsv` | The 92 not heard and not "asked for no track": category, fix group, note, K-UI's log |
| `outputs/routed426.jsonl` | K-UI's routed answer over the 426: READY 215 |
| `outputs/kitL.jsonl` | Redline Racer on the fix L1 reader: READY, record `33ee8b8e…` |
| `outputs/gates-refused.txt` | Every gate of the launch check on its own, for the 54 refused soundtrack discs |
| `outputs/compare.txt` | This run against the group E round 3 recount at `0bc8f83d` |

Not stored, because they equal stored files byte for byte
(`outputs/compare.txt`): `prod-std-426.jsonl`, `kit{C,D,F,G,H,I,J}.jsonl`
and `gates426.jsonl`. They are `../cdda-group-e-round-3/outputs/` under
the same names.

## Results [count]

- Routed READY 215 of 426, the same rows as at `0bc8f83d`. The only
  difference in any output is Redline's `asked_digest`, which binds the
  reader file.
- 183 soundtrack discs: 129 READY, 54 refused (B 8, C 10, D 6, E 23, F 7).
- The Expendable and CART readers cannot be loaded by this harness (exit 3,
  its lease check). Expendable (US), Millennium Soldier (E), CART (U) and
  Super Speed Racing (J) take those readers on the console; here they show
  the standard reader's answer.

## Limits

- Host checks only. Nothing here runs a reader's stage.
- `trial_route.py` (the launcher path with packaged files) was not rerun.
  The routed answers equal the recount at `0bc8f83d`, and no triage target
  outside the in-flight round is a trial row.
- The standing (heard, copies, no track) is taken from the records, not
  recomputed.
- No game program other than the boot program of each disc was read. The
  game programs behind launchers (`RELEASE.BIN`, `SPACERACE.BIN`,
  `QUAKE3/Q3_USA.BIN`) were not checked.
