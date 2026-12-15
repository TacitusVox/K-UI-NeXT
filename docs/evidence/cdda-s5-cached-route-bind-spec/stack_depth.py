#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""S5 spec (prototype): the emitted stack depth of the heap call's route searches. Loads the stage's GCC
callgraph reports (-fcallgraph-info=su), resolves the discovery's one indirect call to the stage's native_read
(the only callback it is given), and prints the closed depth of the discovery leaf and the finder, and of the
bind's chain through them (bind frame + 12-byte scope frame + leaf). usage: stack_depth.py REPO BUILD_DIR"""
import sys
from pathlib import Path
R = Path(sys.argv[1]); sys.path[:0] = [str(R / 'tools'), str(R / 'tests')]
from check_retail_stack import load
B = Path(sys.argv[2])
frames, calls = load(sorted((B / 'stage').rglob('*.ci')), qualified=True)
def find(short):
    m = [n for n in frames if n.rsplit(':', 1)[-1].split('.', 1)[0] == short]
    assert len(m) == 1, (short, m); return m[0]
read = find('native_read')
# The two assembly scopes have no emitted report: each is a 12-byte frame (R8, R9, PR) over its one leaf.
for scope, leaf in (('kui_native_heap_cached_route_discover', 'kui_native_heap_route_discover_leaf'),
                    ('kui_native_heap_cached_sdk_family', 'kui_native_sdk_sci_family_find')):
    try: frames[scope] = 12; calls[scope] = [(find(leaf), '')]
    except AssertionError: pass
def depth(node, path=()):
    assert node not in path, 'recursion ' + node
    best = (0, [])
    for callee, _ in calls.get(node, []):
        c = read if callee == '__indirect_call' else callee
        assert c in frames, (node, c)
        d = depth(c, (*path, node))
        if d[0] > best[0]: best = d
    return frames[node] + best[0], [node.rsplit(':', 1)[-1], *best[1]]
for short in ('kui_native_heap_route_discover_leaf', 'kui_native_sdk_sci_route_discover', 'kui_native_sdk_sci_family_find',
              'kui_native_heap_cached_route_discover', 'kui_native_heap_cached_sdk_family', 'native_sdk_sci_route_bind', 'native_sdk_sci_route_wait'):
    try: n = find(short)
    except AssertionError: print(short, 'not in this build'); continue
    d, p = depth(n); print('%-40s frame %5d closed depth %6d via %s' % (short, frames[n], d, ' > '.join(p[:6])))
