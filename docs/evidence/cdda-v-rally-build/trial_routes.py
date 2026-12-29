# SPDX-License-Identifier: GPL-3.0-only
"""Check 6 (docs/cdda-v-rally-study.md 7.5), the file side: the two V-Rally discs through the actual Games launcher
with the packaged file, as ../cdda-rogue-spear-build/trial_routes.py: ../cdda-cl-batch2-failure/trial_route.py with the
changes below, applied to its text at run time. The rows of readers vr, r, b1, pd202, y and s; the wrong file for ours is
round B1's, and ours for the others; and run D, no file at the path. The programs are authored ones of each row's size
and CRC-32, so run A stops at the row's SHA-256; run B replaces the row's two pins and answers the SDK check with an
ordinary record. The real programs' records are results/tests.txt's.
usage: python3 -I trial_routes.py TREE MAKELOG OUT VR.kui
  TREE: a scratch tree at the build's commit with ../cdda-run-readers/scripts/trial-override.patch applied.
  MAKELOG: make -n -B -f Makefile.dc KUI_SMASH_LAUNCH_TIMING=1 BUILD_ID=000000000000."""
import sys
from pathlib import Path
E = Path(__file__).resolve().parents[1]
HOME = E / 'cdda-cl-batch2-failure'
s = (HOME / 'trial_route.py').read_text()


def sub(old, new):
    global s
    assert s.count(old) == 1, old
    s = s.replace(old, new)


files = {'vr': Path(sys.argv[4]).resolve(),
         'r': E / 'cdda-rogue-spear-build/retail-native-cdda-r-1a35e65b2b25.kui',
         'pd202': E / 'cdda-cleopatra-build/retail-native-cdda-pd202-2109d2a0ef78.kui',
         'y': E / 'cdda-yamazaki-build/retail-native-cdda-y-091554d03891.kui',
         's': E / 'cdda-run-fix/retail-native-cdda-s-5708ddc599b8.kui',
         'b1': E / 'cdda-b1-build/retail-native-cdda-b1-9b45e89e94cc.kui'}
sub('HERE = Path(__file__).resolve().parent', f'HERE = Path({str(HOME)!r})')
sub(r"r'trial_(\w)=\{", r"r'trial_(\w+)=\{")
sub(r"\},&trial_(\w)\}', s):", r"\},&trial_(vr|r|pd202|y|s|b1)\}', s):")
sub('    kit_files = {}\n', '    kit_files = {%s}\n' % ', '.join(f'{k!r}: Path({str(v)!r})' for k, v in files.items()))
sub('    for d in KITDIRS:', '    for d in ():')
sub('wrong = kit_files["f" if kit.lower() == "d" else "d"]', 'wrong = kit_files["b1" if kit == "vr" else "vr"]')
sub('            trial_line = [l', '            [e] = cards.launches(folder, "cdda-reader", "off", [], [("ready", "whole", T.CDDA | T.NEW_X)])\n'
    '            trial_line = [l')
sub('C_wrong_reader=wrong.name.split("-")[3], C_wrong_reader_refusal=c.refusal)',
    'C_wrong_reader=T.identity(wrong.read_bytes())[0], C_wrong_reader_refusal=c.refusal, C_staged=c.staged,\n'
    '                       D_no_file_refusal=e.refusal, D_staged=e.staged,\n'
    '                       route_line=[l for l in b.log if l.startswith("CD music: this program takes")])')
sys.argv = [sys.argv[0], *sys.argv[1:4]]
exec(compile(s, str(HOME / 'trial_route.py'), 'exec'))
