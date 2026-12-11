#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Test 104 (WHOSE): the CD-music report tool (tools/toy_cdda_report.py) on the
rows CD T and CD TF, and on Test 103's reports, which have neither.

usage: test_toy_cdda_report_whose.py HARNESS STREAM_OUT

HARNESS (tests/test_toy_cdda_report_whose.c, built with the recipe's
switches) first checks the report's room with every counter at its widest,
then writes STREAM_OUT, a survey file whose slots hold the report the
production formatter writes for an authored memory of the game's spare
timers. Of each slot the tool must say what is listed below. Test 103's
console STREAM.TXT (docs/evidence/cdda-background-test-103/console-2026-12-05)
must still read as its recorded reports.txt, byte for byte, and say nothing
of the timers. Run from the repository root.
"""
import os
import subprocess
import sys

TOOL = os.path.join("tools", "toy_cdda_report.py")
BEFORE = os.path.join("docs", "evidence", "cdda-background-test-103", "console-2026-12-05")
# Test 105 (SHUT): Test 104's console reports must read as recorded too, and
# a harness built with the rule writes the windows' row, which the tool says
# in words.
TEST104 = os.path.join("docs", "evidence", "cdda-background-test-104", "console-2026-12-05")
SHUT = {
    "001": ["CD E OW ER WT BAD ST SRC", "25 0 2 5 0 1",
            "read-ahead windows (Test 105): 37 opened for ordinary reads, 0 given up for an error, 2 given up because "
            "a waiting read saw no growth for a quarter second; 5 sectors failed their check",
            "the rule: 0 windows that held nothing given up at a sector that failed twice as stored, the row at 0; "
            "the disc is a source of windows"],
    "002": ["3 3 0 6 33 0", "3 opened for ordinary reads, 3 given up for an error, 0 given up because",
            "the rule: 3 windows that held nothing given up at a sector that failed twice as stored, the row at 3; "
            "the rule has ended the windows for this session"],
    "003": ["13 12 4 97 21 1", "19 opened for ordinary reads, 18 given up for an error, 4 given up because",
            "the rule: 2 windows that held nothing given up at a sector that failed twice as stored, the row at 1; "
            "the disc is a source of windows"],
    "004": ["0 0 0 0 0 0", "the rule: 0 windows that held nothing given up at a sector that failed twice as stored, "
            "the row at 0; the disc is no source of windows: the rule ended them before these statistics began, or "
            "the disc never was one"],
}

WANTED = {
    "001": ["TEST 104", "CD T ON OFF ST LS COR CNT", "25 0 40 0 0 0", "CD TF A B", "80000001 20002",
            "the reader's timer (Test 104): 37 streams begun with a spare timer of the game's, 0 without one; a stream "
            "has had: TMU2; not taken again in this session: none",
            "timers let go: 0; waits under a timer that the clock ended: 0; entries of the timer's callback outside a "
            "wait: 0",
            "at the session's first stream start: start bits 01, priorities 0000; entries not the game's default: none; "
            "TMU1's control 0002, TMU2's 0002",
            "read-back marks: none"],
    "002": ["15 2 2301A464 405 12345 12000", "80001001 20002",
            "21 streams begun with a spare timer of the game's, 2 without one; a stream has had: TMU1 and TMU2; not "
            "taken again in this session: TMU2",
            "timers let go: 1; waits under a timer that the clock ended: 3; entries of the timer's callback outside a "
            "wait: 2",
            "the first let go: TMU2, a wait stood armed: under a wait its control was not the reader's; as the reader "
            "read it before writing anything: start bits 05, control 0004, reload 00012345, count 00012000",
            "start bits 01, priorities 0010; entries not the game's default: none; TMU1's control 0002, TMU2's 0002",
            "read-back marks: none"],
    "003": ["0 9 6 0 0 0", "83000007 220022",
            "0 streams begun with a spare timer of the game's, 9 without one; a stream has had: none; not taken again "
            "in this session: TMU1 and TMU2",
            "timers let go: 0;",
            "start bits 07, priorities 0000; entries not the game's default: TMU1 and TMU2; TMU1's control 0022, "
            "TMU2's 0022"],
    "004": ["FFFF FFFF FFFF1232 2203 FFFFFFFF 10", "FC001001 2",
            "65535 or more streams begun with a spare timer of the game's, 65535 or more without one; a stream has had: "
            "TMU1; not taken again in this session: TMU1",
            "timers let go: 255 or more; waits under a timer that the clock ended: 15 or more; entries of the timer's "
            "callback outside a wait: 15 or more",
            "the first let go: TMU1, no wait stood armed: outside a wait the timer was running; as the reader read it "
            "before writing anything: start bits 03, control 0022, reload FFFFFFFF, count 00000010",
            "start bits 01, priorities 0010; the vector base was not the admitted one, the entries not read; TMU1's "
            "control 0002, TMU2's 0000; the chosen timer's reload and count read all ones",
            "read-back marks: a control read back at arming was not 0022; a timer put back did not read back as found"],
}
# What a slot must not say.
NEVER = {"001": ["the first let go"], "003": ["the first let go"]}


def slots(text):
    found, name = {}, None
    for line in text.split("\n"):
        if line.startswith("==== SLOT "):
            name = line.split()[2]
            found[name] = []
        elif name:
            found[name].append(line)
    return found


# The serial route bound again (docs/cdda-sci-route-rebind-spec.md, 2.9): the
# tool's timers() on authored words. Bits 18 to 31 of the timers' fourth word
# give one new line, and only when they are not 0; the control is bits 8 to 17.
ROUTE = (
    (0x00000000 | 0x0022 << 8 | 0x01, ["control 0022"], ["the serial route"]),
    (1 << 21 | 0x0022 << 8 | 0x01, ["control 0022", "the serial route: bound again 1 time; no refusal"], []),
    (5 << 18, ["the serial route: bound again 0 times; first refusal: WORDS"], []),
    (2 << 21 | 3 << 18 | 0x0022 << 8, ["the serial route: bound again 2 times; first refusal: HALF"], []),
    (3 << 21 | 6 << 18, ["the serial route: bound again 3 times; stopped: VERIFY"], []),
    (2047 << 21 | 7 << 18, ["the serial route: bound again 2047 times; stopped: FULL"], []),
)


def route(problems):
    import contextlib
    import importlib.util
    import io
    spec = importlib.util.spec_from_file_location("toy_cdda_report", TOOL)
    tool = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(tool)
    for word, wanted, never in ROUTE:
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            tool.timers((1, 0, 1 << 16 | 1 << 8 | 1 << 12, word, 0, 0), None)
        text = out.getvalue()
        problems += ["timers %08X lacks: %s" % (word, w) for w in wanted if w not in text]
        problems += ["timers %08X says: %s" % (word, w) for w in never if w in text]


def main():
    harness, stream = sys.argv[1:3]
    done = subprocess.run([harness, stream], capture_output=True, text=True)
    if done.returncode:
        sys.exit("FAIL the report's harness: %s" % (done.stderr.strip() or done.stdout.strip()))
    print(done.stdout.strip())
    tool = subprocess.run([sys.executable, "-I", TOOL, stream], capture_output=True, text=True)
    if tool.returncode:
        sys.exit("FAIL the tool on the formatter's slots: %s" % tool.stderr.strip())
    found, problems = slots(tool.stdout), []
    shut = "TEST 105" in tool.stdout
    wanted_all = {name: [w.replace("TEST 104", "TEST 105") if shut else w for w in wanted] + (SHUT[name] if shut else [])
                  for name, wanted in WANTED.items()}
    if sorted(found) != sorted(WANTED):
        problems.append("slots %s, not %s" % (sorted(found), sorted(WANTED)))
    for name, wanted in wanted_all.items():
        text = "\n".join(found.get(name, []))
        problems += ["slot %s lacks: %s" % (name, w) for w in wanted if w not in text]
        problems += ["slot %s says: %s" % (name, w) for w in NEVER.get(name, []) if w in text]
        if not shut and "read-ahead windows (Test 105" in text:
            problems.append("slot %s says something of Test 105's row" % name)
    old = subprocess.run([sys.executable, "-I", TOOL, os.path.join(BEFORE, "STREAM.TXT")], capture_output=True)
    with open(os.path.join(BEFORE, "reports.txt"), "rb") as handle:
        recorded = handle.read()
    if old.returncode or old.stdout != recorded:
        problems.append("Test 103's console STREAM.TXT does not read as its recorded reports.txt")
    if b"the reader's timer" in old.stdout or b"CD T ON" in old.stdout:
        problems.append("Test 103's reports say something of the timers")
    for folder, number in ((TEST104, 104),):
        old = subprocess.run([sys.executable, "-I", TOOL, os.path.join(folder, "STREAM.TXT")], capture_output=True)
        with open(os.path.join(folder, "reports.txt"), "rb") as handle:
            recorded = handle.read()
        if old.returncode or old.stdout != recorded:
            problems.append("Test %d's console STREAM.TXT does not read as its recorded reports.txt" % number)
        if b"read-ahead windows (Test 105" in old.stdout:
            problems.append("Test %d's reports say something of Test 105's row" % number)
    route(problems)
    if problems:
        sys.exit("FAIL Test %d report tool:\n  " % (105 if shut else 104) + "\n  ".join(problems))
    print("PASS Test %d report tool: %d slots of the production formatter read in words (a timer kept; one let go "
          "under a wait and barred; no timer for a game that uses both; the marks and every count at its end); "
          "Test 103's console reports read as recorded, byte for byte, with nothing said of the timers; Test 104's "
          "read as recorded%s" % (105 if shut else 104, len(WANTED), "; Test 105's row of the windows read in words "
          "in each slot" if shut else "") + "; the serial route's re-binds and causes read in words, and nothing said "
          "of them while their bits are 0")


if __name__ == "__main__":
    main()
