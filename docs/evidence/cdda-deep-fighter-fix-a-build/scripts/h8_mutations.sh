#!/bin/bash
# H8 (docs/cdda-deep-fighter-fix-a-spec.md 7): two named mutations of fix A's hook, each built
# (switch on, resident only) in the scratch tree WT at commit 1 and run through commit 1's linked
# test (tests/test_native_disc_header.py hook). Each must fail. The .S is restored after each.
#   M1 the copy's source +4: ADD #4,R1 after the guard, before the copy;
#   M2 the guard's branch removed: the BF .Ldisc_header_done line deleted.
# usage: h8_mutations.sh WT OUTDIR
WT=$(readlink -f "$1"); O=$(mkdir -p "$2" && readlink -f "$2"); cd "$WT" || exit 1
source .deps/kos/environ.sh >/dev/null 2>&1
S=src/loader/retail_resident.S
echo "tree $(git rev-parse HEAD) changes $(git status --porcelain --untracked-files=no | wc -l)"
run() { name=$1; shift
  python3 - "$S" "$@" <<'PY'
import sys
p, kind = sys.argv[1], sys.argv[2]; s = open(p).read()
if kind == "M1":
    old = "    mov.l .Ldisc_current_header,r2\n"; new = "    add #4,r1\n" + old
else:
    old = "    bf .Ldisc_header_done\n"; new = ""
assert s.count(old) == 1; open(p, "w").write(s.replace(old, new))
PY
  git diff --stat -- $S | tail -1
  rm -rf build/mut-$name
  make -j4 -f Makefile.native-standalone-general STANDALONE_DISC_HEADER=1 BUILD=build/mut-$name build/mut-$name/resident-sci.elf > $O/$name-make.log 2>&1 || echo "$name build FAILED"
  python3 tests/test_native_disc_header.py hook build/mut-$name/resident-sci.elf > $O/$name-test.txt 2>&1
  rc=$?; [ $rc != 0 ] && echo "$name: test FAILED as required (exit $rc): $(grep -E 'Error|FAIL' $O/$name-test.txt | tail -1)" || echo "$name: test PASSED (mutation not caught)"
  git checkout -- $S; }
run M1 M1
run M2 M2
echo "changes after: $(git status --porcelain --untracked-files=no | wc -l)"
