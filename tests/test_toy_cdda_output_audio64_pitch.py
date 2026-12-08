#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Test 95 (LEND): the CD-music output on the original AUDIO64 drivers, each
image's own pitch commands for its idle port 62. The output, unmodified and
built as delivered with LEND, runs over sound memory as each standalone
AUDIO64 image of the corpus (its 18 builds) leaves it after its own start-up,
with the image's own group stop, as tests/test_toy_cdda_output_audio64.py
runs it; and here also with the words the image's own 0xAC and 0x98 write to
channel 62's pitch register (tests/test_toy_cdda_output_audio64.c).

usage: test_toy_cdda_output_audio64_pitch.py HARNESS SOUND_FILES_JSON DRIVER_DIR

DRIVER_DIR holds the owner's files named by their SHA-256, as the CD-audio
sound-driver archive gives them; they are read and never copied (the memory a
start-up leaves goes to the harness through a pipe, the pitch words as its
arguments). Run with python3 -I. Needs the unicorn and capstone packages, as
tools/manatee_read.py does, whose ARM7 model this uses.

The commands are the image's own code on that model, from the state its
start-up left. Only their packets are authored: port 62; 0x91, the port's
template from the default; 0x90, a 16-bit sample of 0x1000 bytes at 0x40000;
0xAC, the pitch set to OCT -1 and FNS 0x100; 0x98, the pitch bent by FNS
0x40 from the port's own. Of each image:
- 0x91 and 0x90 write no register of channels 62 and 63; 0xAC and 0x98 each
  write channel 62's pitch register (+0x18) once and nothing else of the two
  channels (0xAC's word (OCT << 11) | FNS, 0x98's that word bent from the
  port's template, which 0xAC set: the reading of every build's commands);
  none of the four writes a playing byte of ports 62 and 63, which stay 0.
Then two minutes of play on the harness, a heartbeat every frame of video
(13,021 ticks of TMU0), the image's group stop at the first minute:
- the 0xAC's word at 30 s, into a ring a second and more into its run: put
  back, the ring begun again, MV's low half 1, no start over spent;
- the 0x98's word half a second after the next key-on: the play lent (TAKE,
  detail 0x10; LOST's low byte 1), MV's high half that word (channel 62);
- the 0xAC's word before each of the 300 heartbeats behind that look (five
  seconds): lent throughout, each word a look of 62 found put back and the
  lent looks' only store, WR's high half 140 and more;
- back at the 60th look from the one that found the last word, which is
  that word's own or the next (RT's low half 1, the hold in its high half 58
  to 61 of 2^16 ticks);
- the ring keyed on four times, each of both planes at one strobe; no start
  over spent; the reckoning within 8 frames of the chip's; no read of the
  chip behind a card visit (Rule F1).
One line an image with its full SHA-256: the input inventory.

What rests on what: everything in sound memory, and the pitch words, are the
image's own code's on the model. The model is not a console: it applies no
pitch (a game's pitch, what it does to the sound, is the console's to say),
and no other host command of a game's reaches the driver.
"""
import hashlib
import importlib.util
import json
import os
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
PORT = 62
PITCH = 0x80 * PORT + 0x18      # (channel 62's pitch register in the chip's window)
OURS = (0x80 * 62, 0x80 * 64)   # (channels 62 and 63)
QUEUE, NOTIFY = 0xb200, 0xb400
SET = (0x100, 0xf, 0)           # 0xAC: FNS, OCT
BEND = (0x40, 0, 0)             # 0x98: FNS, OCT added to the port's own
WRITES = 300


def load_check():
    """Test 93's check of the same images: its study of an image's start-up
    and group stop, and its loader of tools/manatee_read.py."""
    spec = importlib.util.spec_from_file_location("test_toy_cdda_output_audio64",
                                                  os.path.join(HERE, "test_toy_cdda_output_audio64.py"))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def bent(word, fns, octave):
    """A pitch word bent: FNS added, its carry into OCT, OCT added (four bits)."""
    f = (word & 0x3ff) + (fns & 0x3ff)
    o = octave + (1 if f >= 0x400 else 0)
    return (((word >> 11) + o) & 15) << 11 | (f & 0x3ff)


def pitch_study(reader, image):
    """The image's own 0x91 and 0x90 for port 62, then its 0xAC and its 0x98
    for the idle port: their stores to channels 62 and 63 and to the two
    ports' playing bytes; None where the start-up did not run."""
    from unicorn.arm_const import UC_ARM_REG_PC

    class Run(reader.Run):
        def __init__(self, image):
            super().__init__(image)
            self.mu.mem_write(len(image), bytes(0x200000 - len(image)))
            for phase in ("idle", "setup", "set", "bend"):
                self.touched[phase] = set()
            self.watch = None
            self.ours = []              # (phase, register, value, size)
            self.byte_writes = []       # (phase, port, value)

        def on_write(self, mu, access, address, size, value, data):
            super().on_write(mu, access, address, size, value, data)
            if address >= 0x800000:
                register = address - 0x800000
                if OURS[0] <= register < OURS[1]:
                    self.ours.append((self.phase, register, value & ((1 << 8 * size) - 1), size))
                return
            if self.watch is not None:
                for at in range(max(address, self.watch), min(address + size, self.watch + 2)):
                    self.byte_writes.append((self.phase, 62 + at - self.watch, value >> 8 * (at - address) & 255))

    def send(run, pc, code, words, slot):
        run.mu.mem_write(QUEUE + 16 * slot, bytes([code, 0xff, PORT, 0]) + b"".join(struct.pack("<I", w) for w in words))
        run.mu.mem_write(NOTIFY, b"\x01")
        run.go(pc, 400000)
        return run.mu.reg_read(UC_ARM_REG_PC)

    run = Run(image)
    if not run.go(0, 3000000) or run.fault:
        return None
    ports = reader.le32(image, 0xe0)
    run.watch = ports + 62
    pc = run.mu.reg_read(UC_ARM_REG_PC)
    run.phase = "setup"
    pc = send(run, pc, 0x91, (0, 0, 0), 0)
    pc = send(run, pc, 0x90, (0x40000, 0x1000, 0), 1)
    run.phase = "set"
    pc = send(run, pc, 0xac, SET, 2)
    run.phase = "bend"
    send(run, pc, 0x98, BEND, 3)
    return {"ours": run.ours, "byte_writes": run.byte_writes, "bytes": bytes(run.mu.mem_read(ports + 62, 2)),
            "fault": run.fault}


