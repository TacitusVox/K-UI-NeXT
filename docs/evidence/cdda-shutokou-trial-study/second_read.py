# SPDX-License-Identifier: GPL-3.0-only
"""Shutokou Battle (Japan, trial): the second reader's additions to docs/cdda-shutokou-trial-study.md, read from the
owner's program in place: which race the player can start, when that race asks for a CD track, what the result menu
does, which disc commands ask for the music, what the game does with the drive's state, and round 88's line for the
sound driver file. Prints addresses and small numbers, never program bytes. A place that does not hold what the page
says stops the script.
usage: python3 -I second_read.py CORPUS TREE   (CORPUS holds games/)"""
import glob
import hashlib
import struct
import sys

BASE = 0x8C010000
folder = glob.glob(sys.argv[1] + "/games/1146-*")[0]
data = open(folder + "/1ST_READ.BIN", "rb").read()


def get(form, a):
    return struct.unpack_from("<" + form, data, a - BASE)[0]


def half(a):
    return get("H", a)


def literal(a):
    assert half(a) >> 12 == 0xD, hex(a)
    return get("I", (a + 4 & ~3) + 4 * (half(a) & 255))


def move(a, register):
    """The small number that the instruction at a moves into the register."""
    assert half(a) >> 8 == 0xE0 | register, hex(a)
    return half(a) & 255


def target(a):
    op = half(a)
    d, sign = (op & 0xFFF, 0x800) if op >> 12 == 0xA else (op & 255, 0x80)
    assert op >> 12 == 0xA or op >> 8 in (0x89, 0x8B), hex(a)
    return a + 4 + 2 * (d - 2 * sign if d & sign else d)


def choices(a):
    """A row of comparisons of R0 with small numbers: number -> where it goes."""
    out = {}
    while half(a) >> 8 == 0x88:
        near = half(a + 2) >> 8 == 0x89
        out[half(a) & 255] = target(a + 2) if near else target(a + 4)
        a = a + 4 if near else target(a + 2)
    return out


def called(value):
    """Every place in the program that calls this address: a load from a pool with a call or a jump through that
    register soon after, or a direct branch."""
    out = []
    for a in range(BASE, BASE + len(data) - 40, 2):
        op = half(a)
        if op >> 12 == 0xD and (a + 4 & ~3) + 4 * (op & 255) + 4 <= BASE + len(data) and literal(a) == value:
            for b in range(a + 2, a + 40, 2):
                if half(b) in (0x400B | op & 0xF00, 0x402B | op & 0xF00):
                    out.append(a)
                if half(b) & 0xF0FF in (0x400B, 0x402B) and out[-1:] == [a] or half(b) >> 8 == op >> 8:
                    break
        elif op >> 12 in (0xA, 0xB) and a + 4 + 2 * ((op & 0xFFF) - (op & 0x800) * 2) == value:
            out.append(a)
    return " ".join("%08X" % a for a in out) or "nowhere"


def show(row):
    return ", ".join("%d %08X" % x for x in sorted(row.items()))


print("== Which race the player can start")
print("title menu, line and where it goes:", show(choices(0x8C0411C2)))
print("  8C041224 only plays sound %d" % move(0x8C041226, 4))
print("next screen: a line other than 0 goes to %08X, which only plays sound %d" % (
    target(0x8C0416A0), move(0x8C0416B8, 4)))
print("  its line and the race mode set: 0 -> %d, 1 -> %d" % (move(0x8C0416FC, 0), move(0x8C0416FE, 0)))

print("\n== When the battle asks for a CD track")
assert literal(0x8C023CD6) == 0x8C013A62 and half(0x8C023CDC) == 0x430B
print("8C023CDC, only after more than %d frames, with half the cars' distance under %d and their speeds within %g; "
      "repeat %d" % (half(0x8C023D20), move(0x8C023CAA, 0), get("f", 0x8C023BA8), move(0x8C023CC6, 6)))
assert literal(0x8C023DB6) == 0x8C013B86 and target(0x8C013A82) == 0x8C013B60 and half(0x8C0239EE) >> 8 == 0x8B
print("  until then: the sound chip's sequence bank %d, number %d, which every request for a CD track stops (8C013B60)" % (
    move(0x8C023DB0, 4), move(0x8C023C3C, 5)))
print("  8C0239E2 sets the car's speed for the first %d frames; TV pictures to a frame (the start-up's R6): %d" % (
    half(0x8C023B64), move(0x8C010708, 6)))
