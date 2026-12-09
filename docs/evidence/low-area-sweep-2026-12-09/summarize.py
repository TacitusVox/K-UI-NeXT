# SPDX-License-Identifier: GPL-3.0-only
"""Per-program summary of the low-area sweep (result.json from scan.py).
Writes identities, counts, addresses and opcodes only; no game bytes."""
import json, sys, collections
from pathlib import Path
BASE = 0x8C010000
r = json.load(open(sys.argv[1])); root = Path(sys.argv[2])

READ_BY_HAND = {
    "clears the area": {
        "464-": "8C0A4760 calls the byte fill 8C0B1994(8C004100, 0, 0x3F00); reached through the NUCLEAR record at 8C0DE134",
        "1026-": "8C010278..8C01027E: byte fill 8C09BE04(8C004000, 0, 0x4000) at start; then keeps its own data at 8C004000 and 8C006000",
        "1066-": "the same code as 1026 at the same addresses",
        "1068-": "the same code as 1026 at the same addresses",
    },
    "runs its own code there": {k: "8C010000..8C010014: copies AC010100..AC013FFF to AC004000..AC007EFF, then jmp AC004000 (first 40 bytes identical in all 13)"
        for k in ("1114-", "1117-", "1118-", "1121-", "1122-", "1125-", "1126-", "1127-", "1131-", "1376-", "1379-", "1445-", "1469-")},
    "calls AC004000 in code with no caller found": {k: "five functions call AC004000 unconditionally; no address word and no branch reaches their starts"
        for k in ("965-", "966-", "967-", "968-", "969-", "973-")},
    "calls AC004000 under a flag": {
        "458-": "calls AC004000 only when the word at 8C0E3DF4 is non-zero (who sets it: not checked)",
        "459-": "the same code as 458",
        "850-": "the same stub shape as 458 (its flag not read)",
    },
    "misread data or reads only": {
        "603-": "the 'loads' are a byte table at 8C098850.. misread as code",
        "757-": "words in data; the two 'calls' are data misread as code", "758-": "as 757", "759-": "as 757",
        "789-": "the 'load' at 8C01007E is inside a text string; the real start paints 8C00C000..8C00F3FF with 'SEGA'",
        "790-": "as 789", "791-": "as 789",
        "944-": "reads the byte at 8C004020 and compares it with 'K'; the later store goes to a computed address",
        "945-": "as 944",
        "951-": "8C0102B8..8C01030E: if SR bit 30, compares the code at AC004000 and AC008000 with brk/rts; read only. AC0072E0 is in graphics data",
        "1264-": "the AC004000 'argument' is a pointer table misread as code; its stub calls are skipped",
        "257-": "8C007800 is two packed halfwords (0x7800, 0x8C00) in a table stepping by 0x1400",
    },
}

def hand(oid):
    for cls, m in READ_BY_HAND.items():
        for k, note in m.items():
            if oid.startswith(k):
                return cls, note
    return None, None

def hw(d, a):
    o = a - BASE; return d[o] | d[o + 1] << 8

def stub_kind(d, at, jsr):
    pro = None
    for a in range(at, at - 26, -2):
        if hw(d, a) == 0x4F22: pro = a; break
    if pro is None: return "unclear"
    p1 = hw(d, pro - 4)
    if p1 >> 12 == 0xA:
        disp = p1 & 0xFFF; disp = disp - 0x1000 if disp & 0x800 else disp
        return "skipped" if pro + disp * 2 > jsr else "unclear"
    if p1 in (0x002B, 0x000B): return "dead"
    return "unclear"

rows = []; tally = collections.Counter()
for o in r:
    if not o["words"]: continue
    d = (root / o["id"] / o["boot"]).read_bytes()
    loaded = [w for w in o["words"] if w["loads"]]
    stubs = collections.Counter()
    for w in o["words"]:
        for l in w["loads"]:
            for u in l["uses"]:
                if u[0] == "jump-into" and w["value"] == "AC004000":
                    stubs[stub_kind(d, int(l["at"], 16), int(u[1], 16))] += 1
    reads_4020 = any(w["value"] == "8C004020" and w["loads"] for w in o["words"])
    cls, note = hand(o["id"])
    if not cls:
        if stubs and set(stubs) <= {"skipped", "dead"}: cls = "calls AC004000 only in skipped or dead stubs"
        elif stubs: cls = "UNREAD"
        elif any(l["uses"] for w in loaded for l in w["loads"]): cls = "reads only"
        else: cls = "words not used by code"
    tally[cls] += 1
    rows.append({"id": o["id"], "product": o["product"], "version": o["version"], "area": o["region"],
                 "boot": o["boot"], "bytes": o["bytes"], "crc32": o["crc32"], "sha256": o["sha256"],
                 "words": len(o["words"]), "words_loaded_by_code": len(loaded),
                 "values": sorted({w["value"] for w in o["words"]}),
                 "AC004000_call_sites": dict(stubs), "reads_8C004020": reads_4020,
                 "class": cls, "read_by_hand": note})
json.dump({"programs_scanned": len(r), "programs_with_words": len(rows),
           "classes": dict(tally), "programs": rows}, open(sys.argv[3], "w"), indent=1)
for k, v in tally.most_common(): print(v, k)
print("reads 8C004020:", sum(1 for x in rows if x["reads_8C004020"]))
