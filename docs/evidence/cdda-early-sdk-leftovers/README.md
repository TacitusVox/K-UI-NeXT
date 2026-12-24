<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the early SDK leftovers (group F), 19 December 2026

For [cdda-early-sdk-leftovers-spec.md](../../cdda-early-sdk-leftovers-spec.md).
Host only. Nothing here was built for delivery or run on a console. No
program bytes, disc data or saves are kept here; the programs were read in
place.

## Inputs

| Input | Identity |
|---|---|
| Source tree | `0bc8f83d42a4bdc23f365eddfa0d1f223fe36d08`, clean worktree |
| K-UI `0bc8f83d42a4` (`KUI/runtime.kui` = `KUI/boot.kui`) | 4,034,708 bytes; SHA-256 `ccd5deab163ea848ae7e1be97ff93f8e3a3ad7f6267597aed7ea70ea67fe8320`; payload CRC-32 `3FB25AAE` |
| Standard CD music reader `78b9fec622e6` | 380,096 bytes; SHA-256 `3d55f24fea397bf61829ac41559373767ed1a0f2e7c14fe276e6440cfcf84ec4`; payload CRC-32 `CBA66E0A`; word `0xFFA407FF` |
| K-UI build's make log | SHA-256 `24b829ed98cd20b1…`. Not kept: it names host folders. Its `-D` switches per object are `outputs/switches.txt` |
| K-UI exit rule mask | `0x37ff` |
| `cdda-cl-batch2-failure/real_route_prod.sh` | `639bdfa3…` |
| `cdda-cl-batch2-failure/make_real_route.py` | `35da27ae…` |
| `cdda-cl-batch1-port/step0c.sh` | `8433f714…` (step 0's single switch set; not used for the results below) |
| `cd-audio-corpus-2026-11-20/games.json` | `61b58177…` |
| `cdda-s3-zero-tail-store/replay/paths.py` | `0a0bc638…` |
| `kui-launch-prep-speed/kspeed_route.c`, `.sh` | `a0621fb8…`, `84d8d778…` |
| `cdda-s3-zero-tail-store-spec/make_fixture.py` | `bbd7bd22…` |
| `cdda-b2-study-2026-12-05/corpus.py` | `0efdb4aa…` |
| The owner's corpus bundle | the 426 rows, read in place (`B2_CORPUS`) |

The programs named (their `1ST_READ.BIN`):

| Row | Disc | Bytes | CRC-32 | SHA-256 |
|---|---|---|---|---|
| 1146 | Shutokou Battle (J, trial, 6107134 V1.002) | 1,089,504 | `8001924A` | `e7d61e11a1e917c7652dce944e75338173ff0b829ca0eb04625f0b9bada7ea41` |
| 243 | My Trackman (J, T37001M) | 4,433,024 | `44609CE6` | `a45817be…` |
| 573 | Hydro Thunder (U, T-9702N V1.002) | 1,922,582 | `0BD36DCB` | `5749211d…` |
| 1230 | Star Gladiator 2 (J, 6107181 V1.000) | 9,513,816 | `780DCABA` | `21d80772…` |
| 1231 | Star Gladiator 2 (J, T1204M V1.002) | 9,514,072 | `3235BBF6` | `7b33bdd5…` |
| 890 | Plasma Sword (E, T7005D-50 V1.001) | 9,518,936 | `F28415D1` | `ece7c353…` |
| 891 | Plasma Sword (U, T1207N V1.001) | 9,514,104 | `0B9BD71C` | `92562472…` |
| 987 | Redline Racer (J, T15002M) | 901,280 | `48F9DCCB` | `ad84bc99…` |

## Scripts

- `rerun.sh`: reruns every output below. Usage in its header.
- `summarize.py`: group F's early-SDK rows from a 426 run.
- `compare.py`: two 426 runs, row by row (results, record digests, log lines).
- `heap_probe.c`: why the heap scan is ambiguous (each slot word and its call proof).
- `pd109_probe.c`: each step of pd 1.09's driver discovery.
- `gates.c`, `build_gates.sh`: each gate of K-UI's record builder, built with K-UI's own switches per object.
- `twin_start.py`: Shutokou Battle's two start-up copies, their selector and its one caller.
- `probe-scratch.patch`: the host-only what-if (two lines). **Not a proposed change.** It names the program by size and the slot by address, with no SHA-256; the spec's change replaces it.
- `program_path.py`: one row's program file in the bundle.

## Outputs

- `outputs/base-426.jsonl`: K-UI `0bc8f83d42a4`'s launch check over the 426 with the standard reader's real payload (`real_route_prod.sh`). READY 203, UNSUPPORTED 156, POOL_OVERLAP 42, POOL_SMALL 15, READER_TOO_OLD 8, POOL_STAGE 2.
- `outputs/group-f-base.txt`: group F's rows in that run.
- `outputs/probe-426.jsonl`, `outputs/probe-426-compare.txt`: the same run with the scratch patch. One row of 426 differs: 1146 goes from UNSUPPORTED to READY, first and repeat, "Native reader: controller pd 1.09".
- `outputs/probes.txt`: the probes on 1146, 243, 573 and 1230, base tree and scratch patch.
- `outputs/twin-start.txt`: `twin_start.py` on 1146.
- `outputs/switches.txt`: the K-UI build's `-D` switches for each object these runs compile.

## Limits

- Host only. No console run. No record was replayed through a reader stage here; that is the build's check.
- The launch check here is the host harness of K-UI's production source with its switches per object. The console K-UI's large-program path (pieces and witness search) is not modelled for the 9 MB programs.
- That copy B of Shutokou Battle's start-up never runs is a static reading of the program (one caller, R4 = 0). No model or console run reached it.
- `step0c.sh`'s single switch set gives 198 READY against the production switches' 203 (17 rows differ, mostly kit routes). The results here use the production switches.