def main():
    harness, inventory, directory = sys.argv[1:4]
    check = load_check()
    reader = check.load_reader()
    entries = [e for e in json.load(open(inventory)) if e.get("family") == "AUDIO64"]
    lines, problems, missing = [], [], []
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
        facts = check.study(reader, image)
        pitched = pitch_study(reader, image)
        why = []
        if facts is None or pitched is None or pitched["fault"]:
            problems.append("%s: the image's start-up or its commands did not run on the model" % key)
            lines.append("%s %s FAIL: the start-up or the commands did not run" % (entry["sha256"], label))
            continue
        # (What Test 93's check holds of the image, as it holds it.)
        if facts["base"] != 0x00800000 or facts["bytes"] != b"\0\0":
            why.append("the ports' base word %08x, the playing bytes of 62 and 63 %s after start-up" % (
                facts["base"], facts["bytes"].hex()))
        if [c for c, v in facts["stop"]] != [63, 62] or any(v & 0x4000 for c, v in facts["stop"]):
            why.append("the group stop wrote %s" % facts["stop"])
        # The image's own commands: 0x91 and 0x90 nothing of channels 62 and
        # 63; 0xAC and 0x98 each channel 62's pitch register once and nothing
        # else of them; no playing byte written, both still 0.
        words = {}
        for phase in ("setup", "set", "bend"):
            stores = [(register, value, size) for p, register, value, size in pitched["ours"] if p == phase]
            if phase == "setup":
                if stores:
                    why.append("0x91 and 0x90 wrote %s" % ["%04x=%x" % (r, v) for r, v, s in stores])
                continue
            if len(stores) != 1 or stores[0][0] != PITCH or stores[0][2] < 2:
                why.append("0x%s wrote %s" % ("AC" if phase == "set" else "98",
                                              ["%04x=%x (%d bytes)" % store for store in stores]))
                continue
            words[phase] = stores[0][1] & 0xffff
        if pitched["byte_writes"] or pitched["bytes"] != b"\0\0":
            why.append("a playing byte written %s, the bytes now %s" % (pitched["byte_writes"], pitched["bytes"].hex()))
        expected = {"set": (SET[1] & 15) << 11 | (SET[0] & 0x3ff)}
        expected["bend"] = bent(expected["set"], BEND[0], BEND[1])
        for phase, name in (("set", "0xAC"), ("bend", "0x98")):
            if phase in words and words[phase] != expected[phase]:
                why.append("%s's word %04x, not %04x" % (name, words[phase], expected[phase]))
        if why:
            problems.append("%s %s" % (key, "; ".join(why)))
            lines.append("%s %s FAIL: %s" % (entry["sha256"], label, "; ".join(why)))
            continue
        counts = bool(facts["scieb"] and facts["scieb"][0] & 0x40)
        stop = dict(facts["stop"])
        done = subprocess.run([harness, "%d" % counts, "%d" % stop[63], "%d" % stop[62], "%d" % words["set"],
                               "%d" % words["bend"]], input=facts["memory"], capture_output=True)
        if done.returncode:
            reason = done.stderr.decode("ascii", "replace").strip()
            problems.append("%s: %s" % (key, reason))
            lines.append("%s %s FAIL: %s" % (entry["sha256"], label, reason))
            continue
        r = dict(kv.split("=") for kv in done.stdout.decode("ascii").split())
        back, moved, lent = int(r["back"], 16), int(r["mv"], 16), int(r["wr"], 16)
        if int(r["version"], 16) != version or int(r["hash"], 16) != reader.date_hash(image):
            why.append("not the image's version bytes and date hash")
        if r["family"] != "5" or r["channels"] != "62,63" or r["ring"] != "0d040" or r["frames"] != "12160":
            why.append("family %s, channels %s, ring %s of %s frames" % (r["family"], r["channels"], r["ring"], r["frames"]))
        # (Key-ons: the output's first, after the 0xAC word, at the return
        # and after the group stop, each both channels; restarts, the 0xAC
        # word's and the stop's.)
        if r["phase"] != "2" or r["why"] != "0" or r["keys"] != "4" or r["key_ons"] != "8" or r["takes"] != "0" or \
           r["drops"] != "1" or r["restarts"] != "2" or r["mixed"] != "0" or r["rearms"] != "0":
            why.append("phase %s, reason %s, %s key-ons (%s channels keyed on, %s not both at one strobe), %s takes, %s drops, "
                       "%s restarts, %s starts over spent at the most" % (r["phase"], r["why"], r["keys"], r["key_ons"],
                                                                         r["mixed"], r["takes"], r["drops"], r["restarts"],
                                                                         r["rearms"]))
        if moved != words["bend"] << 16 | 1:
            why.append("MV %08x" % moved)
        if r["lends"] != "1" or r["lent_why"] != "6" or r["lent_detail"] != "10":
            why.append("%s plays lent, reason %s, detail 0x%s" % (r["lends"], r["lent_why"], r["lent_detail"]))
        found = lent >> 16
        if r["writes"] != str(WRITES) or found < 140 or (lent & 0xffff) < found or r["puts"] != str(found) or \
           r["lent_stores"] != "0":
            why.append("%s words written while lent, WR %08x, %s put back, %s other stores of the lent looks" % (
                r["writes"], lent, r["puts"], r["lent_stores"]))
        if back & 0xffff != 1 or not 58 <= back >> 16 <= 61 or r["lag"] not in ("0", "1") or r["return"] != "60":
            why.append("RT %08x, the last word found %s looks after it was written, back %s looks after that" % (
                back, r["lag"], r["return"]))
        for name in ("underruns", "clock_faults", "faults", "timeouts", "late"):
            if r[name] != "0":
                why.append("%s %s" % (name, r[name]))
        if int(r["looks"]) < 6000 or int(r["worst"]) > 8:
            why.append("%s looks, the frames played reckoned %s out" % (r["looks"], r["worst"]))
        text = ("0x91, 0x90: nothing of 62 and 63; 0xAC: 62's pitch %04x; 0x98: %04x; nothing else, bytes 0; 2 minutes: "
                "the 0xAC word at 30 s begun again, the 0x98 word lent (detail 0x10), MV %08x; %d words in 5 s, WR %08x, "
                "each found put back; back %s looks after the last (RT %08x), %s key-ons each of both planes at one strobe, "
                "the group stop (63=%04x 62=%04x), %s looks, reckoning within %s frames [the image's own start-up, commands "
                "and stop]" % (words["set"], words["bend"], moved, WRITES, lent, r["return"], back, r["keys"], stop[63],
                               stop[62], r["looks"], r["worst"]))
        lines.append("%s %s %08x: %s %s" % (entry["sha256"], label, version, text, "ok" if not why else "FAIL: " + "; ".join(why)))
        if why:
            problems.append("%s %s" % (key, "; ".join(why)))
    print("\n".join(lines))
    print("%d standalone AUDIO64 images listed, %d absent, %d not as expected" % (len(entries), len(missing), len(problems)))
    if missing:
        print("absent: " + " ".join(sha[:12] for sha in missing))
    if problems or missing:
        sys.exit("FAIL\n" + "\n".join(problems))
    print("PASS the output's lend on every original standalone AUDIO64 driver: each image's own 0xAC and 0x98 write channel "
          "62's pitch and nothing else of it; their words begin an old ring again with no start over spent, lend a young one, "
          "keep it lent while written and give it back a second after the last")


if __name__ == "__main__":
    main()
