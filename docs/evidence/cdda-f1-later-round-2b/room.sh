#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 2b, check 9 (docs/cdda-f1-later-round-2b-spec.md 3.12 and 5): room, from the builds.
#   The reader: BASE_READER (A1's recipe at label 75805fbde542, A1's bytes) and NEW_READER (the round's recipe at
#   its label) build folders, part by part, against 3.12's stop rules over A1's reader (section 0's amendment,
#   item 6: stage.bin at most 370,024 bytes, worker at most 53,184; auxiliary, front page, low reader and low hook
#   unchanged).
#   K-UI: BASE_KUI (the merge's own K-UI, built from 92923eef by tools/build_distribution_gui.sh --candidate) and
#   NEW_KUI (the delivered K-UI): each a folder with runtime.kui and build/kui-runtime.elf. The stop rule: code at
#   most 2 KiB over the merge's; the crossed layout kept (.init at 8C220000, three LOAD segments in order, code
#   below 8C220000: no second step); payload under 4 MiB, memory under 8 MiB.
# usage: room.sh BASE_READER NEW_READER BASE_KUI NEW_KUI
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
python3 -I - "$@" <<'PY'
import subprocess, sys, os, json
br, nr, bk, nk = (os.path.realpath(x) for x in sys.argv[1:5])
def run(*a): return subprocess.run(a, capture_output=True, text=True).stdout
def sec(elf):
    s = {}
    for x in run('sh-elf-readelf', '-SW', elf).splitlines():
        p = x.replace('[ ', '[').split()
        if len(p) > 6 and p[0].startswith('[') and p[1].startswith('.'): s[p[1]] = (int(p[3], 16), int(p[5], 16))
    return s
def size_A(elf, name):
    for x in run('sh-elf-size', '-A', elf).splitlines():
        p = x.split()
        if p[:1] == [name]: return int(p[1])
def reader(b):
    s = sec(b + '/stage.elf')
    return dict(stage=os.path.getsize(b + '/stage.bin'), end=s['.bss'][0] + s['.bss'][1],
                text=s['.text'][1], rodata=s['.rodata'][1], bss=s['.bss'][1],
                worker=os.path.getsize(b + '/native-worker.bin'), aux=os.path.getsize(b + '/native-ra-aux.bin'),
                front=size_A(b + '/native-ra-aux.elf', '.front'), sci=os.path.getsize(b + '/resident-sci.bin'),
                hook=size_A(b + '/observe_boot_asm.o', '.text.vmu_observe_boot'))
a, n = reader(br), reader(nr)
ok = True
print('== the reader')
for name, r in (('base (A1, 75805fbde542)', a), ('new', n)):
    print('%s: stage.bin %d (.text %d, .rodata %d, .bss %d), stage end %X (%d below 8CF00000); worker %d; auxiliary %d, front page %d of 4096; resident-sci %d; low hook %d' % (
        name, r['stage'], r['text'], r['rodata'], r['bss'], r['end'], 0x8cf00000 - r['end'], r['worker'], r['aux'], r['front'], r['sci'], r['hook']))
def rule(text, good):
    global ok; ok &= good; print('  %s %s' % ('PASS' if good else 'STOP', text))
rule('stage.bin +%d (at most 370,024 bytes: %d)' % (n['stage'] - a['stage'], n['stage']), n['stage'] <= 370024 and n['stage'] - a['stage'] <= 2048)
rule('stage end %X -> %X (+%d)' % (a['end'], n['end'], n['end'] - a['end']), n['end'] < 0x8cf00000)
rule('worker +%d (at most 53,184: %d)' % (n['worker'] - a['worker'], n['worker']), n['worker'] <= 53184)
for k in ('aux', 'front', 'sci', 'hook'): rule('%s unchanged (%d)' % (k, n[k]), n[k] == a[k])
def kui(t):
    elf = t + '/build/kui-runtime.elf'; s = sec(elf)
    out = run('sh-elf-readelf', '-lW', elf)
    l = [x.split() for x in out.splitlines() if x.split()[:1] == ['LOAD']]
    m = [' '.join(x.split()[1:]) for x in out.split('Section to Segment mapping:')[1].splitlines() if x.strip()[:2].isdigit()]
    loads = ['%s filesz %s memsz %s [%s]' % (x[2][2:].upper(), x[4][2:].upper(), x[5][2:].upper(), m[i]) for i, x in enumerate(l)]
    r = json.loads(run('python3', '/home/user/K-UI-NeXT/tools/runtime_package.py', 'verify', t + '/runtime.kui'))
    return dict(text=s['.text'][1], end=s['.text'][0] + s['.text'][1], init=s['.init'][0], loads=loads, maps=m[:3],
                size=os.path.getsize(t + '/runtime.kui'), payload=r['payload_bytes'], memory=r['memory_bytes'],
                crc=r['crc32'], build=r['build'], ro=sum(int(x[4], 16) for x in l[1:]))
print('== K-UI')
K = {}
for name, t in (('the merge 92923eef', bk), ('new', nk)):
    k = K[name] = kui(t)
    print('%s, build %s: runtime.kui %d bytes; .text 8C010000 to %X (%d bytes), %d below 8C220000; .init at %X' % (
        name, k['build'], k['size'], k['end'], k['text'], 0x8c220000 - k['end'], k['init']))
    for x in k['loads']: print('  LOAD ' + x)
    print('  payload %d (%d below 4 MiB), memory %d (%d below 8 MiB), CRC32 %s' % (
        k['payload'], 4194304 - k['payload'], k['memory'], 8388608 - k['memory'], k['crc']))
b, k = K['the merge 92923eef'], K['new']
rule('code +%d over the merge (at most 2 KiB); +%d over 24e67e824a4c (2,154,432)' % (k['text'] - b['text'], k['text'] - 2154432), k['text'] - b['text'] <= 2048)
rule('read-only and data (LOAD file sizes after .text) +%d; runtime.kui +%d' % (k['ro'] - b['ro'], k['size'] - b['size']), True)
rule('the crossed layout kept: .init at %X, code ends %X below it, segments [%s] as the merge\'s; no second step' % (
    k['init'], k['end'], '] ['.join(k['maps'])), k['init'] == 0x8c220000 and k['end'] <= 0x8c220000 and k['maps'] == b['maps'])
rule('payload under 4 MiB and memory under 8 MiB', k['payload'] < 4194304 and k['memory'] < 8388608)
print('room: %s' % ('within every stop rule' if ok else 'A STOP RULE FIRES'))
sys.exit(0 if ok else 1)
PY
