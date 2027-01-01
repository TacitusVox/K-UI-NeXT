# SPDX-License-Identifier: GPL-3.0-only
"""Count, per regular boot program, the busy test of the controller driver:
    mov.l @(R0,Rctx),Rb ; mov.l @(0x18,Rb),R0 ; tst #1,R0
(the Maple register base comes out of the driver's context block, MDST is
read at base+0x18 and bit 0 is tested). Every driver family K-UI recognises
carries it (src/core/vmu_native_discovery*.c). The instruction before it
loads the context offset: into R0 in the older drivers ("context_r0"), into
R1 in the pd 2.02 form ("context_r1").

A count of an instruction form, not a proof that the code after it is the
consumer of the replies. Reads private programs in place and writes counts
only. Virtual VMU reservation study, 1 January 2027.
Usage: maple_gate_idiom.py CORPUS_DIR OUT_JSON"""
import json, sys, os, collections
import numpy as np
root = sys.argv[1]
index = json.load(open(os.path.join(root, "index.json")))
seen = set(); rows = []
for r in index:
    if r.get("windows_ce"): continue
    d = os.path.join(root, r["bundle"] + "__" + r["slug"])
    for f in r["files"]:
        if os.path.basename(f["name"]).upper() == "IP.BIN" or f["sha256"] in seen: continue
        seen.add(f["sha256"])
        data = open(os.path.join(d, f["name"].replace("/", "__")), "rb").read()
        hws = np.frombuffer(data[: len(data) // 2 * 2], dtype="<u2")
        forms = collections.Counter(); sites = []
        for i in np.nonzero(hws == 0xC801)[0].tolist():
            if i < 3: continue
            a, b, rd = int(hws[i - 3]), int(hws[i - 2]), int(hws[i - 1])
            if (rd & 0xFF0F) != 0x5006: continue
            rb = (rd >> 4) & 15
            if (b & 0xF00F) != 0x000E or ((b >> 8) & 15) != rb: continue
            forms["context_r%d" % ((a >> 8) & 15) if (a >> 12) == 9 else "context_other"] += 1
            sites.append("%08X" % (0x8C010000 + (i - 2) * 2))
        rows.append({"id": r["slug"], "title": r.get("title"), "product": r.get("product"), "boot": f["name"],
                     "sha256": f["sha256"], "forms": dict(forms), "sites": sites})
json.dump({"schema": "kui.vmu-reservation-study.maple-gate-idiom.v2", "programs": rows}, open(sys.argv[2], "w"), indent=1)
print("regular programs", len(rows))
print("with the busy test:", sum(1 for x in rows if x["forms"]))
print("forms (programs):", dict(collections.Counter(k for x in rows for k in x["forms"])))
print("sites per program:", dict(sorted(collections.Counter(len(x["sites"]) for x in rows).items())))
print("without it:", [(x["title"], x["boot"]) for x in rows if not x["forms"]])
