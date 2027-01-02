#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Each program's own start on the PC model: as it is, and with the rows of rows.py beside the reader's memory.

usage: GAMES=DIR[:DIR..] RECORDS=DIR[:DIR..] KUI_SH=DIR python3 -I model_rows.py MODEL WORK SCREENS ID [ID ..]
MODEL is the model of ../cdda-few-tracks-failures-2027-01-01 with model-compare.patch. WORK is a new, private folder.
GAMES holds the unpacked programs as ID-NAME/ (1ST_READ.BIN, IP.BIN, startup-info.json), RECORDS the .nvr records of
K-UI's launch check as ID-NAME/*. Pictures and sound indexes are the stand-ins of that round's standin.py. Here every
sound bank (.KAT) that is not on hand gets made-up bytes behind 64 zeros, so that the sound memory of two runs can be
compared. The untouched program runs alone: the model, unlike a reader, answers its reads into sound memory.
Printed for both runs: the disc reads, those whose target lies outside main memory, requests to the pool that got
nothing, screens and frames. Compared: the files in the order in which they are read, the whole sound memory at the end,
and the pictures (the checksum of every drawing list, each once, in order)."""
import glob
import hashlib
import json
import os
import random
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.dont_write_bytecode = True
import rows  # noqa: E402

LEASE, SCREEN = 0x47000, 1600000  # the reader's bytes in the game's pool; the model's steps for one screen
STANDIN = os.path.join(os.path.dirname(HERE), "cdda-few-tracks-failures-2027-01-01", "standin.py")


def find(var, pattern):
    return [f for d in os.environ[var].split(":") for f in glob.glob(os.path.join(d, pattern))][0]


def disc(i, work):
    """The disc list of the model: every file of the inventory, with a path where there is something to read."""
    d = find("GAMES", i + "-*")
    with open(os.path.join(d, "startup-info.json")) as f:
        info = json.load(f)
    first, second, last = (os.path.join(work, i + e) for e in (".disc0", ".disc1", ".disc"))
    with open(first, "w") as o:
        for t in info["tracks"]:
            print("track", t["number"], t["start_lba"], file=o)
        for f in info["inventory"]:
            if not f.get("flags", 0) & 2:  # directories are built by the model
                p = os.path.abspath(os.path.join(d, f["path"]))
                print(f["path"], f["lba"], f["bytes"], p if os.path.exists(p) else "", file=o)
    folder = os.path.join(work, "files" + i)
    subprocess.run([sys.executable, "-I", STANDIN, first, second, folder], check=True)
    with open(second) as f, open(last, "w") as o:
        for line in f.read().splitlines():
            p = line.split()
            if len(p) == 3 and p[0].upper().endswith(".KAT"):
                path = os.path.abspath(os.path.join(folder, p[0]))
                os.makedirs(os.path.dirname(path), exist_ok=True)
                with open(path, "xb") as k:
                    k.write((bytes(64) + random.Random(p[0]).randbytes(int(p[2])))[:int(p[2])])
                line += " " + path
            print(line, file=o)
    return last


def lines(name, key):
    with open(name) as f:
        for line in f:
            try:
                x = json.loads(line)
            except ValueError:
                continue
            if isinstance(x, dict) and key in x:
                yield x


def run(job):
    model, work, screens, i, changed = job
    d, n = find("GAMES", i + "-*"), os.path.join(work, i + ("new" if changed else "old"))
    p, data = rows.program(i)
    image = d + "/1ST_READ.BIN"
    if changed:
        image = n + ".bin"
        with open(image, "wb") as f:
            f.write(rows.patched(data, rows.rows(p, data)))
    with open(find("RECORDS", i + "-*/*"), "rb") as f:
        b = f.read()
    w = struct.unpack("<%dI" % (len(b) // 4), b[:len(b) // 4 * 4])
    allocate, release, after, size = w[177], w[178], w[188], w[190]
    e = dict(os.environ, EMU_DISC=os.path.join(work, i + ".disc"), EMU_GDLOG=n + ".gd", EMU_TALOG=n + ".ta",
             EMU_ALLOCLOG="%x,%x" % (allocate, release), EMU_TRACE="1", EMU_SND="12418:c,f8:43455845",
             EMU_SNDDUMP=n + ".snd")
    if changed:
        e["EMU_LEASE"] = "%x,%x,%x,%x,%x" % (after, allocate, release, size - LEASE - 0x40, LEASE)
    steps = str(screens * SCREEN)
    with open(n + ".out", "w") as out, open(n + ".err", "w") as err:
        subprocess.run([model, d + "/IP.BIN", image, steps, "8c000000", steps], env=e, stdout=out, stderr=err, timeout=900)
    log = next(lines(n + ".err", "alloc_log"))
    reads = [x for x in lines(n + ".gd", "command") if x["command"] in (16, 17) and "p" in x]
    seen = next(lines(n + ".err", "screens"))
    files = []
    for x in reads:
        name = (x.get("file") or "?").split("+")[0].split(" (")[0]
        if name not in files:
            files.append(name)
    with open(n + ".snd", "rb") as f:
        sound = f.read()
    pictures = []
    for x in lines(n + ".ta", "sum"):
        if x["sum"] not in pictures:
            pictures.append(x["sum"])
    return dict(reads=len(reads), sectors=sum(int(x["p"][1], 16) for x in reads), files=files, sound=sound,
                outside=[(x["file"].split("+")[0], x["p"][2]) for x in reads
                         if int(x["p"][2], 16) >> 24 not in (0xC, 0x8C, 0xAC)],
                nothing=sum(a["kind"] == "allocate" and not int(a["r0"], 16) for a in log["alloc_log"]),
                screens=seen["screens"], frames=seen["renders"], vertices=seen["vertices"], pictures=pictures,
                end="%s at %s" % (log["end"], log["pc"]))


def main():
    model, work, screens, idents = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2]), int(sys.argv[3]), sys.argv[4:]
    os.makedirs(work, exist_ok=True)
    for i in idents:
        disc(i, work)
    with ThreadPoolExecutor(int(os.environ.get("JOBS", "2"))) as pool:
        answers = list(pool.map(run, [(model, work, screens, i, c) for i in idents for c in (False, True)]))
    for i, old, new in zip(idents, answers[::2], answers[1::2]):
        print({**rows.PROGRAMS, **rows.NUMBERS}[i]["name"])
        for what, a in (("as it is, alone", old), ("with the rows, beside the reader", new)):
            banks = [f for f, _ in a["outside"]]
            print(f"  {what}: {a['reads']} reads, {a['sectors']} sectors, {len(banks)} reads outside main memory"
                  + (f" ({', '.join(dict.fromkeys(banks))})" if banks else "")
                  + f"; pool requests that got nothing: {a['nothing']}; {a['screens']} screens, {a['frames']} frames, "
                  f"{a['vertices']} vertices; {a['end']}")
        used = sum(1 for k in range(0, len(old["sound"]), 2048) if any(old["sound"][k:k + 2048]))
        apart = [k for k in range(0, len(old["sound"]), 4) if old["sound"][k:k + 4] != new["sound"][k:k + 4]]
        common = min(len(old["files"]), len(new["files"]))
        alike = sum(1 for a, b in zip(old["pictures"], new["pictures"]) if a == b)
        print(f"  sound memory at the end: {used} blocks of 2 KB in use, {len(apart)} longwords differ"
              + (f" (first {apart[0]:06X}, last {apart[-1]:06X})" if apart else "")
              + f", sha256 {hashlib.sha256(new['sound']).hexdigest()[:16]}")
        print(f"  files in the same order: {old['files'][:common] == new['files'][:common]} "
              f"({len(old['files'])} and {len(new['files'])}); drawing lists: {len(old['pictures'])} and "
              f"{len(new['pictures'])} different ones, {alike} the same at the same place", flush=True)


if __name__ == "__main__":
    main()
