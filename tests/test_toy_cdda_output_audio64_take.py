#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Test 94 (RETURN): the CD-music output on the original AUDIO64 drivers, each
image's own take of port 62 and its own end of it. The output, unmodified and
built as delivered with RETURN, runs over sound memory as each standalone
AUDIO64 image of the corpus (its 18 builds) leaves it after its own start-up,
with the image's own group stop, as tests/test_toy_cdda_output_audio64.py
runs it; and here also with the image's own one-shot on port 62 at 30 s,
which its own poll ends at 32 s (tests/test_toy_cdda_output_audio64.c).

usage: test_toy_cdda_output_audio64_take.py HARNESS SOUND_FILES_JSON DRIVER_DIR

DRIVER_DIR holds the owner's files named by their SHA-256, as the CD-audio
sound-driver archive gives them; they are read and never copied (the memory a
start-up leaves goes to the harness through a pipe, the take's register
values as its arguments). Run with python3 -I. Needs the unicorn and capstone
packages, as tools/manatee_read.py does, whose ARM7 model this uses.

The take is the image's own code on that model, from the state its start-up
left, with the execute bit of a channel's first register reading back as 0
(as MAME and flycast keep it). Only the commands' packets are authored: port
62, a 16-bit sample of 0x1000 bytes at 0x40000, played once.
- 0x91 sets port 62's template from the default and 0x90 the sample; then
  0x93 plays it: the port's playing byte (header word 0xE0, + 62) set to
  0xFF before any register, and channel 62's first register written twice,
  each with the execute bit, its key bit clear and then set.
- The image's poll, with the channel's position (CA, read behind the monitor
  select) moving, ends nothing; with it standing, it writes that register
  once without the execute bit and with the key bit clear (no strobe: the
  chip goes on with the channel keyed), and then the byte 0.
Then two minutes of play on the harness, a heartbeat every frame of video
(13,021 ticks of TMU0): the take at 30 s, the poll's end at 32 s, the image's
group stop at the first minute. Of each image: the play silent from the
take (TK 1), nothing stored to a channel whose port plays, the music given
back at the 60th heartbeat from the poll's end, its own the first (RT's low
half 1): a second from the last look that found the byte the game's, to
within a heartbeat (no hold-off would give it back at the first; 0.95 s at
the 57th, 1.05 s at the 63rd); the game's hold of two seconds in RT's high
half (22 to 24 of 2^16 ticks), the ring keyed on three times, each with
both planes at one strobe (each AUDIO64 key-on begins, as the image's own
0x93 does, with both keyed off by one strobe: without it the image's
channel, keyed in the chip since its 0x93, would not start again), the
reckoning within 8 frames of the chip's, and no read of the chip behind a
card visit. One line an image with its full SHA-256: the input inventory.

What rests on what: everything in sound memory, every value written to the
channel and to the byte, is the image's own code's on the model. The model
is not a console, and no other host command of a game's reaches the driver.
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
REGISTER0 = 0x80 * PORT     # (channel 62's first register in the chip's window)
QUEUE, NOTIFY = 0xb200, 0xb400
CA = 0x2814                 # the monitored channel's position


