#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The sound-memory read, checks 9 and 7's second part (docs/cdda-sound-memory-read-spec.md 4.6, 4.7, 7), from the
# builds in TREE: build/snd-off (round 2b's recipe without TOY_GD_SOUND_READ at label 9d30e9155a1e: 9d30e9155a1e's
# bytes, check 1) and build/snd-new (the new reader at its label). Round 2b's and S5's room.sh, with 4.6's rules:
#   the low resident: its image (__retail_resident_binary_end) at or below 8C007E00, .bss end at or below the hook
#     stack's bottom 8C007E80, the stack 8C007E80..8C007FE0 unchanged; which of T1..T3 the build took;
#   the worker: at most +640 bytes; its .bss end below its stack's bottom;
#   the stage: its own code (stage.bin less the worker blob and its relocation table, both carried in the stage) at
#     most +384 bytes; the end moves from 8CED8588;
#   unchanged byte for byte (4.6, 4.7, check 7): native-ra-aux.bin, the front page, the low hook
#     (.text.vmu_observe_boot), resident-legacy.bin.
# usage: room.sh TREE OLD_LABEL NEW_LABEL
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
cd "${1:?}" || exit 1
python3 -I - build/snd-off build/snd-new ${2:?} ${3:?} <<'PY'
import os, subprocess, sys, tempfile
a_dir, n_dir, la, ln = sys.argv[1:5]
def run(*a): return subprocess.run(a, capture_output=True, text=True, check=True).stdout
def sec(elf):
    s = {}
    for x in run('sh-elf-readelf', '-SW', elf).splitlines():
        p = x.replace('[ ', '[').split()
        if len(p) > 6 and p[0].startswith('[') and p[1].startswith('.'): s[p[1]] = (int(p[3], 16), int(p[5], 16))
    return s
def nm(elf):
    return {p[2]: int(p[0], 16) for p in (x.split() for x in run('sh-elf-nm', elf).splitlines()) if len(p) == 3}
def size_A(elf, name):
    for x in run('sh-elf-size', '-A', elf).splitlines():
        p = x.split()
        if p[:1] == [name]: return int(p[1])
def blob(path, sect):
    with tempfile.TemporaryDirectory() as t:
        run('sh-elf-objcopy', '-O', 'binary', '-j', sect, path, t + '/x'); return open(t + '/x', 'rb').read()
def reader(b):
    s = sec(b + '/stage.elf'); r = nm(b + '/resident-sci.elf'); w = nm(b + '/native-worker.elf')
    return dict(file=os.path.getsize(b + '/retail-toy-test-105.kui'), stage=os.path.getsize(b + '/stage.bin'),
                end=s['.bss'][0] + s['.bss'][1], worker=os.path.getsize(b + '/native-worker.bin'),
                wreloc=os.path.getsize(b + '/native-worker.reloc'), sci=os.path.getsize(b + '/resident-sci.bin'),
                image=r['__retail_resident_binary_end'], rbss=r['__retail_resident_bss_end'],
                sbot=r['__retail_hook_stack_bottom'], stop=r['__retail_hook_stack'],
                wbss=w['__vmu_native_worker_bss_end'], wstack=w['__vmu_native_worker_stack_bottom'],
                aux=open(b + '/native-ra-aux.bin', 'rb').read(), front=blob(b + '/native-ra-aux.elf', '.front'),
                hook=blob(b + '/observe_boot_asm.o', '.text.vmu_observe_boot'),
                legacy=open(b + '/resident-legacy.bin', 'rb').read())
a, n = reader(a_dir), reader(n_dir)
ok = True
def rule(text, good):
    global ok; ok &= good; print('  %s %s' % ('PASS' if good else 'STOP', text))
for name, r in (('base (%s, build/snd-off)' % la, a), ('new (%s, build/snd-new)' % ln, n)):
    print('%s: file %d; stage.bin %d, stage end %X (%d below 8CF00000); worker %d (.bss end %X, stack bottom %X, gap %d), '
          'relocation table %d; resident-sci %d (image end %X, .bss end %X, hook stack %X..%X)' % (
          name, r['file'], r['stage'], r['end'], 0x8cf00000 - r['end'], r['worker'], r['wbss'], r['wstack'],
          r['wstack'] - r['wbss'], r['wreloc'], r['sci'], r['image'], r['rbss'], r['sbot'], r['stop']))
print('== the low resident')
rule('image end %X, at or below 8C007E00 (%d bytes free)' % (n['image'], 0x8c007e00 - n['image']), n['image'] <= 0x8c007e00)
rule('.bss end %X at or below the hook stack bottom %X' % (n['rbss'], n['sbot']), n['rbss'] <= n['sbot'])
rule('hook stack %X..%X unchanged' % (n['sbot'], n['stop']), (n['sbot'], n['stop']) == (a['sbot'], a['stop']) == (0x8c007e80, 0x8c007fe0))
print('== the worker')
rule('worker +%d (stop above +640)' % (n['worker'] - a['worker']), n['worker'] - a['worker'] <= 640)
rule('worker .bss end %X below its stack bottom %X (gap %d)' % (n['wbss'], n['wstack'], n['wstack'] - n['wbss']), n['wbss'] <= n['wstack'])
print('== the stage')
own_a = a['stage'] - a['worker'] - a['wreloc']; own_n = n['stage'] - n['worker'] - n['wreloc']
print('  stage.bin +%d = worker blob +%d, its relocation table +%d, the stage\'s own +%d' % (
      n['stage'] - a['stage'], n['worker'] - a['worker'], n['wreloc'] - a['wreloc'], own_n - own_a))
rule("stage's own +%d (stop above +384)" % (own_n - own_a), own_n - own_a <= 384)
rule('stage end %X -> %X (+%d), below 8CF00000' % (a['end'], n['end'], n['end'] - a['end']), n['end'] < 0x8cf00000)
print('== unchanged byte for byte')
for k, t in (('aux', 'native-ra-aux.bin'), ('front', 'the front page (.front)'), ('hook', 'the low hook (.text.vmu_observe_boot)')):
    rule('%s: %d bytes, %s' % (t, len(n[k]), 'byte-identical' if a[k] == n[k] else 'DIFFERS'), a[k] == n[k])
# resident-legacy.bin carries the 12-character build label (S5's room.sh compares it the same way)
x, y = a['legacy'], n['legacy']; d = [i for i in range(min(len(x), len(y))) if x[i] != y[i]]
same = len(x) == len(y) and x.replace(la.encode(), b'L' * 12) == y.replace(ln.encode(), b'L' * 12)
rule('resident-legacy.bin: %d bytes, %s (%d bytes differ, at file offsets %s..%s: the label %s -> %s)' % (
     len(y), 'equal with the build label replaced' if same else 'DIFFERS', len(d), d[0] if d else '-', d[-1] if d else '-',
     x[d[0]:d[-1] + 1].decode('latin-1') if d else '', y[d[0]:d[-1] + 1].decode('latin-1') if d else ''), same)
print('room: %s' % ('PASS' if ok else 'STOP'))
PY
echo "== which trade steps the build took (4.6): each counter's increment and the switch line above it"
for c in exec_calls requests calls; do
  l=$(grep -n "DIAG_OBSERVE(++s->diag\.$c\b" src/core/retail_gd.c | cut -d: -f1)
  u=$(sed -n "$((l-5)),$((l-1))p" src/core/retail_gd.c | grep -c '^#if KUI_NATIVE_GD_SOUND_READ')
  echo "  ++s->diag.$c (line $l): $([ "$u" = 1 ] && echo 'dropped under the switch' || echo 'kept')"
done
