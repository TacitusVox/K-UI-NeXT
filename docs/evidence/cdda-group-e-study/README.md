<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: CD music group E study and round 1's step 0

For [cdda-group-e-study.md](../../cdda-group-e-study.md) and
[cdda-group-e-round-1-spec.md](../../cdda-group-e-round-1-spec.md).
Run 14 December 2026 (CST) on the host. Docs and host analysis only:
nothing here was built for delivery. **No console run.**

No program bytes are in this folder: only ids, addresses, sizes, flags,
counts, CRC-32s and SHA-256 digests. The harnesses read the programs in
place from the owner's corpus (`B2_CORPUS`, through the B2 study's
`corpus.py`), as A1's check 4 and check 7 did; the scripts that list
them run under `python3 -I` from this folder, outside the game folders.
The traced layout signatures used to read the roots (the C/D study's
`rootsig.py`) print instruction words, so their output stayed in a
scratch folder and is not here; the study names the shapes in words.

## Inputs

| Input | Identity |
|---|---|
| K-UI source | `24e67e824a4c` (git archive `24e67e82`, commit `24e67e824a4caa9f27e62fbd4292089ab11b1e7e`) |
| CD music reader, actual file | `../cdda-disc-check-a1/retail-native-cdda-75805fbde542.kui`, SHA-256 `b284a4a39e9e2c6f3b46c17cdb4f6b5815bf21f8cbc3e691d3838bbd361443dd` |
| CD music reader source | `75805fbde542cff93f411583ddf496ae890ed986` (git archive: `include src tests Makefile`) |
| The corpus | the 426 startup programs of the B2 study (`cdda-b2-study-2026-12-05/corpus.py`) |
| The start-up model's first heap call | `../cdda-f1-study-2026-12-11/model-base.jsonl` |
| Dreamcast toolchain, for object sizes only | the main checkout's `.deps` (read only), `Makefile.dc` |

## Files

