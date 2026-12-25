# Reader comparison across the FTP commit

**Follow-up, 17 December 2026.** All 24 Windows CE readers now reproduce
byte for byte using the original launch label in an isolated checkout.
[Read the controlled comparison](version-replay.md). The original results
below show what a build using the current RC1 label produces.

## FTP comparison on 17 December 2026

The 30 tested recipes produced identical
files before and after `fa8cf2c6`. All 48 pinned app files matched their
published hashes at both revisions and in the current checkout. All 24
Windows CE recompilations differed from their pinned releases even at the
parent revision. This comparison alone did not establish the complete release reproduction
required on 15 December. No new reader is being shipped.

## Scope

The two clean trees were `1c3422afe00e2534e3ac5e498c55502d9fcddc21` and
`fa8cf2c62aef8d3cfaa7429466783244bd88eb67`. Both reader input inventories
had 962 paths. The only differences were the GUI line in `Makefile.dc` and
the declaration in `src/dreamcast/sci2_gate.h`. The prior input digest was
`391f713230c21e5ed120d2195c6314e935780db22267c1cbf83af9e37856ea04`.
The new digest was
`e3d7cf57769b1e0c4da15976ea06eaa81cded40a1d1c01feb1ea584da958f273`.
Main `2e732f6e29c8` and the Virtual VMUs GUI `67db511b7a9d` still have
that second digest. Their app tree is
`7b31e4c7e75e1fa70a8ce8d4103f07768b8364f7`.

| Test | Result | Limit |
| --- | --- | --- |
| Six native comparison recipes | All pairs match and reproduce the 15 December B-native hashes | Three also have archived modules for direct byte comparison |
| S5, CART lease and native CD music | Match the three archived modules exactly | No console playback or launch time measured |
| 24 Windows CE recipes with installed build labels | All pairs match each other, zero match their shipped module | The later comparison isolates the launch label |
| 48 pinned app files, including support files | Identical contents and SHA-256 at both revisions and the reviewed checkout | Preserved bytes alone do not establish rebuild equivalence |

S5 has build `713ffc33dbcf`, CRC32 `E9CBD75C` and SHA-256
`74aeedcafe33e88598fbf294e4dd2081b4194f4d17e3ae1764236f8f4a15f369`.
For one concrete CE example, both rebuilt copies of `ce-boot.kui` measure
85,316 bytes. The pinned copy measures 85,300 under the same build label
`91b0540103f0`. The prior CE comparison using a common test label is a
separate measurement. Keep the pinned files and use the historical label for a release replay. Other legacy native
and Smash roles were checked as shipped files only.

## Reproduce

Use a full checkout containing both commits and the reviewed main revision.
Set up the pinned KOS and SH-4 dependencies first. From the repository root
run the following with an empty scratch directory outside the checkout.

```sh
source .deps/kos/environ.sh
d=docs/evidence/sci2-reader-comparison-2026-12-17
scratch=$(mktemp -d)
python3 -B "$d/replay.py" "$scratch"
python3 -B "$d/compare.py" "$scratch"
```

[Reader results](reader-replay.csv) gives both freshly built hashes and
the reference for each comparison. [Preserved apps](preserved-apps.csv)
lists the unchanged inventory. The scratch directory also receives the
input hashes, logs and disposable test builds. Do not install them.
