#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Test 93: the CD-music output on the original AUDIO64 drivers. The output,
unmodified, runs over sound memory as each AUDIO64-lineage image of the corpus
(the 18 standalone builds and the five MIDI/DA hybrids) leaves it after its
own start-up (tests/test_toy_cdda_output_audio64.c).

usage: test_toy_cdda_output_audio64.py HARNESS SOUND_FILES_JSON DRIVER_DIR

DRIVER_DIR holds the owner's files named by their SHA-256, as the CD-audio
sound-driver archive gives them; they are read and never copied (the memory a
start-up leaves goes to the harness through a pipe). Run with python3 -I. Needs
the unicorn and capstone packages, as tools/manatee_read.py does, whose ARM7
model this uses.

What the output takes from AUDIO64 is held, image by image, against what the
image's own code does on the model (docs/evidence/cdda-background-test-90/
console-2026-11-28/reading.md section 4, and Test 93's second reading),
nothing authored:
- its start-up, from cleared memory, reaches its idle loop, writes the ports'
  base word before the playing bytes (header word 0xE0: 0x00800000; the
  hybrids 0x00801800; 0 in the image), leaves the playing bytes of ports 62
  and 63 at 0, and names its command history 0xC800 (header word 0xD4);
- neither the start-up, 3,000,000 instructions of its idle loop nor 3,528 of
  its timer interrupts touch 0xD040..0xFFFF, the output's ring (fix A);
- every interrupt adds one to 0x18C; the start-up asks for timer A's
  interrupt in the first seven builds (SCIEB bit 6) and for none in the rest;
- its own group stop (command 0x9D, ports 62 and 63 in its masks) writes the
  first register of channels 63 and 62, key bit clear.
Then two minutes of play on the harness, the image's own group stop at the
first minute: a standalone build is admitted, its ring at 0xD040 with 12,160
frames a plane on channels 62 and 63, keyed on, keyed off by the stop and on
again, the output's reckoning within a few frames of the chip's (the chip at
the console's ratio to TMU0), and no read of the chip behind a card visit; a
hybrid is refused (PROOF, detail 2) with nothing written. One line an image
with its full SHA-256: the input inventory. (Built with LEND, Test 95, the
output keeps no account of 0x18C beside TMU0, the report's AT and TM: the
line says it is not kept.)

Fix A, over a movie library's fill: each standalone build started again from
sound memory as Spec Ops' sd library leaves it after a movie (0x44504D44 over
all 2 MiB, the image over 0..0x5160 with the rest of that span cleared, a zero
word at 0x30040), then 1,000 no-op commands (code 0x40) one at a time through
its queue at 0xB200, a timer interrupt after each; an access outside sound
memory is given a page of the fill (docs/evidence/cdda-h1/console-2026-12-08/
study/audio64-history/drv_hist.py). The check fails if any store lands in
0xD010..0xFFFF. One line a build: the history's index (0xB40C) after the
start-up, the stores into 0xD000..0xD00F by address and driver pc, and the
accesses outside sound memory. A build whose start-up does not run over the
fill, or that makes no store into 0xD000..0xD00F in the 1,000 commands (the
crossing not reached), is listed as not established and counted, not passed.

What rests on what: everything in sound memory is the image's own, written by
its start-up as run on the model. The model is not a console, and no host
command of a game's reaches the driver but the group stop sent here.
"""
import hashlib
import importlib.util
import json
import os
import struct
import subprocess
import sys

INTERRUPTS = 8 * 441
RING = (0xd040, 0x10000)
FILL = 0x44504d44
HISTORY_REACH = (0xd000, 0xd010)
COMMANDS = 1000
STANDALONE = (0x50, 0x5a)


def load_reader():
    path = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "tools", "manatee_read.py")
    spec = importlib.util.spec_from_file_location("manatee_read", path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def started(reader, image):
    """The image's start-up from cleared memory (what the AUDIO64 start-up
    needs: with the model's A5 fill it faults on a pointer it reads first)."""
    run = reader.Run(image)
    run.mu.mem_write(len(image), bytes(0x200000 - len(image)))
    run.touched["idle"] = set()
    run.touched["stop"] = set()
    if not run.go(0, 3000000) or run.fault:
        return None
    return run


