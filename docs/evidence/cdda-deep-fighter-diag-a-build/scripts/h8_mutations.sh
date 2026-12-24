#!/bin/bash
# H8 (docs/cdda-deep-fighter-diag-a-spec.md 7): two named mutations, each must fail its check.
#  (a) the STEP row points at diag.last_error: in the replay tree RT (= the tool's replay tree, H4),
#      build the switch-on standalone with the label, then run the linked page check (H5) on it;
#  (b) failure() records 0x30 without result: in the clean commit-1 worktree WT, run the harness
#      target (H6). Each file is restored after its run.
# usage: h8_mutations.sh RT WT CHECK_TOOL OUTDIR
RT=$(readlink -f "$1"); WT=$(readlink -f "$2"); TOOL=$(readlink -f "$3"); O=$(mkdir -p "$4" && readlink -f "$4")
source $WT/.deps/kos/environ.sh >/dev/null 2>&1
mutate() { python3 - "$1" "$2" "$3" <<'PY'
import sys
p, old, new = sys.argv[1:]; s = open(p).read()
assert s.count(old) == 1, (p, old); open(p, "w").write(s.replace(old, new))
PY
}
# (a)
cd $RT; F=src/loader/retail_resident.c; cp $F $O/a-saved.c
mutate $F '"STEP",&service.diag.rejected,1u' '"STEP",&service.diag.last_error,1u'
diff $O/a-saved.c $F
rm -rf "${RT:?}/build/mut-a"
make -j4 -f Makefile.native-standalone-general BUILD=build/mut-a BUILD_ID=a23c0014c59d STANDALONE_DISC_HEADER=1 STANDALONE_STOP_STEP=1 build/mut-a/resident-sci.elf > $O/a-make.log 2>&1 || echo "(a) build FAILED"
python3 $TOOL build/mut-a/resident-sci.elf --tree $RT > $O/a-check.txt 2>&1; rc=$?
[ $rc != 0 ] && echo "(a) page check FAILED as required (exit $rc): $(grep -E 'Error|FAIL|assert|refused' $O/a-check.txt | tail -1 | cut -c1-200)" || echo "(a) page check PASSED (mutation not caught)"
cp $O/a-saved.c $F; rm -rf "${RT:?}/build/mut-a"
# (b)
cd $WT; F=src/loader/retail_async.c
mutate $F 'stop_step(KUI_STOP_STEP_FAILURE | result);' 'stop_step(KUI_STOP_STEP_FAILURE);'
git diff -- $F
rm -rf "${WT:?}/build/mut-b"
make -B -f Makefile.native-standalone-general BUILD=build/mut-b STANDALONE_DISC_HEADER=1 STANDALONE_STOP_STEP=1 standalone-stop-step-test > $O/b-harness.log 2>&1; rc=$?
[ $rc != 0 ] && echo "(b) harness FAILED as required (exit $rc): $(grep -E 'FAIL|failed|Assertion|expected' $O/b-harness.log | head -2 | cut -c1-200 | tr '\n' ' ')" || echo "(b) harness PASSED (mutation not caught)"
git checkout -- $F; rm -rf "${WT:?}/build/mut-b"
echo "changes after: WT $(git -C $WT status --porcelain --untracked-files=no | wc -l)"
