#!/usr/bin/env python3
# Room round 2 (measurement aid): print each const unsigned symbol of an SH (little-endian) object.
import struct, subprocess, sys
obj = sys.argv[1]
out = subprocess.check_output(["sh-elf-readelf", "-W", "-s", obj], text=True)
sec = subprocess.check_output(["sh-elf-readelf", "-W", "-S", obj], text=True)
secs = {}
for line in sec.splitlines():
    if "]" in line and line.strip().startswith("[") and "Nr" not in line:
        parts = line.split("]", 1)[1].split()
        idx = int(line.split("[")[1].split("]")[0])
        secs[idx] = (parts[0], int(parts[3], 16))
data = open(obj, "rb").read()
for line in out.splitlines():
    p = line.split()
    if len(p) >= 8 and p[3] == "OBJECT":
        ndx = int(p[6]); off = int(p[1], 16); name = p[7]
        base = secs[ndx][1]
        print(name, struct.unpack_from("<I", data, base + off)[0])
