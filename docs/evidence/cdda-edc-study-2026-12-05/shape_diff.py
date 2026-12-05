#!/usr/bin/env python3
"""Study tool (EDC rule, 5 December 2026): one function of two linked SH-4
images, instruction by instruction, with every address and displacement
left out. Shows whether a function that differs was changed in one place or
written anew by the compiler.

usage: python3 -I shape_diff.py A.elf B.elf FUNCTION [--tools DIR]"""
import difflib, os, re, subprocess, sys

a, b, name = sys.argv[1:4]
tools = sys.argv[sys.argv.index('--tools') + 1] if '--tools' in sys.argv else ''


def shape(path):
    t = lambda n: os.path.join(tools, n) if tools else n
    out = subprocess.check_output([t('sh-elf-objdump'), '-d', '--no-show-raw-insn', path], text=True)
    lines, on = [], False
    for line in out.splitlines():
        m = re.match(r'^[0-9a-f]+ <(.+)>:$', line)
        if m:
            on = m.group(1) == name
            continue
        if on and re.match(r'^\s*[0-9a-f]+:\t', line):
            ins = line.split('\t', 1)[1]
            ins = ins.split('!')[0]
            ins = re.sub(r'<[^>]*>', '', ins)
            ins = re.sub(r'\b(0x)?[0-9a-f]{6,8}\b', 'ADDR', ins)      # absolute addresses
            ins = re.sub(r'\.word 0x[0-9a-f]+', '.word W', ins)       # literal pool
            lines.append(' '.join(ins.split()))
    return lines


x, y = shape(a), shape(b)
sm = difflib.SequenceMatcher(None, x, y, autojunk=False)
same = sum(j2 - j1 for tag, i1, i2, j1, j2 in sm.get_opcodes() if tag == 'equal')
print('%s: %d and %d lines; %d in common, in order' % (name, len(x), len(y), same))
for tag, i1, i2, j1, j2 in sm.get_opcodes():
    if tag == 'equal':
        continue
    print('  %s at line %d of the first (%d lines) / line %d of the second (%d lines)' % (tag, i1 + 1, i2 - i1, j1 + 1, j2 - j1))
    for s in x[i1:i2]:
        print('    - ' + s)
    for s in y[j1:j2]:
        print('    + ' + s)
