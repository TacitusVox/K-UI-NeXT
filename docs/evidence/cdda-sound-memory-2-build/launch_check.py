#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""K-UI's whole launch check on a PC with the built reader, for the six programs of rows.py.

usage: GAMES=DIR[:DIR..] launch_check.py TREE READER.kui EVERYDAY.kui OUT.jsonl     (KOS's environ.sh sourced)
TREE is the clean checkout whose K-UI code is asked. The launcher code runs with its own switches and the real reader
files (../cdda-a1-direct-start/route_paths.sh), a first and a second launch of each program. The six must be READY on
READER, twice, with the same launch record, and with the record that the everyday reader gives them. OUT.jsonl holds
answers, sizes and digests, never program bytes."""
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
sys.dont_write_bytecode = True
import rows  # noqa: E402

tree, reader, everyday, out = (Path(x).resolve() for x in sys.argv[1:5])
with tempfile.TemporaryDirectory() as tmp:
    work = Path(tmp)
    log = work / "kui.log"
    with open(log, "w") as f:
        subprocess.run(["make", "-n", "-B", "-f", "Makefile.dc", "BUILD_ID=000000000000"], cwd=tree, stdout=f,
                       stderr=subprocess.DEVNULL, check=True)
    text = (HERE.parent / "cdda-a1-direct-start/route_paths.sh").read_text()
    source = 'SRC="$SRC src/core/'
    assert text.count(source) == 1
    script = work / "route.sh"  # the discovery file that came after that script
    script.write_text(text.replace(source, 'SRC="$SRC src/core/vmu_native_discovery_pd202.c src/core/'))
    paths = work / "paths.tsv"
    idents = [*rows.PROGRAMS, *rows.NUMBERS]
    paths.write_text("".join(f"{i}\t{rows.find(i)}\n" for i in idents))
    answers = {}
    for name, module in (("sm2", reader), ("everyday", everyday)):
        result = work / f"{name}.jsonl"
        r = subprocess.run(["bash", str(script), str(tree), str(log), str(module), str(result), str(paths)], text=True,
                           env={**os.environ, "REPO_TREE": str(HERE.parents[2]), "KUI_MASK": "0x37ff"}, capture_output=True)
        assert r.returncode == 0, r.stdout[-2000:] + r.stderr[-2000:]
        answers[name] = {d["id"]: d for d in map(json.loads, result.read_text().splitlines())}
ok = len(answers["sm2"]) == len(idents)
with open(out, "w") as f:
    for name, found in answers.items():
        for d in found.values():
            f.write(json.dumps({"reader": name, **d}) + "\n")
for i in idents:
    p = {**rows.PROGRAMS, **rows.NUMBERS}[i]
    a, b, e = answers["sm2"][i]["first"], answers["sm2"][i]["repeat"], answers["everyday"][i]["first"]
    good = a["result"] == b["result"] == "READY" and a["record"] == b["record"] == e.get("record")
    ok &= good
    print(f"{p['name']}: {a['result']}, again {b['result']}; the everyday reader: {e['result']}; "
          f"{'one launch record' if good else 'RECORDS DIFFER'} {a.get('record', '')[:16]}; {'; '.join(a['lines'])}")
print("PASS" if ok else "FAIL")
sys.exit(not ok)
