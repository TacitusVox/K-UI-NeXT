#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Room of the trial builds. usage: python3 trial_builds.py NM STANDARD_BUILD LONG_BUILD FIT_BUILD > trial-builds.txt"""
import hashlib, os, subprocess, sys
nm = sys.argv[1]
KEPT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'cdda-run-fix', 'retail-native-cdda-1897440c59f4.kui')
def sy(p):
    o = subprocess.run([nm, p], capture_output=True, text=True, check=True).stdout
    return {l.split()[-1]: int(l.split()[0], 16) for l in o.splitlines() if len(l.split()) == 3}
print('Trial builds for measuring only, never delivered: the standard recipe (../cdda-run-fix/recipes/standard) and the switches named.')
print('All carry the label 1897440c59f4, so that only the switches differ.')
for name, d in zip(('the standard recipe', 'with TOY_LONG_MAP=1', 'with TOY_LONG_MAP=1 TOY_YAMAZAKI_FIT=1 (fit-row.patch)'), sys.argv[2:5]):
    k = open(d + '/retail-toy-test-105.kui', 'rb').read()
    w, s, a = (sy(d + '/' + f) for f in ('native-worker.elf', 'stage.elf', 'native-ra-aux.elf'))
    e, b, t = w['__vmu_native_worker_end'], w['__vmu_native_worker_bss_end'], w['__vmu_native_worker_stack_bottom']
    print('\n== %s\nfile %d bytes%s' % (name, len(k), '; the delivered 1897440c59f4, byte for byte' if k == open(KEPT, 'rb').read() else ''))
    print('worker: span %X, stack %d bytes, free below the stack %d bytes' % (e - 0xAC100000, e - t, t - b))
    print('auxiliary stack %d bytes; stage live end %08X' % (a['__native_ra_stack_top'] - a['__native_ra_stack_bottom'], s['__retail_stage_live_end']))
    for f in ('native-worker.bin', 'native-ra-aux.bin', 'resident-sci.bin', 'worker.bin', 'resident-legacy.bin'):
        print('  %-20s %s' % (f, hashlib.sha256(open(d + '/' + f, 'rb').read()).hexdigest()[:16]))
    print('  VGA check in the build: ' + ('PASS' if os.path.exists(d + '/native-vga-checked') else 'not run'))