def study(reader, image):
    """What the image shows by itself; None where the start-up did not run."""
    from unicorn.arm_const import UC_ARM_REG_PC
    le32 = reader.le32
    run = started(reader, image)
    if run is None:
        return None
    memory = bytes(run.mu.mem_read(0, RING[1]))
    facts = {"memory": memory, "ports": le32(image, 0xe0), "history": le32(image, 0xd4)}
    facts["base_image"] = le32(image, facts["ports"] - 4) if 4 <= facts["ports"] <= len(image) else None
    facts["base"] = le32(memory, facts["ports"] - 4)
    facts["bytes"] = memory[facts["ports"] + 62:facts["ports"] + 64]
    scieb = [v for phase, register, v in run.chip_writes if register == 0x289c]
    facts["scieb"] = scieb
    touched = set(run.touched["start"])
    pc = run.mu.reg_read(UC_ARM_REG_PC)
    run.phase = "idle"
    run.go(pc, 3000000)
    touched |= run.touched["idle"]
    run.phase = "timer"
    before = run.word(0x18c)
    taken = 0
    for _ in range(INTERRUPTS):
        if not run.interrupt(2) or not run.go(run.mu.reg_read(UC_ARM_REG_PC), 400) or run.fault:
            break
        taken += 1
    touched |= run.touched["timer"]
    facts["fiqs"] = taken
    facts["count"] = (run.word(0x18c) - before) & 0xffffffff
    facts["ring_touched"] = sorted(a for a in touched if RING[0] <= a < RING[1])
    # The image's own group stop of ports 62 and 63, from the state its
    # start-up left: the command in the first slot of its queue (0xB200),
    # its notify byte (0xB400) set, its idle loop run.
    stop = started(reader, image)
    stop.phase = "stop"
    stop.chip_writes.clear()
    stop.mu.mem_write(0xb200, struct.pack("<4I", 0x0000ff9d, 0xc0000000, 0, 0))
    stop.mu.mem_write(0xb400, b"\x01")
    stop.go(stop.mu.reg_read(UC_ARM_REG_PC), 400000)
    facts["stop"] = [(register >> 7, v) for phase, register, v in stop.chip_writes
                     if phase == "stop" and register < 0x2000 and not register & 0x7f]
    facts["stop_touched"] = sorted(a for a in stop.touched["stop"] if RING[0] <= a < RING[1])
    return facts