assert get("I", 0x8C0A4130) == 0x8C0406A0 and literal(0x8C0407E0) == 0x8C013B86 and half(0x8C0407E2) == 0x6563
print("the title's set-up 8C0406A0 ends with a request to the sound chip too: bank %d, number %d" % (
    move(0x8C0407E4, 4), move(0x8C0407DE, 6)))
print("every place that asks for a CD track:", called(0x8C013A62))
assert target(0x8C019B1A) == 0x8C019B22 and half(0x8C019B1E) == 0x8803
print("  8C019B26 is the race's set-up: race modes 0 and 3 only, so not the battle (2) and not the demo (6)")
print("the pause menu stops the track (called at %s), and going on starts it over (called at %s)" % (
    called(0x8C013A86), called(0x8C013AA8)))
print("tracks, in turn: battle %s; finish %s; result menu %d" % (
    " ".join(str(get("I", 0x8C04D4E0 + 4 * k)) for k in range(2)),
    " ".join(str(get("I", 0x8C04D4E8 + 4 * k)) for k in range(3)), move(0x8C01A75E, 5)))

print("\n== The result menu (1 REPLAY, 2 END RACE, 3 FREE RUN, 4 NEXT STAGE, 5 RETRY)")
answers = choices(0x8C01A2A2)
print("answer and where it goes:", show(answers))
for mode in range(6):
    print("  race mode %d offers %s" % (mode, " ".join(str(get("H", 0x8C04D844 + 8 * mode + 2 * k)) for k in range(4))))
callers = []
for a in range(BASE, BASE + len(data) - 5, 2):
    if half(a) >> 12 == 0xD and (a + 4 & ~3) + 4 * (half(a) & 255) + 4 <= BASE + len(data) and literal(a) == 0x8C0226A0:
        call = 0x400B | half(a) & 0xF00
        callers += [b for b in range(a + 2, a + 18, 2) if half(b) == call]
print("the loader's second caller 8C0227AE is in 8C0226A0, which is called at", " ".join("%08X" % a for a in callers),
      "(inside answer 4: %s)" % all(answers[4] <= a < answers[5] for a in callers))
assert literal(0x8C01A584) == 0x8C013A62
print("answer 5 asks for the battle's track at once, at 8C01A590")

print("\n== The disc commands behind the music")
table, device = 0x8C10C5DC, literal(0x8C0B901C)
for name, cell, entry in (("play", 0x8C0A96C8, 40), ("pause", 0x8C0A9712, 48)):
    routine = get("I", table + move(cell, 0))
    sender = get("I", device + entry)
    command = next(half(a) & 255 for a in range(sender, sender + 40, 2) if half(a) >> 8 == 0xE4)
    print("%s: %08X, sent by %08X as command %d" % (name, routine, sender, command))
assert literal(0x8C013AF2) == literal(0x8C013A94) == 0x8C0A9708
assert literal(0x8C013AB8) == literal(0x8C013A70) == 0x8C0A96BE
print("the game ends a track with the second one; to go on after the pause menu (8C013AA8) it plays the same track anew")

print("\n== The drive's state")
assert target(0x8C010654) == 0x8C0104A8 and move(0x8C0104AA, 2) == 52
print("read at %s; the first is the main loop, once a frame, and keeps it at +52" % called(0x8C0A968E))
print("asked for anew at %s; the first is the main loop, once, when it is 0 or %d" % (
    called(0x8C0A96A6), half(0x8C0104DA) & 255))
assert get("I", table + move(0x8C0A9772, 0)) == 0x8C0A8B70
print("the others are the library's error handling and its tray check 8C0A8B70; calls of the tray check (8C0A9768): %s" % (
    called(0x8C0A9768)))
assert literal(0x8C01097E) == 0x8C012420 and literal(0x8C01242C) == 0x8C14BB50 and literal(0x8C0104CA) == 0x8C0AA0B8
errors = [(half(a) & 255) - 256 for a in (0x8C012422, 0x8C012428)]
print("the disc library's error call-back 8C012420 sets mask %d of the game's flags at 8C012432 for the errors %d and %d;\n"
      "  with it the main loop leaves for the console's menu at 8C0104CC" % (half(0x8C012430) & 255, *errors))

print("\n== The sound driver in round 88's run of every driver")
digest = hashlib.sha256(open(folder + "/SOUND/MANATEE.DRV", "rb").read()).hexdigest()
log = open(sys.argv[2] + "/docs/evidence/cdda-background-test-88/manatee-read.log")
line, = [x for x in log if x.startswith(digest)]
print(line.strip())