| File | SHA-256 | What |
|---|---|---|
| `ge_gates.c` | `41184f473e079375e702c60712e06437ddf94c0e4f4841597cfc8c239c31a9bb` | Every check of K-UI's launch check on its own, from the production functions; the model's call stands in for an unproved call |
| `build_gates.sh` | `34dbae6b17067ad2b857111c23256e25e7276814a457bd14a1970cdaa648df85` | Compiles it in a K-UI tree with `games_retail.o`'s switches and A1's check 4 switches |
| `run_gates.py` | `44366e152f4b1a72a1e6a584db89f28d669540b2a7b18e10e4dd6b7a2abdd461` | Runs it over the corpus with the model's first call |
| `groups_today.py` | `c5cbc56368e310b76d0a3e1904eed56e942c0bb2f3cccf392c9b19c58a423ef1` | The groups A to F, and the harness against the launch check |
| `run_ids.py` | `d1ab964c8a7f16e593f1777625d7979620c9c80cd69d679ea7c473121f0efc68` | Runs a one-path harness over named ids (used for `why_layout`) |
| `rows14.py` | `fff6641a983ecbabe6204c6074e5276b292b2db0142ed237ce5d6fdf62c1a26c` | The F-1 row each of the 14 would need: slots, loads, the call's form, the zero tail, the row's fields |
| `make_round1_proto.py` | `73d891b1bfe4b81b2f89a6be5d7436f5ff8102d7b048f8c7910a19506ee7cac1` | Round 1's prototype edits (rule D9, the three rows), each anchor asserted once. It has no switch: it is the build with `KUI_NATIVE_ENTRY_ROOT` on |
| `stage_compare.py` | `60b285ecc7a501f4721e9718935044b9cd99b214c5f61352e738af30d277dbea` | The stage's answers against A1's check 7 |
| `step0.sh` | `63989874f129f352c47bf0d60d54a70d45aff96f8fcec2a34a4a003f628ece24` | Round 1's step 0, end to end |
| `outputs/check4-compare.txt` | `8631a1a46831d1b520cca1fd9fb29d4699489f504ac7cef3ba722a8dddef88b8` | A1's check 4 reproduced: READY 195, 0 rows differ. Its rows are byte-identical to `../cdda-disc-check-a1/outputs/check4-route-E-a1.jsonl`, so they are not copied |
| `outputs/check4-route-E-a1.log` | `cea9be93388510481f2f4e3c40e3abee6d10808a495c089874f658315c7e1f06` | Its tree, module and switches |
| `outputs/gates426.jsonl` | `09e0f5cd9417183935289ecd122b003b1f4df6ae9163bdc4fdd83239bd4630c2` | Every check for the 426, K-UI `24e67e824a4c`, bits `3FF`, lease `47000` |
| `outputs/groups-today.txt` | `845a3105a81e3310f64ebdf8d62f8179b715734ff5b4ba246550602d797083c8` | Today's groups; harness and launch check agree 426 of 426; group E's 4+ list |
| `outputs/why-layout.jsonl` | `af80f5954caaf70070b91165874f4328df52399ec063a69ca50397395cc4414f` | Where the layout proof stops, 16 programs (addresses as integers, step counts) |
| `outputs/rows14.jsonl` | `9c69584a918c21d196caab90997b459d15a42322b9b9254770417cccca527519` | The row fields of the 14 |
| `outputs/kui-objects.txt` | `7e57f320e2b3667325cf5ebd1fecc1d99a4866eacd5ff6180375a8514f81f821` | Round 1's room: the three K-UI objects, base and prototype |
| `outputs/round1-proto.diff` | `dfce823fd953bf159289548b041a150580e96752f880f950511055151f2648bc` | The prototype as a diff (5 files) |
| `outputs/step0-route-both.jsonl`, `.log` | `3e0487574ae3ed9e74d4a1bb00e59a4d55aef2edd18688f99edcbeb9a4308fc4`, `d7811aa9b23edf9362b8994c89372454b82ca820df05fb44e24ff5fc01f155df` | The launch check over the 426: both commits |
| `outputs/step0-route-rule.jsonl`, `.log` | `3d5c65a6d0dbaddfd35ff4b8f71bc18cc2798fd49f2f8867625fc8412309b9c6`, `1c81b52137e788ce0bdb700ff28e2a7825433f2469bdbd4a1a03df560aaf7f29` | Commit 1 alone |
| `outputs/step0-route-rows.jsonl`, `.log` | `f15023bc58b33e0e8e3b8c9611aa56a4dfc3520af326ac59722513b72bcba825`, `0381c26ee9f589bfda0dfe1883aa7b73e6a862b83ca8e7bad422aa1d86df0d3f` | Commit 2 alone |
| `outputs/step0-compare-both.txt` | `396e364d684c1fe46476033e322a597c831832eef58adc5a08c9e5987eb3da57` | 195 → 198: exactly 962, 963, 964 |
| `outputs/step0-compare-rule.txt` | `00cacf268320a28f3615743db1625b05bfd7684000a54bb9195d60a8f0a51b37` | 195; 0 rows differ |
| `outputs/step0-compare-rows.txt` | `39be0304c213f03026108d17338501e4cc1a52e19c1f144d6b7045d80573da96` | 195; the three gain the zero-tail line only |
| `outputs/step0-gates426.jsonl` | `e12173d7864ee80b4118734ffce432a6e4b415095972a2153a10148b8a0a7320` | Every check on the prototype; only 961 to 964 change |
| `outputs/groups-step0.txt` | `ab75a06eec9a26ef5067b0173fb1431b0b514169da07803393e4c5802e5a3d5f` | The groups after round 1: A 198 (4+ 114), E 89 (4+ 30) |
| `outputs/step0-stage-8CED8188.jsonl`, `.txt` | `fb59897c7e981e3717a21a3c6ed298d8e1c68ae88afb911c27ff2a5264f5b57f`, `845b653b2992cc83cc9f50ec93218479d9a9fb663034112a411cdd3e81e1ff1f` | The stage over the 198 records at `8CED8188`, with the named stacks |
| `outputs/step0-stage-compare.txt` | `d3097e7f7c348e6e38e3099427545026e575896c390233ef214fbe8bcb78a030` | 195 shared records equal A1's check 7; the three new |
| `outputs/step0-run.log` | `bc398f11e8a4340a07730688d9d3948d2ea1c64710300e1a1da161e4df2d3b99` | `step0.sh`'s own log |

