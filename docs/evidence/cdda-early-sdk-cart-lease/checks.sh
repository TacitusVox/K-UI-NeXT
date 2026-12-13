#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# CART lease, check 2 on the build tree: the static asserts, module_parts, stage sections and room, as in
# docs/evidence/cdda-early-sdk-cart-stop-page/checks.sh. Run after build.sh (both builds) in the clean
# worktree REPO; LOG is build.sh's output for "lease" (its compile line of native_readahead_aux.o, which
# holds the layout's asserts, is reused). Writes OUT/check2-*.txt and OUT/room.txt.
# usage: REPO=... checks.sh LOG OUT
R=${REPO:?clean worktree}; LOG=$(readlink -f ${1:?}); O=$(readlink -f ${2:?}); mkdir -p $O
ST=/home/user/K-UI-NeXT/docs/evidence/cdda-early-sdk-cart-disc-stop-2026-12-13
cd "$R" || exit 1; export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
OFF=build/cart-stop; NEW=build/cart-lease
head="worktree $(git rev-parse HEAD), changes: $(git status --porcelain --untracked-files=no | wc -l)"

# 2a: the asserts compile: the read-ahead aux object's own compile line, preprocessed.
{ echo "$head"
  line=$(grep -- '-c src/loader/native_readahead_aux.c -o build/cart-lease/ra/src/loader/native_readahead_aux.o' $LOG)
  echo "compile line has -DKUI_TOY_CART_LEASE=1: $(grep -c -- '-DKUI_TOY_CART_LEASE=1' <<<"$line"); -Werror: $(grep -c -- '-Werror' <<<"$line")"
  echo "the object: $(sha256sum < $NEW/ra/src/loader/native_readahead_aux.o | cut -c1-64)"
  pp=$(mktemp)
  eval "$(sed -e 's/ -c / -E /' -e "s# -o build/cart-lease/ra/src/loader/native_readahead_aux.o# -o $pp#" <<<"$line")" && echo "preprocess rc=0"
  echo "the CART lease's asserts as compiled (preprocessed text):"
  grep -E '"(The CART lease|36 raw sectors|Kept counters end before the ring|All admitted raw request bytes)' $pp | sed 's/^ */  /'
  rm -f $pp
  echo "outputs compiled or linked with -DKUI_TOY_CART_LEASE=1, by part:"
  grep -- '-DKUI_TOY_CART_LEASE=1' $LOG | grep -oE -- ' -o build/cart-lease/[^ ]+' | sed 's# -o build/cart-lease/##' |
    sed -E 's#^native/.*#worker: native/...#; s#^ra/.*#read-ahead aux: ra/...#; s#^resident/.*#low resident: resident/...#; s#^legacy/.*#legacy low resident: legacy/...#; s#^worker/.*#observe worker: worker/...#' | sort | uniq -c
  echo "the descriptor and toggle record in the module (lease and flags words):"
  python3 -I - $NEW/retail-toy-test-105.kui <<'PY'
import struct, sys
m = open(sys.argv[1], 'rb').read()
for tag in (b'KDR1DUAL', b'KUIVMT01'):
    at = m.find(tag)
    while at >= 0:
        print('  %s at 0x%x: %s' % (tag.decode(), at, ' '.join('%08x' % w for w in struct.unpack_from('<8I', m, at))))
        at = m.find(tag, at + 1)
PY
} > $O/check2-static-asserts.txt

# 2b: the study's module_parts.py, label swapped.
python3 -I $ST/module_parts.py $OFF $OFF/retail-toy-test-105.kui $NEW/retail-toy-test-105.kui 990176ee5645 be05b52800ec \
  > $O/check2-module-parts.txt

# 2c: stage.elf sections.
{ for b in $OFF $NEW; do echo "== $b"; sh-elf-readelf -SW $b/stage.elf | grep -E ' \.(text|rodata|data|bss) '
    grep -E '_native_worker_blob_begin|_native_worker_blob_end|_native_worker_reloc_begin|_native_worker_reloc_end' $b/stage.map | awk '{print "  "$1, $2}'; done
} > $O/check2-stage.txt

# 2d: room (the study's room.sh) on both builds.
{ echo "== the stop page (990176ee5645)"; bash $ST/room.sh $OFF .; echo; echo "== the CART lease (be05b52800ec)"; bash $ST/room.sh $NEW .
  echo; echo "the lease's worker link asserts (native-worker.map):"; grep -oE 'ASSERT .*' $NEW/native-worker.map
  echo; echo "native-worker.bin $(stat -c %s $OFF/native-worker.bin) -> $(stat -c %s $NEW/native-worker.bin)"
  echo "native-ra-aux.bin $(stat -c %s $OFF/native-ra-aux.bin) -> $(stat -c %s $NEW/native-ra-aux.bin)"
  echo "resident-sci.bin $(stat -c %s $OFF/resident-sci.bin) -> $(stat -c %s $NEW/resident-sci.bin)"
  echo "stage.bin $(stat -c %s $OFF/stage.bin) -> $(stat -c %s $NEW/stage.bin)"
} > $O/room.txt 2>&1
grep -h 'rc=\|has -D\|ASSERT' $O/check2-*.txt $O/room.txt | head -20
