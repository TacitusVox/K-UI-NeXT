<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: CD music A1, direct-start rows (spec step)

For [cdda-a1-direct-start-spec.md](../../cdda-a1-direct-start-spec.md).
Run 19 December 2026 (CST) on the host. **No console run. Nothing was
built.** Both games stop at K-UI's launch check.

No game bytes are in this folder: only ids, sizes, CRC-32s, SHA-256s,
addresses, answers and flags. The owner's files were read in place with
`python3 -I` and never copied. Rogue Spear's `GINSU.INI` is described in
the spec, not copied.

## Inputs

The owner's files (collected with the bundle helper, 19 December):

| Disc | File | Bytes | CRC-32 | SHA-256 |
|---|---|---:|---|---|
| Rogue Spear (EU) `T45002D-05` V1.001 | `1ST_READ.BIN` | 169,120 | `6FD4BAEC` | `0854775733e5b0e5824c382291d8e34c1abf95c6cda482fc2594d1897ee322cc` |
| | `RELEASE.BIN` | 3,215,524 | `CDA7D79C` | `d9211e593ed376aa9f655b22069fffdeb884e29223afba2e0180bd07e881121d` |
| | `GINSU.INI` | 358 | `5BD537A5` | `0e1bd522c78486737174152efd5fe9fde8cf15701342a059223d7ada09e656c1` |
| | `IP.BIN` | 32,768 | `61798ECF` | `0a5edc0fe68a86d6a5c07869f509cca8ecce7b75c38c881d66525acf920c0ac1` |
| | `AUDIO64.DRV` | 18,608 | `E88ACECD` | `9fcdbb82d761157f917a3a0568d2ce5efb185c12a1f5005c11a16c204dc7f947` |
| | `disc.gdi` | 10,667 | `68C7FADF` | `97f47ef13d67ebf9ca2be1fc5beb71babf392df3e113b82db58fc46361a3a14b` |
| | `startup-info.json` | 64,721 | `064A12F2` | `4d6d9acb443f08cd89cb25466f100c302d4469bf096499aa4097f5042c9e541b` |
| Looney Tunes Space Race (EU) `T15108D` V1.001 | `1ST_READ.BIN` | 108,344 | `645925A3` | `b1948018c9df00e05816278f49a34480bb38e54c0da85354bf094bbe8090fbc7` |
| | `SPACERACE.BIN` | 2,217,196 | `BDDED551` | `9183b340df1c1426fc6f3fcd98e15ed5623cb228b4f846f95b8b34cdb8b95c10` |
| | `IP.BIN` | 32,768 | `E52F29A4` | `e26862388defffd37e75ea5a992c843720392f1570fb55062f043c9dc9b62f14` |
| | `AUDIO64.DRV` | 18,632 | `01E241A0` | `45906bf0bdd150368bfcb9b2c6ae261af5ad54e406e97599088e2bde427c3f03` |
| | `MIDIDA.DRV` | 31,312 | `F45D66D1` | `10c1e706b17bab582545702e88d06695d4b01d5076cd2cffdb6e49c97346437b` |
| | `disc.gdi` | 1,379 | `D7766DAC` | `5915acf9dcc5c3a55f15dc8eaa7a51d99a1a476dbd6c05393c9169b3a3ed3845` |
| | `startup-info.json` | 103,783 | `67C6FF02` | `f65aed8e95cfdaecf47e06fef9055cf99fcedec8655e26813681b2543d4a8ed8` |

Looney Tunes' `GINSU.INI` (241 bytes) was not among the files sent.

In this repository and its records:

