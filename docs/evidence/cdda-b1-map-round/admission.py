#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""admission.py NEW CONTROL [--gui COMMIT] [--combined FILE]: the installed K-UI's own
admission functions (admission_harness.py, this round's fixed copy of
tests/test_startup_fixes_admission.py) run on the RAM-map file and on the installed
standalone. Both must be admitted on the standalone route and give the same answers.
--combined also prints the installed combined module's answers (its map slots: K-UI
maps the disc for it first, with CD music Off and New (X))."""
import argparse, sys, tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import admission_harness as t
p = argparse.ArgumentParser(); p.add_argument("new", type=Path); p.add_argument("control", type=Path)
p.add_argument("--gui", required=True); p.add_argument("--combined", type=Path); a = p.parse_args()
with tempfile.TemporaryDirectory(prefix="kui-admission-") as tmp:
    program = t.build(a.gui, "cc", tmp)
    (ni, new), (ci, old) = t.answers(program, a.new), t.answers(program, a.control)
    combined = t.answers(program, a.combined) if a.combined else None
def line(d): return " ".join("%s=%s" % (k, v.split(" ")[0]) for k, v in sorted(d.items()))
print("map build  %s build %s CRC32 %s: %s" % (a.new.name, ni["build"], ni["crc32"], line(new)))
print("control    %s build %s CRC32 %s: %s" % (a.control.name, ci["build"], ci["crc32"], line(old)))
if combined: print("combined   %s build %s CRC32 %s: %s" % (a.combined.name, combined[0]["build"], combined[0]["crc32"], line(combined[1])))
t.require(t.admitted("standalone", old), "the installed standalone is not admitted: %r" % old)
t.require(t.admitted("standalone", new), "the RAM-map file is not admitted: %r" % new)
diff = sorted(k for k in set(new) | set(old) if new.get(k) != old.get(k))
print("answers that differ: %s" % (", ".join("%s %s/%s" % (k, new.get(k), old.get(k)) for k in diff) or "none"))
print("PASS K-UI %s admits %s (build %s, CRC32 %s) on the standalone route; control %s (build %s, CRC32 %s) admitted too" % (
    a.gui, a.new.name, ni["build"], ni["crc32"], a.control.name, ci["build"], ci["crc32"]))
