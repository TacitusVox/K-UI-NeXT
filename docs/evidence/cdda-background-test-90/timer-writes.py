# SPDX-License-Identifier: GPL-3.0-only
# usage: python3 -I timer-writes.py REPO SOUND_FILES_JSON DRIVER_DIR (a record of Test 90's host reading, not a maintained tool)
"""Which of timers A, B, C each MANATEE-lineage image writes, in its start-up and its timer interrupt (manatee_read's model)."""
import hashlib, importlib.util, json, os, sys
root, inventory, directory = sys.argv[1:4]
spec = importlib.util.spec_from_file_location("manatee_read", os.path.join(root, "tools", "manatee_read.py"))
r = importlib.util.module_from_spec(spec); spec.loader.exec_module(r)
entries = [e for e in json.load(open(inventory)) if e.get("family") == "MANATEE"]
for e in sorted(entries, key=lambda e: e["sha256"]):
    path = os.path.join(directory, e["sha256"])
    if not os.path.isfile(path): print(e["sha256"][:12], "absent"); continue
    data = open(path, "rb").read()
    image = data[e.get("image_offset", 0):]
    run = r.Run(image)
    if not run.go(0, 3000000) or run.fault: print(e["sha256"][:12], "start-up not run"); continue
    run.phase = "timer"
    for _ in range(441 * 8):
        if not run.interrupt(2) or not run.go(run.mu.reg_read(r.UC_ARM_REG_PC), 400) or run.fault: break
    w = {}
    for phase, reg, v in run.chip_writes:
        if 0x2890 <= reg <= 0x28bf: w.setdefault((phase, reg), set()).add(v)
    def show(reg):
        out = []
        for ph in ("start", "timer"):
            vals = sorted(v for (p, rg), s in w.items() if rg == reg and p != "timer" for v in s) if ph == "start" else sorted(w.get(("timer", reg), set()))
            if vals: out.append("%s %s" % (ph, ",".join("%x" % v for v in vals[:4]) + ("..." if len(vals) > 4 else "")))
        return "; ".join(out) or "none"
    print("%s %d.%02x.%02x  A[%s]  B[%s]  C[%s]  enables[%s]" % (e["sha256"][:12], image[0x20], image[0x21], image[0x22], show(0x2890), show(0x2894), show(0x2898), show(0x289c)))
