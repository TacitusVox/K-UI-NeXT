#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""NBA Showtime on the PC model for longer than model_rows.py, past its legal pages, and with pieces of its CD track.

usage: GAMES=DIR RECORDS=DIR python3 -I long_run.py MODEL MR WORK NAME SCREENS old|new [EMU_SAY=screen:start:end;...]
MODEL is model_rows.py's model; for EMU_SAY with model-say.patch. MR is the folder that model_rows.py worked in (028.disc and
028new.bin); WORK is a new, private folder. old: the program as it is, alone. new: with the rows, beside the reader's memory.
GEN_SEQ.ANI is not on the PC: a stand-in takes its place, the word that the program asks for at its start and then zeros.
EMU_SAY sets the three words that the game's own player entry sets (8C0E17E0), start and end counted from track 4's start; the
game's own code does the rest from its screen interrupt. The model answers "playing" until the piece's length has passed."""
import collections, glob, json, os, struct, subprocess, sys

LEASE, SCREEN, MAGIC = 0x47000, 1600000, 0x3703F1DE
model, mr, work, name, screens, which = sys.argv[1:7]
model, mr = os.path.abspath(model), os.path.abspath(mr)
game = [d for g in os.environ["GAMES"].split(":") for d in glob.glob(g + "/028-*")][0]
record = [d for g in os.environ["RECORDS"].split(":") for d in glob.glob(g + "/028-*/*.nvr")][0]
os.makedirs(work, exist_ok=True); os.chdir(work)
lines = open(mr + "/028.disc").read().splitlines()
with open("028.disc", "w") as out:
    for line in lines:
        part = line.split()
        if part[0] == "GEN_SEQ.ANI":
            with open("GEN_SEQ.ANI", "wb") as f: f.write(struct.pack("<I", MAGIC) + bytes(int(part[2]) - 4))
            line = " ".join(part[:3] + [os.path.abspath("GEN_SEQ.ANI")])
        print(line, file=out)
b = open(record, "rb").read(); w = struct.unpack("<%dI" % (len(b) // 4), b[:len(b) // 4 * 4])
allocate, release, after, size = w[177], w[178], w[188], w[190]
e = dict(os.environ, EMU_DISC="028.disc", EMU_GDLOG=name + ".gd", EMU_TALOG=name + ".ta", EMU_ALLOCLOG="%x,%x" % (allocate, release),
         EMU_TRACE="1", EMU_SND="12418:c,f8:43455845")
if which == "new": e["EMU_LEASE"] = "%x,%x,%x,%x,%x" % (after, allocate, release, size - LEASE - 0x40, LEASE)
e.update(a.split("=", 1) for a in sys.argv[7:])
steps = str(int(screens) * SCREEN)
with open(name + ".out", "w") as out, open(name + ".err", "w") as err:
    subprocess.run([model, game + "/IP.BIN", game + "/1ST_READ.BIN" if which == "old" else mr + "/028new.bin", steps, "8c000000", steps],
                   env=e, stdout=out, stderr=err, timeout=1800)


def rows(path):
    for line in open(path):
        try: x = json.loads(line)
        except ValueError: continue
        if isinstance(x, dict): yield x


reads, outside, files, since, pieces = 0, [], [], None, []
for x in rows(name + ".gd"):
    if x.get("command") in (16, 17) and "p" in x:
        reads += 1; f = (x.get("file") or "?").split("+")[0].split(" (")[0]
        if f not in files: files.append(f)
        if int(x["p"][2], 16) >> 24 not in (0x0C, 0x8C, 0xAC): outside.append(f)
    if "say" in x: pieces.append([x["say"], x["screen"], collections.Counter(), None]); continue
    if "piece_ended" in x: pieces[-1][3] = x["screen"]; continue
    if pieces and pieces[-1][3] is None and "p" in x:
        pieces[-1][2][x["command"]] += 1
        if x["command"] == 21: pieces[-1].append([int(v, 16) for v in x["p"][:3]])
print(name, which, "with" if which == "new" else "without", "the rows:", reads, "reads,", len(outside), "outside main memory", " ".join(sorted(set(outside))))
print("  files:", len(files), "in this order:", " ".join(files[3:]))
for x in rows(name + ".err"):
    if "screens" in x: print("  screens", x["screens"], "frames", x["renders"], "vertices", x["vertices"])
    if "alloc_log" in x:
        print("  pool requests", len(x["alloc_log"]), "that got nothing:", sum(a["kind"] == "allocate" and not int(a["r0"], 16) for a in x["alloc_log"]))
for say, screen, n, end, *play in pieces:
    print("  piece %d to %d, asked for at screen %d: command 21 with %s; questions for the position (34): %d; reads meanwhile: %d; over at screen %s"
          % (*say, screen, play, n[34], n[16] + n[17], end))
