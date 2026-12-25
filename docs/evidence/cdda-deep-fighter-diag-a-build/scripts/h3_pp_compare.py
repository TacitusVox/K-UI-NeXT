#!/usr/bin/env python3
# H3 (docs/cdda-deep-fighter-diag-a-spec.md 7), as fix A's scripts/h3_pp_compare.py, for the touched
# C files (src/loader/retail_async.c, src/core/retail_gd.c, src/loader/retail_display.c,
# src/loader/retail_resident.c; the new include/kui/native_stop_step.h is reached only through them).
# Each compile of a touched file found in a make log (H1's and H2's build logs, and `make -n -B` logs of
# the standalone, DOA2 pilot, Smash native menu and the two VC2 CE recipes) is preprocessed with its
# own flags (sh-elf-gcc -E -P: line markers aside) in BASE_TREE and NEW_TREE; the outputs must be equal.
# -I paths into a build folder are made absolute into the tree that ran the build. Identical
# (file, flags) compiles are preprocessed once and counted once per log line.
# Sensitivity: for each file, the standalone's resident flags plus the switch as the recipe applies it
# (STANDALONE_STOP_STEP=1: -DKUI_NATIVE_STOP_STEP=1 -DKUI_NATIVE_STREAM_REPORT=1) must give
# a different preprocessing at commit 1 (and not an error).
# The two VC2 CE recipes' retail_resident.c compile includes symbol headers generated from their own
# resident link, which fails at the base ("retail resident overlaps its guarded service stack"); for
# those logs the build folder is a stub tree with empty generated headers (the same input both sides).
# The sensitivity lines use the standalone's own resident compile of each file.
# usage: h3_pp_compare.py BASE_TREE NEW_TREE LOG:BUILT_TREE ...
import hashlib, os, shlex, subprocess, sys
base, new = sys.argv[1:3]
SRCS = ["src/loader/retail_async.c", "src/core/retail_gd.c", "src/loader/retail_display.c",
        "src/loader/retail_resident.c"]
def flags_of(t, built):
    out, skip = [], False
    for i, x in enumerate(t):
        if skip: skip = False; continue
        if i == 0 or x in ("-c", "-MMD", "-MP") or x.endswith((".c", ".S")): continue
        if x in ("-o", "-MF", "-MT"): skip = True; continue
        if x.startswith("-I") and x[2:].startswith("build"):
            x = "-I" + os.path.join(built, x[2:])
        out.append(x)
    return out
cache = {}
def pp(tree, cc, src, flags):
    k = (tree, cc, src, tuple(flags))
    if k not in cache:
        r = subprocess.run([cc, "-E", "-P", *flags, src], cwd=tree, capture_output=True)
        cache[k] = ("ERROR:" + r.stderr.decode()[-300:].replace("\n", " | ")) if r.returncode \
            else hashlib.sha256(r.stdout).hexdigest()[:16]
    return cache[k]
bad = n = 0; per = {s: 0 for s in SRCS}; standalone = {}
for arg in sys.argv[3:]:
    log, built = arg.rsplit(":", 1)
    for line in open(log, errors="replace"):
        line = line.strip()
        if " -c " not in line or not line.split() or "sh-elf-gcc" not in line.split()[0]:
            continue
        t = shlex.split(line)
        for src in SRCS:
            if src not in t: continue
            cc = t[0]; f = flags_of(t, built)
            a = pp(base, cc, src, f); b = pp(new, cc, src, f); n += 1; per[src] += 1
            same = a == b and not a.startswith("ERROR")
            bad += not same
            print(f"{os.path.basename(log):34s} {os.path.basename(src):18s} base {a[:60]} new {b[:60]} "
                  f"{'same' if same else 'DIFFERENT'}")
            o = t[t.index("-o") + 1] if "-o" in t else ""
            if "native-standalone-general" in log and "/resident/" in o:
                standalone[src] = (cc, f)
print("compiles per file: " + ", ".join(f"{os.path.basename(s)} {c}" for s, c in per.items()))
print(f"compiles compared: {n}; different or failed: {bad}; distinct preprocessings: {len(cache)}")
if standalone:
    for src in SRCS:
        if src not in standalone: print(f"sensitivity {src}: no standalone resident compile"); bad += 1; continue
        cc, f = standalone[src]
        g = f + ["-DKUI_NATIVE_STOP_STEP=1", "-DKUI_NATIVE_STREAM_REPORT=1"]
        a = pp(base, cc, src, g); b = pp(new, cc, src, g)
        ok = a != b and not b.startswith("ERROR")
        print(f"sensitivity {os.path.basename(src)} (standalone resident flags + the switch: -DKUI_NATIVE_STOP_STEP=1 -DKUI_NATIVE_STREAM_REPORT=1): "
              f"base {a[:16]} new {b[:60]} {'differ (as required)' if ok else 'SENSITIVITY FAILED'}")
else:
    print("sensitivity: no standalone compile found")
