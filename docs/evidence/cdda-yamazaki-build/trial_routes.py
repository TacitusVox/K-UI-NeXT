# SPDX-License-Identifier: GPL-3.0-only
"""Check 6 (docs/cdda-yamazaki-study.md 7.4): Yamazaki, Rogue Spear, Looney Tunes and round B1's six through the actual
Games launcher with the packaged files. ../cdda-cl-batch2-failure/trial_route.py with the changes below, applied to
its text at run time (as ../cdda-b1-build/b1_trial_route.py does): the rows of readers y, d, s and b1; kit D's file as
the wrong file for Y and Y's for the others; and run D, no file at the path. The programs are authored ones of each
row's size and CRC-32, so run A stops at the row's SHA-256; run B replaces the row's two pins and answers the SDK
check with an ordinary record. The real program's answer is check 5's.
usage: python3 -I trial_routes.py TREE MAKELOG OUT Y.kui
  TREE: a scratch worktree at the build's commit with ../cdda-run-readers/scripts/trial-override.patch applied."""
import sys
from pathlib import Path
E = Path(__file__).resolve().parents[1]
HOME = E / 'cdda-cl-batch2-failure'
s = (HOME / 'trial_route.py').read_text()


def sub(old, new):
    global s
    assert s.count(old) == 1, old
    s = s.replace(old, new)


files = {'y': Path(sys.argv[4]).resolve(),
         'd': E / 'cdda-cl-batch1-port/retail-native-cdda-d-1926a68fb9b8.kui',
         's': E / 'cdda-run-fix/retail-native-cdda-s-5708ddc599b8.kui',
         'b1': E / 'cdda-b1-build/retail-native-cdda-b1-9b45e89e94cc.kui'}
sub('HERE = Path(__file__).resolve().parent', f'HERE = Path({str(HOME)!r})')
sub(r"r'trial_(\w)=\{", r"r'trial_(\w+)=\{")
sub(r"\},&trial_(\w)\}', s):", r"\},&trial_(y|d|s|b1)\}', s):")
sub('    kit_files = {}\n', '    kit_files = {%s}\n' % ', '.join(f'{k!r}: Path({str(v)!r})' for k, v in files.items()))
sub('    for d in KITDIRS:', '    for d in ():')
sub('wrong = kit_files["f" if kit.lower() == "d" else "d"]', 'wrong = kit_files["d" if kit == "y" else "y"]')
sub('            trial_line = [l', '            [e] = cards.launches(folder, "cdda-reader", "off", [], [("ready", "whole", T.CDDA | T.NEW_X)])\n'
    '            trial_line = [l')
sub('C_wrong_reader=wrong.name.split("-")[3], C_wrong_reader_refusal=c.refusal)',
    'C_wrong_reader=T.identity(wrong.read_bytes())[0], C_wrong_reader_refusal=c.refusal, C_staged=c.staged,\n'
    '                       D_no_file_refusal=e.refusal, D_staged=e.staged)')
sys.argv = [sys.argv[0], *sys.argv[1:4]]
exec(compile(s, str(HOME / 'trial_route.py'), 'exec'))
