<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Reader `dfd2c53fd015` (Mortal Kombat Gold off the music's channels), K-UI `5ea69e1572cb`

What and why: [the study](../../cdda-mk-gold-study.md#the-fix-of-27-december-2026-built-host-checked-not-run-on-a-console).
**Accepted on the console, 27 December 2026,** both versions ([reports](console-2026-12-27)). All checks below ran on a PC.

| | |
|---|---|
| ZIP | `KUI-CD-Music-Mortal-Kombat-Gold-Channels-26DEC2026-2140-CST-5ea69e1572cb.zip`, 12,534,751 bytes, SHA-256 `b354803d5ad559d71ab192cd6aa9b42f26b69c45e15d5f46caeaf839d30e474c` |
| `KUI/boot.kui` = `KUI/runtime.kui` | 4,117,624 bytes (+2,264 against `bb1e4616e537`) |
| `retail-native-cdda-mk.kui` | build `dfd2c53fd015`, 378,548 bytes, CRC-32 `E7B48AF8`; replaces `8ad13adec18f` (+24 bytes) |
| Every other reader | not in the ZIP, not changed |
| To go back | K-UI `bb1e4616e537` and reader `8ad13adec18f`, both in the ZIP. They go together: each K-UI refuses the other's file |

## Source, one change each

| Commit | What |
|---|---|
| `f6012efc` | Reader: three halfwords that keep the game off channels 62 and 63, `TOY_MK_CHANNELS` |
| `dfd2c53f` | The reader's recipe, `../cdda-mk-gold-build/recipes/mk-channels` |
| `b46e425d` | K-UI: a reviewed launch record for each of the two programs, of a new kind for a game without a memory allocator |
| `2a57717b` | K-UI: the new file's build, size and CRC |
| `5ea69e15` | The reader-inputs record; K-UI's build ID |

The reader is built with `bash ../cdda-mk-gold-build/build.sh mk-channels DIR`, K-UI with
`NATIVE_STANDARD_MANIFEST=docs/evidence/sci4-test-kui/vga-standard-sci4-test.h`, as before.

## Checks

- **The channels:** 1,300 plays through each game's own routines. After the edits none is on 62 or 63 ([run](results/channels.txt), `channels.py`).
- **The new reader against the one the console ran,** under one label: everything that stays beside the game is byte for byte the same. Only the
  start-up part differs, by the three rows ([parts](results/same-parts.txt)). South Park Rally's rows in it are the same.
- **Every other reader:** all 47 delivered or accepted before rebuild to their bytes ([list](results/other-readers.txt)).
- **The records:** made again from the two programs with this K-UI's switches, equal to the source, and replayed on the unedited programs
  ([run](results/records.txt)). Plasma Sword's (US) row came out unchanged; the other seven programs are not here, and their rows are untouched.
- **K-UI's launch check on the real programs:** both ready, at the first and the second launch, with the records of the last round. South Park Rally,
  Reel Fishing Wild, Virtual-On, Roadsters and Fire Pro Wrestling D keep every answer ([answers](results/launch-answers.txt)).
- **Too little free memory:** both programs are ready when read in pieces, and refused with one byte changed. The independent reader ran this
  on the real programs; the test in the tree runs that path on made-up ones.
- **The controller buffers, the linked stage, the places:** as in the last round ([buffers](results/bind.txt), [linked](results/linked.txt)).
- **All discs with a reader of their own** get the right file, unaltered, and refuse a wrong or missing one. Against the last round only this file's
  build changed ([routes](results/trial-routes.txt)).
- **The exit-rule tests** in all 25 build states pass. **The Python tests:** 1,855 ran, 139 of them skipped, no failure.
- `make test-game-vga`, the K-UI link test, `--verify-gui` and `check_gui_lines.py` pass; the K-UI contains main `b499e244323b`
  ([K-UI](results/kui.txt)).

## The independent read

One reader, before delivery. **Nothing that blocks it, and no code changed after it.** What it found, all left as it is:

1. **The game's sound library still closes all 64 channels when it shuts its sound down**, apparently around movies (`8C1727AA`; V1.001:
   `8C171688`). It plays nothing there, but a short break in the music at those moments, and a few takes in the report, can remain.
2. `test_native_mk_gold.py --build` does not say no to a reader without the channel rows. `test_stage_memory_fit.py --mk-channels` does, and it ran.
3. The path that reads in pieces does not ask about the virtual VMU itself. K-UI refuses CD music with a virtual VMU before it.

## Limits

- That the two channels were the only cause of the dropouts is not proven; only the console can show it.
- The movies' driver was not read again in this round.
- `tests/test_toy_route_rebind_linked.py` says no to this reader, as it does to its parents: it is pinned to a reader of 11 December.

`package.py OUT KUI_RUNTIME` makes the ZIP; [its README](package-README.txt), [inventory](package-INVENTORY.json) and
[sums](package-SHA256SUMS.txt).
