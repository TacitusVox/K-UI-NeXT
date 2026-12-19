# Looney Tunes round A: the build (evidence)

Sections 2 to 4 of
[docs/cdda-looney-tunes-round-a-spec.md](../../../cdda-looney-tunes-round-a-spec.md),
built on 19 December 2026 (CST) on design M's K-UI source. The build's
amendments are in that spec's section 11. Host checks only: nothing has
run on a console, and nothing here is packaged. The delivered K-UI also
carries the Viva stack spec
([its build evidence](../../cdda-viva-stack-spec-2026-12-19/build-checks/README.md)).

## Commits

| Commit | What |
|---|---|
| `24cd9e0d` | Commit 1: the direct-start row for Looney Tunes Space Race (EU) |
| `8666bc40` | Commit 2: layout rule D13 under `KUI_NATIVE_HOOK_ENTRY_ROOT` (`GUI_HOOK_ENTRY_ROOT ?= 1`) |
| `bef95161` | Commit 3: exit widening E2 under `KUI_NATIVE_CRT_ZERO_BSS` (`GUI_CRT_ZERO_BSS ?= 1`) |
| `e85f07a2` | Commit 4: the reader-inputs pin (`2c5e7090…2ed5`) |
| `190f0b61` | Test only: the witness test counts the two new cache builds (amendment 7) |

## Files

| File | What |
|---|---|
| `build_readers.sh` | Check 2: rebuilds the 13 readers (amendment 3) in a clean worktree, each by its own recipe. With `VPRIME` it also builds the Viva stack's V′. |
| `kui_variants.sh` | Checks 7 and 8: the K-UI built as `on`, `off`, `hook`, `crt` and `base` (`7ad39aa8`) in one worktree with one build ID, keeping each make log, package and object set |
| `objcmp.py` | Check 7: two object sets compared without debug sections (amendment 2) |
| `routes.sh` | Checks 4, 5, 8 and 9: the production route with each variant's make log and the packaged readers |
| `outputs/reader-builds-c3.txt` | Check 2 at commit 3: all 13 equal their delivered SHA-256 (`../../cdda-sg2-round-1/outputs/reader-builds-c4.txt`) |
| `outputs/reader-inputs.txt` | The fingerprint at the base, commit 3, commit 4 and the witness commit |
| `outputs/pp-compare.txt` | Check 3: `../pp_compare.sh` between `7ad39aa8` and commit 3, with the `off` make log and the standard reader's build log at commit 3. All 14 objects "same". |
| `outputs/kui-objects.txt` | Checks 7 and 8: objects and `runtime.kui` of the five variants, build ID `e85f07a23422` |
| `outputs/routes.txt` | Checks 4, 5, 8 and 9: the 426 in every state, the standard reader and M at both limits, and the nine kits, each identical to its reference |
| `outputs/tests.txt` | Check 6 at commit 4, and `make test-shared-game-launch` again after `190f0b61` |
| `outputs/check-gui-lines.txt` | Check 1 at commit 4 |
| `outputs/identities.txt`, `outputs/sci2-gui-link.txt` | This round's K-UI at commit 4 (intermediate) |

## Results [host-checked]

1. **K-UI lines.** PASS. One warning: the docs-only commit `26ae715e`
   (design M's independent read) is on `claude/hopeful-franklin-iw92h9`
   and not in this branch.
2. **Readers.** At commit 3 the standard, Expendable, CART, C, D, F, G,
   H, I, J, L, V and M readers each equal their delivered bytes. Then
   commit 4.
3. **Switches off.** Every changed file preprocesses to the base's text
   in every K-UI object and in every standard-reader compile.
4. **The 426 and the kits.** With the standard reader and no limit, the
   rows are byte-identical to
   `../../cdda-combined-19dec/outputs/sdk/std-426.jsonl` in each of the
   four states. The standard reader and M at 7,704,576 and 4,730,880
   bytes equal design M's own runs. Kits C, D, F, G, H, I, J, L and V
   equal the combined round's.
5. **Looney Tunes.** With both switches on: launcher READY `fab8c5b1…`,
   `FMV.BIN` READY `3c9f1ba7…`, `SPACERACE.BIN` READY
   `9ab18b18b0cb7c445ba95507fc8c891d445e128268ae23710e03fb241dd034a7`
   with "exit rule family 19", "layout rule D13" and "allocator syMalloc
   2.01", no stored key, no repeat hit. The four files (on, hook, crt,
   off) are byte-identical to step 0's `../outputs/lt-both.jsonl`,
   `lt-d13.jsonl`, `lt-e2.jsonl` and `lt-base.jsonl`, so they are not
   stored again.
6. **Tests.** `test-native-direct-start`, `test-games-native-cache` and
   its two new builds, `test-native-exit-rules` (with the `hook` and
   `zerobss` states) and the witness test pass. `test-shared-game-launch`
   failed at commit 4 in the witness test, which counts the users of the
   cache fixture. After the test-only commit `190f0b61` it passes.
   `--verify-gui` was run on the delivered K-UI (the Viva stack build's
   `outputs/verify-gui.txt`).
7. **Withdraw by 0.** With both switches 0, only `native_direct_start.o`
   differs from the base (commit 1's row).
8. **Each switch alone.** `hook` changes `games_retail.o` and
   `vmu_native_layout.o`; `crt` changes `games_retail.o` and
   `vmu_native_exit.o`. In each, and with both off, `SPACERACE.BIN` stays
   UNSUPPORTED and the 426 are unchanged.
9. **The real admission path.** The runs of checks 4 and 5 use the
   packaged reader bytes (amendment 5). The standard reader takes
   `SPACERACE.BIN`'s record.

## Rerun

1. `VPRIME= bash build_readers.sh WT LOGDIR` in a clean worktree of
   commit 3.
2. `SCRATCH=DIR ID=e85f07a23422 BRANCH=ltv-build bash kui_variants.sh WT
   on off hook crt base`. Then `python3 -I objcmp.py DIR/objs/off
   DIR/objs/base`, and the same for the other pairs.
3. `bash ../pp_compare.sh BASE_TREE TREE DIR/kui-off/make.log
   STD_BUILD_LOG`.
4. `B=DIR WT=TREE COMB=… MBUILD=… B2_CORPUS=… LT=… bash routes.sh`.

Game files are read in place. Only ids and hashes are stored here.
Neither the make logs nor the built files are stored.

## Not measured

- Any console run.
- The direct start, D13 and E2 on hardware. The stage's replay of
  `SPACERACE.BIN`'s record, the movie program's hand-over and the music
  track numbers are not run on the host.
