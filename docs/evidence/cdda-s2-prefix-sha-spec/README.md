<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: S2 spec, step 0 (host)

For [docs/cdda-s2-prefix-sha-spec.md](../../cdda-s2-prefix-sha-spec.md). Run on 15 December 2026 (CST) in a
worktree at `04cab01c`, whose K-UI sources equal `24e67e82`'s (K-UI `24e67e824a4c`). Host checks only: nothing
here is a console test. No game bytes are kept: the jsonl files hold program IDs, results, digests, keys and counts.
The originals were read in place by the harness; the corpus list was read with `python3 -I`.

The two-launch harness (`s23_run.sh`, `s23_route.c`, `make_fixture.py`) is in the S3 spec's folder,
[`../cdda-s3-zero-tail-store-spec/`](../cdda-s3-zero-tail-store-spec/README.md); S2's step 0 uses it too.

## The prototype

- `s2-proto.patch`: S2 on `04cab01c` (Makefile.dc switch `GUI_ZERO_TAIL_MARKS`, header, `vmu_native_heap.c`,
  `games_native_cache.inc`, the test fixture's seam). It is a prototype for the spec, not the build's commit.
- `s2_edit.py`: the same edits as text substitutions, which apply with or without S3's patch (used for the S2+S3
  tree, where `git apply` refused).

## Commands, as run

```
# K-UI builds (each packaged with --build-id 24e67e824a4c); BUNDLE made by
# tools/stage_distribution.py --gui-inputs in the clean 04cab01c tree
SCRATCH=<scratch> BUNDLE=<bundle> kui_build.sh <tree> KUI_CLEAN_HEAD=24e67e824a4c [GUI_ZERO_TAIL_MARKS=0|1] [GUI_ZERO_TAIL_STORE=0|1]
python3 -I room.py <sh-elf-readelf> base=<elf>,<kui> s2=<elf>,<kui> s3=... s2+s3=...      > outputs/room.txt
# route E as A1 ran it (A1's check4.sh: round 1b's route_run.sh, SDP=1, rounds 2's, 1b's and 3's switches)
SDP=1 EXTRA_DEF="<A1's R2 F2 LR> -DKUI_NATIVE_ZERO_TAIL_MARKS=1" route_run.sh <s2 tree> retail-native-cdda-75805fbde542.kui <out>
python3 -I cmp_rows.py <A1's check4-route-E-a1.jsonl> <out>                                    -> outputs/route426.txt
# two launches per program on one card (the S3 folder's harness)
B2_CORPUS=<corpus> s23_run.sh <base tree> outputs/two-base.jsonl
B2_CORPUS=<corpus> EXTRA_DEF=-DKUI_NATIVE_ZERO_TAIL_MARKS=1 s23_run.sh <s2 tree> outputs/two-s2.jsonl
python3 -I compare_s2.py outputs/two-base.jsonl outputs/two-s2.jsonl                         > outputs/compare-s2.txt
python3 -I bounds.py                                                                          > outputs/bounds.txt
```

## Results

| Check | Output | Result |
|---|---|---|
| Base rebuilt | `switch-off.txt` | `ffe0156e…` from the clean `24e67e82` tree, and from `04cab01c` with `KUI_CLEAN_HEAD=24e67e824a4c`. Without it, `04cab01c` gives `1977829d…` (the source-verified bit is 0 when HEAD is not the build ID) |
| Switch off | `switch-off.txt` | `GUI_ZERO_TAIL_MARKS=0` gives `ffe0156e…`; on gives `12ebd787…`; the flag is on 2 compile lines |
| Room | `room.txt` | `.text` +224 bytes, crosses `8C21E000`; 3 LOAD segments; `runtime.kui` +8,192; 8,032 bytes of code room below `8C220000`; payload left 288,196, memory left 114,748 |
| The 426 answers | `route426.txt` | 0 rows differ from A1's route E; the output is byte-identical to A1's `check4-route-E-a1.jsonl` (`3d5c65a6…`); READY 195 |
| Two launches, every field | `compare-s2.txt` | No difference apart from the SHA-256 bytes on the six zero-tail rows; each hashes its prefix less the part past its last 64 KiB mark fewer (3,342,336 to 3,735,552 bytes); first and repeat alike |
| Saving | `bounds.txt` | [estimate] 1.51 to 1.69 s per zero-tail launch at the median SHA-256 rate; 1.32 to 3.73 s over the observed rates |

