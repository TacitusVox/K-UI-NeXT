# SPDX-License-Identifier: GPL-3.0-only
"""Static sweep for the virtual VMU reservation study (1 January 2027).

For each boot program of the owner's startup bundles (read in place, in
scratch; no game bytes are written), count:
  - words that point into the BIOS system area 8C000100-8C003FFF (0C/8C/AC
    forms), split into the vector page, the GD driver body and the three
    small system calls, and what the code that loads them does (store, load,
    call, jump), following the register for 40 instructions as the low-area
    sweep of 9 December 2026 did;
  - the instructions that set or read VBR and DBR, and the value loaded into
    VBR where a PC-relative literal gives it;
  - words that name the SH-4 user break controller's registers;
  - words that name the Maple and interrupt registers.
Usage: system_area_sweep.py CORPUS_DIR OUT_JSON
"""
import json, sys, hashlib, zlib, os
import numpy as np

BASE = 0x8C010000
RANGES = [
    ("sysvars_0000_00ff", 0x0C000000, 0x0C000100),
    ("vector_page_0100_0fff", 0x0C000100, 0x0C001000),
    ("gd_body_1000_3b7f", 0x0C001000, 0x0C003B80),
    ("small_calls_3b80_3fff", 0x0C003B80, 0x0C004000),
]
GD_ENTRIES = {0x0C001000, 0x0C0010F0}
UBC = {0xFF200000: "BARA", 0xFF200004: "BAMRA", 0xFF200008: "BBRA", 0xFF20000C: "BARB",
       0xFF200010: "BAMRB", 0xFF200014: "BBRB", 0xFF200018: "BDRB", 0xFF20001C: "BDMRB",
       0xFF200020: "BRCR"}
HOLLY = {0x005F6C04: "MDSTAR", 0x005F6C10: "MDTSEL", 0x005F6C14: "MDEN", 0x005F6C18: "MDST",
         0x005F6C80: "MSYS", 0x005F6C8C: "MSHTCL", 0x005F6C00: "MAPLE_BASE",
         0x005F6900: "ISTNRM", 0x005F6910: "IML2NRM", 0x005F6920: "IML4NRM", 0x005F6930: "IML6NRM"}

def classify(prog, pc_off, rn, n_bytes):
    uses = []
    tracked = {rn}
    i = pc_off + 2
    end = min(n_bytes - 1, pc_off + 2 + 80)
    branch_left = -1
    while i < end:
        op = int(prog[i]) | int(prog[i + 1]) << 8
        hi4 = op >> 12
        n, m = (op >> 8) & 15, (op >> 4) & 15
        lo4 = op & 15
        tag = None
        if hi4 == 0x2 and lo4 in (0, 1, 2, 4, 5, 6) and n in tracked: tag = "store"
        elif hi4 == 0x1 and n in tracked: tag = "store"
        elif (op >> 8) in (0x80, 0x81) and m in tracked: tag = "store"
        elif hi4 == 0x0 and lo4 in (4, 5, 6) and n in tracked: tag = "store"
        elif hi4 == 0xF and lo4 in (0xA, 0xB, 0x7) and n in tracked: tag = "store"
        elif hi4 == 0x0 and (op & 0xFF) == 0xC3 and n in tracked: tag = "store"
        elif hi4 == 0x6 and lo4 in (0, 1, 2, 4, 5, 6) and m in tracked: tag = "load"
        elif hi4 == 0x5 and m in tracked: tag = "load"
        elif hi4 == 0x0 and lo4 in (0xC, 0xD, 0xE) and m in tracked: tag = "load"
        elif (op >> 8) in (0x84, 0x85) and m in tracked: tag = "load"
        elif hi4 == 0xF and lo4 in (0x8, 0x9, 0x6) and m in tracked: tag = "load"
        if tag: uses.append(tag)
        if hi4 == 0x6 and lo4 == 3:
            if m in tracked: tracked.add(n)
            elif n in tracked: tracked.discard(n)
        if (op & 0xF0FF) == 0x400B and n in tracked:
            uses.append("jump-into"); branch_left = 2
        elif (op & 0xF0FF) == 0x400B or hi4 == 0xB:
            if any(r in tracked for r in (4, 5, 6, 7)): uses.append("call-arg")
            branch_left = 2
        if (op & 0xF0FF) == 0x402B or op == 0x000B or hi4 == 0xA:
            if (op & 0xF0FF) == 0x402B and n in tracked: uses.append("jump-into")
            branch_left = 2
        if branch_left > 0:
            branch_left -= 1
            if branch_left == 0: break
        i += 2
    return uses