def over_fill(reader, image):
    """Fix A: the image started over a movie library's fill and sent 1,000
    no-op commands. Returns (established, facts)."""
    from unicorn import UC_HOOK_MEM_WRITE, UC_HOOK_MEM_READ_UNMAPPED, UC_HOOK_MEM_WRITE_UNMAPPED
    from unicorn.arm_const import UC_ARM_REG_PC
    run = reader.Run(image)
    run.mu.mem_write(len(image), struct.pack("<I", FILL) * ((reader.MEMORY - len(image)) // 4))
    if len(image) < 0x5160:
        run.mu.mem_write(len(image), bytes(0x5160 - len(image)))
    run.mu.mem_write(0x30040, bytes(4))
    command = [0]
    outside, reach, ring = [], [], []

    def on_unmapped(mu, access, address, size, value, data):
        page = address & ~0xfff
        mu.mem_map(page, 0x1000)
        mu.mem_write(page, struct.pack("<I", FILL) * 0x400)
        outside.append((command[0], address, "w" if access in (20, 21) else "r", mu.reg_read(UC_ARM_REG_PC)))
        return True

    def on_write(mu, access, address, size, value, data):
        if address < reader.MEMORY and address + size > HISTORY_REACH[0] and address < 0x10000:
            pc = mu.reg_read(UC_ARM_REG_PC)
            (reach if address + size <= HISTORY_REACH[1] else ring).append((command[0], address, pc))

    run.mu.hook_add(UC_HOOK_MEM_READ_UNMAPPED | UC_HOOK_MEM_WRITE_UNMAPPED, on_unmapped)
    run.mu.hook_add(UC_HOOK_MEM_WRITE, on_write)
    facts = {"outside": outside, "reach": reach, "ring": ring, "processed": 0}
    if not run.go(0, 3000000):
        facts["why"] = "the start-up did not run over the fill on the model"
        return False, facts
    run.fault = None
    facts["index"] = run.word(0xb40c)
    slot = 0xb200
    for n in range(1, COMMANDS + 1):
        command[0] = n
        run.mu.mem_write(slot, bytes([0x40, 0xff, 0, 0]) + bytes(12))
        run.mu.mem_write(0xb400, b"\x01")
        if not run.go(run.mu.reg_read(UC_ARM_REG_PC), 20000):
            facts["why"] = "the model stopped at command %d" % n
            return False, facts
        run.fault = None
        if run.mu.mem_read(slot, 1)[0] == 0:
            facts["processed"] += 1
            slot = 0xb200 + (slot - 0xb200 + 16) % 0x200
        if run.interrupt(2):
            run.go(run.mu.reg_read(UC_ARM_REG_PC), 400)
            run.fault = None
    facts["index_after"] = run.word(0xb40c)
    if not reach:
        facts["why"] = "no store into 0xD000..0xD00F in %d commands (%d taken): the crossing not reached" % (
            COMMANDS, facts["processed"])
        return False, facts
    return True, facts


def fill_line(facts):
    by = {}
    for n, address, pc in facts["reach"] + facts["ring"]:
        by.setdefault((address, pc), []).append(n)
    stores = ", ".join("%05x by pc %x %d times" % (a, pc, len(ns)) for (a, pc), ns in sorted(by.items())) or "none"
    seen = " ".join("%s@%08x(pc %x)" % (k, a, pc) for n, a, k, pc in facts["outside"][:6])
    return "index %s after the start-up, %d of %d commands taken; stores into 0xD000..0xFFFF: %s; %d accesses outside sound " \
        "memory%s" % ("%x" % facts["index"] if "index" in facts else "-", facts["processed"], COMMANDS, stores,
                     len(facts["outside"]), (": " + seen) if seen else "")


def main():
    harness, inventory, directory = sys.argv[1:4]
    reader = load_reader()
    entries = [e for e in json.load(open(inventory)) if e.get("family") in ("AUDIO64", "AUDIO64-MIDIDA")]
    lines, problems, missing = [], [], []
    fill_lines, fill_passed, fill_open = [], [], []
    admitted = refused = 0
    for entry in entries:
        key = entry["sha256"][:12]
        path = os.path.join(directory, entry["sha256"])
        if not os.path.isfile(path):
            missing.append(entry["sha256"])
            continue
        data = open(path, "rb").read()
        if hashlib.sha256(data).hexdigest() != entry["sha256"]:
            problems.append("%s: not the file the inventory names" % entry["sha256"])
            continue
        image = data[entry.get("image_offset", 0):]
        version = reader.le32(image, 0x20)
        label = entry["build_text"].split("Version")[-1].strip()
        # The MIDI/DA hybrids, and ARMCOM 1.69 (01 60, Windows CE discs) of
        # their layout, which is no build of AUDIO64's 1.80 or 1.90.
        hybrid = entry["family"] == "AUDIO64-MIDIDA"
        armcom = (version >> 8 & 255) not in STANDALONE
        facts = study(reader, image)
        why = []
        if facts is None:
            problems.append("%s: the image's start-up did not reach its loop from cleared memory" % key)
            continue
        if facts["base_image"] != 0:
            why.append("the ports' base word in the image is %s" % facts["base_image"])
        if facts["base"] != (0x00801800 if hybrid else 0x00800000):
            why.append("the ports' base word after start-up is %08x" % facts["base"])
        if facts["bytes"] != b"\0\0":
            why.append("the playing bytes of 62 and 63 after start-up are %s" % facts["bytes"].hex())
        if not hybrid and facts["history"] != 0xc800:
            why.append("header word 0xD4 is %x" % facts["history"])
        # (The hybrids' interrupts are their own, counted at 0x13418 and left
        # masked by their start-up on the model: not held here.)
        if not hybrid and (facts["fiqs"] != INTERRUPTS or facts["count"] != INTERRUPTS):
            why.append("%d interrupts taken, 0x18C moved %d" % (facts["fiqs"], facts["count"]))
        if not hybrid and facts["ring_touched"]:
            why.append("the start-up, idle loop or interrupts touched %x" % facts["ring_touched"][0])
        if len(facts["scieb"]) != 1:
            why.append("SCIEB written %d times by the start-up" % len(facts["scieb"]))
        counts = bool(facts["scieb"] and facts["scieb"][0] & 0x40)
        stop = dict(facts["stop"])
        if not hybrid:
            if [c for c, v in facts["stop"]] != [63, 62] or any(v & 0x4000 for c, v in facts["stop"]):
                why.append("the group stop wrote %s" % facts["stop"])
            if facts["stop_touched"]:
                why.append("the group stop touched %x" % facts["stop_touched"][0])
        if why:
            problems.append("%s %s" % (key, "; ".join(why)))
            lines.append("%s %s FAIL: %s" % (entry["sha256"], label, "; ".join(why)))
            continue
        stops = (0, 0) if hybrid else (stop.get(63, 0x8000), stop.get(62, 0x8000))
        done = subprocess.run([harness, "%d" % counts, "%d" % stops[0], "%d" % stops[1]],
                              input=facts["memory"], capture_output=True)
        if done.returncode:
            reason = done.stderr.decode("ascii", "replace").strip()
            problems.append("%s: %s" % (key, reason))
            lines.append("%s %s FAIL: %s" % (entry["sha256"], label, reason))
            continue
        r = dict(kv.split("=") for kv in done.stdout.decode("ascii").split())
        if int(r["version"], 16) != version or int(r["hash"], 16) != reader.date_hash(image):
            why.append("not the image's version bytes and date hash")
        if hybrid:
            # (A hybrid: PROOF, detail 2. ARMCOM: no family by its version
            # bytes, DRIVER, before its records are asked.)
            expected_why, expected_detail = ("1", "0") if armcom else ("4", "2")
            if r["phase"] != "3" or r["why"] != expected_why or r["detail"] != expected_detail or r["ring_stores"] != "0" or \
               r["register_stores"] != "0" or (armcom and r["family"] != "0"):
                why.append("phase %s, reason %s, detail %s, %s ring stores, %s register stores" % (
                    r["phase"], r["why"], r["detail"], r["ring_stores"], r["register_stores"]))
            text = ("refused: DRIVER, no family by its version bytes (its layout the hybrids', base word %08x), nothing written"
                    if armcom else "refused: PROOF, detail 2 (its ports' base word %08x), nothing written") % facts["base"]
            refused += 1
        else:
            if r["family"] != "5" or r["channels"] != "62,63" or r["ring"] != "0d040" or r["frames"] != "12160" or r["spare"] != "1":
                why.append("family %s, channels %s, ring %s of %s frames" % (r["family"], r["channels"], r["ring"], r["frames"]))
            # (A key-on of the output's, the image's group stop, and the
            # key-on again: each seen by the model's chip as both channels.)
            if r["phase"] != "2" or r["why"] != "0" or r["keys"] != "2" or r["key_ons"] != "4" or r["drops"] != "1" or r["restarts"] != "1":
                why.append("phase %s, reason %s, %s key-ons, %s channels keyed on, %s drops, %s restarts" % (
                    r["phase"], r["why"], r["keys"], r["key_ons"], r["drops"], r["restarts"]))
            for name in ("underruns", "clock_faults", "takes", "faults", "timeouts", "late"):
                if r[name] != "0":
                    why.append("%s %s" % (name, r[name]))
            if int(r["looks"]) < 6000 or int(r["worst"]) > 8:
                why.append("%s looks, the frames played reckoned %s out" % (r["looks"], r["worst"]))
            # (The report's AT: 0x18C beside TMU0, one for 44 frames where the
            # start-up asks for timer A's interrupt, none where it does not.
            # Test 95, LEND: not kept, the harness says "-".)
            kept = r["count"] != "-"
            expected = int(r["ticks"]) * 44100 * 1.002489 / 781250 / 44 if kept else 0
            if kept and counts and abs(int(r["count"]) - expected) > 3:
                why.append("0x18C moved %s against TMU0's %s ticks (%.0f expected)" % (r["count"], r["ticks"], expected))
            if kept and not counts and r["count"] != "0":
                why.append("0x18C moved %s with no interrupt asked for" % r["count"])
            text = ("ring %s of %s frames on channels %s; 2 minutes: key-on, the image's group stop (63=%04x 62=%04x) and "
                    "key-on again, %s looks, reckoning within %s frames; 0x18C %s [the image's own start-up and stop]" % (
                        r["ring"], r["frames"], r["channels"], stop.get(63, 0), stop.get(62, 0), r["looks"], r["worst"],
                        "not kept (SCIEB %02x)" % facts["scieb"][0] if not kept else
                        "+%s, one a 44 frames (SCIEB %02x)" % (r["count"], facts["scieb"][0]) if counts else
                        "still (SCIEB %02x)" % facts["scieb"][0]))
            admitted += 1
        lines.append("%s %s %08x: %s %s" % (entry["sha256"], label, version, text, "ok" if not why else "FAIL: " + "; ".join(why)))
        if why:
            problems.append("%s %s" % (key, "; ".join(why)))
        if not hybrid:
            established, fill = over_fill(reader, image)
            if fill["ring"]:
                problems.append("%s over the fill: %d stores into 0xD010..0xFFFF" % (key, len(fill["ring"])))
                verdict = "FAIL: stores into the ring"
            elif established:
                verdict = "ok"
                fill_passed.append(entry["sha256"])
            else:
                verdict = "not established: " + fill["why"]
                fill_open.append(entry["sha256"])
            fill_lines.append("%s %s over the fill: %s %s" % (entry["sha256"], label, fill_line(fill), verdict))
    print("\n".join(lines))
    print("\n".join(fill_lines))
    print("%d AUDIO64-lineage images listed, %d absent; %d admitted, %d refused" % (len(entries), len(missing), admitted, refused))
    print("over the fill (fix A): %d standalone builds run, %d passed, %d not established%s" % (
        len(fill_lines), len(fill_passed), len(fill_open), (": " + " ".join(sha[:12] for sha in fill_open)) if fill_open else ""))
    if missing:
        print("absent: " + " ".join(sha[:12] for sha in missing))
    if problems or missing:
        sys.exit("FAIL\n" + "\n".join(problems))
    print("PASS the output on every original AUDIO64 driver: the standalone builds admitted on channels 62 and 63 in "
          "0xD040..0xFFFF, keyed on again after their own group stop, by TMU0 corrected and under Rule F1; the hybrids and "
          "ARMCOM refused")


if __name__ == "__main__":
    main()
