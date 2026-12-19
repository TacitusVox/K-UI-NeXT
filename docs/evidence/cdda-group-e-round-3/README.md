<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: CD music group E, round 3 (the recount and the Viva trial reader)

For [cdda-group-e-round-3-spec.md](../../cdda-group-e-round-3-spec.md).
Run 19 December 2026 (CST) on the host. Docs and host analysis only.
Nothing here was built for delivery. **No console run.**

No program bytes are in this folder: only ids, addresses, sizes, flags,
counts, version strings of SDK libraries, CRC-32s and SHA-256 digests.
The harnesses read the programs in place from the owner's corpus
(`B2_CORPUS`), with `python3 -I`, from outside the game folders. Paths in
the outputs read `<corpus>` and `<tree>`.

## Inputs

| Input | Identity |
|---|---|
| K-UI source | commit `0bc8f83d42a4bdc23f365eddfa0d1f223fe36d08` (K-UI `0bc8f83d42a4`, installed and accepted), a clean detached worktree |
| K-UI build, for its make log | `../cdda-cl-batch2-port/kui-boot-0bc8f83d42a4.kui`, SHA-256 `ccd5deab163ea848ae7e1be97ff93f8e3a3ad7f6267597aed7ea70ea67fe8320`; the build's `make.log`, SHA-256 `24b829ed98cd20b1cae30c86b7968c098ae5d88f1a9fe0adcc13d6288e55e639` (not stored; its switches are in `outputs/prod-switches.txt`) |
| Standard CD music reader | `../cdda-r3-merge/retail-native-cdda-78b9fec622e6.kui`, SHA-256 `3d55f24fea397bf61829ac41559373767ed1a0f2e7c14fe276e6440cfcf84ec4`, word `0xFFA407FF` |
| Kit readers C, J, L | `../cdda-cl-batch2-port/retail-native-cdda-{c,j,l}-*.kui`: `1eb44b16…156f`, `54f8a8c7…32b6`, `6eb27c49…e153` |
| Kit readers D, F, G, H, I | `../cdda-cl-batch1-port/retail-native-cdda-{d,f,g,h,i}-*.kui`: `41932b1e…b12e`, `d77d97b3…87bc`, `9214cc50…b1b3`, `9984385c…8637`, `02421a43…ffde` |
| R3's reader A (bit 20) | `../cdda-ab-r3-port/retail-native-cdda-a3-1523735084fd.kui`, SHA-256 `f4ea267273f5e7820dcbc896e1c8ddcbcbdee207241e748eacee5e6cd7490f7d`, word `0xFFB803FF` |
| The corpus record | `../cd-audio-corpus-2026-11-20/games.json`, SHA-256 `61b58177ff2ed6c94e4b55c7abf9db795b0399d1b44784d34681c3542dfe3617` |
| The start-up model | `../cdda-f1-study-2026-12-11/model-base.jsonl` (through `run_gates.py`) |
| Harnesses reused | `../cdda-cl-batch2-failure/real_route_prod.sh` (`639bdfa3…ceada`) and `make_real_route.py` (`35da27ae…a46a0`); `../cdda-cl-batch1-port/step0c.sh` (`8433f714…69d6`); `../cdda-group-e-study/ge_gates.c` (`41184f47…bb`), `run_gates.py` (`44366e15…bd461`), `groups_today.py` (`c5cbc563…c1`); `../cdda-stream-ports-round-1/build.sh` |

## Files here

| File | What |
|---|---|
| `routed.py` | K-UI's answer per program with its trial selector: the standard reader's answer, replaced for the 14 C-L trial rows by the answer on that row's kit reader |
| `pdver.py` | The Maple library (`pd Ver`) and allocator (`syMalloc Ver`) version strings of every program, with the routed answer |
| `peek.py` | For one program: where the uniform Maple SDK body's opening pair sits, and the SDK version strings |
| `build_gates.sh` | The group E study's gate build, with `native_scan_index.c` linked (needed by today's tree) |
| `build_v.sh` | Reader V's recipe (spec 4.1): the standard recipe plus `TOY_VIVA_START=1`, labelled with the commit that adds this file |
| `probe_word.py` | A host-only probe: a reader copy with bits OR-ed into its published word and the header CRC fixed. Never a deliverable |
| `summarize.py` | Writes `outputs/recount.txt` from the outputs |
| `SHA256SUMS` | The SHA-256 of every file here |

## Outputs

