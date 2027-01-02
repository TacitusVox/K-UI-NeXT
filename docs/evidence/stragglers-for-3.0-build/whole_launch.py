#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""../cdda-sound-memory-2-build/whole_launch.py (the owner's programs through the actual Games launcher) on round 1's discs:
Ready 2 Rumble Boxing (six), Sydney 2000 (eight) and four of the discs behind a launcher whose first programs are on hand.
Round 2: READER=hs IDS="025 026 049 050 051" with that reader's file: NBA Hoopz and Sega Worldwide Soccer 2000.
usage: GAMES=DIR[:DIR..] GUI_PACK_ROUTE=1 whole_launch.py TREE READERS OUT.json READER.kui    (KOS's environ.sh sourced)
       whole_launch.py --compare NEW.json OLD.json
  TREE is the K-UI source (with .deps); READERS is resources/distribution/apps/games. IDS and JOBS as that script says.
What is changed in its text, each exactly once: the real short start table may answer for these discs; the switches are those
of every object of K-UI's launch check, not of games_retail.o alone; the pack readers are on the card; and a difference
with CD music Off is printed, not refused, because the discs behind a launcher are meant to change there."""
import os
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
SCRIPT = HERE.parent / "cdda-sound-memory-2-build/whole_launch.py"
sys.dont_write_bytecode = True
os.environ.setdefault("IDS", "041 042 043 044 198 399 065 066 277 278 279 280 281 552 062 190 214 300")
READER = os.environ.get("READER", "r2r")
CHANGES = [
    ("        if name == 'games_retail.c':\n",
     "        if name == 'test_games_native_cdda_route.c':\n"
     "            old = 'assert(!__real_kui_native_short_start_candidate(m,ip_crc32));'\n"
     "            assert text.count(old) == 1\n"
     "            text = text.replace(old, 'const struct kui_native_short_start *own=__real_kui_native_short_start_candidate('\n"
     "                                     'm,ip_crc32);if(own)return own;')\n"
     "        if name == 'games_retail.c':\n"),
    ("'build/dc/src/apps/games_retail.o', 'build/dc/src/core/vmu_native_heap.o']",
     "'build/dc/src/apps/games_retail.o', *OBJECTS]"),
    ("    [line] = [shlex.split(x) for x in log.splitlines() if ' -c src/apps/games_retail.c ' in x]\n",
     "    line = []\n"
     "    for x in log.splitlines():\n"
     "        if ' -c src/' in x:\n"
     "            line += [d for d in shlex.split(x) if d.startswith('-D') and d not in line]\n"
     "    named = [d[2:].split('=')[0] for d in line]\n"
     "    assert len(named) == len(set(named)) > 20, 'two values for one switch'\n"),
    ("names = ('retail-native-dual', 'retail-native-standalone', 'retail-native-cdda', 'retail-physical')",
     "names = ('retail-native-dual', 'retail-native-standalone', 'retail-native-cdda', 'retail-physical')\n"
     "        pack = [('0:/KUI/apps/games/retail-native-foreground.kui', PACK[0]), ('0:/KUI/apps/games/retail-native-pack.kui', PACK[1])]"),
    ("installs += [('0:/KUI/apps/games/retail-native-cdda-sm2.kui', sm2)] if sm2 else []",
     "installs += pack + [('0:/KUI/apps/games/retail-native-cdda-' + READER + '.kui', sm2)]"),
    ("        assert on or n == o, name\n", "        changed += not on and n != o\n"),
    ("    assert set(new) == set(old)\n", "    assert set(new) == set(old)\n    changed = 0\n"),
    ("    print('PASS with CD music Off nothing differs')", "    print(f'with CD music Off {changed} launches differ')"),
]
text = SCRIPT.read_text()
for old, new in CHANGES:
    assert text.count(old) == 1, old
    text = text.replace(old, new)
E = HERE.parent
PACK = [E / "pack-auto-route/retail-native-foreground-9e2427c951f6.kui", E / "pack-new/retail-native-pack-e721601c9dd6.kui"]
OBJECTS = ["build/dc/src/core/" + n + ".o" for n in (
    "vmu_native_heap", "vmu_native_exit", "vmu_native_resolution_cache", "vmu_native_layout",
    "native_short_start", "pack_route")]
sys.argv[0] = str(SCRIPT)
exec(compile(text, str(SCRIPT), "exec"), {"__name__": "__main__", "__file__": str(SCRIPT), "OBJECTS": OBJECTS, "PACK": PACK, "READER": READER})
