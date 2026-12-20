#!/usr/bin/env python3
# H3 (docs/cdda-deep-fighter-fix-a-spec.md 7): every recipe preprocesses src/loader/retail_resident.S
# as before. Each compile of the .S found in a make log (H1's and H2's build logs, and `make -n -B`
# logs of the standalone, DOA2 pilot, Smash native menu and VC2 CE recipes) is preprocessed with
# its own flags (sh-elf-gcc -E -P: line markers aside) in BASE_TREE and NEW_TREE; the outputs must
# be equal. -I paths into a build folder are made absolute into the tree that ran the build.
# Sensitivity: the standalone's flags plus -DKUI_RETAIL_NATIVE_DISC_HEADER=1 must differ.
# usage: h3_pp_compare.py BASE_TREE NEW_TREE LOG:BUILT_TREE ...
import hashlib, os, shlex, subprocess, sys
base, new = sys.argv[1:3]
SRC = "src/loader/retail_resident.S"
def flags_of(line, built):
    t = shlex.split(line)
    out, skip = [], False
    for i, x in enumerate(t):
        if skip: skip = False; continue
        if i == 0 or x in ("-c", "-MMD", "-MP") or x.endswith("retail_resident.S"): continue
        if x in ("-o", "-MF", "-MT"): skip = True; continue
        if x.startswith("-I") and x[2:].startswith("build"):
            x = "-I" + os.path.join(built, x[2:])
        out.append(x)
    return out
def pp(tree, cc, flags):
    r = subprocess.run([cc, "-E", "-P", *flags, SRC], cwd=tree, capture_output=True)
    if r.returncode:
        return "ERROR:" + r.stderr.decode()[-300:].replace("\n", " | ")
    return hashlib.sha256(r.stdout).hexdigest()[:16]
seen = {}; bad = 0; n = 0; standalone = None
for arg in sys.argv[3:]:
    log, built = arg.rsplit(":", 1)
    for line in open(log, errors="replace"):
        line = line.strip()
        if SRC not in line or " -c " not in line or "sh-elf-gcc" not in line.split()[0]:
            continue
        cc = line.split()[0]
        f = flags_of(line, built)
        key = tuple(f)
        a = pp(base, cc, f); b = pp(new, cc, f); n += 1
        same = a == b and not a.startswith("ERROR")
        bad += not same
        name = os.path.basename(log)
        print(f"{name:40s} base {a[:60]} new {b[:60]} {'same' if same else 'DIFFERENT'}")
        if "native-standalone-general" in log and "-DKUI_NATIVE_STANDALONE_STRUCTURAL=1" in f:
            standalone = (cc, f)
print(f"compiles compared: {n}; different or failed: {bad}")
if standalone:
    cc, f = standalone
    a = pp(base, cc, f + ["-DKUI_RETAIL_NATIVE_DISC_HEADER=1"]); b = pp(new, cc, f + ["-DKUI_RETAIL_NATIVE_DISC_HEADER=1"])
    print(f"sensitivity (standalone flags + -DKUI_RETAIL_NATIVE_DISC_HEADER=1): base {a} new {b} "
          f"{'differ (as required)' if a != b else 'SAME (sensitivity FAILED)'}")
else:
    print("sensitivity: no standalone compile found")
