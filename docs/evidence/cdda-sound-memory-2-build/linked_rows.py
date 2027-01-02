# SPDX-License-Identifier: GPL-3.0-only
"""The six rows through the built reader's own start-up part: ../cdda-sound-memory-games-study/linked_rows.py with the
programs of rows.py here. The linked hand-over routine runs on tests/sh4_mini.py with the owner's program in memory; the
memory afterwards must be the program that rows.py makes, and nothing else.
usage: python3 -I linked_rows.py BUILD     (GAMES and KUI_SH as for rows.py)"""
import sys
import types
from pathlib import Path

HERE = Path(__file__).resolve().parent
HOME = HERE.parent / "cdda-sound-memory-games-study"
sys.path.insert(0, str(HERE))
sys.dont_write_bytecode = True
import rows  # noqa: E402

shim = types.ModuleType("read_rows")
shim.__dict__.update({k: getattr(rows, k) for k in ("TOOLS", "BASE", "program", "patched", "rows")},
                     PROGRAMS={**rows.PROGRAMS, **rows.NUMBERS}, ALSO={})
s = (HOME / "linked_rows.py").read_text()
old = "import read_rows  # noqa: E402\n"
assert s.count(old) == 1
sys.modules["read_rows"] = shim
s = s.replace("HERE = os.path.dirname(os.path.abspath(__file__))", f"HERE = {str(HOME)!r}")
exec(compile(s, str(HOME / "linked_rows.py"), "exec"))
