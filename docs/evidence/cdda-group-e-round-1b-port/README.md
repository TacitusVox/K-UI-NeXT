<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: group E round 1b ported (Re-Volt), 18 December 2026

Record: [docs/cdda-group-e-round-1b-port.md](../../cdda-group-e-round-1b-port.md).
All host-checked; nothing here is a console result.

- `kui-boot-fc488c22a2ff.kui`, `kui-runtime-fc488c22a2ff.kui`: the K-UI
  pair, built by `../cdda-group-e-round-1/kui_build.sh` at `fc488c22`
  (`outputs/kui-build.txt`).
- `retail-native-cdda-d485bb93f67b.kui`: the CD music reader. It was
  rebuilt from `fc488c22` with
  `../cdda-stream-ports-round-1/build.sh build/e1b d485bb93f67b`, S5's
  switches and `TOY_EARLY_P2_FORM3=1`. It is byte-identical to the reader
  in ChatGPT's tested ZIP (SHA-256 `a721a646…51a2`). The build's pass line
  is in `outputs/reader-build.txt`.
- `step0b.sh`: round 1's step 0 harness. It takes the reader file from
  `MODULE_OVERRIDE` and adds the round 1b switches (`FORM3_DEF`). Outputs:
  - `outputs/step0-newreader.*`: the new reader;
  - `outputs/step0-s5.*`: S5, where Re-Volt is READER_TOO_OLD.
  Compare them with `../cdda-group-e-round-1/outputs/step0-base.jsonl`
  and `step0-both.jsonl`.
- `outputs/verify-gui.txt`: `stage_distribution.py --verify-gui`, 1,556
  checks, with the new reader staged at `apps/games/retail-native-cdda.kui`.
- `outputs/test-shared-game-launch.txt`: `make test-shared-game-launch`
  at `fc488c22`, exit 0, 27 PASS lines.
- `package.py`, `README.template.txt`: the manual-copy archive. The
  `package-*` files are the archive's README, inventory and sums.
