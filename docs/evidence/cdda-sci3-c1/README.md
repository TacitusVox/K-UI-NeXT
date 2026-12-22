# CD music on SCI3, stage C1: package

The manual-copy ZIP for stage C1 of [`docs/cdda-sci3-port-spec.md`](../../cdda-sci3-port-spec.md) (8.1).
Delivery record: [`docs/cdda-sci3-c1-delivery.md`](../../cdda-sci3-c1-delivery.md).

| File | What it is |
|---|---|
| `retail-native-cdda-0c3dccf39d6a.kui` | build (c) of spec 7.2, the SCI3 reader; copied from the build, byte-identical to the independent read's rebuild |
| `retail-native-cdda-0c3dccf39d6a.txt` | its identity lines |
| `package.py` | assembles the ZIP; run `python3 docs/evidence/cdda-sci3-c1/package.py OUTDIR 878C543D9887ECDD02FFBB1C4C098F0C` from the repository root |
| `README.template.txt` | the owner's README before substitution |
| `package-README.txt`, `package-INVENTORY.json`, `package-SHA256SUMS.txt` | the ZIP's own three text files |

The control reader is `docs/evidence/cdda-r3-merge/retail-native-cdda-78b9fec622e6.kui`, not copied here.

ZIP: `KUI-CD-Music-SCI3-C1-21DEC2026-2043-CST-0c3dccf39d6a.zip`, 458,976 bytes,
SHA-256 `0cc806b2d8f5c8378d84c942ab4ed5f27048bbb86f8a0006def1eb0ae427a631`. A rerun of `package.py` gives
other ZIP bytes (its timestamps), with the same member files.

Checks run on the ZIP: `sha256sum -c` on its `SHA256SUMS.txt`; `tools/runtime_package.py verify` on both
readers (0c3dccf39d6a C38D0BB1; 78b9fec622e6 CBA66E0A); `tools/toy_survey.py read` on its blank `STREAM.TXT`
(0 of 100 slots used). Host checks only; not run on a console.
