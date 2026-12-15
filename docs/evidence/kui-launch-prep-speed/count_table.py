#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Before/after instruction counts (host, x86-64 -O2, callgrind inclusive Ir) for the spec's six CD music and six
Virtual VMU rows: the spec's recorded before counts (docs/evidence/kui-launch-prep-speed-spec/outputs/before-*.jsonl)
against this round's after counts (kspeed_count_after.sh on the delivered tree). The scan-heavy functions, their sum,
the scan index's own open (and build), and each row's answer, which must be the same.
usage: count_table.py BEFORE.jsonl AFTER.jsonl ROUTE"""
import json, sys
def load(p): return {json.loads(l)['id']: json.loads(l) for l in open(p)}
b, a, route = load(sys.argv[1]), load(sys.argv[2]), sys.argv[3]
F = ['kui_vmu_native_resolution_cache_build_heap', 'kui_vmu_native_program_extent', 'kui_vmu_native_heap_start_row_extent',
     'kui_vmu_native_program_zero_tail']
M = lambda v: '%.1f' % (v / 1e6)
print('route %s; counts in millions of instructions (M); build_heap is discovery, extent the program extent' % route)
print('%-44s %-10s %9s %9s %9s %9s %9s %9s %7s' % ('program', 'result', 'heap b', 'heap a', 'extent b', 'extent a',
      'scan b', 'scan a', 'index'))
for i in a:
    x, y = b.get(i), a[i]
    if x is None: print(i, 'no before row'); continue
    same = all(x.get(k) == y.get(k) for k in ('result', 'builds', 'lines'))
    sb, sa = sum(x[f] for f in F), sum(y[f] for f in F)
    print('%-44s %-10s %9s %9s %9s %9s %9s %9s %7s%s' % (i[:44], y['result'], M(x[F[0]]), M(y[F[0]]),
          M(x[F[1]]), M(y[F[1]]), M(sb), M(sa), M(y.get('kui_native_scan_open', 0)), '' if same else '  ANSWER DIFFERS'))