Paths in the outputs read `<corpus>` and `<scratch>`.

## Commands, as run

`GE` is a scratch folder; `E` this folder; `EV` the evidence root;
`B2_CORPUS` the corpus; `TMPDIR=$GE/tmp`.

1. The trees: `git archive 24e67e824a4c | tar -x -C $GE/kui-24e` (and
   its commit in `.commit`); `git archive 75805fbd include src tests
   Makefile | tar -x -C $GE/r-a1`.
2. A1's check 4, reproduced: `bash $EV/cdda-disc-check-a1/check4.sh
   $GE/kui-24e $EV/cdda-disc-check-a1/retail-native-cdda-75805fbde542.kui
   $GE/out` → `check4-compare.txt` (and the rows, identical to A1's).
3. The gates: `bash $E/build_gates.sh $GE/kui-24e $GE/ge_gates`;
   `python3 -I $E/run_gates.py $GE/ge_gates 3ff 47000 $GE/out/gates426.jsonl`;
   `python3 -I $E/groups_today.py $GE/out/gates426.jsonl
   $GE/out/check4-route-E-a1.jsonl > groups-today.txt`.
4. The layout's stops: `python3 -I $EV/cdda-c-d-study-2026-12-07/make_traced_layout.py
   $GE/kui-24e $GE/lay/layout_traced.c`; `why_layout.c` (the C/D study's)
   compiled with it in `$GE/kui-24e` with `build_gates.sh`'s switches;
   `python3 -I $E/run_ids.py $GE/out/why-layout.jsonl $GE/lay/why_layout --
   007 008 1395 1396 1398 1440 156 663 715 962 963 964 457 170 1399 1400`.
   The C/D study's `rootsig.py` on the same harness, in scratch only.
5. The rows: `python3 -I $E/rows14.py $GE/out/gates426.jsonl
   $GE/out/rows14.jsonl 007 008 1395 1396 1398 1440 156 663 715 962 963
   964 457 170`.
6. Round 1's step 0: `bash $E/step0.sh $GE/kui-24e $GE/r-a1
   $GE/out/rows14.jsonl $GE/out0` (2 min 45 s). It makes the three
   prototype trees (symbolic-link copies with the five edited files
   real), runs round 1b's `route_run.sh` (`SDP=1`, A1's check 4 switches)
   for each, `cmp_rows.py` against A1's check 4 rows, the gates on
   "both", and round 1b step 0's `stage_f2b.sh` (A1's check 6 switches,
   `NAMED` with 962 to 964 at `8C00F3BC` beside A1's five) at
   `8CED8188`, then `stage_compare.py` against A1's
   `outputs/check7-stage-8CED8188.jsonl`. The same runs made by hand
   first gave byte-identical outputs (the diff's headers aside).
7. Room: `Makefile.dc` with the main checkout's `.deps` (read only),
   `build/dc/src/core/vmu_native_layout.o`, `vmu_native_heap.o` and
   `build/dc/src/apps/games_retail.o` in the base tree and in the
   prototype; `sh-elf-objdump -h`, sums of `.text*`, `.rodata*`,
   `.data*` → `kui-objects.txt`.
8. CRC-32 of the Re-Volt and Dave Mirra programs (for the console table):
   `zlib.crc32` under `python3 -I`, through `corpus.py`.

## Tools reused

Round 1b's `route_run.sh` and `cmp_rows.py`; round 1b step 0's
`stage_f2b.sh` with round 1's `stage_check.c`; A1's `check4.sh`; the C/D
study's `make_traced_layout.py`, `why_layout.c` and `rootsig.py`; the B2
study's `corpus.py`. None was changed.

## Not done

- No build for delivery, no package, no console run.
- No reading of the six programs' exit failures, the two drivers, the
  wrappers of Marionette Handler 2 and 4 Wheel Thunder, Lake Masters'
  second load, or Vanishing Point's pre-clear beyond the F-1 study's
  record (the study, 7).
- Whether Re-Volt names its BIOS disc check (round 1's check 7).
