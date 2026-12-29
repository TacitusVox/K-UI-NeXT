#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The room in the trial builds of the new reader M, and what changed in each part of the file.
usage: python3 -I -B room.py NM KEPT_STANDARD.kui NAME=BUILD_DIR ... > trial-builds.txt"""
import hashlib, os, struct, subprocess, sys
nm, kept = sys.argv[1], open(sys.argv[2], 'rb').read()
def sy(p):
    o = subprocess.run([nm, p], capture_output=True, text=True, check=True).stdout
    return {l.split()[-1]: int(l.split()[0], 16) for l in o.splitlines() if len(l.split()) == 3}
print('Trial builds, for measuring only: none was delivered, and none is kept.')
print('Tree: main line 8f2bfe5d with trial.patch. Recipe: ../cdda-run-fix/recipes/standard and the switches named.')
print('All carry the label 1897440c59f4, so that only the switches differ.')
for a in sys.argv[3:]:
    name, d = a.split('=', 1)
    name = name.replace(':', '=')
    k = open(d + '/retail-toy-test-105.kui', 'rb').read()
    w, s, x = (sy(d + '/' + f) for f in ('native-worker.elf', 'stage.elf', 'native-ra-aux.elf'))
    e, b, t = w['__vmu_native_worker_end'], w['__vmu_native_worker_bss_end'], w['__vmu_native_worker_stack_bottom']
    same = k == kept
    print('\n== %s\nfile %d bytes%s' % (name, len(k), '; the accepted 1897440c59f4, byte for byte' if same else ''))
    m, x2 = k.index(b'KUINMP01'), k.find(b'KUIXRL02')
    print('told to K-UI: %d map slots, extension bits %X' % (struct.unpack_from('<I', k, m + 12)[0],
                                                             struct.unpack_from('<I', k, x2 + 12)[0] if x2 >= 0 else 0))
    print('worker: span %X, stack %d bytes, free below the stack %d bytes' % (e - 0xAC100000, e - t, t - b))
    print('auxiliary stack %d bytes; stage live end %08X, %d bytes below 8CF00000'
          % (x['__native_ra_stack_top'] - x['__native_ra_stack_bottom'], s['__retail_stage_live_end'], 0x8CF00000 - s['__retail_stage_live_end']))
    for f in ('native-worker.bin', 'native-ra-aux.bin', 'resident-sci.bin', 'worker.bin', 'resident-legacy.bin'):
        print('  %-20s %s' % (f, hashlib.sha256(open(d + '/' + f, 'rb').read()).hexdigest()[:16]))
    print('  VGA check in the build: ' + ('PASS' if os.path.exists(d + '/native-vga-checked') else 'not run'))