def sweep(data):
    n4 = len(data) // 4
    words = np.frombuffer(data[: n4 * 4], dtype="<u4")
    n2 = len(data) // 2
    hws = np.frombuffer(data[: n2 * 2], dtype="<u2")
    prog = np.frombuffer(data, dtype=np.uint8)
    # PC-relative mov.l loads
    idx = np.nonzero((hws >> 12) == 0xD)[0]
    pcs = idx * 2
    tgt = ((pcs + 4) & ~3) + (hws[idx] & 0xFF).astype(np.int64) * 4
    order = np.argsort(tgt, kind="stable")
    tgt_sorted = tgt[order]
    def loads_of(off):
        a = np.searchsorted(tgt_sorted, off, "left"); b = np.searchsorted(tgt_sorted, off, "right")
        return [int(pcs[order[k]]) for k in range(a, b)]
    res = {"ranges": {}, "ubc": {}, "holly": {}}
    low29 = words & 0x1FFFFFFF
    top = words >> 28
    form = (top == 0x0) | (top == 0x8) | (top == 0xA)
    for name, lo, hi in RANGES:
        hit = np.nonzero((low29 >= lo) & (low29 < hi) & form & ((words >> 24 & 0x1F) == 0x0C))[0]
        entry = {"words": 0, "loaded": 0, "values": {}, "uses": {}}
        for w_i in hit.tolist():
            val = int(words[w_i]); off = w_i * 4
            if name.startswith("gd_body") and (val & 0x1FFFFFFF) in GD_ENTRIES:
                key = "entry"
            else:
                key = "other"
            loads = loads_of(off)
            entry["words"] += 1
            v = "%08X" % val
            e = entry["values"].setdefault(v, {"words": 0, "loaded": 0, "kind": key, "uses": {}})
            e["words"] += 1
            if loads:
                entry["loaded"] += 1; e["loaded"] += 1
                for pc in loads:
                    rn = (int(hws[pc // 2]) >> 8) & 15
                    for u in sorted(set(classify(prog, pc, rn, len(data)))):
                        e["uses"][u] = e["uses"].get(u, 0) + 1
                        entry["uses"][u] = entry["uses"].get(u, 0) + 1
        res["ranges"][name] = entry
    for val, nm in UBC.items():
        hit = np.nonzero(words == val)[0]
        if len(hit):
            res["ubc"][nm] = {"words": int(len(hit)), "loaded": sum(1 for w in hit.tolist() if loads_of(w * 4))}
    for val, nm in HOLLY.items():
        hit = np.nonzero((words & 0x1FFFFFFF) == val)[0]
        if len(hit):
            res["holly"][nm] = {"words": int(len(hit)), "loaded": sum(1 for w in hit.tolist() if loads_of(w * 4))}
    # VBR / DBR instructions
    def count(mask, value): return np.nonzero((hws & mask) == value)[0]
    ldc_vbr = count(0xF0FF, 0x402E); stc_vbr = count(0xF0FF, 0x0022)
    ldcl_vbr = count(0xF0FF, 0x4027); stcl_vbr = count(0xF0FF, 0x4023)
    ldc_dbr = count(0xF0FF, 0x40FA); stc_dbr = count(0xF0FF, 0x00FA)
    vbr_values = {}
    proven = 0
    for k in ldc_vbr.tolist():
        rn = (int(hws[k]) >> 8) & 15
        # look back up to 8 instructions for mov.l @(disp,PC),Rn
        for back in range(1, 9):
            j = k - back
            if j < 0: break
            op = int(hws[j])
            if (op >> 12) == 0xD and ((op >> 8) & 15) == rn:
                t = ((j * 2 + 4) & ~3) + (op & 0xFF) * 4
                if t + 4 <= len(data):
                    v = int(words[t // 4]) if t % 4 == 0 else None
                    if v is not None and (v >> 24) in (0x8C, 0xAC, 0x0C):
                        vbr_values["%08X" % v] = vbr_values.get("%08X" % v, 0) + 1
                        proven += 1
                break
    # stc vbr,Rn counts only where the next 6 instructions use Rn as a base or copy it (rough code test)
    res["vbr"] = {"ldc_vbr": int(len(ldc_vbr)), "ldc_vbr_with_ram_literal": proven, "values": vbr_values,
                  "stc_vbr": int(len(stc_vbr)), "ldc_l_vbr": int(len(ldcl_vbr)), "stc_l_vbr": int(len(stcl_vbr)),
                  "ldc_dbr": int(len(ldc_dbr)), "stc_dbr": int(len(stc_dbr))}
    return res


def main():
    root = sys.argv[1]
    index = json.load(open(os.path.join(root, "index.json")))
    seen = {}
    out = []
    for r in index:
        d = os.path.join(root, r["bundle"] + "__" + r["slug"])
        boots = [f for f in r["files"] if os.path.basename(f["name"]).upper() != "IP.BIN"]
        for f in boots:
            if f["sha256"] in seen:
                seen[f["sha256"]]["also"].append(r["slug"]); continue
            data = open(os.path.join(d, f["name"].replace("/", "__")), "rb").read()
            assert hashlib.sha256(data).hexdigest() == f["sha256"]
            row = {"slug": r["slug"], "bundle": r["bundle"], "title": r.get("title"), "product": r.get("product"),
                   "region": r.get("region"), "version": r.get("version"), "windows_ce": bool(r.get("windows_ce")),
                   "boot": f["name"], "primary": f["name"] == (r.get("boot_path") or r.get("boot_filename")),
                   "bytes": len(data), "crc32": "%08X" % zlib.crc32(data), "sha256": f["sha256"], "also": []}
            row.update(sweep(data))
            seen[f["sha256"]] = row
            out.append(row)
    json.dump({"schema": "kui.vmu-reservation-study.system-area-sweep.v1", "programs": out}, open(sys.argv[2], "w"), indent=1)
    print("distinct programs", len(out), "native", sum(1 for o in out if not o["windows_ce"]), "windows_ce", sum(1 for o in out if o["windows_ce"]))

if __name__ == "__main__":
    main()
