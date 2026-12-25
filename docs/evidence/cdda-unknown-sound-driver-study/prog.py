# SPDX-License-Identifier: GPL-3.0-only
"""prog.py : reads one of the four programs in place (B2_CORPUS=<the unpacked bundle>) for the scripts beside it. Program
bytes stay in memory: the scripts print addresses, sizes, file names and register values only."""
import json, os, struct
CORPUS = os.environ["B2_CORPUS"]
FOLDERS = {"ggx": "524-T-2402M-GUILTY-GEAR-X", "ggs": "525-6107937-GUILTY-GEAR-X-SAMPLE",
           "wsh": "1445-6107179-WHATS-SHENMUE", "idj": "574-T5703M-IDOL-JANSHI-WO-TSUKUTTYAOU"}
BASE = 0x8C010000


def inventory(name):
    inv = json.load(open(os.path.join(CORPUS, "games", FOLDERS[name], "startup-info.json")))["inventory"]
    inv = inv.get("files", inv) if isinstance(inv, dict) else inv
    return {f["path"].upper(): f["bytes"] for f in inv}


class P:
    def __init__(self, name):
        self.b = open(os.path.join(CORPUS, "games", FOLDERS[name], "1ST_READ.BIN"), "rb").read()
        self.base, self.end = BASE, BASE + len(self.b)
        self.h = struct.unpack("<%dH" % (len(self.b) // 2), self.b[:len(self.b) // 2 * 2])

    def r16(self, a):
        return self.h[(a - self.base) >> 1]

    def r32(self, a):
        return struct.unpack_from("<I", self.b, a - self.base)[0]

    def cstr(self, a, limit=80):
        o = (a & 0x1FFFFFFF | 0x80000000) - self.base
        if not 0 <= o < len(self.b):
            return None
        e = self.b.find(b"\0", o, o + limit)
        t = self.b[o:e if e >= 0 else o + limit]
        return t.decode() if len(t) >= 3 and all(32 <= c < 127 for c in t) else None

    def words(self, value):
        """every aligned word of the image that holds value"""
        out, p = [], struct.pack("<I", value & 0xFFFFFFFF)
        i = self.b.find(p)
        while i >= 0:
            if not i & 3:
                out.append(self.base + i)
            i = self.b.find(p, i + 1)
        return out

    def loads(self, literal, op=13, size=4):
        """every PC-relative load of a literal: mov.l (op 13, size 4) or mov.w (op 9, size 2)"""
        out = []
        for d in range(256):
            for x in ((literal - 4 - 4 * d, literal - 2 - 4 * d) if size == 4 else (literal - 4 - 2 * d,)):
                if self.base <= x < self.end - 1:
                    w = self.r16(x)
                    if w >> 12 == op and w & 255 == d:
                        out.append(x)
        return sorted(out)
