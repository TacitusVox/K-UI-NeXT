# SPDX-License-Identifier: GPL-3.0-only
"""Two counts over the regular boot programs (virtual VMU reservation study,
1 January 2027):
  rom_jump   code that loads the boot ROM's start address (A0000000) and
             jumps or calls through that register within 40 instructions:
             an exit that does not pass the menu vector K-UI owns;
  recopy     the routine that copies the system-call area back from the boot
             ROM (source A0001000, destination 8C001000, a count and a cache
             purge), and the ROM bytes its guard compares.
Reads private programs in place; writes counts and addresses only.
Usage: rom_exit_and_recopy.py CORPUS_DIR OUT_JSON"""
import json, sys, os
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import system_area_sweep as S
root = sys.argv[1]
index = json.load(open(os.path.join(root, "index.json")))
seen = set(); rows = []
for r in index:
    d = os.path.join(root, r["bundle"] + "__" + r["slug"])
    for f in r["files"]:
        if os.path.basename(f["name"]).upper() == "IP.BIN" or f["sha256"] in seen: continue
        seen.add(f["sha256"])
        data = open(os.path.join(d, f["name"].replace("/", "__")), "rb").read()
        hws = np.frombuffer(data[: len(data) // 2 * 2], dtype="<u2")
        words = np.frombuffer(data[: len(data) // 4 * 4], dtype="<u4")
        prog = np.frombuffer(data, dtype=np.uint8)
        idx = np.nonzero((hws >> 12) == 0xD)[0]
        pcs = idx * 2
        tgt = ((pcs + 4) & ~3) + (hws[idx] & 0xFF).astype(np.int64) * 4
        ok = tgt + 4 <= len(words) * 4
        vals = np.zeros(len(tgt), dtype=np.uint64); vals[ok] = words[(tgt[ok] // 4)]
        rom_jump = []
        for k in np.nonzero(ok & (vals == 0xA0000000))[0].tolist():
            pc = int(pcs[k]); rn = (int(hws[pc // 2]) >> 8) & 15
            if "jump-into" in S.classify(prog, pc, rn, len(data)): rom_jump.append(0x8C010000 + pc)
        recopy = []
        for k in np.nonzero(ok & (vals == 0xA0001000))[0].tolist():
            pc = int(pcs[k]); win = hws[pc // 2: pc // 2 + 14].tolist()
            # mov.l src,R1 ; mov.l dst,R2 ; mov.l count,R3 ; mov.l @R1+,R0 ; mov.l R0,@R2 ; dt R3 ; bf.s ; add #4,R2 ... ocbp @R2
            if len(win) >= 12 and (win[3] & 0xF00F) == 0x6006 and (win[4] & 0xF00F) == 0x2002 and 0x00A3 in [w & 0xF0FF for w in win]:
                def lit(i):
                    op = int(hws[i]); t = ((i * 2 + 4) & ~3) + (op & 0xFF) * 4
                    return int(words[t // 4])
                dst, count = lit(pc // 2 + 1), lit(pc // 2 + 2)
                guard = [("%04X" % int(x)) for x in hws[pc // 2 - 12: pc // 2].tolist()]
                recopy.append({"at": "%08X" % (0x8C010000 + pc), "destination": "%08X" % dst, "words": count, "guard_opcodes": guard})
        rows.append({"slug": r["slug"], "title": r.get("title"), "product": r.get("product"), "windows_ce": bool(r.get("windows_ce")),
                     "boot": f["name"], "rom_jump_sites": ["%08X" % a for a in rom_jump], "recopy": recopy})
json.dump({"schema": "kui.vmu-reservation-study.rom-exit-and-recopy.v1", "programs": rows}, open(sys.argv[2], "w"), indent=1)
nat = [x for x in rows if not x["windows_ce"]]; ce = [x for x in rows if x["windows_ce"]]
print("regular programs", len(nat), "with a jump through A0000000:", sum(1 for x in nat if x["rom_jump_sites"]))
print("Windows CE kernels", len(ce), "with a jump through A0000000:", sum(1 for x in ce if x["rom_jump_sites"]))
print("regular programs with the recopy routine:", sum(1 for x in nat if x["recopy"]), [x["title"] for x in nat if x["recopy"]])
for x in nat:
    if x["recopy"]: print("  ", x["title"], x["recopy"][0]["at"], x["recopy"][0]["destination"], hex(x["recopy"][0]["words"]), " ".join(x["recopy"][0]["guard_opcodes"])); break
import collections
print("rom jump site count per regular program:", dict(sorted(collections.Counter(min(len(x["rom_jump_sites"]), 5) for x in nat).items())))
