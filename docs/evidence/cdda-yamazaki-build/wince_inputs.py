#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check 1's Windows CE part: none of the 24 distributed Windows CE recipes reads a file this round changed. Nothing is
rebuilt. For each recipe (tools/rebuild_distribution_wince.py): the files make considers and the makefiles it reads
(make -n -B -d), and every file each of its compile lines opens (the same line with -M). Those lists against
git diff --name-only BASE HEAD, docs/ left out.
usage: wince_inputs.py BASE    (.deps/kos/environ.sh sourced, sh-elf tools on PATH)"""
import os
import re
import shlex
import subprocess
import sys
from pathlib import Path
ROOT = Path(__file__).resolve().parents[3]
os.chdir(ROOT)
sys.path.insert(0, str(ROOT / 'tools'))
import rebuild_distribution_wince as tool  # noqa: E402
changed = {f for f in subprocess.check_output(['git', 'diff', '--name-only', sys.argv[1], 'HEAD'], text=True).split()
           if not f.startswith('docs/')}
print('changed outside docs/:', *sorted(changed))
env = {n: v for n, v in os.environ.items() if not n.startswith(('KUI_', 'ARMADA_'))
       and n not in {'MAKEFLAGS', 'MFLAGS', 'MAKEOVERRIDES', 'GNUMAKEFLAGS', 'SD_PROFILE', 'BUILD_ID'}}
bad, seen = 0, {}
for name, r in sorted(tool.recipes(ROOT).items()):
    out = subprocess.run(['make', '-n', '-B', '-d', '-f', r.makefile, r.target, 'BUILD_ID=cecompare000', *r.options],
                         env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=True).stdout
    makefiles = set(re.findall(r"^Reading makefile '([^']+)'", out, re.M))
    files = set(re.findall(r"Considering target file '([^']+)'", out)) | makefiles
    lines = 0
    for line in re.sub(r'\\\n', ' ', out).splitlines():
        if not re.search(r'(^|[ /@])sh-elf-gcc ', line) or ' -c ' not in line:
            continue
        for part in re.split(r'&&|;', line):
            words = shlex.split(part)
            if '-c' not in words:
                continue
            while words and not words[0].lstrip('@').endswith('sh-elf-gcc'):
                words.pop(0)
            words[0] = words[0].lstrip('@')
            keep, skip = [], False
            for w in words:
                if skip:
                    skip = False
                elif w in ('-o', '-MF', '-MT', '-MQ'):
                    skip = True
                elif w not in ('-c', '-MMD', '-MD', '-MP'):
                    keep.append(w)
            key = tuple(keep)
            if key not in seen:
                # -MG: a header the build itself generates is named and not opened.
                deps = subprocess.run([*keep, '-M', '-MG'], env=env, stdout=subprocess.PIPE, text=True, check=True).stdout
                seen[key] = set(deps.replace('\\\n', ' ').split()[1:])
            files |= seen[key]
            lines += 1
    files = {os.path.relpath(os.path.join(ROOT, f), ROOT) for f in files}
    hit = sorted(files & changed)
    bad += bool(hit) or not lines
    ours = sum(1 for f in files if not f.startswith(('..', '.deps', 'build/')) and os.path.isfile(f))
    print(f"{'READS ' + ' '.join(hit) if hit else 'none  '}  {name}  {len(makefiles)} makefiles, {lines} compile lines, "
          f'{ours} files of the tree')
print(f'{bad} recipes read a changed file or gave no compile line')
sys.exit(1 if bad else 0)
