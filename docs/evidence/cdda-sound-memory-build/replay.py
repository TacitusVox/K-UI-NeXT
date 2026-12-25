# SPDX-License-Identifier: GPL-3.0-only
"""Check 2, commit 4 (docs/cdda-sound-memory-games-study.md 8.8): ../cdda-sound-memory-games-study/replay.py on the
final tree. The tree's own source, with K-UI's switch KUI_NATIVE_HYDRO_US from its make log, takes the place of the
patch; the reader's stage, compiled from the same source without the switch, must accept K-UI's record.

usage: B2_CORPUS=... python3 -I replay.py TREE MAKELOG SCRATCH   (after TREE/.deps/kos/environ.sh)"""
import sys
from pathlib import Path

HOME = Path(__file__).resolve().parents[1] / 'cdda-sound-memory-games-study'
s = (HOME / 'replay.py').read_text()


def sub(old, new):
    global s
    assert s.count(old) == 1, old
    s = s.replace(old, new)


sub('    subprocess.run(["patch", "-s", "-p1", "-i", f"{HERE}/hydro-us-what-if.patch"], cwd=patched, check=True)\n', '')
sub('    program("record", patched, join(open(log).read()), "", RECORD, tree, scratch)\n',
    '    kui = join(open(log).read())\n'
    '    named = [n for n in CORE if "-DKUI_NATIVE_HYDRO_US=1" in (switches(kui, n, "") or ())]\n'
    '    stage = [n for n in CORE if "-DKUI_NATIVE_HYDRO_US=1" in (switches(join(dry.stdout), n, "/stage/") or ())]\n'
    '    print("KUI_NATIVE_HYDRO_US=1 in K-UI:", *named, "; in the stage:", *(stage or ["none"]))\n'
    '    if sorted(named) != ["vmu_native_heap", "vmu_native_layout"] or stage: sys.exit("FAIL: the switch")\n'
    '    program("record", tree, kui, "", RECORD, tree, scratch)\n')
sub('K-UI with the patch: ', 'K-UI: ')
sub("the reader's stage without it: ", "the reader's stage without the switch: ")
exec(compile(s, str(HOME / 'replay.py'), 'exec'))
