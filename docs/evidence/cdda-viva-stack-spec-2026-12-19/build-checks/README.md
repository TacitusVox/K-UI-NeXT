# Viva Rock Vegas (PAL): the top stack build (evidence)

Sections 4 and 5 of
[docs/cdda-viva-stack-spec.md](../../../cdda-viva-stack-spec.md), built on
19 December 2026 (CST). The build sits on Looney Tunes round A, which
sits on design M. The build's amendments are in that spec's section 12.
Host checks only: nothing has run on a console, and nothing here is
packaged.

## Commits

| Commit | What |
|---|---|
| `0342270b` | Commit 1: the source under `KUI_NATIVE_VIVA_STACK`, with `TOY_VIVA_STACK` and `GUI_VIVA_STACK` both 0. Includes the host tests. |
| `34aa7080` | Commit 1b: the reader-inputs pin |
| `639839a7` | Commit 2: V′'s recipe, `../../cdda-viva-stack-build/build_v2.sh`. V′'s build ID is this commit. |
| `9b8b6e62` | Commit 3: `GUI_VIVA_STACK ?= 1`, and `trial_v` takes V′ (amendment 2) |
| `6cb08771` | Commit 3b: the reader-inputs pin. The K-UI build. |
| `352d266f` | Test only: the witness accounts for the fixture and re-pins the stage relay (amendment 10) |

Identities: `outputs/identities.txt`. The K-UI is `6cb08771e479`,
SHA-256 `d8e71f0a…2ddf`, payload CRC-32 `ad9315a4`. V′ is `639839a7adba`,
SHA-256 `ece1b148…1da3`, payload CRC-32 `7584908e`.

## Files

| File | What |
|---|---|
| `routes.sh`, `rowdiff.py`, `route_compare.py` | The production route over the 426 at no limit and at both console limits, with the standard reader, M, the kits, V and V′ (amendment 8) |
| `trial/`, `trial-override.patch`, `trial_compare.py` | Design M's trial routing. The table parser reads the build's own `trial_v`, and the patch is regenerated against commit 3 (amendment 9). The patch is applied only for the run, then reverted. |
| `outputs/reader-builds-c1.txt`, `-c3.txt` | The 13 readers rebuilt at commits 1 and 3. At commit 3 they were built from empty folders, and V′ with them (amendment 13). |
| `outputs/reader-inputs.txt` | The fingerprint at each commit |
| `outputs/vprime-vs-v.txt` | V′ against V: packaged parts and objects (amendment 5) |
| `outputs/stage-memory-fit.txt` | `tests/test_stage_memory_fit.py`: V′ with `--viva`, and the standard reader, V and M without it. A V′ check is refused on the standard reader. |
| `outputs/vga.txt` | `make test-game-vga`; `tools/check_native_test_vga.py` on V′ and V |
| `outputs/other-catalogs.txt` | No VGA, TV60, low-keep or port-split row for Viva (amendment 7) |
| `outputs/rerun.txt`, `outputs/top-symbols-vprime.txt` | `../rerun.sh` with V′'s build folder (amendment 6) |
| `outputs/kui-objects.txt` | The K-UI with the switch on and off, and the base at the same ID. Also where the define reaches (amendments 11 and 12). |
| `outputs/routes.txt` | The production route results |
| `outputs/trial-route.jsonl`, `-defines.txt`, `trial-compare.txt` | The trial routing, 18 rows, against design M's |
| `outputs/tests.txt` | The host tests, with Viva's and Speed Devils' originals read in place |
| `outputs/verify-gui.txt`, `outputs/check-gui-lines.txt` | On the K-UI and its commit |

## Results [host-checked]

| Check (section 5) | Result |
|---|---|
| Every accepted reader | PASS. At commits 1 and 3 the standard, Expendable, CART, C, D, F, G, H, I, J, L, V and M readers equal their delivered bytes. |
| V′ against V | PASS. With V's label, only `stage.bin` and the entry differ. `native-worker`, `native-ra-aux`, `worker`, both residents and the SD profile are identical. |
| Top symbols | PASS. 0 sections and 0 symbols in `8CFF0000`–`8CFFFFFF`. Two expected new words. |
| VGA | PASS. No other catalog edit can meet the memory-fit halfword. |
| Memory fit | PASS. On V′ the stage links 4 entries and 6 edits, with Viva's two line texts; on the standard reader, 3 entries. |
| The production route | PASS, for the standard reader and M, every limit. Every program's route, record and repeat key equal round A's, except Viva's `asked_digest`, which is the repeat key's new text. With V′ under both K-UIs, only Viva's row moves: its record, its stored key, and the names asked. Its result (READY) and its lines (family 12, reviewed start-up pool, D2) are unchanged. From V to V′, no result or record moves but Viva's. |
| The trial routing | PASS. 17 rows equal design M's. Only `trial_v`'s pins and staging move. |
| The corpus check | PASS. `others.py`: 1 program per key (`rerun.txt`). The new host test with the corpus: the memory-fit row and the image key each match one program, Viva. |
| Viva's record | PASS. On the original it replays under the old pin with the switch off and under `87053480…0f32` with it on. The other pool size is refused. |
| K-UI bytes | PASS. With the switch at 0, byte-identical to round A built with the same ID. With it on, 3 objects differ, all of them `GUI_VIVA_OBJECTS`. |
| `--verify-gui`, witness | PASS. The witness passes after the test-only commit `352d266f`. |
| `test-shared-game-launch` | PASS at `352d266f` |
| `check_gui_lines.py` | PASS at `6cb08771`. One warning: the docs-only commit `26ae715e` (design M's independent read) is on `claude/hopeful-franklin-iw92h9` and not here. |

## Rerun

1. `VPRIME=639839a7adba bash
   ../../cdda-looney-tunes-round-a-2026-12-19/build-checks/build_readers.sh
   WT LOGDIR` in a clean worktree. Do it at commit 1 without `VPRIME`.
2. `SCRATCH=DIR bash ../../cdda-group-e-round-1/kui_build.sh WT
   6cb08771e479 OUT`, once with `GUI_VIVA_STACK=0`. Do the same at
   `190f0b61`.
3. `TREE=… BASETREE=… NEWLOG=… BASELOG=… P1=… COMB=… MBUILD=… VPRIME=…
   OUT=… B2_CORPUS=… bash routes.sh`.
4. `git apply trial-override.patch`; `python3 -I trial/trial_route.py
   TREE MAKELOG OUT KITDIR`, with V′ in place of V in the kit folder;
   `git checkout src/apps/games_cdda_trials.inc`. Then `python3 -I
   trial_compare.py ../../cdda-sg2-round-1/outputs/trial-route.jsonl
   OUT/trial-route.jsonl`.

The game files are read in place. Only ids and hashes are stored here.
Neither the make logs nor the built files are stored.

## Not measured

- Any console run: Viva with CD music On through a race, and the
  comparison launch (section 7).
- The stage's IP write, the relay at `8CFFFFAC`, and the stop "VIVA
  STACK WITHOUT ITS RECORD" in a real stage run. The host checks read
  the source, the linked catalog and the words. They do not execute the
  stage.
- The game's stack depth in play, against the 65,280-byte top window
  (section 2's counts only).
- The byte-level difference between Viva's old and new records. The
  route tool keeps only the record's digest. That only the pool size
  moves rests on the code and on the cache test: the same record
  replays under each pin with its own pool size.
