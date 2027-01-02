#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Quake III Arena (US) on a PC: K-UI's whole launch check with the built reader, first and second launch, and then the
reader's own start checks on the record that check makes.
usage: launch_checks.py FILES READER.kui WORK OUT   (from the repository root, KOS's environ.sh sourced)
  FILES: the disc's files, read in place: 1ST_READ.BIN and QUAKE3/Q3_USA.BIN. WORK: a new scratch folder. OUT: results.
Prints and stores answers, sizes, addresses and digests, never program bytes.

1. ../cdda-a1-direct-start/route_paths.sh (K-UI's launcher code with its own switches and the real reader file), with the
   route of the fixed-place readers on, as ../cdda-b1-build/routes.sh sets it, for the game program; and with it off.
2. K-UI's code writes the record alone; ../cdda-f1-later-round-1-spec/stage_check.c, compiled with the switches the q3
   recipe gives the reader's start-up part, takes it at the game's own stack at the borrowed call, 8CFFFFD4."""
import hashlib
import json
import os
import subprocess
import sys
from pathlib import Path
ROOT, HERE = Path.cwd(), Path(__file__).resolve().parent
EV = HERE.parent
sys.path.insert(0, 'tests')
import test_native_b1_arena_route as route  # noqa: E402
files, reader, work, out = (Path(x).resolve() for x in sys.argv[1:5])
work.mkdir(parents=True)
out.mkdir(parents=True, exist_ok=True)
game = files / 'QUAKE3/Q3_USA.BIN'
b1 = route.b1
objects = ['build/dc/src/apps/games_retail.o', *(f'build/dc/src/core/{c}.o' for c in route.CORE)]
gui = subprocess.run(['make', '-n', '-B', '-f', 'Makefile.dc', 'BUILD_ID=000000000000', *objects], cwd=ROOT,
                     capture_output=True, text=True)
assert gui.returncode == 0, gui.stderr[-1000:]
log = work / 'kui.log'
log.write_text(gui.stdout)
paths = work / 'paths.tsv'
paths.write_text(f'Q3-GAME\t{game}\n')
text = (EV / 'cdda-a1-direct-start/route_paths.sh').read_text()
source = 'SRC="$SRC src/core/'
assert text.count(source) == 1
text = text.replace(source, 'SRC="$SRC src/core/vmu_native_discovery_pd202.c src/core/')
make = 'python3 -I "$H/make_real_route.py" "$K/kspeed_route.c" "${KUI_MASK:?}" "$W/route.c"\n'
assert text.count(make) == 1
on = ("python3 -I - \"$W/route.c\" <<'P'\nimport sys\ns=open(sys.argv[1]).read();old='    vmu_route=getenv(\"VMU\")'\n"
      "assert s.count(old)==1\nopen(sys.argv[1],'w').write(s.replace(old,'    native_cache_b1_route=true;\\n'+old))\nP\n")
answers = []
for name, script in (('with the route', text.replace(make, make + on)), ('without it', text)):
    (work / 'route.sh').write_text(script)
    result = work / 'route.jsonl'
    run = subprocess.run(['bash', str(work / 'route.sh'), str(ROOT), str(log), str(reader), str(result), str(paths)],
                         env={**os.environ, 'REPO_TREE': str(ROOT), 'KUI_MASK': '0x37ff'}, capture_output=True, text=True)
    assert run.returncode == 0, run.stdout[-2000:] + run.stderr[-2000:]
    answers += [dict(route=name, **json.loads(line)) for line in result.read_text().splitlines()]
(out / 'launch-check.jsonl').write_text(''.join(json.dumps(a) + '\n' for a in answers))
for a in answers:
    print(a['route'], a['id'], 'first', a['first']['result'], 'second', a['repeat']['result'], a['first']['lines'],
          'stored files', a['card_files'])
kui = route.compile_route(work, 'kui', route.switches(gui, 'gui'), ['-DB1_BUILD=1'])
recipe = (HERE / 'recipes/q3').read_text().split()
found = route.switches(b1.make(*recipe), 'stage')
record = work / 'record'
lines = [subprocess.run([str(kui), 'build', str(game), str(record)], check=True, capture_output=True, text=True).stdout]
print(lines[0], end='')
data = record.read_bytes()
first = next(a for a in answers if a['route'] == 'with the route')['first']['record']
lines.append(f'the same record as the launch check made: {hashlib.sha256(data).hexdigest() == first}\n')
print(lines[-1], end='')
record.write_bytes(data + data[992:])       # the record carries its own pin; stage_check.c takes it after the record
flags = found['vmu_native_resolution_cache']
binary = work / 'stage_check'
names = [c for c in route.CORE if c != 'native_scan_index'] + ['vmu_native_stage_placement']
parts = []
for c in dict.fromkeys(names):
    parts.append(str(work / f'{c}.stage.o'))
    subprocess.run(['cc', '-std=c11', '-O1', '-w', '-fno-pie', *found.get(c, flags), '-Iinclude', '-c', f'src/core/{c}.c', '-o',
                    parts[-1]], check=True)
# A fixed place has no allocator of the game's (native_arena): the start-up part then skips its release entry and asks
# the arena's own placement rule (src/loader/vmu_native_passive_stage.inc:259, vmu_native_heap_probe_stage.c:351).
check = (EV / 'cdda-f1-later-round-1-spec/stage_check.c').read_text()
for old, new in (('tf(release_head())', '"null"'),
                 ('kui_vmu_native_stage_bottom_allocation_safe(&out.heap,(uint32_t)n,',
                  'out.heap.family==KUI_VMU_NATIVE_HEAP_ARENA && kui_vmu_native_stage_arena_safe((uint32_t)n,')):
    assert check.count(old) == 1
    check = check.replace(old, new)
(work / 'stage_check.c').write_text(check)
subprocess.run(['cc', '-std=c11', '-O1', '-w', '-fno-pie', '-no-pie', *flags, '-Iinclude', '-I.',
                str(work / 'stage_check.c'), *parts, '-o', str(binary)], check=True)
for end in ('8CED8B68', '8CEE0000'):        # the built start-up part's own end, and a later one
    lines.append(subprocess.run([str(binary), str(game), str(record), '8CFFFFD4', end], capture_output=True, text=True).stdout)
    assert lines[-1], 'stage_check.c gave no answer'
    print(lines[-1], end='')
(out / 'stage-check.txt').write_text(''.join(lines))
