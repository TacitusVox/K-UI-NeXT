# SPDX-License-Identifier: GPL-3.0-only
"""Check 2 (docs/cdda-sound-memory-games-study.md 8.8): ../cdda-sound-memory-games-study/apply_test.py on the final tree.
The study's script puts the rows into a copy of the table first, and refuses a table that has them. Here the tree's own
table is compiled with the reader's switch KUI_NATIVE_SOUND_ROWS, and the search for other rows at the same places leaves
out that table's own rows for these programs.
usage: B2_CORPUS=... python3 -I apply_test.py"""
from pathlib import Path

HOME = Path(__file__).resolve().parents[1] / 'cdda-sound-memory-games-study'
s = (HOME / 'apply_test.py').read_text()


def sub(old, new):
    global s
    assert s.count(old) == 1, old
    s = s.replace(old, new)


sub('HERE = os.path.dirname(os.path.abspath(__file__))', f'HERE = {str(HOME)!r}')
sub('            text = f.read()\n        edits =', '            text = f.read()\n'
    '        text = re.sub(r"(?s)#if defined\\(KUI_NATIVE_SOUND_ROWS\\).*?#endif\\n", "", text)\n        edits =')
sub('f.write(old.replace(mark, arrays + mark + profiles + "\\n"))', 'f.write(old)')
sub('"-Werror", "-I", tmp,', '"-Werror", "-DKUI_NATIVE_SOUND_ROWS=1", "-I", tmp,')
exec(compile(s, str(HOME / 'apply_test.py'), 'exec'))
