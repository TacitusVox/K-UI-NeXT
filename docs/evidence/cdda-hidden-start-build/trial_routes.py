# SPDX-License-Identifier: GPL-3.0-only
"""Host check 7 (docs/cdda-hidden-start-study.md 7.6): the two games through the actual Games launcher with the packaged
file, as ../cdda-cleopatra-build/trial_routes.py: ../cdda-cl-batch2-failure/trial_route.py with the changes below, applied
to its text at run time. The rows of readers w, y and pd202; Cleopatra Fortune's file as the wrong file for ours and ours
for the others; and run D, no file at the path. The programs are authored ones of each row's size and CRC-32, so run A
stops at the row's SHA-256; run B replaces the row's two pins and answers the SDK check with an ordinary record. The real
programs' answers are the route test's (tests/test_games_native_early_rows_route.py).
usage: python3 -I trial_routes.py TREE MAKELOG OUT W.kui
  TREE: a scratch copy of the build's commit with ../cdda-run-readers/scripts/trial-override.patch applied."""
import sys
from pathlib import Path
E = Path(__file__).resolve().parents[1]
HOME = E / 'cdda-cl-batch2-failure'
s = (HOME / 'trial_route.py').read_text()


def sub(old, new):
    global s
    assert s.count(old) == 1, old
    s = s.replace(old, new)


files = {'w': Path(sys.argv[4]).resolve(),
         'y': E / 'cdda-yamazaki-build/retail-native-cdda-y-091554d03891.kui',
         'pd202': E / 'cdda-cleopatra-build/retail-native-cdda-pd202-2109d2a0ef78.kui'}
sub('HERE = Path(__file__).resolve().parent', f'HERE = Path({str(HOME)!r})')
sub(r"r'trial_(\w)=\{", r"r'trial_(\w+)=\{")
sub(r"\},&trial_(\w)\}', s):", r"\},&trial_(w|y|pd202)\}', s):")
sub('    kit_files = {}\n', '    kit_files = {%s}\n' % ', '.join(f'{k!r}: Path({str(v)!r})' for k, v in files.items()))
sub('    for d in KITDIRS:', '    for d in ():')
sub('wrong = kit_files["f" if kit.lower() == "d" else "d"]', 'wrong = kit_files["pd202" if kit == "w" else "w"]')
sub('            trial_line = [l', '            [e] = cards.launches(folder, "cdda-reader", "off", [], [("ready", "whole", T.CDDA | T.NEW_X)])\n'
    '            trial_line = [l')
sub('C_wrong_reader=wrong.name.split("-")[3], C_wrong_reader_refusal=c.refusal)',
    'C_wrong_reader=T.identity(wrong.read_bytes())[0], C_wrong_reader_refusal=c.refusal, C_staged=c.staged,\n'
    '                       D_no_file_refusal=e.refusal, D_staged=e.staged)')
sys.argv = [sys.argv[0], *sys.argv[1:4]]
exec(compile(s, str(HOME / 'trial_route.py'), 'exec'))
