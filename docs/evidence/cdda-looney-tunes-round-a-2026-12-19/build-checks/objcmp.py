# SPDX-License-Identifier: GPL-3.0-only
"""Looney Tunes round A, check 7: two K-UI object sets compared without debug sections, as design M's
record did (sh-elf-objcopy -R .comment -g); an object objcopy cannot read is compared raw.
usage: python3 -I objcmp.py DIR_A DIR_B   (OBJCOPY: the objcopy, default sh-elf-objcopy)"""
import hashlib, os, subprocess, sys, tempfile
OC = os.environ.get('OBJCOPY', 'sh-elf-objcopy')
def h(p, t):
    o = os.path.join(t, 'x.o')
    if subprocess.run([OC, '-R', '.comment', '-g', p, o], capture_output=True).returncode:
        return 'raw:' + hashlib.sha256(open(p, 'rb').read()).hexdigest()
    return hashlib.sha256(open(o, 'rb').read()).hexdigest()
a, b = sys.argv[1], sys.argv[2]
def lst(d): return sorted(os.path.relpath(os.path.join(r, f), d) for r, _, fs in os.walk(d) for f in fs if f.endswith('.o'))
la, lb = lst(a), lst(b)
with tempfile.TemporaryDirectory() as t:
    diff = [f for f in la if f not in lb or h(os.path.join(a, f), t) != h(os.path.join(b, f), t)]
print(f'{os.path.basename(a)} vs {os.path.basename(b)} ({len(la)} objects, lists {"equal" if la == lb else "DIFFER"}, '
      f'without debug sections): differ: {" ".join(diff) or "none"}')