## Limits

- Host only. The harness runs K-UI's launch check (`games_native_cache.inc`) through the test fixture, with the
  actual reader file's word and lease, not on a console. Times are estimates from the round 3 diagnosis's rates.
- The fixture's `start_row_image` in A1's route E answers "not listed" for originals; the two-launch fixture uses
  the real table (see the S3 folder).
- The crossed layout has not run on a console.

## Inputs

| File | SHA-256 |
|---|---|
| `docs/evidence/cdda-disc-check-a1/retail-native-cdda-75805fbde542.kui` (CD music reader) | `b284a4a39e9e2c6f3b46c17cdb4f6b5815bf21f8cbc3e691d3838bbd361443dd` |
| `docs/evidence/cdda-disc-check-a1/outputs/check4-route-E-a1.jsonl` | `3d5c65a6d0dbaddfd35ff4b8f71bc18cc2798fd49f2f8867625fc8412309b9c6` |
| `docs/evidence/cdda-disc-check-a1/check4.sh` | `b50960e7631adcb2113b21494c166dc09211d6f1fd94854b30389d36707212f2` |
| `docs/evidence/cdda-f1-later-round-1b-spec/route_run.sh` | `65d79cf7487977a6c0aefd1939b19611b37bacd5f2ec73456e929f4a14421192` |
| `docs/evidence/cdda-f1-later-round-1b-spec/cmp_rows.py` | `072c9d5b0cf47fc9f57bb9ccbda7772bf44eeabcaa976eb4c539df259fac8a87` |
| `docs/evidence/cdda-b2-study-2026-12-05/corpus.py` | `0efdb4aa8e66e372a47b77fe7f8be7d28d968121400fd614197add3784e0e16d` |
| `tests/test_games_native_cache.c` at `04cab01c` | `80674155badd66a1678ffea73349b44053bbe7fd4052c40a8b813591a1c36998` |
| `docs/evidence/cdda-f1-later-round-3/console-2026-12-14/diagnosis/bounds.py` (method) | `5786b02bb7e5447681f2f5c02c237053153c17b02b5eb3147fead5f9ea28cd95` |
| K-UI `24e67e824a4c` `runtime.kui` (delivered; rebuilt here) | `ffe0156e23ed46071faa026ac479e44abe54872b6e3db1e8329437703f19b18c` |

## Files

| File | SHA-256 |
|---|---|
| `bounds.py` | `996f31d645d9308ad3d801862431264ea0a6335a3980405955d38be9128451af` |
| `compare_s2.py` | `94729d2038e1024d837b5e319c097e893c61441f119912906c018326a6b4385a` |
| `kui_build.sh` | `994be234f3d835d05cad6f55bd2fcc669b4876b6e5d0e33efbc9e38e9876d420` |
| `outputs/bounds.txt` | `a1ca6a0612b276fc7f9d12e7917c58368320353b9d916e53d1b5dfa0185fb3e8` |
| `outputs/compare-s2.txt` | `66a2c7d619f839fa6f51ef534f569baa469e752d6afe38022c3deeecf9efad21` |
| `outputs/room.txt` | `bfa0509c3c190062fe57beed204bea4566f523d796b916e00b88d992d7c09ba9` |
| `outputs/route426.txt` | `9f550ad0311524ef15a55ad2f20c28bc43f605b760080a3cb8c57ca1b5abc0f7` |
| `outputs/switch-off.txt` | `033dd465399f051df68d8680f01f4421756ca89129b6ca899ca59a70bb5be4ce` |
| `outputs/two-base.jsonl` | `30a8badd94a260b3426b96698006b7d60b336a76e928549c8f11f2709b431fd6` |
| `outputs/two-s2.jsonl` | `5770ac965d61908dd0bf6b5b29c10fb947a56a720d6d038c26caa1e374f377ea` |
| `room.py` | `be0d805dfa0380fdf700bfde2d5e99674000a1d825a8b7a26bbc35ae9a5033a4` |
| `s2-proto.patch` | `270c6972e5d37970610380e76cabb69d55f6e288bd7376c9dde322a70a1f2a36` |
| `s2_edit.py` | `fc4ebdedc041c6447138491728e865d954d45aef718aea792a566ea0f7bee453` |
