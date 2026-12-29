# SPDX-License-Identifier: GPL-3.0-only
"""Check 6 (docs/cdda-nine-mb-programs-study.md 7.4): the four discs through the actual Games launcher with the packaged
file, as ../cdda-cleopatra-build/trial_routes.py: ../cdda-sg2-round-1/trial/trial_route.py (its made memory pool starts
past a 9 MB program) with the changes below, applied to its text at run time. The rows of reader M, and Cleopatra
Fortune's for comparison. Run C: the wrong file at the path. For M it is the old M, 914a28b493c2; then the everyday reader
and Cleopatra Fortune's. Run D: no file at the path.
The programs are authored ones of each row's size and CRC-32, so run A stops at the row's SHA-256; run B replaces the
row's two pins and answers the SDK check with an ordinary record. The real programs' answers are in launch-answers.txt.
usage: python3 -I trial_routes.py TREE MAKELOG OUT
  TREE: a scratch tree at the build's commit with ../cdda-run-readers/scripts/trial-override.patch applied."""
import sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
E = HERE.parent
HOME = E / 'cdda-sg2-round-1/trial'
s = (HOME / 'trial_route.py').read_text()


def sub(old, new):
    global s
    assert s.count(old) == 1, old
    s = s.replace(old, new)


[new] = HERE.glob('retail-native-cdda-m-*.kui')
pd202 = E / 'cdda-cleopatra-build/retail-native-cdda-pd202-2109d2a0ef78.kui'
files = {'m': new, 'pd202': pd202}
others = {'m': [E / 'cdda-all-tests-19dec/retail-native-cdda-m-914a28b493c2.kui',
                E / 'cdda-run-fix/retail-native-cdda-1897440c59f4.kui', pd202], 'pd202': [new]}
sub('HERE = Path(__file__).resolve().parent', f'HERE = Path({str(HOME)!r})')
sub(r"r'trial_(\w)=\{", r"r'trial_(\w+)=\{")
sub(r"\},&trial_(\w)\}', s):", r"\},&trial_(m|pd202)\}', s):")
sub('    kit_files = {}\n', '    kit_files = {%s}\n' % ', '.join(f'{k!r}: Path({str(v)!r})' for k, v in files.items()))
sub('    for d in KITDIRS:', '    for d in ():')
sub('            wrong = kit_files["f" if kit.lower() == "d" else "d"]\n', '')
sub('            [c] = cards.launches(folder, "cdda-reader", "off", [(path, wrong)], [("ready", "whole", T.CDDA | T.NEW_X)])\n',
    '            wrongs = []\n'
    f'            for w in map(Path, {({k: [str(p) for p in v] for k, v in others.items()})!r}[kit]):\n'
    '                [c] = cards.launches(folder, "cdda-reader", "off", [(path, w)], [("ready", "whole", T.CDDA | T.NEW_X)])\n'
    '                wrongs.append(dict(file=T.identity(w.read_bytes())[0], refusal=c.refusal, staged=c.staged))\n'
    '            [e] = cards.launches(folder, "cdda-reader", "off", [], [("ready", "whole", T.CDDA | T.NEW_X)])\n')
sub('C_wrong_reader=wrong.name.split("-")[3], C_wrong_reader_refusal=c.refusal)',
    'C_wrong_files=wrongs, D_no_file_refusal=e.refusal, D_staged=e.staged)')
sys.argv = [sys.argv[0], *sys.argv[1:4]]
exec(compile(s, str(HOME / 'trial_route.py'), 'exec'))
