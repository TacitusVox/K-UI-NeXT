#!/usr/bin/env python3
"""admission.py NEW CONTROL [--gui COMMIT]: the installed K-UI's own admission
functions (tests/test_startup_fixes_admission.py's harness, taken verbatim from
the K-UI's commit) run on the RAM-map file and on the installed standalone.
Both must be admitted on the standalone route and give the same answers."""
import argparse, sys, tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "tests"))
import test_startup_fixes_admission as t
p = argparse.ArgumentParser(); p.add_argument("new", type=Path); p.add_argument("control", type=Path)
p.add_argument("--gui", default="945f4e0a836c"); a = p.parse_args()
with tempfile.TemporaryDirectory(prefix="kui-admission-") as tmp:
    program = t.build(a.gui, "cc", tmp)
    (ni, new), (ci, old) = t.answers(program, a.new), t.answers(program, a.control)
t.require(t.admitted("standalone", old), "the installed standalone is not admitted: %r" % old)
t.require(t.admitted("standalone", new), "the RAM-map file is not admitted: %r" % new)
t.require(new == old, "answers differ: %r / %r" % (new, old))
print("PASS K-UI %s admits %s (build %s, CRC32 %s) on the standalone route as %s (build %s, CRC32 %s): %s" % (
    a.gui, a.new.name, ni["build"], ni["crc32"], a.control.name, ci["build"], ci["crc32"],
    " ".join("%s=%s" % (k, v.split(" ")[0]) for k, v in sorted(new.items()))))
