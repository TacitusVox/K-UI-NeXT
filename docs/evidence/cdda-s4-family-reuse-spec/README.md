<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the S4 spec's step 0 (host only)

For [docs/cdda-s4-family-reuse-spec.md](../../cdda-s4-family-reuse-spec.md).
Made 14 December 2026 (CST). Host only: nothing here was run on a console
or packaged. The prototype (`proto.patch`) is not a delivery; the build
makes its own commits from the spec.

## Commands

Trees: `BASE` = a worktree at `04cab01c` (source equal to `75805fbd`);
`PROTO` = the same with `proto.patch` applied. Each needs the repository's
`.deps`. `CORPUS` = the owner's game folder, read only by
`feed_all.py` under `python3 -I`.

1. The prototype reader, switch off and on (A1's recipe, which runs
   `cdda-stream-ports-round-1/build.sh`):
   - `REPO=$PROTO bash docs/evidence/cdda-disc-check-a1/build.sh new 75805fbde542`
     gives `b284a4a3…361443dd`;
   - the same recipe with `TOY_LATE_FAMILY_REUSE=1` and label
     `000000005400` gives `a0206785…4edf4de`;
   - each twice, from an empty build folder. Stack use from
     `-fstack-usage`. Results in `outputs/step0.txt`.
2. `OFF=… ON=… room.sh` → `outputs/room.txt`; `OFF=… ON=… linked.sh` →
   `outputs/linked.txt` (our own linked builds; no game bytes).
3. `CORPUS=… PROTO=… BASE=… OUT=<scratch> family_reuse.sh` →
   `outputs/family-reuse-426.txt`; the same with `MUTATE=1000` and the
   five late ids (206 207 425 1284 1285) → `outputs/family-reuse-mutations.txt`.
   Each run twice; the outputs were byte-identical.
4. `python3 -I same_text.py $BASE` → `outputs/same-text.txt`.
5. `REPO=$BASE recipes.sh` (dry runs, `make -n -B`) →
   `outputs/recipes.txt`; `python3 -I modules.py $BASE` →
   `outputs/modules.txt`.
6. The stage at both ends: `B2_CORPUS=… docs/evidence/cdda-disc-check-a1/check6.sh
   $BASE <the on reader> 8CED8268 <out>` →
   `outputs/stage-8CED8188.*`, `outputs/stage-8CED8268.*`; then
   `python3 -I stage_compare.py <A1's check7-stage-8CED8188.jsonl>
   outputs/stage-*.jsonl` → `outputs/stage-compare.txt`.
