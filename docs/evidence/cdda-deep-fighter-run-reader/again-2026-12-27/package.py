#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble Deep Fighter's reader with runs (docs/cdda-deep-fighter-run-reader.md) as one manual-copy archive: the
stand-alone New reader f6419bb24044 in KUI/, and the everyday reader 8ba142e721b5 it replaces for the test in RESTORE/.
No K-UI: the installed 5ea69e1572cb admits both (outputs/admission.txt).
usage: package.py OUTDIR   (from the repository root)"""
import datetime, hashlib, json, os, subprocess, sys, zipfile, zoneinfo
out = sys.argv[1]
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../../.."))
GUI, CARD = "5ea69e1572cb", "KUI/apps/games/retail-native-standalone.kui"
FILES = [  # folder in the archive, file, build, payload CRC, SHA-256, role
    ("", os.path.join(E, "../retail-native-standalone-f6419bb24044.kui"), "f6419bb24044", "ddf490de",
     "0d791eb4c4987cb8139f31a95e3ed65db29d65fa28eac645bf019e295de014dd",
     "replaced for the test: the everyday reader's source with fix A and the STEP page, without the read timer"),
    ("RESTORE/", os.path.join(REPO, "resources/distribution/apps/games/retail-native-standalone.kui"), "8ba142e721b5",
     "bd31b1e7", "0ea34d21fde40699c65683293d38d3f5da9267dcb8ae565603aa5972b7db93f0",
     "not for copying now: the everyday reader, to put back after the test"),
]
def sha(d): return hashlib.sha256(d).hexdigest()
def git(*a): return subprocess.check_output(["git", "-C", REPO, *a], text=True)
installed = json.load(open(os.path.join(REPO, "docs/gui-lines.json")))["installed"]
assert installed["build"] == GUI
subprocess.check_call([sys.executable, os.path.join(REPO, "tools/check_gui_lines.py"), "--installed-has", "63b5e1f4"])
admission = open(os.path.join(E, "outputs/admission.txt")).read()
assert "PASS K-UI %s admits" % GUI in admission and "answers that differ: none" in admission
source = git("rev-parse", FILES[0][2]).strip()
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-Deep-Fighter-New-Reader-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, FILES[0][2])
members, rows = [], []
for top, p, build, crc, digest, role in FILES:
    d = open(p, "rb").read()
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", p], text=True))
    assert (r["build"], r["crc32"], sha(d)) == (build, crc, digest), r
    assert "build %s CRC32 %s" % (build, crc) in admission
    members.append((top + CARD, d)); rows.append(dict(path=top + CARD, card_path=CARD, bytes=len(d), sha256=sha(d), runtime=r, role=role))
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "Deep Fighter on the New reader with runs, fix A and the STEP page (docs/cdda-deep-fighter-run-reader.md)",
    "source_commit": source, "packaged_at": git("rev-parse", "HEAD").strip(),
    "gui": {"build": GUI, "replaced": False, "status": "installed; not in this archive; admits both files"},
    "changed": rows[:1], "restore": rows[1:],
    "retained": {"everything else": "K-UI, every other reader, STREAM.TXT, banks, settings, cards, saves and games"},
    "excluded": "K-UI, KUPs, activation records, banks, settings, game and user data",
    "console": "not run on a console; host checks only"}
text = open(os.path.join(E, "README.template.txt")).read()
for k, v in {"@GUI@": GUI, "@NEWBYTES@": format(rows[0]["bytes"], ","), "@OLDBYTES@": format(rows[1]["bytes"], ","),
             "@NEW@": FILES[0][2], "@OLD@": FILES[1][2], "@NEWCRC@": FILES[0][3].upper()}.items():
    assert k in text, k; text = text.replace(k, v)
bad = [l for l in text.splitlines() if len(l) > 72]; assert "@" not in text and not bad, bad
files = [("README.txt", text.encode("ascii")), ("INVENTORY.json", (json.dumps(inventory, indent=2) + "\n").encode("ascii"))] + members
files.append(("SHA256SUMS.txt", "".join("%s  %s\n" % (sha(d), p) for p, d in files).encode("ascii")))
os.makedirs(out, exist_ok=True); zp = os.path.join(out, name)
with zipfile.ZipFile(zp, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for p, d in files:
        i = zipfile.ZipInfo(p, (now.year, now.month, now.day, now.hour, now.minute, 0)); i.compress_type = zipfile.ZIP_DEFLATED; i.external_attr = 0o644 << 16
        z.writestr(i, d)
with zipfile.ZipFile(zp) as z: assert z.namelist() == [p for p, _ in files] and all(z.read(p) == d for p, d in files)
for p, d in (files[0], files[1], files[-1]): open(os.path.join(E, "package-" + p), "wb").write(d)
z = open(zp, "rb").read(); print(name, len(z), sha(z))
