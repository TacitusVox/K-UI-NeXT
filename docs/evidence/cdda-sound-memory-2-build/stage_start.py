#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The reader's own start checks on the launch records that K-UI makes for the six programs of rows.py.

usage: GAMES=DIR[:DIR..] RECORDS=DIR[:DIR..] stage_start.py BUILDLOG BUILD     (from the repository root)
BUILDLOG is the make log of BUILD, the built reader. ../cdda-f1-later-round-1-spec/stage_check.c, compiled with the
switches that the log gives the start-up part, takes each record with the program as it is on the disc, with the game's
own stack at the borrowed call (from the PC model: r15 at the moment the reader takes its bytes) and with the built
start-up part's real end. RECORDS holds K-UI's stored records as ID-NAME/*.nvr. Prints answers, sizes and addresses."""
import glob
import hashlib
import json
import os
import re
import shlex
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), "tests"]
sys.dont_write_bytecode = True
import rows  # noqa: E402

STACK = {"030": "8C00F3B4", "031": "8C00F3B4", "029": "8C00F3B4", "032": "8C00F38C", "039": "8C00F364", "984": "8C00F3D8"}
# The last of them are K-UI's only; they are compiled with the record code's switches, because the others name them.
CORE = ("vmu_native_program vmu_native_cache_seed vmu_native_resolution_cache vmu_native_discovery vmu_native_layout "
        "vmu_native_heap vmu_native_exit vmu_native_patch native_sdk_sci_family hash data vmu_native_stage_placement "
        "vmu_native_discovery_pd109 vmu_native_discovery_pd107 vmu_native_discovery_pd202").split()
log, build = Path(sys.argv[1]).read_text().replace("\\\n", " "), Path(sys.argv[2]).resolve()
flags = {}
for line in log.splitlines():
    m = re.search(r"\bsrc/core/(\w+)\.c\b", line)
    if m and f" -o {build}/stage/" in line:
        flags.setdefault(m[1], [w for w in shlex.split(line) if w.startswith("-DKUI_") and "KUI_BUILD_ID" not in w])
main = flags["vmu_native_resolution_cache"]
end = subprocess.run([os.path.join(rows.TOOLS, "sh-elf-nm"), str(build / "stage.elf")], capture_output=True, text=True, check=True).stdout
end = re.search(r"^([0-9a-f]{8}) \w __retail_stage_live_end$", end, re.M)[1]
ok = True
with tempfile.TemporaryDirectory() as tmp:
    objects = []
    for c in CORE:
        objects.append(f"{tmp}/{c}.o")
        subprocess.run(["cc", "-std=c11", "-O1", "-w", "-fno-pie", *flags.get(c, main), "-Iinclude", "-c", f"src/core/{c}.c", "-o",
                        objects[-1]], check=True)
    subprocess.run(["cc", "-std=c11", "-O1", "-w", "-fno-pie", "-no-pie", *main, "-Iinclude", "-I.",
                    "docs/evidence/cdda-f1-later-round-1-spec/stage_check.c", *objects, "-o", f"{tmp}/check"], check=True)
    for i, p in {**rows.PROGRAMS, **rows.NUMBERS}.items():
        rows.program(i)  # size and CRC-32
        name = [f for d in os.environ["RECORDS"].split(":") for f in glob.glob(f"{d}/{i}-*/*.nvr")][0]
        record = Path(name).read_bytes()[64:1088]
        assert record[992:] == hashlib.sha256(record[:992]).digest()
        Path(f"{tmp}/record").write_bytes(record + record[992:])
        out = subprocess.run([f"{tmp}/check", rows.find(i), f"{tmp}/record", STACK[i], end], capture_output=True, text=True).stdout
        a = json.loads(out)
        good = all(a.get(k) is True for k in ("replay", "release_head", "coherence", "placed", "stack_today"))
        ok &= good
        print(f"{p['name']}: {'accepted' if good else 'NOT ACCEPTED'}; record {hashlib.sha256(record).hexdigest()[:16]}; {out.strip()}")
print(f"{'PASS' if ok else 'FAIL'}: the start-up part ends at {end.upper()}")
sys.exit(not ok)
