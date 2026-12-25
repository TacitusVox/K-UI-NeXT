#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 2b, section 0's amendment, items 6 and 7: room (spec 3.12) measured from the new base, and
# K-UI's crossing of 8C21E000.
#   The reader: A1's reader rebuilt in BASE_TREE (build/a1-new, A1's build.sh new 75805fbde542): its parts and the
#   limits 3.12's stop rules give over it. The reader's side is not prototyped here (as in the study).
#   K-UI: 24e67e824a4c's recorded figures (round 3's check9-room.txt) beside two builds made here by
#   tools/build_distribution_gui.sh --candidate: BASE_TREE (A1's source with remote Main merged) and PROTO_TREE
#   (BASE_TREE with the study's make_proto_kui.py; its reader-inputs digest updated in the scratch tree only).
# usage: room.sh BASE_TREE PROTO_TREE
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
B=$(readlink -f ${1:?}); P=$(readlink -f ${2:?}); b=$B/build/a1-new
echo "== the reader: A1's 75805fbde542 rebuilt in the base tree ($(sha256sum < $b/retail-toy-test-105.kui | cut -c1-64))"
echo "stage.bin $(stat -c %s $b/stage.bin)"
sh-elf-readelf -SW $b/stage.elf | python3 -I -c "
import sys
for l in sys.stdin:
    p=l.replace('[ ','[').split()
    if len(p)>6 and p[1] in ('.text','.rodata','.bss'):
        print('  %-8s %8d at %s'%(p[1],int(p[5],16),p[3].upper()))
        if p[1]=='.bss': end=int(p[3],16)+int(p[5],16)
print('  stage end %X; room below 8CF00000 %d'%(end,0x8cf00000-end))
print('  stop rule +2 KiB: stage.bin at most %d bytes; the end then near %X (%d below 8CF00000)'%(0,end+2048,0x8cf00000-end-2048))" | sed "s/at most 0 bytes/at most $(( $(stat -c %s $b/stage.bin) + 2048 )) bytes/"
w=$(stat -c %s $b/native-worker.bin)
echo "native-worker.bin $w; stop rule +192: at most $((w+192))"
echo "native-ra-aux.bin $(stat -c %s $b/native-ra-aux.bin); front page (native-ra-aux.elf .front, of 4096) $(sh-elf-size -A $b/native-ra-aux.elf | awk '$1==".front" {print $2}'); resident-sci.bin $(stat -c %s $b/resident-sci.bin); low hook .text.vmu_observe_boot $(sh-elf-size -A $b/observe_boot_asm.o | awk '$1==".text.vmu_observe_boot" {print $2}'): stop rule any change"
echo "== K-UI"
echo "24e67e824a4c (recorded, round 3's check9-room.txt): runtime.kui 3897980 bytes; .text 8C010000 to 8C21DFC0 (2154432 bytes), 64 below 8C21E000; .init at 8C21E000; LOAD 8C010000 filesz 3B6004 [.text .init .fini .rodata .eh_frame], 8C3C6084 filesz 19B8 memsz 42BF40; payload 3897916, memory 8265668, CRC32 ae031f93"
python3 -I - $B $P <<'PY'
import subprocess, sys, os, json
def sec(elf):
    out = subprocess.run(['sh-elf-readelf', '-SW', elf], capture_output=True, text=True).stdout; s = {}
    for x in out.splitlines():
        p = x.replace('[ ', '[').split()
        if len(p) > 6 and p[0].startswith('[') and p[1].startswith('.'): s[p[1]] = (int(p[3], 16), int(p[5], 16), p[2])
    return s
def loads(elf):
    out = subprocess.run(['sh-elf-readelf', '-lW', elf], capture_output=True, text=True).stdout
    l = [x.split() for x in out.splitlines() if x.split()[:1] == ['LOAD']]
    m = [' '.join(x.split()[1:]) for x in out.split('Section to Segment mapping:')[1].splitlines() if x.strip()[:2].isdigit()]
    return ['%s filesz %s memsz %s [%s]' % (x[2][2:].upper(), x[4][2:].upper(), x[5][2:].upper(), m[i]) for i, x in enumerate(l)]
def pkg(t):
    r = json.loads(subprocess.run(['python3', '/home/user/K-UI-NeXT/tools/runtime_package.py', 'verify', t + '/runtime.kui'], capture_output=True, text=True).stdout)
    return r, os.path.getsize(t + '/runtime.kui')
rows = {}
for name, t in (('base (A1 + Main)', sys.argv[1]), ('prototype', sys.argv[2])):
    s = sec(t + '/build/kui-runtime.elf'); r, size = pkg(t)
    te = s['.text'][0] + s['.text'][1]
    ro = sum(int(x.split()[2], 16) for x in loads(t + '/build/kui-runtime.elf')[1:])  # the LOAD file sizes after .text's
    rows[name] = dict(text=s['.text'][1], end=te, init=s['.init'][0], ro=ro, size=size, payload=r['payload_bytes'], memory=r['memory_bytes'])
    print('%s, build %s: runtime.kui %d bytes; .text 8C010000 to %X (%d bytes); .init at %X; %s below 8C220000' % (
        name, r['build'], size, te, s['.text'][1], s['.init'][0], 0x8c220000 - te))
    for x in loads(t + '/build/kui-runtime.elf'): print('  LOAD ' + x)
    print('  payload %d (%d below 4 MiB), memory %d (%d below 8 MiB), CRC32 %s' % (r['payload_bytes'], 4194304 - r['payload_bytes'], r['memory_bytes'], 8388608 - r['memory_bytes'], r['crc32']))
a, p = rows['base (A1 + Main)'], rows['prototype']
r3 = dict(text=2154432, end=0x8c21dfc0, size=3897980, ro=0x3b6004 - (0x8c21e000 - 0x8c010000) + 0x19b8)
print('Main merge over 24e67e824a4c: code +%d; read-only and data (LOAD file sizes after .text) +%d; runtime.kui +%d (= 8192 + %d)' % (
    a['text'] - r3['text'], a['ro'] - r3['ro'], a['size'] - r3['size'], a['size'] - r3['size'] - 8192))
print('the round (prototype) over the merged base: code +%d (stop 2 KiB: %s); read-only and data (LOAD file sizes after .text) +%d; runtime.kui +%d' % (
    p['text'] - a['text'], 'within' if p['text'] - a['text'] <= 2048 else 'OVER', p['ro'] - a['ro'], p['size'] - a['size']))
print('the round and Main over 24e67e824a4c: code +%d (%s 2 KiB)' % (p['text'] - r3['text'], 'within' if p['text'] - r3['text'] <= 2048 else 'OVER'))
print('crossing: 24e67e824a4c ends %X (below 8C21E000); the merged base ends %X (%s); the prototype ends %X, %d below 8C220000 (%s)' % (
    r3['end'], a['end'], 'crossed, .init at %X' % a['init'] if a['end'] > 0x8c21e000 else 'not crossed',
    p['end'], 0x8c220000 - p['end'], 'no second step' if p['end'] <= 0x8c220000 and p['init'] == 0x8c220000 else 'A SECOND STEP (stop)'))
PY
