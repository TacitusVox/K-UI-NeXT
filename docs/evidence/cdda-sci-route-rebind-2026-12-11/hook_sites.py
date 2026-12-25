#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""SCI route re-bind spec: where the linked auxiliary calls the low
resident's hook() and unhook().
The auxiliary reaches the resident through its operations table
(struct kui_native_ra_low_ops, include/kui/native_readahead.h): the table's
address is the word at offset 56 of the auxiliary's configuration, hook is
the word at offset 20 of the table and unhook the word at offset 24. This
lists every `mov.l @(20,Rn),Rm` or `mov.l @(24,Rn),Rm` whose Rn was loaded
by `mov.l @(56,..)` just before and whose Rm is called by `jsr` just after,
with the function it lies in. It also lists the front page's functions.
usage: python3 hook_sites.py OBJDUMP AUX_ELF"""
import sys, subprocess, re
text = subprocess.run([sys.argv[1], '-d', sys.argv[2]], check=True, capture_output=True, text=True).stdout
rows = []; func = '?'
for line in text.splitlines():
    m = re.match(r'^([0-9a-f]{8}) <(\w+)>:', line)
    if m: func = m.group(2); continue
    m = re.match(r'^([0-9a-f]{8}):\t[0-9a-f ]+\t(.*)$', line)
    if m: rows.append((int(m.group(1), 16), func, m.group(2).split('!')[0].strip()))
for i, (addr, func, ins) in enumerate(rows):
    m = re.match(r'mov\.l\t@\((20|24),(r\d+)\),(r\d+)$', ins)
    if not m: continue
    member, src, dst = m.groups()
    before = any(re.match(r'mov\.l\t@\(56,r\d+\),%s$' % src, rows[j][2]) for j in range(max(0, i - 3), i))
    after = any(rows[j][2] == 'jsr\t@%s' % dst for j in range(i + 1, min(len(rows), i + 3)))
    if before and after:
        print('%08x in %s: calls the table\'s %s' % (addr, func.lstrip('_'), 'hook' if member == '20' else 'unhook'))
syms = subprocess.run([sys.argv[1], '-t', sys.argv[2]], check=True, capture_output=True, text=True).stdout
for line in sorted(syms.splitlines()):
    m = re.match(r'^(8c420[0-9a-f]{3}) .* \.front\t([0-9a-f]{8}) (\S+)$', line)
    if m and int(m.group(2), 16):
        print('front page: %s at %s, 0x%x bytes' % (m.group(3).lstrip('_'), m.group(1), int(m.group(2), 16)))
