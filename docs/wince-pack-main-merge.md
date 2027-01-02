<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Windows CE and pack discs together on Main

1 January 2027. Host builds and host tests only: nothing here was run on a console, and nothing went to Main. Roadmap item 11's preparation, on branch `claude/project-thread-1og1n7`, from Main `ca2ea46b`.

**The lines merge, and no shipped file changed.** Every shipped reader that today's sources can rebuild comes out as the same file. One thing is different on purpose: the newer CD256 readers, which are not shipped, get one more reset of the serial port (step 5).

## What is in it

| Step | Commit | Contents |
|---|---|---|
| 1 | `8459b787` | `claude/project-thread-cm51px` (`d3e82366`): pack step A, and with it the Windows CE line `claude/project-thread-eulyl2` (`cff5c30d`) |
| 2 | `4e56ba5a` | `claude/project-thread-h67inw` (`361cfa0a`): Surfer's two readers, records only |
| 3 | `13d24ffd` | `claude/project-thread-dknm36` (`d1ca6d83`): the accepted readers' rebuild, records only |
| 4 | `2d67331f` | `codex/wince-reader-handoff` up to `40ba6fe7`: the Quartz reader and the CD music reader with the 256 KiB pool (CD256). Off in every shipped recipe |
| 5 | `77e9162f` | From `c1637d4a`, only its general part: one more reset of the serial port when the hand-back to the game fails, and its row on the error page. CD256 only |
| 6 | `80e72e27` | The names `SLOW OK` and `SLOW ERR` on the error page, limited to CD256 |
| 7 | `4e3d5484` | The CD256 stop detail of step 5 moved out of the other readers' text |
| 8 | `9e0c3be8`, `cf89c2e6`, `049276d0` | Four tests know the newer sources |
| 9 | `2fef4614` | One Quartz file asks for the console the way the project's rule wants. Same bytes |

Two files conflicted, both in step 1:

- `src/experimental/sci3/sci3.c`: the two fixes for the read that never ends are one condition now, `#if CE_FORM || KUI_LATE_REREAD_FIX`.
- `config/distribution.json`: Main's file, with the standard CD music reader `39945c20773a` kept, and `reader_inputs_sha256` computed again.

## What was left out

| Left out | Why |
|---|---|
| Surfer 2, 3 and 4 (`ee14c6de`, `ab548f9f`, `1100bb6e`) and the movie player edit in `c1637d4a` | Experiments with Surfer's own player. Surfer passed on the console with the game's own player |
| `094f567e`, the handoff's record: 157 files, 36 MB of kits and archives | Not needed to build the everyday readers. **Its branch must stay:** Spirit of Speed's `f8aeff3c3a14`, Surfer 3 and the accepted Surfer reader `abb301276619` rebuild only from it |
| The new slow setting (window 2, adapt 3) in the other Windows CE readers | Waits for the KISS and Resident Evil 2 movie freezes |
| The larger launch settings store, `claude/project-thread-iomhn8` | Has its own pull request, 47. It merges here without a conflict |

So the accepted Surfer reader has no recipe here. Its everyday form, CD256 with the new slow setting, is not built.

## The readers, byte for byte

Complete files, each built with the shipped file's build ID and version text.

| Readers | Source | Same as shipped |
|---|---|---|
| CD music for regular games | `9e0c3be8` | **35 of 35** |
| Windows CE | `9e0c3be8` | **24 of 24** |
| Standard without VMU, `9209cc9e1e42` | driver of `9e0c3be8` in the reader's recorded source | **1 of 1** |
| Stand-alone New, `8ba142e721b5` | `9e0c3be8` | **1 of 1** |
| Accepted pack reader `9e2427c951f6`, not shipped | `9e0c3be8` | **1 of 1** |
| Quartz `27923cdf4ae7`, not shipped | `cf89c2e6` | **1 of 1** |
| CD256 `cf9c7e21b842`, not shipped; four of its games worked on the console | `2d67331f`, step 4 | **6 of 6** |
| The same | `cf89c2e6` | 0 of 6: steps 5 and 6 change them, as intended |

Step 5's reset is already in Spirit of Speed's reader `f8aeff3c3a14` and in the accepted Surfer reader `abb301276619`. 4x4 Evolution, Taxi 2 and Sno-Cross worked on a reader without it, so a CD256 reader built from the end of this branch is new to them.