| Input | Identity |
|---|---|
| K-UI source | `a4f5234f`; `src`, `include`, `config`, `resources` and the Makefiles equal `477cbc88` |
| K-UI make log (production switches) | group E round 3's test build `477cbc88b184`, `make.log` SHA-256 `872cda11b883f65cc879ee3030994e1779b877a8201f13ef92935bcff2c3522d` (not stored) |
| Standard reader | `../cdda-r3-merge/retail-native-cdda-78b9fec622e6.kui`, `3d55f24fea397bf61829ac41559373767ed1a0f2e7c14fe276e6440cfcf84ec4` |
| Kit readers (the delivered files) | C `1eb44b16…156f`, D `41932b1e…b12e`, F `d77d97b3…87bc`, G `9214cc50…b1b3`, H `9984385c…8637`, I `02421a43…ffde`, J `54f8a8c7…32b6`, L `c40c5bbee67a` `bb2f39eb…3470`, V `eefb4ae97ab7` `adcbd5d0…15bb` |
| Harnesses reused | `../cdda-cl-batch2-failure/real_route_prod.sh` (`639bdfa3…ceada`), `make_real_route.py` (`35da27ae…a46a0`); `../kui-launch-prep-speed/kspeed_route.c` (`a0621fb8…aefa`); `../cdda-s3-zero-tail-store-spec/make_fixture.py` (`bbd7bd22…7262`); `../cdda-group-e-round-3/build_gates.sh` (`f1f62591…38dc`); `../cdda-group-e-study/ge_gates.c` (`41184f47…a9bb`) |

## Files

| File | What |
|---|---|
| `facts.py` | Sizes, CRC-32s and SHA-256s of the owner's files; the root entries; a few file names and the staging constants in each program |
| `route_paths.sh` | `real_route_prod.sh` with a file of `id<TAB>path` lines in place of corpus ids, so a game program behind a launcher can be checked |
| `outputs/facts.txt` | `facts.py`'s output |
| `outputs/sdk-std-78b9fec622e6.jsonl`, `outputs/sdk-kitD-1926a68fb9b8.jsonl` | K-UI's SDK check on both game programs and both launchers, first and repeat launch |
| `outputs/sdk-every-reader.txt` | The game programs' answer with each of the ten reader files |
| `outputs/gates.jsonl` | Each gate of the launch check on its own, for the four programs |

## Commands, as run

`L` is the folder with the owner's files (`rs/`, `lt/`), `T` the worktree
at `a4f5234f`, `ML` the make log above, `K` the folder of kit reader
files, `E` this folder.

1. `python3 -I $E/facts.py $L/rs $L/lt > $E/outputs/facts.txt`
2. A paths file: `RS-RELEASE`, `RS-LAUNCHER`, `LT-SPACERACE`,
   `LT-LAUNCHER`, each with its file in `L`.
3. `REPO_TREE=$T KUI_MASK=0x37ff bash $E/route_paths.sh $T $ML <reader> <out.jsonl> <paths>`,
   with the standard reader and kit D (all four programs), and with every
   reader file (the two game programs).
4. `EXTRA_DEF="<games_retail.c's -DKUI_NATIVE* switches from ML, without ZERO_TAIL_MARKS>" bash $T/docs/evidence/cdda-group-e-round-3/build_gates.sh $T ge_gates`;
   then `ge_gates <program> 37ff 47000` for each program.

## Results [count]

- Both game programs: UNSUPPORTED on every reader, first and repeat
  launch: "Native reader: SDK not recognized; the stage would stop".
- Both launchers: READY on the standard reader and kit D.
- `RELEASE.BIN` fails the heap gate (no allocator family). `SPACERACE.BIN`
  passes the heap (v2.01, family 5, pool `8C23F180` + `DC0E80`) and fails
  layout and exit.
- Each launcher equals the 20 November corpus's (ids 677 and 1326, by
  SHA-256). Rogue Spear's `IP.BIN` and `disc.gdi` CRC-32s equal the kit D
  console launch record (`../cdda-kit-d-diagnosis/console-report.txt`).

## Limits

- Host checks only. Nothing here runs a reader's stage.
- The gates stop at the first failing check that later ones depend on:
  Rogue Spear's exit was not reached.
- No start-up model (`EMU_LEASE`) was run.