7. `python3 -I bounds_s4.py` (the round 3 diagnosis's counts) →
   `outputs/bounds-s4.txt`.

## Results in short

- **Switch off** gives `75805fbde542`'s bytes exactly. Switch on: stage
  +224 bytes; worker, auxiliary, front page, low reader and low hook
  unchanged with the label replaced. Stage end `8CED8188` → `8CED8268`.
- **Linked:** the bind calls only the renamed discovery. The waiting
  route copies the record's roles and calls the finder only when the
  result is 2 (NOT_RUN). The low reader's callback `8C0072E4` is in the
  discovery's bound.
- **Family:** 426 programs × 3 live models. The discovery's return and plan
  are equal in 1,278 of 1,278 cases, NOT_RUN 0, and the record equals the
  flagged finder in every case.
  - It differs from the reader's finder for 41 pd 1.07/1.09 programs, none
    a late row: the reader's finder is compiled without the early shapes
    (spec 5.2).
  - The five late rows: SAME under all three models.
  - 5,000 mutations of the late images: 0 differ.
- **Same text:** the vector-prefix scan and the full family's checks are the
  same source in both searches; both call `early_family`.
- **Reach:** only A1's CD music recipe compiles the waiting route. Of 118
  kept module files, 2 carry its screen line (`75805fbde542`,
  `40a75f064390`).
- **Stage:** 195 records at each end, the same records and answers as A1's
  check 7. Both JSONL files are byte-identical to A1's
  `check7-stage-8CED8188.jsonl` (`deb7a55d…`).
- **Saving** (estimate): Dave Mirra 0.39 to 0.65 s, Suzuki 0.11 to 0.18 s,
  F1 Racing Championship 0.16 to 0.26 s.

## Inputs

| Input | SHA-256 |
|---|---|
| `docs/evidence/cdda-disc-check-a1/retail-native-cdda-75805fbde542.kui` (the base reader) | `b284a4a39e9e2c6f3b46c17cdb4f6b5815bf21f8cbc3e691d3838bbd361443dd` |
| `docs/evidence/cdda-disc-check-a1/build.sh` | `879b797127e9d830b0792e65e6b1e23290712d28e271d03ba68d8ad338988080` |
| `docs/evidence/cdda-disc-check-a1/outputs/check7-stage-8CED8188.jsonl` | `deb7a55da0b44ed64f07f60e89ce0111e4fe3b2d1403f42007905dabe81cf7cd` |
| `docs/evidence/cdda-f1-later-round-3/console-2026-12-14/diagnosis.md` | `0d3090490750cf8504c1e0ae5fe6fa288d907e3499cfbfcac91515d045e0d1f1` |
| The prototype reader (not kept; switch on) | `a02067858efd7ebef8a2a88f392a1be1f58918e6afbfb3dcdaa3405da4edf4de` |
| The owner's 426 programs | read in place; only ids, results, addresses and counts kept |

## Files

| File | SHA-256 |
|---|---|
| `bounds_s4.py` | `14189804777e315a24ce275a3cfb87a5714e7cba3e6a80dd0e0decedba748cb9` |
| `feed_all.py` | `478a8d40c412e329e9522c4a3858728a03824e1ad096027ca6f16c50bbf17afb` |
| `modules.py` | `46673421a3935ef2a18e18a84c7e1fa09d23722350d15b12a30e50294905e802` |
| `same_text.py` | `f31a52266f3d5178feb2f24fbebe0b4cd38b3902ce0441fdf187cdfce3843a25` |
| `stage_compare.py` | `9c1501592dbe045ecb30ee466918a5f63272e31196c0c05fe705aa9f12d1c288` |
| `family_reuse.sh` | `bec7183148adf2be47d9877672ab7ea975148290d9a694236ca4033e68f4dfda` |
| `linked.sh` | `ce50e840c0550bb9688f780941e86b3d822e147287d38bba0c3869a4daed6d81` |
| `recipes.sh` | `43670ed79d437c78b41ad1bd310fadd5ee70240abd70a62387bbcf3594b007f2` |
| `room.sh` | `003a91b6ea98cc860364a5f3947e4c2ead5fa93ccfbb5cff713af4534dead1b0` |
| `family_reuse.c` | `4c2b3eabafaf036c2fa5e766e80e66d70c330f8daac0c242be7710faaed0a478` |
| `proto.patch` | `5dd606ba09264f63ee1d632199b9b7fbe88dc794d616ab0dc508cd27ccf4d952` |
| `outputs/bounds-s4.txt` | `5e9e84de2af774277d3134aa84e03a4779b3d6628ac71d481e88af79446d1e9a` |
| `outputs/family-reuse-426.txt` | `ee881b31129f1e9507c178fee9f0ae70a376c8a9b92f52f1382dc6e54b33e015` |
| `outputs/family-reuse-mutations.txt` | `db1c55adec23da1589499474097925b3b3287febb156479cbae21136b3fa7659` |
| `outputs/linked.txt` | `4cd516b68a2d7df64780c83b3dc3b1ca8c2edf3f1c33c0a1ef2130d48021bfe3` |
| `outputs/modules.txt` | `de423550bbd7de09351757f5b46dd47ee6509343fa1558cd6b5bf1e5a3113604` |
| `outputs/recipes.txt` | `0a1aa7edf5f67947e79b840037c94c51b26e90b436dae5230f9518e0edfe5a34` |
| `outputs/room.txt` | `d9b26d5b8815b1b79a0501afb4e7d5db1357d0f82c85b37f34a4cb9dfac9dd48` |
| `outputs/same-text.txt` | `8c5c93ee8e00219ace403d933735eadbe1f9cf51ffb7e169e8afc9265d85d330` |
| `outputs/stage-8CED8188.jsonl` | `deb7a55da0b44ed64f07f60e89ce0111e4fe3b2d1403f42007905dabe81cf7cd` |
| `outputs/stage-8CED8188.txt` | `484be46215796efcc9cc0154f2aca8360f3e6f6b522ecb014d9b466c0c3eb986` |
| `outputs/stage-8CED8268.jsonl` | `deb7a55da0b44ed64f07f60e89ce0111e4fe3b2d1403f42007905dabe81cf7cd` |
| `outputs/stage-8CED8268.txt` | `ed38e2602409c2a3f2e381c151d5bba41de192168debc074350f09c2c00ea123` |
| `outputs/stage-compare.txt` | `7e46803c5bd158c00a30309a2a208d68a5a7d19c860cdadcaa9556a3b73925e5` |
| `outputs/step0.txt` | `f0a6ae948eae494b49dcf051f9d6dd072e6accb1eccd24648429f3391c2b3394` |

## Limits

- Host only. The SH-4 searches were not executed on the originals; the
  family checks ran the same C source compiled for the host.
- The five late images were checked as files and under mutation, not as the
  start-up model's memory at the heap call.
- The saving is an estimate by the diagnosis's method; COLD 40 has never
  been timed on the console.
- No game bytes are kept here.
