#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Test 94 (RETURN): the CD-music report tool (tools/toy_cdda_report.py) on
the rows it reads; Test 95 (LEND): and on Test 95's.

usage: test_toy_cdda_report.py HARNESS STREAM_OUT

HARNESS (tests/test_toy_cdda_report_slots.c, built with the recipe's
switches) writes STREAM_OUT, a survey file whose slots hold the report the
production formatter writes for an authored state of the output. Of each
slot the tool must spell out the RT row and the HB row without LV: the
ring's place by the family (MANATEE 2 0x16000; both MANATEE 1 and NAMIHEI
0x15000; AUDIO64's from the frames, 0xD000 at 12,224 and, slot 010, fix A's
0xD040 at 12,160; with no family, not in the report), the returns
(not music heard), the holds in all and a time, the takes not followed by a
return with the family's reason, the levels as not kept, and the rings run
dry a minute of music. Built with LEND (Test 95), the slots are those rows
under LEND's (no places counted; a lent play's detail 0x10; the plays lent
beside the takes; the rings begun again split; MV, WR and the plays lent;
the heartbeats that visited no card; AT and TM not kept), and one more slot
lent for a pitch the game wrote. And Test 93's and Test 94's console
STREAM.TXT (docs/evidence/cdda-background-test-93/console-2026-11-29,
docs/evidence/cdda-background-test-94/console-2026-11-30) must each read as
its recorded reports.txt, byte for byte. Run from the repository root.
"""
import os
import subprocess
import sys

TOOL = os.path.join("tools", "toy_cdda_report.py")
EVIDENCE = (os.path.join("docs", "evidence", "cdda-background-test-93", "console-2026-11-29"),
            os.path.join("docs", "evidence", "cdda-background-test-94", "console-2026-11-30"))
RETURNS = ("(RT: each a second of both ports' playing bytes 0 passed in a lent play, the ring begun again; not that the "
           "music was heard again)")
LENT = "a pause, a new play or the save came first, or the play was still lent"
LOST = "the driver was lost or started again, which ends a lent play; the takes' family is not in the report"
END = "under this family a take is the play's end"
SPARE = "(the family's spare memory: RT has RING's place)"
MOVED = "a register the game moved"


def expected(lend):
    """The lines of each slot the tool must print: Test 94's rows, or with
    LEND Test 95's, where AUDIO64's takes and lent plays are counted
    together, the places are not counted, and slot 009 is LEND's own."""
    places = "places not counted (Test 95)" if lend else "places taken 1"
    takes = "lent plays" if lend else "takes"
    wanted = {
        "001": ["CD O ST V ID RT N", "CD O HB LONG TICK KB SKIP",
                "the output: playing; reason (the present silence's): none; family AUDIO64",
                "the ring: at 0x00D000 %s, 12224 frames a plane (277 ms); %s; ADPCM in the driver's spare memory" % (
                    SPARE, places),
                "7 returns %s; the game held the channels 35.2 s in all before them (5.03 s a time), in whole steps of "
                "83.9 ms; 2 of 9 %s not followed by a return (%s)" % (RETURNS, takes, LENT),
                "levels not kept (they follow from MX, the CD mixers)",
                "rings run dry 15 in 483.3 s of music: 1.86 a minute"],
        "002": ["the output: silent; reason (the present silence's): a channel taken (detail 0x1); family AUDIO64",
                "the ring: at 0x00D000 %s" % SPARE,
                "8 returns %s; the game held the channels 25.2 s in all before them (3.15 s a time), in whole steps of "
                "83.9 ms; 1 of 9 %s not followed by a return (%s)" % (RETURNS, takes, LENT)],
        "003": ["family none",
                "the ring: at a place not in the report (RT has RING's place, and with no family the driver was lost or "
                "started again after the ring was placed), 12224 frames a plane",
                "2 returns %s; the game held the channels 2.5 s in all before them (1.26 s a time), in whole steps of "
                "83.9 ms; 7 of 9 %s not followed by a return (%s)" % (RETURNS, takes, LOST)],
        "004": ["family MANATEE 2", "the ring: at 0x016000 %s, 8128 frames a plane" % SPARE,
                "0 returns %s; the game held the channels 0.0 s in all before them, in whole steps of 83.9 ms; 1 of 1 take "
                "not followed by a return (%s)" % (RETURNS, END), "rings run dry 0 in 483.3 s of music: 0.00 a minute"],
        "005": ["family MANATEE 1 from 1.01.37", "the ring: at 0x015000 %s" % SPARE,
                "1 of 1 take not followed by a return (%s)" % END],
        "006": ["family older MANATEE 1", "the ring: at 0x015000 %s" % SPARE, "1 of 1 take not followed by a return (%s)" % END],
        "007": ["family NAMIHEI", "the ring: at 0x015000 %s" % SPARE, "1 of 1 take not followed by a return (%s)" % END],
        "010": ["the output: playing; reason (the present silence's): none; family AUDIO64",
                "the ring: at 0x00D040 %s, 12160 frames a plane (276 ms)" % SPARE],
        "008": ["the output: off", "the ring: none placed; %s" % ("places not counted (Test 95)" if lend else "places taken 0"),
                "0 returns %s; the game held the channels 0.0 s in all before them, in whole steps of 83.9 ms; 0 of 0 %s "
                "not followed by a return (%s)" % (RETURNS, takes, LENT)],
    }
    if not lend:
        return wanted
    for name in ("001", "002", "003"):
        wanted[name].append("AT and TM (the driver's count beside TMU0) not kept (Test 95)")
    wanted["001"] += [
        "of the 15 rings begun again: 15 run dry, 0 for the clock, 0 for %s a second and more into the ring (no start "
        "over spent); the other 0 for a key dropped, a guard lost or bytes lost in a fill" % MOVED,
        "rings begun again for %s a second and more into the ring: 0; no pitch the game wrote found by a running look" % MOVED,
        "looks of a lent play with both ports idle: 0 (about 0.0 s at 60 a second); 0 of them found a pitch",
        "plays lent for %s within a second of the key-on of a ring begun again for a moved register: 0;" % MOVED,
        "heartbeats without a visit of the card's: 45482 of 45482",
        "rings lost to a guard 0; segments the card refused 0; heartbeats without the stack 0"]
    wanted["004"].append("the other 15 for a key dropped, a guard lost or bytes lost in a fill, or a register moved (a start "
                         "over spent)")
    wanted["009"] = [
        "the output: silent; reason (the present silence's): a channel taken (detail 0x10: lent for a register the "
        "game moved within a second of the key-on of a ring begun again for a moved register); family AUDIO64",
        "the ring: at 0x00D000 %s, 12224 frames a plane (277 ms); places not counted (Test 95); ADPCM in the driver's "
        "spare memory" % SPARE,
        "5 returns %s; the game held the channels 25.2 s in all before them (5.03 s a time), in whole steps of 83.9 ms; "
        "7 of 12 lent plays not followed by a return (%s)" % (RETURNS, LENT),
        "of the 91 rings begun again: 15 run dry, 0 for the clock, 76 for %s a second and more into the ring (no start "
        "over spent); the other 0 for a key dropped, a guard lost or bytes lost in a fill" % MOVED,
        "rings begun again for %s a second and more into the ring: 76; the last pitch word the running look found the "
        "game had written: 7800 on channel 63 (OCT -1, FNS 0: 22050 Hz)" % MOVED,
        "looks of a lent play with both ports idle: 360 (about 6.0 s at 60 a second); 150 of them found a pitch the game "
        "had written, put back (each look reads one of the two channels, in turn)",
        "plays lent for %s within a second of the key-on of a ring begun again for a moved register: 3; AT and TM "
        "(the driver's count beside TMU0) not kept (Test 95)" % MOVED,
        "heartbeats without a visit of the card's: 34653 of 45482 (mostly looks of a silent play while the drive played: "
        "about 578 s at 60 a second)",
        "rings lost to a guard 0; segments the card refused 0; heartbeats without the stack 0"]
    return wanted


