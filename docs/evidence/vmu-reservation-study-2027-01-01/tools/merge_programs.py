# SPDX-License-Identifier: GPL-3.0-only
"""Join the three sweeps into one row per boot program (virtual VMU
reservation study, 1 January 2027). No game bytes: titles, product numbers,
sizes, hashes, counts and addresses only.
Usage: merge_programs.py SWEEP_JSON GATE_JSON ROM_JSON OUT_JSON"""
import json, sys, collections
sweep = json.load(open(sys.argv[1]))["programs"]
gate = {(r["id"], r["boot"]): r for r in json.load(open(sys.argv[2]))["programs"]}
rom = {(r["slug"], r["boot"]): r for r in json.load(open(sys.argv[3]))["programs"]}
rows = []
for p in sweep:
    sysv = p["ranges"]["sysvars_0000_00ff"]["values"]
    gd = p["ranges"]["gd_body_1000_3b7f"]["values"]
    row = {"id": p["slug"], "title": p["title"], "product": p["product"], "version": p["version"],
           "area": p["region"], "windows_ce": p["windows_ce"], "boot": p["boot"], "bytes": p["bytes"],
           "crc32": p["crc32"], "sha256": p["sha256"],
           "loads_gd_vector_8C0000BC": sysv.get("8C0000BC", {}).get("loaded", 0) > 0,
           "gd_entry_words_loaded": sorted(v for v, x in gd.items() if x["kind"] == "entry" and x["loaded"] > 0),
           "ubc_registers_loaded": sorted(n for n, x in p["ubc"].items() if x["loaded"] > 0),
           "vbr_literals": p["vbr"]["values"]}
    if not p["windows_ce"]:
        key = (p["slug"], p["boot"])
        row["busy_test_forms"] = gate[key]["forms"]
        row["rom_jump_sites"] = len(rom[key]["rom_jump_sites"])
        # the routine's own opcodes stay out of the record
        row["recopy_routine"] = [{k: v for k, v in x.items() if k != "guard_opcodes"} for x in rom[key]["recopy"]]
    rows.append(row)
reg = [r for r in rows if not r["windows_ce"]]; ce = [r for r in rows if r["windows_ce"]]
summary = {
    "programs": len(rows), "regular": len(reg), "windows_ce_kernels": len(ce),
    "areas": dict(collections.Counter(r["area"] for r in rows).most_common()),
    "regular_loading_gd_vector": sum(r["loads_gd_vector_8C0000BC"] for r in reg),
    "regular_with_recopy_routine": sum(1 for r in reg if r["recopy_routine"]),
    "regular_with_rom_jump": sum(1 for r in reg if r["rom_jump_sites"]),
    "regular_with_busy_test": sum(1 for r in reg if r["busy_test_forms"]),
    "regular_busy_test_forms": dict(collections.Counter(k for r in reg for k in r["busy_test_forms"]).most_common()),
    "regular_without_busy_test": [r["title"] for r in reg if not r["busy_test_forms"]],
    "regular_with_three_or_more_ubc_registers": sorted(r["title"] for r in reg if len(r["ubc_registers_loaded"]) >= 3),
    "ce_kernels_loading_entry_8C0010F0": sum(1 for r in ce if "8C0010F0" in r["gd_entry_words_loaded"]),
    "ce_with_three_or_more_ubc_registers": sum(1 for r in ce if len(r["ubc_registers_loaded"]) >= 3)}
json.dump({"schema": "kui.vmu-reservation-study.programs.v1", "summary": summary, "programs": rows},
          open(sys.argv[4], "w"), indent=1)
print(json.dumps(summary, indent=1))
