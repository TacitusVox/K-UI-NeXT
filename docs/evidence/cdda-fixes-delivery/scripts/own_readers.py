# SPDX-License-Identifier: GPL-3.0-only
"""Every disc that K-UI sends to a reader file of its own, through the launch check with that file, and 4 Wheel Thunder,
L.O.L. and Speed Devils Online with the everyday file. The reader comes from K-UI's own choice (reader_of's list); the
file's build, payload size and CRC-32 must be the ones K-UI allows on that path. A direct start gets the game's program, a
short start the shortened one. Three sizes of room for a whole program: any, 7,704,576 and 4,700,000 bytes.
usage: own_readers.py TREE READERS.tsv DISCS.tsv BIN SCRATCH OUT.jsonl ONLY-OLD(0|1)"""
import json, os, re, struct, subprocess, sys, zlib
from pathlib import Path
tree, readers, discs, binary, scratch, out, only_old = sys.argv[1:]
E = Path(os.environ.get('EVIDENCE') or Path(sys.argv[1]) / 'docs/evidence')  # where the packed files are: the merged tree's docs/evidence, for both trees
F = E / 'cdda-run-fix'
file_of = {'b1': E/'cdda-b1-build/retail-native-cdda-b1-9b45e89e94cc.kui', 'm': E/'cdda-nine-mb-build/retail-native-cdda-m-9279b5b7d51b.kui',
    'pd202': E/'cdda-cleopatra-build/retail-native-cdda-pd202-2109d2a0ef78.kui', 'r': E/'cdda-rogue-spear-build/retail-native-cdda-r-1a35e65b2b25.kui',
    'rows': E/'cdda-rows-build/retail-native-cdda-rows-4f931ddd3515.kui', 'sm': E/'cdda-sound-memory-build/retail-native-cdda-sm-1b8a1fb3dd39.kui',
    't': E/'cdda-shutokou-trial-build/retail-native-cdda-t-2d1c156bc592.kui', 'vr': E/'cdda-v-rally-build/retail-native-cdda-vr-597176e37754.kui',
    'w': E/'cdda-hidden-start-build/retail-native-cdda-w-f82e93563063.kui', 'y': E/'cdda-yamazaki-build/retail-native-cdda-y-091554d03891.kui',
    'd': E/'cdda-cl-batch1-port/retail-native-cdda-d-1926a68fb9b8.kui', 'everyday': F/'retail-native-cdda-1897440c59f4.kui',
    'exp': F/'retail-native-cdda-exp-8bcc660ce96e.kui', 'cart': F/'retail-native-cdda-cart-39128c094353.kui'}
for k in 'cfghijlsv': file_of[k] = next(F.glob(f'retail-native-cdda-{k}-*.kui'))
if only_old == '1': file_of['m'] = E/'cdda-all-tests-19dec/retail-native-cdda-m-914a28b493c2.kui'
route_of = {'b1': 'b1', 'r': 'b1', 'vr': 'b1', 'pd202': 'pd202', 'w': 'early', 'exp': 'exp', 'cart': 'cart'}
table = (Path(tree)/'src/apps/games_cdda_trials.inc').read_text()
pins = {k: {(b, int(n), int(c, 16))} for k, b, n, c in re.findall(r'trial_(\w+)=\{\s*"[^"]*","(\w+)",(\d+)u,0x(\w+)u\}', table)}
for m in re.finditer(r'trial_(\w+)=\{\s*"[^"]*","(\w+)",(\d+)u,0x(\w+)u\}', table): pins[m[1]].add((m[2], int(m[3]), int(m[4], 16)))
for k, b, n, c in re.findall(r'\{&trial_(\w+),\{"(\w+)",(\d+)u,0x(\w+)u\}\}', table): pins[k].add((b, int(n), int(c, 16)))
pins['exp'] = {(b, int(n), int(c, 16)) for b, n, c in re.findall(r'\{"(\w+)",(\d+)u,0x(\w+)u\}', table.split('cdda_exp_readers[]')[1].split('};')[0])}
path = {l.split('\t')[0]: l.rstrip('\n').split('\t')[2] for l in open(discs)}
done = []
for l in open(readers):
    i, head, reader, build, what = l.rstrip('\n').split('\t')
    k = reader.replace('-cdda-', '').replace('.kui', '')
    if k == 'everyday' and not what and '-L-O-L' not in i: continue
    p = Path(path[i])
    if what.startswith('direct start'):
        p = p.parent / what.split()[2].rstrip(',')
        if not p.is_file():
            print('no game program on hand for', i, file=sys.stderr); continue
    if what.startswith('short start'):
        n = int(what.split()[2].rstrip(',')); q = Path(scratch)/f'{i}.short'; q.write_bytes(p.read_bytes()[:n]); p = q
    f = file_of[k].read_bytes()
    size, crc, b = struct.unpack_from('<I', f, 32)[0], zlib.crc32(f[64:]), f[40:52].decode()
    assert size == crc, file_of[k]
    pin = 'the everyday or CART path has no pin' if k in ('everyday', 'cart') else 'right file' if (b, len(f) - 64, crc) in pins[k] else 'WRONG FILE'
    done.append((i, k, b, pin, str(p)))
with open(out, 'w') as o:
    for limit in ('0', '7704576', '4700000'):
        for i, k, b, pin, p in done:
            env = dict(os.environ, BOOT_LIMIT=limit, ROUTE=route_of.get(k, ''))
            r = subprocess.run([binary + ('/route' if limit == '0' else '/route-limit'), str(file_of[k])], input=f'{i}\t{p}\n', text=True, capture_output=True, env=env)
            assert r.returncode == 0, (i, k, r.returncode)
            o.write(json.dumps(dict(json.loads(r.stdout), reader=k, build=b, pin=pin, room=limit)) + '\n')
