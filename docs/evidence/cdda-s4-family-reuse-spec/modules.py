# SPDX-License-Identifier: GPL-3.0-only
# S4 spec (docs/cdda-s4-family-reuse-spec.md 4): which module files kept in this repository's evidence carry the
# stage's waiting-route screen line ("SDK SCI ROUTE WAITS / LEVEL 0", printed only by native_sdk_sci_route_wait) and
# the structural route's ready line ("SDK SCI ROUTE READY / LEVEL 1"). Reads our own module files only; prints one
# line per distinct file that has the waiting line, then the counts. usage: python3 -I modules.py <repo>
import sys, os, hashlib
root = sys.argv[1]
WAIT, READY = b'SDK SCI ROUTE WAITS / LEVEL 0', b'SDK SCI ROUTE READY / LEVEL 1'
seen = {}; ready = set(); n = 0
for d, _, fs in os.walk(os.path.join(root, 'docs', 'evidence')):
    for f in fs:
        if not f.endswith('.kui'): continue
        p = os.path.join(d, f); b = open(p, 'rb').read(); n += 1
        h = hashlib.sha256(b).hexdigest()
        if READY in b: ready.add(h)
        if WAIT in b: seen.setdefault(h, []).append(os.path.relpath(p, root))
print('module files read: %d' % n)
for h, ps in sorted(seen.items(), key=lambda kv: kv[1][0]):
    print('%s waiting line: %s' % (h[:16], '; '.join(sorted(ps))))
print('distinct files with the waiting line: %d; with the ready line: %d' % (len(seen), len(ready)))
