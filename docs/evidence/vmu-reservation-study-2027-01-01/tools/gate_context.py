# SPDX-License-Identifier: GPL-3.0-only
"""Tally the instruction forms just before and after each busy-test site
(virtual VMU reservation study, 1 January 2027). Reads private programs in
place and prints counts of normalised forms on the terminal; its output was
read, not kept.
Usage: gate_context.py CORPUS_DIR"""
import json, sys, os, collections
import numpy as np
root = sys.argv[1]
index = json.load(open(os.path.join(root, "index.json")))
seen = set(); before = collections.Counter(); after = collections.Counter(); both = collections.Counter()
per = []
for r in index:
    if r.get("windows_ce"): continue
    d = os.path.join(root, r["bundle"] + "__" + r["slug"])
    for f in r["files"]:
        if os.path.basename(f["name"]).upper() == "IP.BIN" or f["sha256"] in seen: continue
        seen.add(f["sha256"])
        data = open(os.path.join(d, f["name"].replace("/", "__")), "rb").read()
        hws = np.frombuffer(data[: len(data) // 2 * 2], dtype="<u2")
        for i in np.nonzero(hws == 0xC801)[0].tolist():
            if i < 8 or i + 8 >= len(hws): continue
            a, b, rd = int(hws[i - 3]), int(hws[i - 2]), int(hws[i - 1])
            if (rd & 0xFF0F) != 0x5006: continue
            rb = (rd >> 4) & 15
            if (b & 0xF00F) != 0x000E or ((b >> 8) & 15) != rb: continue
            pre = tuple("%04x" % int(x) for x in hws[i - 7:i - 2])
            post = tuple("%04x" % int(x) for x in hws[i + 1:i + 6])
            # normalise displacements of mov.w/mov.l pc-relative loads and branches
            def norm(t):
                out = []
                for h in t:
                    v = int(h, 16)
                    if (v >> 12) in (9, 0xD): out.append("%xn..".replace("n", "%x" % ((v >> 8) & 15)) % (v >> 12))
                    elif (v >> 8) in (0x89, 0x8B, 0x8D, 0x8F): out.append("%02x.." % (v >> 8))
                    elif (v >> 12) in (0xA, 0xB): out.append("%x..." % (v >> 12))
                    else: out.append(h)
                return tuple(out)
            before[norm(pre)] += 1; after[norm(post)] += 1
            per.append((r["slug"], i, norm(pre), norm(post)))
print("sites", len(per))
print("BEFORE (5 instructions ending at the context-offset load):")
for k, v in before.most_common(14): print("  %4d  %s" % (v, " ".join(k)))
print("AFTER (5 instructions after tst #1,r0):")
for k, v in after.most_common(14): print("  %4d  %s" % (v, " ".join(k)))
