<!-- SPDX-License-Identifier: GPL-3.0-only -->
# The Windows CE CD music line, brought up to date with main, and a K-UI from it (25 Dec 2026)

**Status: merged and host checked. K-UI `bfebfd03014a`: built and host checked,
not run on a console.**

## The merges

| Commit | What |
|---|---|
| `c13970dd` | main `5bd21d38` (SCI3 in the CD music readers, music by runs, the three run fixes) into the Windows CE CD music line at `80558446` |
| `eda6f410` | `claude/hopeful-franklin-iw92h9` at `8f2bfe5d` on top: that line delivered K-UI `24bbf42dda98` (six refused games) and `805766aa1783` (Yamazaki) on 24 December, after main |
| `bfebfd03` | the reader-inputs hash of `config/distribution.json`, `6eae01a7...` |

Conflicts, in the first merge only: `src/experimental/sci3/sci3.c` and
`tests/sci3_model.h`. Main's SCI3 has the CD music form, which this line had
taken unchanged (`8d220019`) before adding the Windows CE form and the music's
runs. Both files keep this line's text, which is main's
with the Windows CE parts added; the native readers below show that main's part
gives the same code. `tests/sci3_cdda_compare.py` was added on both sides with the
same contents.

The second merge is the rule of [one K-UI for every thread](gui-lines.md): a K-UI
without that line would drop its two routes.

## Proof by bytes

Each module rebuilt with the build ID it was delivered or recorded with.

| Built from | Modules | Result |
|---|---|---|
| `c13970dd` | the 24 accepted Windows CE recipes, against [check 7](evidence/cdda-s1-zero-tail-cache/outputs/check7-readers.txt) | 24 of 24 the same payload |
| `c13970dd` | six of the new Windows CE modules of build `4273cae13c8c`: the regular loader, Worms World Party, Armada, Virtua Cop 2, Sega Rally 2, Nightmare Creatures II | 6 of 6 the same file |
| `c13970dd` | native readers `2169b7ca8619` (CD music), `f8807cb16561` (dual and physical), `4abc63b0cc58` (dual), against check 7 | 4 of 4 the same file |
| `c13970dd` and main | the Standard reader's SCI3 and SCI4 test recipes, one label | the same file, both |
| `bfebfd03` | eight of those Windows CE modules again: the regular loader, Armada all-on and the four groups' own of the accepted recipes; Sega Rally 2 and Nightmare Creatures II of the new ones | 8 of 8 the same |
| `bfebfd03` | the 12 CD music readers with runs and their fixes, against [the baseline](evidence/cdda-run-fix/reader-builds-run-fix.txt) | 12 of 12 the same file |
| `bfebfd03` | the 15 delivered CD music readers without runs, against [their list](evidence/cdda-run-fix/results/delivered-readers.txt) | 15 of 15 the same file |
| `bfebfd03` | Yamazaki's reader `091554d03891`, the six games' `9b45e89e94cc`, the stand-alone reader `8ba142e721b5`, Deep Fighter's `f6419bb24044` | 4 of 4 the same file |

So the reader-inputs hash moves and no delivered reader does.

## The K-UI

`bfebfd03014a`, built by
[kui_build.sh](evidence/cdda-group-e-round-1/kui_build.sh) (its `make` with `-j2`)
with `NATIVE_STANDARD_MANIFEST=docs/evidence/sci4-test-kui/vga-standard-sci4-test.h`,
as `9697e21d4a05` and `805766aa1783` were.

- `boot.kui` = `runtime.kui`: 4,040,936 bytes, payload CRC `E6374022`, SHA-256
  `0274e12125b0eb0bb70f0b90e32e98937636ec2368593724eb9530da61d17fbf`.
- **This environment builds K-UI as delivered.** `9697e21d4a05` rebuilt here differs
  from the delivered file in nine characters: KallistiOS's own build date in its
  banner (and so in the payload CRC).
- **What is new in it.** Against `805766aa1783` one K-UI source differs,
  `src/apps/games_retail.c` (`465e0a39`): a CD music module that carries the
  `KUICEM01` record gets a background map of 96 slots instead of 64. Two headers it
  includes give the same values as before.
- **Every line is in it.** `tools/check_gui_lines.py` cannot tell here: this clone is
  shallow, so it reports commits of `codex/gui-priority-fixes` that main has. GitHub's
  comparison shows that branch 0 commits ahead of main; at `805766aa1783` the check
  passed in a full clone.

### Checks

- `tests/test_sci2_gui_link.py` and `tools/stage_distribution.py --verify-gui` (1,556
  checks) pass.
- **Admission**, with K-UI's own launch code (`test-wince-packaged-prepare`), real
  kernels, raw and 2048-byte DATA: Nightmare Creatures II's module on a disc of 89
  tracks (92 of 96 slots); 40 more modules of build `4273cae13c8c`; 20 of the 22
  accepted CD music modules. The two PAL modules of each set have no kernel at hand.
- `make test-shared-game-launch`, `make test-gui-launch-preparation`,
  `make test-game-vga` and `tests/test_games_retail.py` (414 cases) pass on the K-UI's
  source.
- On `c13970dd`: `tests/run_sci3.sh`, `tests/run_sci3_cdda.sh` (256 seeds) and
  `tests/run_sci3_ce.sh` (512 seeds), the native and the Windows CE form of the
  driver; `test-ce-cdda-vram`, the four CD music groups and
  `test-wince-runtime-families`.
- On the K-UI's source: `tests/run_sci3_demand.py`, and the 23 deliberate faults of the
  CD music form, `tests/run_sci3_cdda_faults.sh`, all caught. Faults 6 and 13 change a
  text that the Windows CE form has too, so `tests/sci3_cdda_faults.py` now names the
  CD music form's copy; from main's driver it makes the same 23 copies as before.

Not checked: any console. `tests/run_sci3_faults.sh`, SCI3's own 77 faults, stops
before its first run, on main too: `tests/sci3_faults.py` changes a text that the
driver has twice.

## Its package

`KUI-Nightmare-Creatures-II-CD-Music-24DEC2026-2035-CST-bfebfd03014a.zip` (SHA-256
`3c935f8aea16a219192dde35fa5458403cd9221f565ea732603aa3f4f4f17e02`), in the project
files; not sent when this was written. It holds the K-UI pair, Nightmare Creatures
II's module (`ce-cdda-5908b5d30c5f.kui`, build `4273cae13c8c`) and, in `IF-NEEDED/`,
K-UI `9697e21d4a05`, the last one known to have run on the console.

The new K-UI looks for the reader files of the six games and of Yamazaki, so the
package has them too, unchanged.
