#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The track map over 80 tracks (docs/cdda-track-map-spec.md): the prototype's room. In TREE (a clean
# worktree with prototype.diff applied and .deps linked), builds the accepted standard CD music reader's
# recipe (the E1b line plus TOY_EXIT_J=1 TOY_R3_ROWS=1, label 78b9fec622e6) with the switch off, which
# must give 3d55f24f...4ec4, and the same recipe with TOY_MAP_WIDE=1 (label 0000000a1d00, a prototype,
# never delivered). Prints both builds' parts, room, capacity record, published word and stage end.
# The wide slot count is the prototype's KUI_NATIVE_MAP_WIDE_SLOTS (255; room-240.txt is the 240-slot run).
# usage: room.sh TREE
set -e
T=$(readlink -f "${1:?tree}")
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
E1B="TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1 TOY_LATE_ROUTE=1 TOY_DISC_CHECK_PASS=1 TOY_ZERO_TAIL_CACHED=1 TOY_ROUTE_BIND_CACHED=1 TOY_EARLY_P2_FORM3=1"
cd "$T"
rm -rf "${T:?}/build/std-off" "${T:?}/build/wide"
REPO=$T bash docs/evidence/cdda-stream-ports-round-1/build.sh build/std-off 78b9fec622e6 $E1B TOY_EXIT_J=1 TOY_R3_ROWS=1 -j4 > /dev/null 2>&1
REPO=$T bash docs/evidence/cdda-stream-ports-round-1/build.sh build/wide 0000000a1d00 $E1B TOY_EXIT_J=1 TOY_R3_ROWS=1 TOY_MAP_WIDE=1 -j4 > /dev/null 2>&1
echo "tree: commit $(git rev-parse --short=12 HEAD) with the prototype ($(git diff --stat | tail -1 | sed 's/^ *//'))"
for B in build/std-off build/wide; do
  echo "== $B: $(sha256sum < $B/retail-toy-test-105.kui | cut -c1-64), $(stat -c %s $B/retail-toy-test-105.kui) bytes"
  for f in native-worker.bin native-ra-aux.bin resident-sci.bin resident-legacy.bin worker.bin stage.bin; do
    printf '   %-20s %7d bytes  sha256 %s\n' $f $(stat -c %s $B/$f) $(sha256sum < $B/$f | cut -c1-16); done
  python3 -I - "$B" <<'PY'
import re, struct, subprocess, sys
b = sys.argv[1]
def syms(elf):
    out = subprocess.run(['sh-elf-nm', elf], capture_output=True, text=True, check=True).stdout
    return {p[2]: int(p[0], 16) for p in (l.split() for l in out.splitlines()) if len(p) == 3}
def secs(elf):
    out = subprocess.run(['sh-elf-readelf', '-SW', elf], capture_output=True, text=True, check=True).stdout
    found = {}
    for l in out.splitlines():
        m = re.match(r'\s*\[\s*\d+\]\s+(\S+)\s+\S+\s+([0-9a-f]+)\s+[0-9a-f]+\s+([0-9a-f]+)', l)
        if m: found[m.group(1)] = (int(m.group(2), 16), int(m.group(3), 16))
    return found
phys = lambda a: a & 0x1fffffff
s, x = syms(b + '/native-ra-aux.elf'), secs(b + '/native-ra-aux.elf')
fa, fl = x['.front']; span = 0x8c421000 - fa
print('   auxiliary front page: at %08X, %d bytes, %d used, %d free' % (fa, span, fl, span - fl))
print('   auxiliary main: code and constants end %08X, stack (%d bytes) begins %08X: %d bytes free' % (
    s['__native_ra_image_end'], s['__native_ra_stack_bytes'], s['__native_ra_stack_bottom'],
    phys(s['__native_ra_stack_bottom']) - phys(s['__native_ra_image_end'])))
w = syms(b + '/native-worker.elf')
print('   worker: span %d; variables end %08X, stack (%d bytes) begins %08X: %d bytes free' % (
    w['__kui_native_worker_span'], w['__vmu_native_worker_bss_end'],
    phys(w['__vmu_native_worker_stack_top']) - phys(w['__vmu_native_worker_stack_bottom']),
    w['__vmu_native_worker_stack_bottom'], phys(w['__vmu_native_worker_stack_bottom']) - phys(w['__vmu_native_worker_bss_end'])))
for r in ('resident-sci', 'resident-legacy'):
    z = syms('%s/%s.elf' % (b, r))
    print('   %s: image end %08X, bss end %08X' % (r, z['__retail_resident_binary_end'], z['__retail_resident_bss_end']))
st = open(b + '/stage.map').read()
print('   stage: live end %s' % re.search(r'(0x[0-9a-f]+)\s+__retail_stage_live_end', st).group(1))
m = open(b + '/retail-toy-test-105.kui', 'rb').read()
at = m.index(b'KUIXRL01'); assert m.find(b'KUIXRL01', at + 1) < 0
print('   published word %08X' % struct.unpack_from('<8I', m, at)[3])
p = m[64:]; rec = p[0x160:0x170]
print('   map capacity record: %s version %d slots %d' % (rec[:8].decode(), struct.unpack_from('<I', rec, 8)[0], struct.unpack_from('<I', rec, 12)[0]))
PY
done
python3 -I - <<'PY'
import subprocess
def dis(p):
    out = subprocess.run(['sh-elf-objdump', '-d', '--no-show-raw-insn', p], capture_output=True, text=True).stdout
    funcs = {}; cur = None
    for l in out.splitlines():
        if l.endswith('>:'): cur = l.split('<')[1][:-2]; funcs[cur] = []
        elif cur and '\t' in l: funcs[cur].append(l.split('\t', 1)[1])
    return funcs
print('== functions whose code differs (off -> wide); .LM labels are line-table stubs')
for e in ['native-worker.elf', 'native-ra-aux.elf', 'resident-sci.elf', 'resident-legacy.elf', 'worker.elf']:
    a = dis('build/std-off/' + e); b = dis('build/wide/' + e)
    diff = [f for f in a if f in b and a[f] != b[f] and not f.startswith('.LM')]
    print('   %-20s %4d functions, %3d differ: %s' % (e, len(a), len(diff), ', '.join(diff[:10]) + (' ...' if len(diff) > 10 else '')))
PY