| File | What |
|---|---|
| `prod-std-426.jsonl` | K-UI's SDK check over the 426 (first and repeat launch), each source compiled with its own production switches, the standard reader's real payload: READY 203 |
| `kit{C,D,F,G,H,I,J,L}.jsonl` | The same check for each trial row's programs on its kit reader: all 14 READY |
| `e14-{C,D,F,G,H,I,J,L,std}.jsonl` | The group E 14 on each reader (the Expendable and CART readers cannot be loaded by this harness: exit 3, its lease check) |
| `routed426.jsonl` | The routed answer per program (`routed.py`): READY 215 |
| `gates426.jsonl`, `groups-today.txt` | Every gate of the launch check on its own, per program (`build_gates.sh`, `run_gates.py`, bits `37FF`, lease `47000`); the groups A to F from them and the routed answers |
| `recount.txt` | The 14, their answers, their readers and, for the 5 refused, every gate |
| `pdver426.txt` | Version strings per program (`pdver.py`) |
| `viva-a3.jsonl` | Viva Rock Vegas (457) against R3's reader A: READY |
| `viva-probe-b20.jsonl` | Viva against the standard reader with bit 20 alone added to its word (`probe_word.py ... FFA407FF 100000`): READY. K-UI needs nothing more from the reader |
| `proto-reader.txt` | A host prototype of reader V: the standard recipe plus `TOY_VIVA_START=1`; the standard recipe rebuilt byte for byte at the same commit |
| `prod-protoV-426.jsonl` | The SDK check over the 426 with the prototype V: only 457 changes (READER_TOO_OLD → READY) |
| `step0-base.jsonl`, `.log` | `step0c.sh` (one switch set for every file) on the same tree and reader: READY 198. It lacks the R3 and C-L K-UI switches, so it under-counts READY by 5 and names another refusal for 8 (the spec, 1). Use the production-switch route |
| `prod-switches.txt` | The production `-D` switches of `games_retail.c` and the native SDK-check sources, from the K-UI make log |

## Commands, as run

`S` is a scratch folder, `T` the worktree at `0bc8f83d`, `ML` the K-UI
build's make log, `E` this folder, `EV` the evidence root; every command
ran from the repository root with `B2_CORPUS` set and `REPO_TREE` the
repository.

1. `git worktree add --detach $T 0bc8f83d`
2. `KUI_MASK=0x37ff bash $EV/cdda-cl-batch2-failure/real_route_prod.sh $T $ML $EV/cdda-r3-merge/retail-native-cdda-78b9fec622e6.kui $S/prod-std-426.jsonl <all 426 id prefixes>`
3. The same for each kit reader and its rows (and the 14 group E ids on
   each reader): `kit*.jsonl`, `e14-*.jsonl`.
4. `python3 -I $E/routed.py prod-std-426.jsonl kit*.jsonl > routed426.jsonl`
5. `EXTRA_DEF="<games_retail.c's -DKUI_NATIVE* switches, without ZERO_TAIL_MARKS>" bash $E/build_gates.sh $T $S/ge_gates`;
   `python3 -I $EV/cdda-group-e-study/run_gates.py $S/ge_gates 37ff 47000 gates426.jsonl`;
   `python3 -I $EV/cdda-group-e-study/groups_today.py gates426.jsonl routed426.jsonl > groups-today.txt`
6. `python3 -I $E/pdver.py <repo> routed426.jsonl > pdver426.txt`;
   `python3 -I $E/peek.py <program>` for 007, 156, 457 and 1440 (read only; output not stored).
7. Viva: step 2's command with R3's reader A, and with
   `python3 -I $E/probe_word.py <standard reader> FFA407FF 100000 <probe>`.
8. The prototype: `REPO=$T bash $EV/cdda-stream-ports-round-1/build.sh build/std 78b9fec622e6 <E1b line> TOY_EXIT_J=1 TOY_R3_ROWS=1`
   and `... build/viva ee0300000000 <E1b line> TOY_EXIT_J=1 TOY_R3_ROWS=1 TOY_VIVA_START=1`;
   step 2's command with `build/viva/retail-toy-test-105.kui` → `prod-protoV-426.jsonl`.
9. `MODULE_OVERRIDE=<standard reader> KUI_MASK=0x37ff bash $EV/cdda-cl-batch1-port/step0c.sh $S base=$T` → `step0-base.*`.
10. `python3 -I $E/summarize.py $E/outputs > outputs/recount.txt`

## Limits

- Host checks only. No stage replay was run for Viva's record with the
  prototype (the spec names it as build check 4).
- The prototype V carries a scratch label; it was not packaged and is not
  in this folder.
- `peek.py` and `pdver.py` find version strings by pattern; a program
  that carries none reads `-`.
