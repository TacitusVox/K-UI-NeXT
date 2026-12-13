#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Early SDK round 1, check 8's witness part: tests/test_games_native_witness.py's PINS, each computed with the
test's own pinned() in each tree named, against the test's stored digests; and the layout step's text against its
value at 87157b67. usage: python3 -I witness_pins.py TREE..."""
import importlib.util, pathlib, sys
LAYOUT_87157B67 = '23f5ba568654f9134d994ad0055e0a84d5c405b53165af4d02971e82f28f9b7d'
for tree in sys.argv[1:]:
    root = pathlib.Path(tree).resolve()
    spec = importlib.util.spec_from_file_location('witness', root / 'tests/test_games_native_witness.py')
    w = importlib.util.module_from_spec(spec); spec.loader.exec_module(w)
    w.ROOT = root
    print('%s:' % tree)
    for name, path, begin, end, digest in w.PINS:
        got = w.pinned(path, begin, end)
        extra = ' (its value at 87157b67: %s)' % (got == LAYOUT_87157B67) if name == 'the layout step' else ''
        print('  %-36s %s holds %s%s' % (name, got, got == digest, extra))
