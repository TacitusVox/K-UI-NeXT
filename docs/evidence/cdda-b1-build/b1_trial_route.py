# SPDX-License-Identifier: GPL-3.0-only
"""Check 9 (docs/cdda-b1-build-spec.md 5): the six B1 rows through the actual Games launcher with the packaged file.
../cdda-cl-batch2-failure/trial_route.py with the changes below, applied to its text at run time: reader names of more
than one character, the B1 rows only, the standard reader as the wrong file, and run D, no file at the path. The
programs are authored ones of each row's size and CRC-32, so run A stops at the row's SHA-256; run B replaces the
row's two pins and answers the SDK check with an ordinary record. The real programs' answer is check 8's.
usage: python3 -I b1_trial_route.py TREE MAKELOG OUT B1.kui STANDARD.kui
  TREE: a scratch worktree at the build's commit with ../cdda-run-readers/scripts/trial-override.patch applied."""
import sys
from pathlib import Path
HOME = Path(__file__).resolve().parents[1] / 'cdda-cl-batch2-failure'
s = (HOME / 'trial_route.py').read_text()


def sub(old, new):
    global s
    assert s.count(old) == 1, old
    s = s.replace(old, new)


b1, standard = (Path(p).resolve() for p in sys.argv[4:6])
sub('HERE = Path(__file__).resolve().parent', f'HERE = Path({str(HOME)!r})')
sub(r"r'trial_(\w)=\{", r"r'trial_(\w+)=\{")
sub(r"\},&trial_(\w)\}', s):", r"\},&trial_(b1)\}', s):")
sub('    kit_files = {}\n', f"    kit_files = {{'b1': Path({str(b1)!r}), 'std': Path({str(standard)!r})}}\n")
sub('    for d in KITDIRS:', '    for d in ():')
sub('wrong = kit_files["f" if kit.lower() == "d" else "d"]', 'wrong = kit_files["std"]')
sub('            trial_line = [l', '            [e] = cards.launches(folder, "cdda-reader", "off", [], [("ready", "whole", T.CDDA | T.NEW_X)])\n'
    '            trial_line = [l')
sub('C_wrong_reader=wrong.name.split("-")[3], C_wrong_reader_refusal=c.refusal)',
    'C_wrong_reader=T.identity(wrong.read_bytes())[0], C_wrong_reader_refusal=c.refusal, C_staged=c.staged,\n'
    '                       D_no_file_refusal=e.refusal, D_staged=e.staged,\n'
    '                       route_line=[l for l in b.log if l == "CD music: this program takes the B1 arena reader"])')
sys.argv = [sys.argv[0], *sys.argv[1:4]]
exec(compile(s, str(HOME / 'trial_route.py'), 'exec'))
