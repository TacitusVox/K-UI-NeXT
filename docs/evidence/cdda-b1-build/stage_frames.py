#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check 10, stage size and stack: tools/check_vmu_native_stage_stack.py's own answer on both builds, then the linked
stage's end against its limit and each function's own frame (saved registers and r15 steps in its prologue) compared.
A frame comparison is not a bound on the deepest call chain.
usage: stage_frames.py REPO STANDARD_BUILD B1_BUILD   (sh-elf tools on PATH)"""
import re
import subprocess
import sys

LIMIT = 0x8CFE0000  # tools/check_vmu_native_stage_stack.py


def frames(elf):
    text = subprocess.check_output(['sh-elf-objdump', '-d', '--no-show-raw-insn', elf], text=True)
    out = {}
    for name, body in re.findall(r'^[0-9a-f]+ <([^>]+)>:\n((?:.+\n)+)', text, re.M):
        push = len(re.findall(r'\tmov\.l\tr\d+,@-r15|\tsts\.l\tpr,@-r15', body))
        step = sum(-int(v) for v in re.findall(r'\tadd\t#(-\d+),r15', body))
        indirect = len(re.findall(r'\tsub\tr\d+,r15|\tadd\tr\d+,r15', body))
        out.setdefault(name, []).append((4 * push + step, indirect))
    return out


repo, std, b1 = sys.argv[1:4]
for label, d in (('standard', std), ('B1', b1)):
    r = subprocess.run([sys.executable, repo + '/tools/check_vmu_native_stage_stack.py', d], capture_output=True, text=True)
    print(f'{label}: check_vmu_native_stage_stack.py exit {r.returncode}: {(r.stderr or r.stdout).strip().splitlines()[-1][:200]}')
for label, d in (('standard', std), ('B1', b1)):
    end = 0
    for l in subprocess.check_output(['sh-elf-size', '-A', '-d', d + '/stage.elf'], text=True).splitlines():
        w = l.split()
        if len(w) == 3 and w[2].isdigit() and int(w[2]) >= 0x8C000000:
            end = max(end, int(w[1]) + int(w[2]))
    print(f'{label}: stage ends at {end:08X}, limit {LIMIT:08X}, spare {LIMIT - end} bytes')
    assert end <= LIMIT
a, b = frames(std + '/stage.elf'), frames(b1 + '/stage.elf')
print(f'functions: {len(a)} standard, {len(b)} B1')
for n in sorted(set(a) | set(b)):
    if sorted(a.get(n, [])) != sorted(b.get(n, [])):
        print(f'  {n}: (own frame bytes, register-sized steps) {a.get(n, "absent")} -> {b.get(n, "absent")}')
