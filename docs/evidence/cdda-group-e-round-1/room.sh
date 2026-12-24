#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# CD music group E round 1, check 8 (docs/cdda-group-e-round-1-spec.md 0, 3.8 and 5): room. For the base K-UI
# (check 1's build) and the new K-UI, each built by kui_build.sh in its worktree: the three objects this round
# changes (sums of .text*, .rodata* and .data* sections) and the linked K-UI's .text end, LOAD segments with their
# sections, code room below the second segment, payload and memory against their 4 MiB and 8 MiB limits; then the
# growth against the stop rule (code +1 KiB, read-only +512 bytes) and whether the second segment moved.
# usage: room.sh BASE_TREE BASE.kui NEW_TREE NEW.kui
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
H=$(cd "$(dirname "$0")" && pwd); R=$(git -C "$H" rev-parse --show-toplevel)
python3 -I - "$@" <<'PY'
import subprocess, sys, re
trees = (('base', sys.argv[1], sys.argv[2]), ('new', sys.argv[3], sys.argv[4]))
objs = ('src/core/vmu_native_layout.o', 'src/core/vmu_native_heap.o', 'src/apps/games_retail.o')
def obj(path):
    out = subprocess.run(['sh-elf-size', '-A', path], capture_output=True, text=True, check=True).stdout
    t = r = d = 0
    for l in out.splitlines():
        p = l.split()
        if len(p) >= 2 and p[1].isdigit():
            if p[0].startswith('.text'): t += int(p[1])
            elif p[0].startswith('.rodata'): r += int(p[1])
            elif p[0].startswith('.data'): d += int(p[1])
    return t, r, d
def elf(path):
    sec = subprocess.run(['sh-elf-readelf', '-SW', path], capture_output=True, text=True, check=True).stdout
    text = None
    for l in sec.splitlines():
        p = l.replace('[ ', '[').split()
        if len(p) > 6 and p[1] == '.text': text = (int(p[3], 16), int(p[5], 16))
    seg = subprocess.run(['sh-elf-readelf', '-lW', path], capture_output=True, text=True, check=True).stdout
    loads = [l.split() for l in seg.splitlines() if l.strip().startswith('LOAD')]
    m = seg.split('Section to Segment mapping:')[1].splitlines()
    maps = [l.split()[1:] for l in m if re.match(r'\s+\d\d\s', l)]
    return text, loads, maps
res = {}
for name, tree, kui in trees:
    o = {x: obj('%s/build/dc/%s' % (tree, x)) for x in objs}
    text, loads, maps = elf('%s/build/kui-runtime.elf' % tree)
    pk = subprocess.run(['python3', 'tools/runtime_package.py', 'verify', kui], capture_output=True, text=True,
                        cwd=sys.argv[3]).stdout.strip()
    res[name] = (o, text, loads, maps)
    print('== %s K-UI (%s)' % (name, kui.split('/')[-2] + '/' + kui.split('/')[-1]))
    for x in objs: print('   %-28s code %7d read-only %6d data %5d' % (x.split('/')[-1], o[x][0], o[x][1], o[x][2]))
    print('   .text %08X to %08X (%d bytes)' % (text[0], text[0] + text[1], text[1]))
    for i, l in enumerate(loads):
        print('   LOAD %s filesz %d memsz %d [%s]' % (l[2][2:].upper(), int(l[4], 16), int(l[5], 16),
              ' '.join(maps[i]) if i < len(maps) else ''))
    second = int(loads[1][2], 16)
    print('   code room below %08X: %d bytes' % (second, second - text[0] - text[1]))
    print('   ' + pk.replace('\n', '; '))
ob, tb, lb, mb = res['base']; on, tn, ln, mn = res['new']
dc = sum(on[x][0] - ob[x][0] for x in objs); dr = sum(on[x][1] - ob[x][1] for x in objs)
dd = sum(on[x][2] - ob[x][2] for x in objs)
print('growth of the three objects: code %+d, read-only %+d, data %+d; .text %+d' % (dc, dr, dd, tn[1] - tb[1]))
print('stop rule (code +1024, read-only +512): %s' % ('within' if dc <= 1024 and dr <= 512 else 'STOP'))
print('second segment: base %s, new %s; %s' % (lb[1][2], ln[1][2], 'no crossing' if lb[1][2] == ln[1][2] else 'CROSSED'))
print('LOAD segments keep their sections and order:', len(lb) == len(ln) and mb[:len(lb)] == mn[:len(ln)])
PY
