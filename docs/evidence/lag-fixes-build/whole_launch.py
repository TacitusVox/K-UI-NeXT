#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""../stragglers-for-3.0-build/whole_launch.py (the owner's programs through the actual Games launcher) on the five discs of
this build: Vigilante 8: Second Battle and Second Offense, Star Wars Demolition, Hydro Thunder (Europe) and Panzer Front.
usage: GAMES=DIR[:DIR..] GUI_PACK_ROUTE=1 whole_launch.py TREE READERS OUT.json V8.kui HT.kui    (KOS's environ.sh sourced)
       whole_launch.py --compare NEW.json OLD.json
The one change to its text: the card holds readers h and sm, which three of the discs took before, and the two new ones."""
import os
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
SCRIPT = HERE.parent / "stragglers-for-3.0-build/whole_launch.py"
sys.dont_write_bytecode = True
os.environ.setdefault("IDS", "587 305 262 143 353")
OLD = "\"installs += pack + [('0:/KUI/apps/games/retail-native-cdda-' + READER + '.kui', sm2)]\""
NEW = "\"installs += pack + [('0:/KUI/apps/games/retail-native-cdda-' + n + '.kui', f) for n, f in READER]\""
text = SCRIPT.read_text()
assert text.count(OLD) == 1
text = text.replace(OLD, NEW)
old = 'READER = os.environ.get("READER", "r2r")'
assert text.count(old) == 1
text = text.replace(old, "READER = OWN")
OWN = []
if sys.argv[1] != "--compare":
    readers, own = Path(sys.argv[2]).resolve(), [Path(x).resolve() for x in sys.argv[4:6]]
    OWN = [(n, readers / f"retail-native-cdda-{n}.kui") for n in ("h", "sm")] + list(zip(("v8", "ht"), own))
    del sys.argv[4:]
exec(compile(text, str(SCRIPT), "exec"), {"__name__": "__main__", "__file__": str(SCRIPT), "OWN": OWN})
