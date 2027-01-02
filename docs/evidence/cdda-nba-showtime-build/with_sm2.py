#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Runs a script of ../cdda-sound-memory-2-build on the two discs of rows.py here.

usage: python3 -I with_sm2.py SCRIPT.py [its arguments]     (GAMES, RECORDS and KUI_SH as it says)

Only what names sm2's own programs is changed in the script's text before it runs; each change must fit exactly once."""
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
SM2 = HERE.parent / "cdda-sound-memory-2-build"
sys.path.insert(0, str(HERE))
sys.dont_write_bytecode = True
import rows  # noqa: E402,F401  (the scripts find it under this name)

CHANGES = {
    "apply_rows.py": [("-DKUI_NATIVE_SOUND_ROWS2=1", "-DKUI_NATIVE_NBA_SHOWTIME=1")],
    # r15 at the borrowed call, from the PC model
    "stage_start.py": [('STACK = {"030": "8C00F3B4", "031": "8C00F3B4", "029": "8C00F3B4", "032": "8C00F38C", "039": "8C00F364", '
                        '"984": "8C00F3D8"}', 'STACK = {"028": "8C00F3C0", "027": "8C00F3C0"}')],
    # these two and sm2's six, with sm2's file on the card too
    "whole_launch.py": [("'030 031 029 032 039 984'", "'028 027 030 031 029 032 039 984'"),
                        ("installs += [('0:/KUI/apps/games/retail-native-cdda-sm2.kui', sm2)] if sm2 else []",
                         "installs += [('0:/KUI/apps/games/retail-native-cdda-sm2.kui', readers / 'retail-native-cdda-sm2.kui')]\n"
                         "        installs += [('0:/KUI/apps/games/retail-native-cdda-sm3.kui', sm2)] if sm2 else []")],
}
name = sys.argv[1]
text = (SM2 / name).read_text()
for old, new in CHANGES.get(name, ()):
    assert text.count(old) == 1, old
    text = text.replace(old, new)
sys.argv = [str(SM2 / name)] + sys.argv[2:]
exec(compile(text, str(SM2 / name), "exec"), {"__name__": "__main__", "__file__": str(SM2 / name)})
