<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: S3 spec, step 0 (host)

For [docs/cdda-s3-zero-tail-store-spec.md](../../cdda-s3-zero-tail-store-spec.md). Run on 15 December 2026 (CST)
in a worktree at `04cab01c` (K-UI `24e67e824a4c`'s sources). Host checks only: nothing here is a console test. No
game bytes are kept: the jsonl files hold program IDs, results, digests, GMCACHE keys and counts. The originals were
read in place by the harness; the corpus list was read with `python3 -I`. The card dumps (GMCACHE files the harness
wrote) stayed in scratch and are not kept.

The K-UI build script, `room.py`, `bounds.py` and the base and S2 runs (`two-base.jsonl`, `two-s2.jsonl`) are in the
S2 spec's folder, [`../cdda-s2-prefix-sha-spec/`](../cdda-s2-prefix-sha-spec/README.md). This folder's two-launch
harness serves both specs.

## The harness

- `make_fixture.py`: K-UI's launch-check fixture (`tests/test_games_native_cache.c`) changed as round 1b's
  `route_run.sh` changes it (the production builder for an original program; the SDK proof record, SDP=1), and once
  more: for an original program the start-up rows' listed-image lookup is the table's own answer, so a row record
  is a row record here as on the console.
- `s23_route.c`: two launches per program on one card. The first launch runs on an empty card, or on `PRELOAD/<id>/`.
  The record it leaves is published as K-UI publishes it, then the repeat launch runs. It writes one jsonl line per
  program and never program bytes.
- `s23_run.sh`: compiles it with A1's check 4 K-UI switches plus `EXTRA_DEF`, with the actual reader
  `75805fbde542`'s published word and lease, and runs it on the 426.
- `s3-proto.patch`: S3 on `04cab01c` (switch `GUI_ZERO_TAIL_STORE`). It is a prototype for the spec, not the
  build's commit. The S2+S3 tree is this patch plus the S2 folder's `s2_edit.py`.
- `keys.sh`: the key domain of every K-UI version and branch head that names a GMCACHE file.

## Commands, as run

```
B2_CORPUS=<corpus> EXTRA_DEF=-DKUI_NATIVE_ZERO_TAIL_STORE=1 DUMP=<card-s3> s23_run.sh <s3 tree> outputs/two-s3.jsonl
B2_CORPUS=<corpus> EXTRA_DEF="-DKUI_NATIVE_ZERO_TAIL_MARKS=1 -DKUI_NATIVE_ZERO_TAIL_STORE=1" DUMP=<card-s23> \
    s23_run.sh <s2+s3 tree> outputs/two-s23.jsonl
B2_CORPUS=<corpus> PRELOAD=<card-s3> s23_run.sh <base tree> outputs/old-base-s3card.jsonl
B2_CORPUS=<corpus> EXTRA_DEF=-DKUI_NATIVE_ZERO_TAIL_MARKS=1 PRELOAD=<card-s23> s23_run.sh <s2 tree> outputs/old-s2-s23card.jsonl
B2_CORPUS=<corpus> EXTRA_DEF=-DKUI_NATIVE_ZERO_TAIL_STORE=1 PRELOAD=<card-s3> s23_run.sh <s3 tree> outputs/s3-s3card.jsonl
python3 -I compare_s3.py . ../cdda-s2-prefix-sha-spec/outputs                                  > outputs/compare-s3.txt
SDP=1 EXTRA_DEF="<A1's R2 F2 LR> -DKUI_NATIVE_ZERO_TAIL_STORE=1" route_run.sh <s3 tree> retail-native-cdda-75805fbde542.kui <out>
    (and the S2+S3 tree with both flags); cmp_rows.py against A1's rows                    -> outputs/route426.txt
bash keys.sh <repository> 04cab01c                                                         > outputs/keys.txt
```

`switch-off.txt` is a copy of the S2 folder's (the same builds). `room.txt` holds base, S3 and S2+S3. `bounds.txt`
is the S2 folder's `bounds.py` output.

## Results

| Check | Output | Result |
|---|---|---|
| Switch off | `switch-off.txt` | `GUI_ZERO_TAIL_STORE=0` gives `ffe0156e…` (K-UI `24e67e824a4c`); on gives `de055e9a…`; both S2 and S3 off give `ffe0156e…`, both on `b6ebcf34…`; the flag is on 2 compile lines |
| Room | `room.txt` | S3: `.text` +1,088, read-only +48, crosses `8C21E000`, `runtime.kui` +8,240 = 8,192 + 48, 7,168 bytes of room below `8C220000`. S2+S3: +1,312, 6,944 left |
| The 426 answers | `route426.txt` | S3 and S2+S3: 0 rows differ from A1's route E; outputs byte-identical (`3d5c65a6…`); READY 195 |
| Round trip | `compare-s3.txt` 1, 2 | Each of the six zero-tail rows: the first launch stores one record under a distinct tail key and asks 17 names (12 on the base). The repeat launch is a hit with no build, the same record and lines, one name asked, and SHA-256 over the whole file plus the prefix's part past its last 64 KiB mark. The same on S2+S3 against S2 |
| No other record moves | `compare-s3.txt` 1, 2 | The 420 other programs are equal in every field of both launches, including the key stored and the names asked |
| Older K-UI | `compare-s3.txt` 3 | The base K-UI on S3's card, and S2's K-UI on S2+S3's card (193 programs with records): every first launch equals that K-UI's own repeat launch on 426 of 426; none of the six tail records is asked for; the six rebuild with 12 names asked |
| S3 on its own card | `compare-s3.txt` 4 | The first launch equals the repeat launch on 426 of 426 |
| Key domains | `keys.txt` | GMCACHE added in `234f6788` (20 November 2026). All 10 versions of `games_native_repeat.inc`, and the 34 branch heads (of 150) that hold it, use `"K-UI complete native reader proof v1"`. S3's `"K-UI zero-tail row record 1"` differs at byte 5 |
| Saving | `bounds.txt` | [estimate] On a repeat launch: 4.6 to 10.0 s over S2, 6.1 to 11.6 s over `24e67e824a4c` |

## Limits

- Host only, through the test fixture. The card is the fixture's in-memory disk, not an SD card; write failures and
  card timing are not modelled.
- The harness's identity words (transport, reader index) are the fixture's, so its tail-key names are not the
  names a console card will hold.
- The older-K-UI check ran the base and S2 trees only. Other K-UI versions are covered by `keys.txt`'s reading of
  their key domain, not by a run.
- Times are estimates from the round 3 diagnosis's rates.

## Inputs

| File | SHA-256 |
|---|---|
| `docs/evidence/cdda-disc-check-a1/retail-native-cdda-75805fbde542.kui` (CD music reader) | `b284a4a39e9e2c6f3b46c17cdb4f6b5815bf21f8cbc3e691d3838bbd361443dd` |
| `docs/evidence/cdda-disc-check-a1/outputs/check4-route-E-a1.jsonl` | `3d5c65a6d0dbaddfd35ff4b8f71bc18cc2798fd49f2f8867625fc8412309b9c6` |
| `docs/evidence/cdda-f1-later-round-1b-spec/route_run.sh` | `65d79cf7487977a6c0aefd1939b19611b37bacd5f2ec73456e929f4a14421192` |
| `docs/evidence/cdda-f1-later-round-1b-spec/cmp_rows.py` | `072c9d5b0cf47fc9f57bb9ccbda7772bf44eeabcaa976eb4c539df259fac8a87` |
| `docs/evidence/cdda-b2-study-2026-12-05/corpus.py` | `0efdb4aa8e66e372a47b77fe7f8be7d28d968121400fd614197add3784e0e16d` |
| `tests/test_games_native_cache.c` at `04cab01c` | `80674155badd66a1678ffea73349b44053bbe7fd4052c40a8b813591a1c36998` |
| `../cdda-s2-prefix-sha-spec/outputs/two-base.jsonl` | `30a8badd94a260b3426b96698006b7d60b336a76e928549c8f11f2709b431fd6` |
| `../cdda-s2-prefix-sha-spec/outputs/two-s2.jsonl` | `5770ac965d61908dd0bf6b5b29c10fb947a56a720d6d038c26caa1e374f377ea` |

## Files

| File | SHA-256 |
|---|---|
| `compare_s3.py` | `95b02fe2cdbf11f64654199a6959c838e0556912948211d88da1998c375e1423` |
| `keys.sh` | `ec4302ba0ef357bb42db424e685b8ca345d0185bc3fe649118501f352cccbf6d` |
| `make_fixture.py` | `bbd7bd2260e453dfa61cbb5675ecd67ed7f4129aa96d87fe8788d76a34597262` |
| `outputs/bounds.txt` | `a1ca6a0612b276fc7f9d12e7917c58368320353b9d916e53d1b5dfa0185fb3e8` |
| `outputs/compare-s3.txt` | `3853cbee67f0fff5fcef5fbf7e23b3e4c8386b987295860b6932b04662f20c6f` |
| `outputs/keys.txt` | `f3b8814ab1ba53eac465f948641196ecc71b21f0faa62753e1261abe01a4795a` |
| `outputs/old-base-s3card.jsonl` | `9e635816a38a62bd8a326d872d5ad4983aa3c72dca6e1e1db2d1b9c4c61f529a` |
| `outputs/old-s2-s23card.jsonl` | `ad34b46805929d719b14fa443dcc03675bbd985183626d502bdaa5f1e684e777` |
| `outputs/room.txt` | `9349c0d959a4bc820707b698093b5fa7ae3bd1dc3d202feb81bb1e186a7240e8` |
| `outputs/route426.txt` | `fe37060136fa5c76f206355d390415704c89961972c993017c4c2b9553b965f5` |
| `outputs/s3-s3card.jsonl` | `126ccc0e5898a218ef9282db8639e27c3c7dac04ce78ee1baff3b778e14449e0` |
| `outputs/switch-off.txt` | `033dd465399f051df68d8680f01f4421756ca89129b6ca899ca59a70bb5be4ce` |
| `outputs/two-s23.jsonl` | `fae101ddd65b1939426bc09f7a09d7b06dd209b2329137a18de17707b65b55f7` |
| `outputs/two-s3.jsonl` | `26489f957f9d9d74dfa6837b91c68e07ddb9d43b5fb9862438c76e5c5fb777b0` |
| `s23_route.c` | `e39d43e0c757ef25662a15076ea15182d34dd964fbaeb0b47f5a530bf7d0d668` |
| `s23_run.sh` | `11c4c7ebb7209ce4e0dc8b747b4e991b9dd9b8281fef2d26467a495a7946d88d` |
| `s3-proto.patch` | `5565fe24d106dcbcbcfc29ff613a4031057c73eb859d3668ed4350dec5539a58` |
