#!/usr/bin/env python3
"""objcmp.py DIR_A DIR_B: objects of two builds, debug sections removed; for those that differ, per function."""
import hashlib, os, subprocess, sys, tempfile
a, b = sys.argv[1:3]
def objs(d):
    out = {}
    for root, _, files in os.walk(d):
        for f in files:
            if f.endswith(".o"):
                out[os.path.relpath(os.path.join(root, f), d)] = os.path.join(root, f)
    return out
def stripped(path):
    with tempfile.NamedTemporaryFile(suffix=".o") as t:
        subprocess.check_call(["sh-elf-objcopy", "--strip-debug", path, t.name])
        return open(t.name, "rb").read()
def sections(path):
    """name -> bytes of each allocated section (functions are sections: -ffunction-sections)."""
    out = {}
    lines = subprocess.check_output(["sh-elf-readelf", "-S", "-W", path], text=True).splitlines()
    data = open(path, "rb").read()
    for line in lines:
        f = line.replace("[ ", "[").split()
        if len(f) > 7 and f[0].startswith("[") and f[2] in ("PROGBITS",) and not f[1].startswith(".debug") and "A" in f[7]:
            off, size = int(f[4], 16), int(f[5], 16)
            out[f[1]] = out.get(f[1], b"") + data[off:off + size]
    return out
A, B = objs(a), objs(b)
same = differ = 0
for name in sorted(set(A) | set(B)):
    if name not in A or name not in B:
        print("only in %s: %s" % ("B" if name in B else "A", name)); continue
    if stripped(A[name]) == stripped(B[name]):
        same += 1; continue
    differ += 1
    sa, sb = sections(A[name]), sections(B[name])
    eq = [s for s in sa if s in sb and sa[s] == sb[s]]
    ne = [s for s in sorted(set(sa) | set(sb)) if sa.get(s) != sb.get(s)]
    print("DIFFER %s: %d sections equal; differ: %s" % (name, len(eq), ", ".join(
        "%s (%s -> %s)" % (s, len(sa[s]) if s in sa else "absent", len(sb[s]) if s in sb else "absent") for s in ne) or "none in allocated sections (symbols or relocations)"))
print("%d objects identical, %d differ" % (same, differ))
