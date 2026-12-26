#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the B2 and Virtual-On RAM-map round (docs/cdda-b2-map-round.md) as one manual-copy archive: the map build
51494846b661 as KUI/apps/games/retail-native-standalone.kui and nothing else. No copy to go back: the owner keeps their own.
usage: package.py OUTDIR   (from the repository root)"""
import datetime, hashlib, json, os, subprocess, sys, zipfile, zoneinfo
out = sys.argv[1]
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../.."))
BUILD, GUIS = "51494846b661", ("a4a604100142", "8a5fbcc53b51")
def sha(b): return hashlib.sha256(b).hexdigest()
def read(p): return open(p, "rb").read()
src = os.path.join(REPO, "docs/evidence/cdda-speed-devils-ram-map/retail-native-standalone-%s.kui" % BUILD)
d = read(src); own = read(os.path.join(REPO, "resources/distribution/apps/games/retail-native-standalone.kui"))
assert sha(d) == "1023d060f6e7de929b5aa74c97f84329c400a9fc12a66a2e3f611025a4d2b847" and len(d) == 74192 and len(own) == 76232
assert b"RAM MAP TEST - FREE PAGES MARKED" in d and b"RAM MAP TEST" not in own
r = json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", src], text=True))
assert (r["build"], r["payload_bytes"], r["crc32"]) == (BUILD, 74128, "1ece2350")
adm = read(os.path.join(E, "results/admission.txt")).decode()
assert all("PASS K-UI %s admits" % g in adm for g in GUIS) and adm.count("answers that differ: none") == 2
assert json.load(open(os.path.join(REPO, "docs/gui-lines.json")))["installed"]["build"] == GUIS[0]
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-CD-Music-B2-RAM-Map-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, BUILD); P = "KUI/apps/games/retail-native-standalone.kui"
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name, "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "RAM maps with CD music Off: round B2's games and Virtual-On (Japan) (docs/cdda-b2-map-round.md)",
    "packaged_at": subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip(),
    "gui": {"replaced": False, "build": GUIS[0], "also_admits": GUIS[1]},
    "changed": [{"path": P, "bytes": len(d), "sha256": sha(d), "runtime": r, "status": "for this test only; the owner puts their own file back (expected: 8ba142e721b5, 76,232 bytes)"}],
    "retained": "K-UI, the combined reader 5032d31d211d, the CD music readers, every other reader, songs, reports, banks, settings, cards, saves and games",
    "excluded": "K-UI, KUPs, activation records, banks, settings, game and user data",
    "console": "this file made maps on 7 and 19 December 2026; not run on these games"}
text = read(os.path.join(E, "README.template.txt")).decode()
for k, v in {"@BUILD@": BUILD, "@BYTES@": format(len(d), ","), "@PREPARED@": now.strftime("%d %B %Y, %H:%M ") + zone}.items():
    assert k in text, k; text = text.replace(k, v)
bad = [l for l in text.splitlines() if len(l) > 72]; assert "@" not in text and not bad, bad
files = [("README.txt", text.encode("ascii")), ("INVENTORY.json", (json.dumps(inventory, indent=2) + "\n").encode("ascii")), (P, d)]
files.append(("SHA256SUMS.txt", "".join("%s  %s\n" % (sha(b), p) for p, b in files).encode("ascii")))
os.makedirs(out, exist_ok=True); zp = os.path.join(out, name)
with zipfile.ZipFile(zp, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for p, b in files:
        i = zipfile.ZipInfo(p, (now.year, now.month, now.day, now.hour, now.minute, 0)); i.compress_type = zipfile.ZIP_DEFLATED; i.external_attr = 0o644 << 16
        z.writestr(i, b)
with zipfile.ZipFile(zp) as z: assert z.namelist() == [p for p, _ in files] and all(z.read(p) == b for p, b in files)
for p, b in (files[0], files[1], files[-1]): open(os.path.join(E, "package-" + p), "wb").write(b)
z = read(zp); print(name, len(z), sha(z))
