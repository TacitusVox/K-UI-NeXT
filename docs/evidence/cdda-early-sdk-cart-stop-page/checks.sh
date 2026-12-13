#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# CART GD stop page (docs/cdda-early-sdk-cart-stop-page-spec.md section 5), checks 1 to 7 on the build tree.
# Run after build.sh (both builds) in the clean worktree REPO; LOG is build.sh's output for "stop" (its
# compile line of vmu_native_passive.o is reused for check 2). Writes OUT/check*.txt.
# usage: REPO=... checks.sh LOG OUT
R=${REPO:?clean worktree}; LOG=$(readlink -f ${1:?}); O=$(readlink -f ${2:?}); mkdir -p $O
EV=/home/user/K-UI-NeXT/docs/evidence; ST=$EV/cdda-early-sdk-cart-disc-stop-2026-12-13
cd "$R" || exit 1; export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
OFF=build/cart-off; NEW=build/cart-stop
head="worktree $(git rev-parse HEAD), changes: $(git status --porcelain --untracked-files=no | wc -l)"

# 1: the switch off reproduces 8f3c7caca525's delivered bytes.
{ echo "$head"; sha256sum $OFF/retail-toy-test-105.kui $EV/cdda-early-sdk-cart-round/retail-native-cdda-8f3c7caca525.kui
  a=$(sha256sum < $OFF/retail-toy-test-105.kui | cut -c1-64)
  [ "$a" = 8af846530b7cb2496d674fa854b35dedf55eb8f1732a9c8fc14fb2a88620c49d ] && echo "PASS: build/cart-off = 8af84653...c49d" || echo "FAIL"
} > $O/check1-baseline.txt

# 2: the _Static_asserts compile in build/cart-stop: the object's own compile line, preprocessed.
{ echo "$head"
  line=$(grep -- '-c src/loader/vmu_native_passive.c -o build/cart-stop/native/src/loader/vmu_native_passive.o' $LOG)
  echo "compile line has -DKUI_TOY_GD_STOP_PAGE=1: $(grep -c -- '-DKUI_TOY_GD_STOP_PAGE=1' <<<"$line")"
  echo "the object (compiled under -Werror): $(sha256sum < $NEW/native/src/loader/vmu_native_passive.o | cut -c1-64)"
  pp=$(mktemp)
  eval "$(sed -e 's/ -c / -E /' -e "s# -o build/cart-stop/native/src/loader/vmu_native_passive.o# -o $pp#" <<<"$line")" && echo "preprocess rc=0"
  n=$(grep -o '_Static_assert(__builtin_offsetof(kui_retail_async_region_type, [a-z_.]*) == 0x[0-9A-F]*' $pp | tee $O/check2-asserts.txt | wc -l)
  echo "region offset asserts in the preprocessed worker source: $n (spec 3.1 lists 33)"
  rm -f $pp
  echo "outputs compiled or linked with -DKUI_TOY_GD_STOP_PAGE=1, by part:"
  grep -- '-DKUI_TOY_GD_STOP_PAGE=1' $LOG | grep -oE -- ' -o build/cart-stop/[^ ]+' | sed 's# -o build/cart-stop/##' |
    sed -E 's#^native/.*#worker: native/...#; s#^ra/.*#read-ahead aux: ra/...#' | sort | uniq -c
} > $O/check2-static-asserts.txt

# 3: the study's module_parts.py, label swapped.
python3 -I $ST/module_parts.py $OFF $OFF/retail-toy-test-105.kui $NEW/retail-toy-test-105.kui 8f3c7caca525 990176ee5645 \
  > $O/check3-module-parts.txt

