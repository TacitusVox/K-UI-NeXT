<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the B1 RAM-map round, step 0 and package (host only)

For [the delivery record](../../cdda-b1-map-round.md) and
[the study, section 6](../../cdda-b1-lease-home-study.md). 19 December 2026.

- **Host only.** Nothing here ran on a console. No source changed; no build
  for delivery. The CONTROL file was rebuilt only to have its exact bytes.
- **No game bytes.** Step 0 reads no program. Per-program facts come from the
  study's own outputs (`../cdda-b1-lease-home-study/outputs/`) and the corpus
  record (`../cd-audio-corpus-2026-11-20/games.json`).

## Files

| File | What it is |
|---|---|
| `run.sh` | Step 0, as run |
| `admission_harness.py` | `tests/test_startup_fixes_admission.py` with one fix: `games_card_emulation_mode_lease(` is taken from `src/apps/games_vmu_card.inc` before `games_card_emulation_mode(` (it calls it from K-UI `0bc8f83d42a4` on), and `ROOT` points at the repository from this folder. `tests/` is unchanged |
| `admission.py` | The installed K-UI's own admission functions on the map build and the CONTROL file (and the combined module, for its map slots) |
| `map_slots.py` | Each disc's tracks against the two maps |
| `route.py` | The route reading for each of the 13 |
| `package.py`, `README.template.txt` | The archive's assembly and its README |
| `package-README.txt`, `package-INVENTORY.json`, `package-SHA256SUMS.txt` | What the archive holds |
| `outputs/identities.txt` | The CONTROL rebuild against the delivered low-keep inventory; the three modules' sizes, hashes, builds and payload CRCs; the deliveries that changed either file; the installed K-UI |
| `outputs/admission.txt` | `admission.py --gui 3b9385f0698b` |
| `outputs/map-slots.tsv` | `map_slots.py 64 128` (slots from `admission.txt`) |
| `outputs/route.tsv` | `route.py` |
| `outputs/gui-lines.txt` | `check_gui_lines.py --installed-has` for `3b9385f0698b`, `618a538c14e8`, `6a3aecb173cf` |

The map build itself is `../cdda-speed-devils-ram-map/retail-native-standalone-51494846b661.kui`
(not copied). The CONTROL file is not stored: `tools/build_startup_fixes.py` at
`116aa23527c4` gives it, SHA-256 `108f5250…1b596c88d` (full hash in
`package-SHA256SUMS.txt`).
