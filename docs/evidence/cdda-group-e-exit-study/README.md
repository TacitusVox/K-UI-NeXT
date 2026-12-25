<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: CD music group E exit study

Written 19 December 2026, about 01:55 CST. Host runs only. No console
run. No build of any delivered module. The study is
[../../cdda-group-e-exit-study.md](../../cdda-group-e-exit-study.md).

## Inputs

- K-UI source: branch head `0d51bfe1cbe044656f1394c6ebd001320cdb0ce3`,
  checked out detached in a scratch worktree, no local changes
  (`outputs/build.log`). The installed K-UI is `080868ab4032`
  (`docs/gui-lines.json`); its native launch-check sources are the same
  as `0d51bfe1`'s ([cdda-r3-merge step 0](../cdda-r3-merge/)).
  The tree later moved to `32cff4f0` (round 2's docs only); no source
  the harness reads changed.
- Switches: the K-UI launch-check switches of
  `../cdda-r3-merge/outputs/step0-merged.log`, listed in
  `outputs/build.log`. `KUI_NATIVE_VIVA_START=1` is among them.
- Programs: the owner's CD music corpus, opened read-only with
  `python3 -I` through `../cdda-b2-study-2026-12-05/corpus.py`. Only ids, addresses,
  counts and short facts are recorded. No program bytes, disc data or
  saves are stored here.
- Disassembly for the per-program reading was done in scratch with the
  toolchain's `sh-elf-objdump` and is not stored.

## Files

| File | SHA-256 | What |
|---|---|---|
| `instrument.py` | `f5081462c87d…` | Makes host-only copies of `vmu_native_exit.c` and `vmu_native_patch.c` that record which line refused (`kx_line`), the unowned census load, the interior hit and the island refusal. `--proto` adds the prototype "rule c with rule e's fill". |
| `gx_exits.c` | `3e194b46b21…` | Harness: extent, every vector/boot-entry load, then the exit passes bare, rule pass, data-word proof and both, and the same with the three record windows. |
| `gx_record.c` | `fe458b634fb…` | Harness: builds K-UI's launch-check record and prints its families, call, tail, proof, layout rule and Viva flag. |
| `build.sh` | `2731f0f0731…` | Builds the harnesses from a tree into a scratch folder: `gx_exits`, `gx_exits_noviva` (without the Viva start), `gx_exits_proto`, `gx_record`. |
| `run.py` | `278852c157a…` | Runs a harness over the corpus (all 426, or named ids). |
| `tabulate.py` | `5150cfa0821…` | Groups refusals by line and census value; compares two runs. |
| `outputs/build.log` | `22eda23647d…` | Tree, commit, switches. |
| `outputs/six.jsonl` | `29bab5418d3…` | The six (and 169) through every pass. |
| `outputs/viva-noviva.jsonl` | `70dc2743ec1…` | Viva Rock Vegas without the Viva start. |
| `outputs/cb170-windows-today.jsonl` | `06cac283c09…` | 170 with 2b's heap windows, today's code. |
| `outputs/cb170-windows-proto.jsonl` | `2023995e8c0…` | 170 with 2b's heap windows, the prototype. |
| `outputs/records.jsonl` | `2f8805d0012…` | Launch-check records for 169, 170, 457, 833. |
| `outputs/all426.jsonl` | `5416addbd33…` | All 426, today's code. |
| `outputs/all426-proto.jsonl` | `92b0f66e3b5…` | All 426, the prototype. |
| `outputs/tabulate.txt` | `7cfc42d107f…` | The grouping and the one row the prototype changes. |

Full hashes: `sha256sum` in this folder.

## Commands as run

```
S=<scratch>
git worktree add --detach $S/wt-exit 0d51bfe1
sh build.sh $S/wt-exit $S/gxb               > outputs/build.log
export B2_CORPUS=$S/cdaudio-20nov
python3 -I run.py OUT $S/gxb/gx_exits 0x7ff -- 457 1398 156 170 169 007 008
python3 -I run.py OUT $S/gxb/gx_exits_noviva 0x7ff -- 457
python3 -I run.py OUT $S/gxb/gx_exits      0x7ff 8c0c1008 8c0c1168 -- 170
python3 -I run.py OUT $S/gxb/gx_exits_proto 0x7ff 8c0c1008 8c0c1168 -- 170
python3 -I run.py OUT $S/gxb/gx_record -- 169 170 457 833
python3 -I run.py OUT $S/gxb/gx_exits       0x7ff     (all 426)
python3 -I run.py OUT $S/gxb/gx_exits_proto 0x7ff     (all 426)
python3 -I tabulate.py outputs/all426.jsonl outputs/all426-proto.jsonl
```

170's heap windows (`8c0c1008`, `8c0c1168`) are the initializer and
release that round 2b's prototype found
([2b spec](../../cdda-f1-later-round-2b-spec.md)); its submit window
comes from the record harness.

## Not done

- No step 0 of a round: no round 3 source exists. The baseline is the
  R3 merge's step 0 (`../cdda-r3-merge/outputs/step0-merged.jsonl`).
- No reader build, no `make test-game-vga`, no `check_gui_lines.py`
  (no K-UI or reader was built).
- No console run.