# 4: stage.elf sections; .rodata growth against the worker blob and its reloc table.
{ for b in $OFF $NEW; do echo "== $b"; sh-elf-readelf -SW $b/stage.elf | grep -E ' \.(text|rodata|bss) '
    grep -E '_native_worker_blob_begin|_native_worker_blob_end|_native_worker_reloc_begin|_native_worker_reloc_end' $b/stage.map | awk '{print "  "$1, $2}'; done
  python3 -I - $OFF $NEW <<'PY'
import re, subprocess, sys
def sec(b):
    out = subprocess.check_output(['sh-elf-readelf', '-SW', b + '/stage.elf'], text=True)
    d = {}
    for l in out.splitlines():
        p = l.replace('[ ', '[').split()
        if len(p) > 6 and p[1] in ('.text', '.rodata', '.bss'): d[p[1]] = int(p[5], 16)
    m = open(b + '/stage.map').read()
    s = lambda n: int(re.search(r'(0x[0-9a-f]+)\s+' + n + r'\b', m).group(1), 16)
    d['blob+reloc'] = s('_native_worker_reloc_end') - s('_native_worker_blob_begin')
    d['fill after'] = s('native_ra_aux_blob_start') - s('_native_worker_reloc_end')
    return d
a, b = sec(sys.argv[1]), sec(sys.argv[2])
for k in ('.text', '.rodata', '.bss', 'blob+reloc', 'fill after'):
    print('%-10s %8d -> %8d  (%+d)' % (k, a[k], b[k], b[k] - a[k]))
grow = lambda k: b[k] - a[k]
ok = a['.text'] == b['.text'] and a['.bss'] == b['.bss'] and \
    grow('.rodata') == grow('blob+reloc') + grow('fill after') and abs(grow('fill after')) < 32
print('%s: .text and .bss equal; .rodata growth %d = blob+reloc growth %d %+d of the 32-byte alignment fill before the aux blob' % (
    'PASS' if ok else 'FAIL', grow('.rodata'), grow('blob+reloc'), grow('fill after')))
PY
} > $O/check4-stage.txt

# 5: native-worker.elf symbol sizes that change (name and size only).
{ for b in $OFF $NEW; do sh-elf-nm --size-sort -S $b/native-worker.elf | awk '{print $4, $3, strtonum("0x"$2)}' | sort > $b.nm.txt; done
  echo "symbols whose size changes, appear or go (name type size):"
  diff $OFF.nm.txt $NEW.nm.txt | grep '^[<>]'
  echo "native-worker.bin $(stat -c %s $OFF/native-worker.bin) -> $(stat -c %s $NEW/native-worker.bin)"
  rm -f $OFF.nm.txt $NEW.nm.txt
} > $O/check5-worker-symbols.txt

# 6: room (the study's room.sh) on both builds; spec 4's stop rule: the worker grows by at most 1,536 bytes.
{ echo "== switch off (8f3c7caca525)"; bash $ST/room.sh $OFF .; echo; echo "== the page (990176ee5645)"; bash $ST/room.sh $NEW .
  w0=$(stat -c %s $OFF/native-worker.bin); w1=$(stat -c %s $NEW/native-worker.bin)
  echo; echo "the page's worker link asserts (native-worker.map):"; grep -oE 'ASSERT .*' $NEW/native-worker.map
  echo; echo "native-worker.bin growth: $((w1-w0)) bytes ($([ $((w1-w0)) -le 1536 ] && echo 'within the 1,536-byte stop rule' || echo 'OVER the 1,536-byte stop rule'))"
} > $O/room.txt 2>&1

# 7: the host test and the line budget (one retail_display_values = 2 lines, one line = 1, a word row of n = n/5).
{ echo "$head"; make test-toy-gd-stop-which 2>&1; echo rc=$?
  python3 -I - src/loader/vmu_native_passive.c <<'PY'
import re, sys
src = open(sys.argv[1]).read()
body = src[src.index('static bool toy_gd_stop_rows('):]
body = body[:body.index('\n}\n')]
page1, page2 = body.split('        return true;\n    }\n', 1)
page1 = page1[page1.index('if(!page) {'):]
def lines(text):
    n = 2 * len(re.findall(r'retail_display_values\(', text)) + len(re.findall(r'retail_display_line\(', text))
    n += sum(int(c) // 5 for c in re.findall(r'toy_gd_word_rows\([^,]+,(\d+)u\)', text))
    return n
common = page2[:page2.index('if(!(frame')]
in_ram, not_in_ram = page2[page2.index('if(!(frame'):].split('} else ', 1)
print('page 2: %d lines with the game frame in RAM, %d with FRAME NOT IN RAM' % (
    lines(common) + lines(in_ram), lines(common) + lines(not_in_ram)))
print('loop lines (FAULT CODE 2, HEAP RESTARTS 1, PAGE n OF 2 1): 4; page budget 16')
ok = lines(page1) == 12 and lines(common) + lines(in_ram) == 12 and lines(common) + lines(not_in_ram) <= 12
print('%s: 12 and 12' % ('PASS' if ok else 'FAIL'))
PY
} > $O/check7-host-test.txt 2>&1
grep -h 'PASS\|FAIL\|rc=' $O/check*.txt $O/room.txt
