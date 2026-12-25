# CD music: combined round of 19 December 2026 (evidence)

Record: [docs/cdda-combined-19dec.md](../../cdda-combined-19dec.md).
Delivered 19 December 2026, 12:58 CST, as
`KUI-CD-Music-Combined-19DEC2026-1258-CST-3b9385f0698b.zip`
(6,391,667 bytes, SHA-256
`9be52d05c6bf145da99cb04fc3fdddfe9e9826908e9dedef3ee37da8eb34a07d`),
report file ID `D61409D9D31EF4D4B3093195657CA7D9`. Host checks only; no
console run yet.

## Files

| File | What |
|---|---|
| `kui-boot-3b9385f0698b.kui`, `kui-runtime-3b9385f0698b.kui` | K-UI at `3b9385f0`, identical: 4,034,844 bytes, SHA-256 `25f76ade…3475`, payload CRC32 `da9ea2b1` |
| `retail-native-cdda-l-c40c5bbee67a.kui` | kit L fix L1, 378,856 bytes, SHA-256 `bb2f39eb…3470`, payload CRC32 `2c77bc47`, word `FFA00BFF` |
| `retail-native-cdda-v-eefb4ae97ab7.kui` | trial reader V, 380,384 bytes, SHA-256 `adcbd5d0…15bb`, payload CRC32 `7b390bdc`, word `FFB407FF` |
| `package.py`, `README.template.txt` | the manual-copy packager; `package-*` are the archive's README, inventory and sums |
| `build_readers.sh` | every reader K-UI binds, rebuilt at `3b9385f0` by its recipe (`COMB` a scratch folder with the clean worktree `wt`) |
| `realprod.sh` | K-UI's SDK check (`../cdda-cl-batch2-failure/real_route_prod.sh`) on the real programs read in place, with the delivery K-UI's make log: the standard reader over the 426, each trial row on its own reader |
| `compare.py` | compares that run with K-UI `0bc8f83d42a4`'s (`../cdda-group-e-round-3/outputs/`) and lists the round's named rows |
| `trial-override.patch` | the scratch-tree hook `../cdda-cl-batch2-failure/trial_route.py` uses for run B; applied only in a scratch tree, never built for delivery |
| `outputs/reader-builds.txt` | all twelve readers rebuilt at `3b9385f0`: each MATCHES its delivered file (L, V: the built copies) |
| `outputs/reader-inputs.txt` | reader-inputs fingerprint at `3b9385f0` = `config/distribution.json` (`b09e5b5f…95f6`) |
| `outputs/reader-vga.txt` | `tools/check_native_test_vga.py` on the rebuilt L and V: PASS |
| `outputs/check-gui-lines.txt` | `check_gui_lines.py` at `3b9385f0`, clean checkout: PASS |
| `outputs/kui-build.txt` | the K-UI build: boot = runtime, `runtime_package.py verify`, the SCI2 GUI link check (PASS), strings bound (L1 and V present, kit L `273f0f6037af` absent), no twin start-up switch |
| `outputs/verify-gui.txt` | `stage_distribution.py --verify-gui` on the packaged K-UI against a stage made by `--output`: 1,556 checks, exit 0 |
| `outputs/test-game-vga.txt` | `make test-game-vga`: PASS |
| `outputs/trial-route*.{jsonl,txt}` | `trial_route.py`, all 15 trial rows, the packaged reader files at their card paths: A stops at the whole-program pin, B stages each row's own reader with no change outside map page, mode word and seed, C refuses "C-L trial reader mismatch". Identical in every field to reader V's build-check run |
| `outputs/sdk/*.jsonl`, `outputs/routed426.jsonl`, `outputs/route-compare.txt` | the production route over the 426 and its comparison with `0bc8f83d42a4`'s: the standard reader's 426 rows equal in every field (READY 203); the 13 kit rows C to J equal in every field; Redline READY on L1 with the same record `33ee8b8e` (only the reader-bound cache key differs); routed READY 215 → 216, the one move Viva (READER_TOO_OLD → READY on V); Shutokou Battle 6107134 UNSUPPORTED as before; Jet Coaster Dream (J), MagForce Racing (US) and the 17 copies READY on the standard reader |
| `outputs/round-programs.txt` | the round's programs read in place: size, CRC-32, SHA-256 prefix |

Commands, from the repository root: `git worktree add --detach $COMB/wt
3b9385f0` (and `$COMB/kwt` for the K-UI build), `COMB=... bash
build_readers.sh`; `SCRATCH=$COMB bash
docs/evidence/cdda-group-e-round-1/kui_build.sh $COMB/kwt 3b9385f0698b
$COMB/kui`; `python3 tools/check_gui_lines.py` in `kwt`;
`stage_distribution.py --output STAGE` then `--verify-gui
$COMB/kui/runtime.kui --stage STAGE`; `make test-game-vga`; `git apply
trial-override.patch` in `wt`, then `python3 -I
docs/evidence/cdda-cl-batch2-failure/trial_route.py $COMB/wt
$COMB/kui/make.log OUT $COMB/kits` (and the patch reverted); `COMB=...
B2_CORPUS=... bash realprod.sh`; `python3 -I
docs/evidence/cdda-group-e-round-3/routed.py` and `compare.py`;
`python3 package.py OUTDIR STREAM_ID`.

No private game data is stored here. The make log is not stored (its
SHA-256 is in `outputs/kui-build.txt`).
