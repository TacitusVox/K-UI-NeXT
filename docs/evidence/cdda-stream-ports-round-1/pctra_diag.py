#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""tests/test_stage_tv60.py's 'stage main does not read PDTRA' (round 3's
recorded false failure, docs/evidence/cdda-bd-round/tv60-check.txt): for
each PCTRA (FF80002C) load in _kui_retail_stage_main, the two instructions
after it, whether the test's pool() filter drops one as a literal word, and
which decoded pc-relative 'load' makes it do so.
usage: pctra_diag.py BUILD_DIR [LABEL]   (run from the repository root)"""
import subprocess, sys
sys.path.insert(0, 'tests')
from test_stage_hook_putback import functions, pool, literal
build = sys.argv[1]
label = sys.argv[2] if len(sys.argv) > 2 else build
dis = subprocess.run(['sh-elf-objdump', '-d', build + '/stage.elf'], check=True, capture_output=True, text=True).stdout
body = functions(dis)['_kui_retail_stage_main']
words = pool(body)
for n, (at, op, args, comment) in enumerate(body):
    if comment and literal(comment)[0] == 0xFF80002C:
        for at2, op2, args2, _ in body[n:n + 3]:
            who = [f'{a:08x} {o} {x}' for a, o, x, _ in body
                   if o in ('mov.l', 'mov.w') and (x.startswith(f'{at2:08x} <') or (o == 'mov.l' and x.startswith(f'{at2 - 2:08x} <')))]
            print(f'{label:<14} {at2:08x} {op2:<6} {args2:<58} {"DROPPED " + str(who) if at2 in words else "kept []"}')
