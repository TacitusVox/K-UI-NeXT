#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The stop rules of docs/sci4-off-spec.md 12.3, read from this folder's
outputs (host checks and counts, not console results).

    python3 docs/evidence/sci4-off-build/stop_rules.py <folder>

Each rule is printed with what was found and "met" or "NOT MET". The digest
after each commit is printed by the commits themselves and is not in the
folder; it is listed for completeness. Exit 1 if a rule is not met."""
import json
import re
import sys
from pathlib import Path

folder = Path(sys.argv[1])
text = {name: (folder / name).read_text() for name in
        ("modules.txt", "sizes.txt", "unchanged.txt", "host.txt", "faults.txt", "admission.txt")}


def sizes(build):
    line = re.search(r"^%s\s+([\d,]+)\s+([\d,]+)\s+([\d,]+)\s" % build, text["sizes.txt"], re.M)
    return [int(value.replace(",", "")) for value in line.groups()]


def gate(directory):
    answer = re.search(r"tools/check_retail_loader_layout.py %s\):\n(\{.*\})" % re.escape(directory),
                       text["modules.txt"])
    return json.loads(answer.group(1))


code, bss, free = sizes("sci4")
today = sizes("today")[0]
sci4 = gate("build/retail-physical-sci4-test")
today_stack = gate("build/retail-physical-control-test")["resident_stacks"]["sci"]["conservative_bytes"]
stack = sci4["resident_stacks"]["sci"]["conservative_bytes"]
capture = sci4.get("sci3", {}).get("sci", {}).get("sci4_capture", {})
faults = re.search(r"^(\d+) of (\d+) deliberate faults caught", text["faults.txt"], re.M)
comparisons = len(re.findall(r"^SAME ", text["host.txt"], re.M))
differing = len(re.findall(r"^DIFF", text["host.txt"], re.M))
passed = len(re.findall(r"^PASS ", text["host.txt"], re.M))
failed = len(re.findall(r"^FAIL ", text["host.txt"], re.M))
modules = text["modules.txt"]
rules = [
    ("SCI4's SCI resident: code at most 10,388 bytes, and below today's %s" % format(today, ","),
     "%s" % format(code, ","), code <= 10388 and code < today),
    ("Free under the hook stack at least 760 bytes", format(free, ","), free >= 760),
    ("BSS 3,176 bytes", format(bss, ","), bss == 3176),
    ("The layout gate's stack sum at most today's %s" % format(today_stack, ","), format(stack, ","),
     stack <= today_stack),
    ("_capture at most 1,024 bytes and a leaf (the gate)",
     "%s bytes, leaf %s" % (capture.get("bytes"), capture.get("leaf")),
     bool(capture) and capture["bytes"] <= 1024 and capture["leaf"] is True),
    ("The control is Makefile.dc's module byte for byte, before and after the test builds",
     "yes" if ("identical: build/retail-physical/retail-physical.kui = build/retail-physical-control-test/retail-physical.kui"
               in modules and "identical: the ordinary module before and after the test builds" in modules) else "no",
     "identical: the ordinary module before and after the test builds" in modules and "DIFFERENT" not in modules),
    ("The Virtual VMU On test modules and stage 1's module rebuild to their recorded bytes",
     "%d of 3 identical" % text["unchanged.txt"].count("identical to the record:"),
     text["unchanged.txt"].count("identical to the record:") == 3 and "DIFFERENT" not in text["unchanged.txt"]),
    ("tests/run_sci3.sh: every comparison identical, every build's own checks pass",
     "%d identical, %d differ; %d pass, %d fail" % (comparisons, differing, passed, failed),
     comparisons == 10 and not differing and passed == 14 and not failed),
    ("tests/run_sci3_faults.sh: every fault caught",
     "%s of %s" % faults.groups() if faults else "no result", bool(faults) and faults.group(1) == faults.group(2)),
    ("tests/test_retail_package.py passes, the new fixtures included",
     re.search(r"Ran (\d+) tests", text["unchanged.txt"]).group(0),
     bool(re.search(r"Ran \d+ tests in [\d.]+s\n\nOK", text["unchanged.txt"]))),
    ("Both K-UI builds' own checks admit the three packaged modules",
     "%d of 6" % text["admission.txt"].count("  PASS "),
     text["admission.txt"].count("  PASS ") == 6 and "FAIL" not in text["admission.txt"]),
]
status = 0
for rule, found, met in rules:
    print("%-7s %-92s %s" % ("met" if met else "NOT MET", rule, found))
    status |= not met
print("(not in this folder) The reader-inputs digest after each commit: printed by each commit's check")
sys.exit(status)