The remaining shipped readers come from older, pinned sources, so this merge cannot change them, and today's sources do not give their bytes. For those, today's recipes were built from Main and from `cf89c2e6` with one build ID, and all linked code compared: Standard with VMU, Background A2 and A1, physical disc with and without VMU, ZSO, LZO, the Toy Commander and MDK2 pilots, Smash Pack's four roles, both loader probes, and the stand-alone forms. **26 of 26 recipes give the same bytes.**

Lists: [CD music](evidence/wince-pack-main-merge/cdda.txt), [Windows CE](evidence/wince-pack-main-merge/wince.txt), [recipes](evidence/wince-pack-main-merge/recipes.txt). Both also hold for `8459b787`, the first merge, which pack step B builds on: 35 of 35, 24 of 24, the stand-alone New reader and the pack reader.

After `9e0c3be8` only tests, records and the Quartz file of step 9 change.

## Tests

- `make test-images` on `9e0c3be8`: passed.
- `tests/run_sci3_ce.sh`, the Windows CE driver's own checks: passed with the present slow setting (16 and 2) and with the new one (2 and 3).
- `tools/check_gui_lines.py`: passed. Two records of `claude/project-thread-f3qmr9` are missing, the unfinished run reader's draft.
- `make test` on `cf89c2e6`: everything passed but two checks of code rules in `tests/test_asm_audit.py` (1,887 tests in its Python part, 142 skipped). Both are older than this merge and come with the newer Windows CE code.
- After the two fixes: that test passes, and so do 22 of the 23 test files that name the changed build files. The other, `test_native_b1_arena_route.py`, needs arguments and was not run. The whole suite was not run again.

| Failed after the merge | Why | Now |
|---|---|---|
| `test-ce-gd-completion-lifecycle`, `test-ce-virtual-vram-copy` | Compare today's sources with an older state. Failed on both source lines too, pass on Main | They know the newer changes (`9e0c3be8`) |
| `test-toy-test-switches` | The same | Its record of the shared readers' text was made again, only after the byte checks above (`cf89c2e6`) |
| `test_asm_audit.py`, assembly with many operands | `sci_stream_fast.h`, the faster block check | A reviewed exception: it has its own check on every build and ran on the console (`049276d0`) |
| `test_asm_audit.py`, asking for the console by hand | `qvu_apply.c`, the Quartz readers | Asks through `kui/target.h` (`2fef4614`). All eight newer readers keep their bytes, and the 24 shipped ones were built again: 24 of 24 |

## What blocks a pull request

1. **A console run of one K-UI built from this branch.** The accepted runs were on separate K-UIs. This branch's K-UI compiles and passes its link check, as a trial; it was not packaged.
2. **The order of the roadmap.** Item 11 comes after the movie freezes (KISS, Resident Evil 2) and the choice of the everyday Windows CE reader.
3. **The 49 newer CD music modules** (`227448f3f7fa`) are in neither this branch's distribution nor Main's. They have to be built again with the chosen reader.
4. **Pack step B** is being built on `8459b787`. It and pull request 47 should go in first or together, so that one K-UI carries them all.

If only the source is wanted in Main, with no new reader shipped, points 2 to 4 do not stand in its way: no shipped reader changes.

## Again

KallistiOS `fcfa7d869471`, GCC 15.2.0, binutils 2.45.1, Newlib 4.6.0, from `tools/setup_kos.sh` (`gnu_mirror=ftp.gnu.org`, because the default mirror is blocked here).

```sh
source .deps/kos/environ.sh; export PATH=$PWD/.deps/sh-elf/bin:$PATH
E=docs/evidence/wince-pack-main-merge
python3 $E/cdda_readers.py $PWD 9e0c3be8 /tmp/cdda
python3 -B docs/evidence/wince-accepted-rebuild/rebuild.py /tmp/wince shipped 9e0c3be8
python3 tools/build_standalone_runs.py /tmp/alone --revision 9e0c3be8
python3 $E/compare_recipes.py $PWD ca2ea46b 9e0c3be8 /tmp/recipes
make -f Makefile.native-foreground-wave BUILD_ID=9e2427c951f6
```

`tools/build_sci4_physical.py --revision 9e0c3be8` writes that revision as the build ID. For the shipped bytes, `build` in its `qualify()` was set to `9209cc9e1e42` in a copy.
