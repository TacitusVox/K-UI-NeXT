#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Test 94 (RETURN): the CD-music report tool (tools/toy_cdda_report.py) on
the rows it reads.

usage: test_toy_cdda_report.py HARNESS STREAM_OUT

HARNESS (tests/test_toy_cdda_report_slots.c, built with the recipe's
switches) writes STREAM_OUT, a survey file whose slots hold the report the
production formatter writes for an authored state of the output. Of each
slot the tool must spell out the RT row and the HB row without LV: the
ring's place by the family (MANATEE 2 0x16000; both MANATEE 1 and NAMIHEI
0x15000; AUDIO64 0xD000; with no family, not in the report), the returns
(not music heard), the holds in all and a time, the takes not followed by a
return with the family's reason, the levels as not kept, and the rings run
dry a minute of music. And Test 93's console STREAM.TXT
(docs/evidence/cdda-background-test-93/console-2026-11-29) must read as its
recorded reports.txt, byte for byte. Run from the repository root.
"""
import os
import subprocess
import sys

TOOL = os.path.join("tools", "toy_cdda_report.py")
EVIDENCE = os.path.join("docs", "evidence", "cdda-background-test-93", "console-2026-11-29")
RETURNS = ("(RT: each a second of both ports' playing bytes 0 passed in a lent play, the ring begun again; not that the "
           "music was heard again)")
LENT = "a pause, a new play or the save came first, or the play was still lent"
LOST = "the driver was lost or started again, which ends a lent play; the takes' family is not in the report"
END = "under this family a take is the play's end"
SPARE = "(the family's spare memory: RT has RING's place)"
EXPECTED = {
    "001": ["CD O ST V ID RT N", "CD O HB LONG TICK KB SKIP",
            "the output: playing; reason (the present silence's): none; family AUDIO64",
            "the ring: at 0x00D000 %s, 12224 frames a plane (277 ms); places taken 1; ADPCM in the driver's spare memory" % SPARE,
            "7 returns %s; the game held the channels 35.2 s in all before them (5.03 s a time), in whole steps of 83.9 ms; "
            "2 of 9 takes not followed by a return (%s)" % (RETURNS, LENT),
            "levels not kept (they follow from MX, the CD mixers)",
            "rings run dry 15 in 483.3 s of music: 1.86 a minute"],
    "002": ["the output: silent; reason (the present silence's): a channel taken (detail 0x1); family AUDIO64",
            "the ring: at 0x00D000 %s" % SPARE,
            "8 returns %s; the game held the channels 25.2 s in all before them (3.15 s a time), in whole steps of 83.9 ms; "
            "1 of 9 takes not followed by a return (%s)" % (RETURNS, LENT)],
    "003": ["family none",
            "the ring: at a place not in the report (RT has RING's place, and with no family the driver was lost or started "
            "again after the ring was placed), 12224 frames a plane",
            "2 returns %s; the game held the channels 2.5 s in all before them (1.26 s a time), in whole steps of 83.9 ms; "
            "7 of 9 takes not followed by a return (%s)" % (RETURNS, LOST)],
    "004": ["family MANATEE 2", "the ring: at 0x016000 %s, 8128 frames a plane" % SPARE,
            "0 returns %s; the game held the channels 0.0 s in all before them, in whole steps of 83.9 ms; 1 of 1 take not "
            "followed by a return (%s)" % (RETURNS, END), "rings run dry 0 in 483.3 s of music: 0.00 a minute"],
    "005": ["family MANATEE 1 from 1.01.37", "the ring: at 0x015000 %s" % SPARE, "1 of 1 take not followed by a return (%s)" % END],
    "006": ["family older MANATEE 1", "the ring: at 0x015000 %s" % SPARE, "1 of 1 take not followed by a return (%s)" % END],
    "007": ["family NAMIHEI", "the ring: at 0x015000 %s" % SPARE, "1 of 1 take not followed by a return (%s)" % END],
    "008": ["the output: off", "the ring: none placed; places taken 0",
            "0 returns %s; the game held the channels 0.0 s in all before them, in whole steps of 83.9 ms; 0 of 0 takes not "
            "followed by a return (%s)" % (RETURNS, LENT)],
}
# What no slot of Test 94's may print: the returns as music heard, the
# levels read from a row without them.
NEVER = ["the music came back", "levels 0"]


def slots(text):
    """The tool's output by slot: the lines from each launch on."""
    found, name = {}, None
    for line in text.split("\n"):
        if line.startswith("==== SLOT "):
            name = line.split()[2]
            found[name] = []
        elif name:
            found[name].append(line)
    return found


def main():
    harness, stream = sys.argv[1:3]
    problems = []
    subprocess.run([harness, stream], check=True)
    done = subprocess.run([sys.executable, "-I", TOOL, stream], capture_output=True, text=True)
    if done.returncode:
        sys.exit("FAIL the tool on the formatter's slots: %s" % done.stderr.strip())
    found = slots(done.stdout)
    if sorted(found) != sorted(EXPECTED):
        problems.append("slots %s, not %s" % (sorted(found), sorted(EXPECTED)))
    for name, wanted in sorted(EXPECTED.items()):
        text = "\n".join(found.get(name, []))
        for line in wanted:
            if line not in text:
                problems.append("slot %s: no %r" % (name, line))
        for line in NEVER:
            if line in text:
                problems.append("slot %s: %r" % (name, line))
    # Test 93's console file reads as it was recorded.
    recorded = open(os.path.join(EVIDENCE, "reports.txt")).read()
    again = subprocess.run([sys.executable, "-I", TOOL, os.path.join(EVIDENCE, "STREAM.TXT")], capture_output=True, text=True)
    if again.returncode or again.stdout != recorded:
        problems.append("Test 93's STREAM.TXT does not read as its reports.txt (%d of %d lines alike)" % (
            sum(a == b for a, b in zip(again.stdout.split("\n"), recorded.split("\n"))), recorded.count("\n")))
    if problems:
        sys.exit("FAIL\n" + "\n".join(problems))
    print("PASS the report tool: %d slots the formatter wrote, %d lines of the tool's held; Test 93's STREAM.TXT reads as "
          "its reports.txt (%d lines)" % (len(EXPECTED), sum(len(w) for w in EXPECTED.values()), recorded.count("\n")))


if __name__ == "__main__":
    main()