# What no slot of Test 94's may print: the returns as music heard, the
# levels read from a row without them. (Test 95, LEND: nor anything of the
# counts it does not keep: the places, LD's least and longest wait, AT and
# TM, a pair of the table.)
NEVER = ["the music came back", "levels 0"]
NEVER_LEND = ["places taken", "the longest wait between two looks at a running ring", "AUDIO64's count of its interrupts",
              "the two clocks:", "a pair of the table"]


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
    # (The formatter's rows say which build wrote them: LEND's has MV and WR.)
    lend = "CD O MX MV L2 WR LOST" in done.stdout
    if lend == ("CD O MX LD L2 AT TM LOST" in done.stdout):
        problems.append("the slots hold %s of LEND's row and Test 94's" % ("both" if lend else "neither"))
    wanted = expected(lend)
    if sorted(found) != sorted(wanted):
        problems.append("slots %s, not %s" % (sorted(found), sorted(wanted)))
    for name, lines in sorted(wanted.items()):
        text = "\n".join(found.get(name, []))
        for line in lines:
            if line not in text:
                problems.append("slot %s: no %r" % (name, line))
        for line in NEVER + (NEVER_LEND if lend else []):
            if line in text:
                problems.append("slot %s: %r" % (name, line))
    # Tests 93's and 94's console files read as they were recorded.
    sizes = []
    for number, evidence in zip((93, 94), EVIDENCE):
        recorded = open(os.path.join(evidence, "reports.txt")).read()
        again = subprocess.run([sys.executable, "-I", TOOL, os.path.join(evidence, "STREAM.TXT")], capture_output=True,
                               text=True)
        if again.returncode or again.stdout != recorded:
            problems.append("Test %d's STREAM.TXT does not read as its reports.txt (%d of %d lines alike)" % (
                number, sum(a == b for a, b in zip(again.stdout.split("\n"), recorded.split("\n"))), recorded.count("\n")))
        sizes.append(recorded.count("\n"))
    if problems:
        sys.exit("FAIL\n" + "\n".join(problems))
    print("PASS the report tool: %d slots the formatter wrote (%s), %d lines of the tool's held; Test 93's and Test 94's "
          "STREAM.TXT read as their reports.txt (%d and %d lines)" % (
              len(wanted), "Test 95's rows, LEND" if lend else "Test 94's rows", sum(len(w) for w in wanted.values()),
              sizes[0], sizes[1]))


if __name__ == "__main__":
    main()
