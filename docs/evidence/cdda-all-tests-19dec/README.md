<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the all-tests round (host only)

For [the delivery record](../../cdda-all-tests-19dec.md). 19 December 2026 (CST).
Nothing here ran on a console.

| File | What it is |
|---|---|
| `kui-boot-cc6766ddcea1.kui`, `kui-runtime-cc6766ddcea1.kui` | The K-UI, identical files, built at `cc6766dd` by `../cdda-group-e-round-1/kui_build.sh` with build ID `cc6766ddcea1` |
| `retail-native-cdda-m-914a28b493c2.kui` | Reader M, from `../cdda-sg2-round-1/build_m.sh` (SHA-256 `f64a4fc7…dcdb`) |
| `retail-native-cdda-v-639839a7adba.kui` | Reader V′, from `../cdda-viva-stack-build/build_v2.sh` (SHA-256 `ece1b148…1da3`) |
| `package.py`, `README.template.txt` | The archive's assembly and README |
| `package-README.txt`, `package-INVENTORY.json`, `package-SHA256SUMS.txt` | What the archive holds |
| `outputs/kui-objects-vs-6cb08771.txt` | Objects of the merged K-UI against `25511be0` (the source of `6cb08771e479`), both built with ID `cc6766ddcea1`, debug sections stripped: only `sci2_session.o`, `sci2/card.o`, `sci2/reader.o` and `sci2/sh4.o` differ |
| `outputs/verify-gui.txt` | `stage_distribution.py --verify-gui` on the K-UI: 1556 checks |
| `outputs/b1-admission-*.txt` | `../cdda-b1-map-round/admission.py` with `--gui 3b9385f0698b` and with `--gui cc6766dd`: the same answers, equal to the B1 round's record |
| `outputs/sci2-gui-link.txt` | `tests/test_sci2_gui_link.py` on the build |
| `outputs/check-gui-lines.txt` | `check_gui_lines.py`: every line contained, the SCI2 cleanup line included |
| `outputs/build-identities.txt` | SHA-256 of the merged build's make log and of the comparison K-UI |

## What else holds

- The SCI2 source at `cc6766dd` equals `claude/project-thread-inrmqp` at
  `6df45621` (no diff in `src/experimental/sci2` or `src/dreamcast/sci2_*`).
- `reader_inputs_sha256` is unchanged by the SCI2 merge (`84dc63cc…`), so
  every reader stays as the ltv-build checks rebuilt it.
- No game data is stored here. The B1 map build is
  `../cdda-speed-devils-ram-map/retail-native-standalone-51494846b661.kui`.

## Not measured

- Any console run.
- The SCI2 host unit tests were not rerun here; the SCI2 source is the
  SCI2 thread's, byte for byte, and the owner ran that driver on a console.
