#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Rebuild the accepted CD music readers from COMMIT and compare whole files with the distributed ones.

usage: other_readers.py COMMIT OUT [NAME ...]     JOBS=4: readers side by side

The list, with each reader's build ID, recipe and version text, is ../pack-quake3-cdda-clock/results/other-readers.txt; this
clone is shallow, so a recipe's build ID can't be read from its history. Each version has a worktree of its own under OUT."""
import hashlib
import os
import queue
import re
import subprocess as sp
import sys
import threading
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
E = REPO / 'docs/evidence'
LINE = re.compile(r'^same +(retail-native-cdda[\w-]*\.kui) +(\w{12}) ([\w-]+)/([\w-]+) version (\S+) sha256 (\w{16})', re.M)


def git(*a):
    return sp.check_output(['git', *a], cwd=REPO, text=True).strip()


def main():
    commit, out, only = git('rev-parse', sys.argv[1]), Path(sys.argv[2]).resolve(), sys.argv[3:]
    out.mkdir(parents=True, exist_ok=True)
    rows = LINE.findall((E / 'pack-quake3-cdda-clock/results/other-readers.txt').read_text())
    assert len(rows) == 35, len(rows)
    rows = [r for r in rows if not only or r[0] in only]
    for version in sorted({r[4] for r in rows}):
        tree = out / f'tree-{version}'
        if not tree.exists():
            git('worktree', 'add', '-q', '--detach', str(tree), commit)
            (tree / '.deps').symlink_to((REPO / '.deps').resolve())
            header = tree / 'include/kui/version.h'
            text, n = re.subn(r'(#define KUI_VERSION )"[^"]+"', rf'\1"{version}"', header.read_text())
            assert n == 1
            header.write_text(text)
    work, lock, good = queue.Queue(), threading.Lock(), []
    for r in rows:
        work.put(r)

    def worker():
        while True:
            try:
                name, label, folder, recipe, version, sha = work.get_nowait()
            except queue.Empty:
                return
            began, build = time.time(), out / name[:-4]
            with open(out / (name + '.log'), 'w') as log:
                sp.run(['bash', str(E / folder / 'build.sh'), recipe, str(build), label], stdin=sp.DEVNULL, stdout=log,
                       stderr=sp.STDOUT, env=dict(os.environ, REPO=str(out / f'tree-{version}'), PYTHONDONTWRITEBYTECODE='1'))
            file = build / 'retail-toy-test-105.kui'
            got = file.read_bytes() if file.exists() else b''
            want = (REPO / 'resources/distribution/apps/games' / name).read_bytes()
            digest = hashlib.sha256(got).hexdigest()[:16]
            with lock:
                good.append(got == want and digest == sha)
                print(f"{'same' if good[-1] else 'DIFFERENT' if got else 'NO BUILD':9s} {name:32s} {label} {folder}/{recipe} "
                      f'version {version} sha256 {digest} {time.time() - began:.0f}s', flush=True)

    threads = [threading.Thread(target=worker) for _ in range(int(os.environ.get('JOBS', 4)))]
    for t in threads:
        t.start()
    for t in threads:
        t.join()
    print(sum(good), 'of', len(good), 'identical at', commit)
    return not all(good)


if __name__ == '__main__':
    sys.exit(main())
