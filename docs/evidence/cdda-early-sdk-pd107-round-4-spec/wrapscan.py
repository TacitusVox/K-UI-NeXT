#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""wrapscan.py: the pd 1.07 round 4 spec's reach count for Godzilla's wrapper form (spec 3.3). Over the 426
programs of the corpus (B2_CORPUS, as round 2's harnesses read it): which hold the 27-halfword wrapper form
(literal fields masked, as make_r4_proto.py's v101_wrapper() matches it), and how many hold any PC-relative
load into R3 followed by JMP @R3 with R14's pop in its delay slot (the tail shape alone). Programs are read
in place; ids and addresses only are printed.
usage, from the repository root: B2_CORPUS=... python3 -I docs/evidence/cdda-early-sdk-pd107-round-4-spec/wrapscan.py"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'cdda-b2-study-2026-12-05'))
import corpus
# The form, as v101_wrapper() in make_r4_proto.py: the high byte only where a field is a literal's offset.
CODE = [0xe600, 0x2fe6, 0xd300, 0x6e63, 0x2342, 0xd200, 0x2252, 0xd100, 0x2162, 0xd300, 0x2352, 0xd200, 0x2262,
        0x9100, 0xd700, 0x7e01, 0x6063, 0x63ef, 0x2762, 0x3313, 0x8172, 0x8173, 0x8ff7, 0x7708, 0xd300, 0x432b,
        0x6ef6]
c = corpus.load(); found = 0; tails = 0
for i in sorted(c):
    d = open(c[i]['path'], 'rb').read(); n = len(d)
    hw = memoryview(d)[:n - (n & 1)].cast('H')
    hits = []; shape = False
    for k in range(0, len(hw) - len(CODE)):
        if hw[k] != CODE[0] or hw[k + 1] != CODE[1]: continue
        if all(((hw[k + j] & 0xff00) if (w >> 12) in (0xd, 0x9) else hw[k + j]) == w for j, w in enumerate(CODE)):
            hits.append('%08x' % (0x8c010000 + 2 * k))
    for k in range(0, len(hw) - 3):
        if (hw[k] & 0xff00) == 0xd300 and hw[k + 1] == 0x432b and hw[k + 2] == 0x6ef6: shape = True; break
    if hits:
        found += 1; print(c[i]['id'], 'wrapper form at', ' '.join(hits))
    tails += shape
print('programs with the wrapper form: %d of %d; with the tail shape alone (load into R3, JMP @R3, pop R14): %d'
      % (found, len(c), tails))
