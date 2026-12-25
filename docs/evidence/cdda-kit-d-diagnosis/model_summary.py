#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Summarize one model run: breakpoints, the lease calls and the allocator's
log (addresses and values only).

Usage: python3 -I model_summary.py RUN.out RUN.err
"""
import json
import sys


def main():
    out = json.loads(open(sys.argv[1]).read())
    for h in out.get('hits', []):
        print('break %s at step %d: r4 %s r5 %s pr %s' % (h['at'], h['steps'], h['r4'], h['r5'], h['pr']))
    for line in open(sys.argv[2]):
        d = json.loads(line)
        if 'lease_calls' in d:
            print('lease calls at step %d: placeholder -> %s, lease -> %s, release' % (d['at_step'], *d['lease_calls'][:2]))
        elif 'hit' in d:
            print('hit %s at step %d: r0 %s' % (d['hit'], d['steps'], d['r0']))
        elif 'alloc_log' in d:
            for e in d['alloc_log']:
                if e['kind'] == 'allocate':
                    print('allocate %s from %s -> %s (step %d)' % (e['r4'], e['caller'], e['r0'], e['step']))
                else:
                    print('release %s from %s (step %d)' % (e['r4'], e['caller'], e['step']))
            print('end: %s at pc %s after %d steps; jumps taken %s' % (d['end'], d['pc'], d['steps'], d['jumps'][:1]))


if __name__ == '__main__':
    main()