def load_check():
    """Test 93's check of the same images: its study of an image's start-up
    and group stop, and its loader of tools/manatee_read.py."""
    spec = importlib.util.spec_from_file_location("test_toy_cdda_output_audio64",
                                                  os.path.join(HERE, "test_toy_cdda_output_audio64.py"))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def take_study(reader, image):
    """The image's own 0x93 on port 62 and its poll's end of it; None where
    the start-up did not run."""
    from unicorn.arm_const import UC_ARM_REG_PC

    class Run(reader.Run):
        def __init__(self, image):
            super().__init__(image)
            self.mu.mem_write(len(image), bytes(0x200000 - len(image)))
            for phase in ("idle", "take", "poll"):
                self.touched[phase] = set()
            self.watch = None
            self.byte_writes = []       # (the chip's writes before it, the value)
            self.ca = 0
            self.ca_moves = True

        def on_write(self, mu, access, address, size, value, data):
            super().on_write(mu, access, address, size, value, data)
            if address >= 0x800000:
                register = address - 0x800000
                if register < 0x2000 and not register & 0x7f:
                    self.registers[register] = value & 0x7fff
                return
            if self.watch is not None and address <= self.watch < address + size:
                self.byte_writes.append((len(self.chip_writes), value >> 8 * (self.watch - address) & 255))

        def on_read(self, mu, access, address, size, value, data):
            if address == 0x800000 + CA:
                if self.ca_moves:
                    self.ca = (self.ca + 1) & 0xffff
                mu.mem_write(address, struct.pack("<I", self.ca)[:size])
                return
            super().on_read(mu, access, address, size, value, data)

    def send(run, pc, code, words, slot):
        run.mu.mem_write(QUEUE + 16 * slot, bytes([code, 0xff, PORT, 0]) + b"".join(struct.pack("<I", w) for w in words))
        run.mu.mem_write(NOTIFY, b"\x01")
        run.go(pc, 400000)
        return run.mu.reg_read(UC_ARM_REG_PC)

    run = Run(image)
    if not run.go(0, 3000000) or run.fault:
        return None
    ports = reader.le32(image, 0xe0)
    pc = run.mu.reg_read(UC_ARM_REG_PC)
    run.phase = "take"
    pc = send(run, pc, 0x91, (0, 0, 0), 0)
    pc = send(run, pc, 0x90, (0x40000, 0x1000, 0), 1)
    run.chip_writes.clear()
    run.watch = ports + PORT
    pc = send(run, pc, 0x93, (0, 0, 0), 2)
    take = [(i, v) for i, (phase, register, v) in enumerate(run.chip_writes) if register == REGISTER0]
    byte_take = list(run.byte_writes)
    # The poll with the position moving, then standing.
    run.phase = "poll"
    written, bytes_written = len(run.chip_writes), len(run.byte_writes)
    run.go(pc, 200000)
    moving = [v for phase, register, v in run.chip_writes[written:] if register == REGISTER0]
    moving_bytes = run.byte_writes[bytes_written:]
    run.ca_moves = False
    written, bytes_written = len(run.chip_writes), len(run.byte_writes)
    run.go(run.mu.reg_read(UC_ARM_REG_PC), 1500000)
    end = [(i, v) for i, (phase, register, v) in enumerate(run.chip_writes) if i >= written and register == REGISTER0]
    return {"take": take, "byte_take": byte_take, "moving": moving, "moving_bytes": moving_bytes, "end": end,
            "byte_end": run.byte_writes[bytes_written:], "byte_now": run.mu.mem_read(ports + PORT, 1)[0],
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
        taken = take_study(reader, image)
        why = []
        if facts is None or taken is None or taken["fault"]:
            problems.append("%s: the image's start-up or its take did not run on the model" % key)
            lines.append("%s %s FAIL: the start-up or the take did not run" % (entry["sha256"], label))
            continue
        # (What Test 93's check holds of the image, as it holds it.)
        if facts["base"] != 0x00800000 or facts["bytes"] != b"\0\0":
            why.append("the ports' base word %08x, the playing bytes of 62 and 63 %s after start-up" % (
                facts["base"], facts["bytes"].hex()))
        if [c for c, v in facts["stop"]] != [63, 62] or any(v & 0x4000 for c, v in facts["stop"]):
            why.append("the group stop wrote %s" % facts["stop"])
        # The image's own take: the byte first, then the first register twice
        # with the execute bit, key bit clear and then set; the poll's end
        # only once the position stands, without the execute bit and with the
        # key bit clear, and the byte 0 behind it.
        values = [v for i, v in taken["take"]]
        first = taken["byte_take"][0] if taken["byte_take"] else None
        if first is None or first[1] != 0xff or (taken["take"] and first[0] > taken["take"][0][0]):
            why.append("0x93's playing byte %s, not 0xFF before the register" % (taken["byte_take"],))
        if len(values) != 2 or not all(v & 0x8000 for v in values) or values[0] & 0x4000 or not values[1] & 0x4000:
            why.append("0x93's first-register values %s" % ["%04x" % v for v in values])
        if taken["moving"] or taken["moving_bytes"]:
            why.append("the poll ended a one-shot whose position moves (%s)" % ["%04x" % v for v in taken["moving"]])
        ends = [v for i, v in taken["end"]]
        last = taken["byte_end"][-1] if taken["byte_end"] else None
        if len(ends) != 1 or ends[0] & 0xc000 or last is None or last[1] != 0 or last[0] <= taken["end"][0][0] or \
           taken["byte_now"] != 0:
            why.append("the poll's end %s, its byte %s" % (["%04x" % v for v in ends], taken["byte_end"]))
        if why:
            problems.append("%s %s" % (key, "; ".join(why)))
            lines.append("%s %s FAIL: %s" % (entry["sha256"], label, "; ".join(why)))
            continue
        counts = bool(facts["scieb"] and facts["scieb"][0] & 0x40)
        stop = dict(facts["stop"])
        done = subprocess.run([harness, "%d" % counts, "%d" % stop[63], "%d" % stop[62],
                               "%d" % values[0], "%d" % values[1], "%d" % ends[0]], input=facts["memory"], capture_output=True)
        if done.returncode:
            reason = done.stderr.decode("ascii", "replace").strip()
            problems.append("%s: %s" % (key, reason))
            lines.append("%s %s FAIL: %s" % (entry["sha256"], label, reason))
            continue
        r = dict(kv.split("=") for kv in done.stdout.decode("ascii").split())
        back = int(r["back"], 16)
        if int(r["version"], 16) != version or int(r["hash"], 16) != reader.date_hash(image):
            why.append("not the image's version bytes and date hash")
        if r["family"] != "5" or r["channels"] != "62,63" or r["ring"] != "0d000" or r["frames"] != "12224":
            why.append("family %s, channels %s, ring %s of %s frames" % (r["family"], r["channels"], r["ring"], r["frames"]))
        # (Key-ons: the output's first, its return's and its own after the
        # group stop, each both channels; and the image's own, of 62.)
        if r["phase"] != "2" or r["why"] != "0" or r["keys"] != "3" or r["key_ons"] != "7" or r["takes"] != "1" or \
           r["drops"] != "1" or r["restarts"] != "1" or r["mixed"] != "0":
            why.append("phase %s, reason %s, %s key-ons (%s channels keyed on, %s not both at one strobe), %s takes, %s drops, "
                       "%s restarts" % (r["phase"], r["why"], r["keys"], r["key_ons"], r["mixed"], r["takes"], r["drops"],
                                        r["restarts"]))
        if back & 0xffff != 1 or not 22 <= back >> 16 <= 24:
            why.append("RT %08x" % back)
        if r["gap"] != "60":
            why.append("given back at heartbeat %s from the poll's end, not the 60th" % r["gap"])
        for name in ("underruns", "clock_faults", "faults", "timeouts", "late"):
            if r[name] != "0":
                why.append("%s %s" % (name, r[name]))
        if int(r["looks"]) < 6000 or int(r["worst"]) > 8:
            why.append("%s looks, the frames played reckoned %s out" % (r["looks"], r["worst"]))
        text = ("0x93: byte FF, then 62's first register %04x and %04x; the poll's end %04x, then byte 0; 2 minutes: taken at "
                "30 s, back at heartbeat %s from 32 s (RT %08x), %s key-ons each of both planes at one strobe, the group stop "
                "(63=%04x 62=%04x), %s looks, reckoning within %s frames [the image's own start-up, take, end and stop]" % (
                    values[0], values[1], ends[0], r["gap"], back, r["keys"], stop[63], stop[62], r["looks"], r["worst"]))
        lines.append("%s %s %08x: %s %s" % (entry["sha256"], label, version, text, "ok" if not why else "FAIL: " + "; ".join(why)))
        if why:
            problems.append("%s %s" % (key, "; ".join(why)))
    print("\n".join(lines))
    print("%d standalone AUDIO64 images listed, %d absent, %d not as expected" % (len(entries), len(missing), len(problems)))
    if missing:
        print("absent: " + " ".join(sha[:12] for sha in missing))
    if problems or missing:
        sys.exit("FAIL\n" + "\n".join(problems))
    print("PASS the output's return on every original standalone AUDIO64 driver: each image's own one-shot on port 62 "
          "takes the play, its own poll's end gives the channels back a second later, both planes keyed on at one strobe")


if __name__ == "__main__":
    main()
