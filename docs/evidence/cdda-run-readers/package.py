#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble docs/cdda-run-readers.md's console round as one manual-copy archive: 1-RUNS/ holds K-UI 55e8593d95a2
and ten CD music readers on SCI3 with runs; 2-CURRENT/ holds the same ten accepted readers and K-UI 90dc5a7618f5,
the one on the owner's card.
usage: package.py OUTDIR OLD_KUI   (from the repository root; OLD_KUI is K-UI 90dc5a7618f5's boot.kui)"""
import datetime, hashlib, json, os, subprocess, sys, zipfile, zoneinfo
out, old_kui = sys.argv[1:3]
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../.."))
EV = os.path.join(REPO, "docs/evidence")
GUI, OLDGUI = "55e8593d95a2", "90dc5a7618f5"
OLDGUI_SHA = "6e037ab0151907022857aa9f01ca4d75749f35a14b59df3cf3836c3ef7577e05"
READERS = [  # card suffix, runs build, current build, current file, games
    ("cart", "3f236a39e576", "be05b52800ec", "cdda-early-sdk-cart-lease/retail-native-cdda-cart-be05b52800ec.kui", "CART, Super Speed Racing"),
    ("exp", "64aaf27f67c3", "1ad3ccc4bb61", "cdda-r3-merge/retail-native-cdda-exp-1ad3ccc4bb61.kui", "Expendable"),
    ("f", "5f4ca741dcf0", "0ccfad3329b7", "cdda-cl-batch1-port/retail-native-cdda-f-0ccfad3329b7.kui", "Vanishing Point"),
    ("h", "da3eaa4922b6", "b945d92b2d6a", "cdda-cl-batch1-port/retail-native-cdda-h-b945d92b2d6a.kui", "Vigilante 8 2nd Battle"),
    ("i", "e9718a3d2e29", "3a739b73687d", "cdda-cl-batch1-port/retail-native-cdda-i-3a739b73687d.kui", "Disney Racing Tour"),
    ("g", "7fafa36ce7f1", "b3ece7eaa825", "cdda-cl-batch1-port/retail-native-cdda-g-b3ece7eaa825.kui", "Cool Boarders Burrrn"),
    ("l", "b8f5f7ae4986", "c40c5bbee67a", "cdda-combined-19dec/retail-native-cdda-l-c40c5bbee67a.kui", "Redline Racer"),
    ("c", "41f8a3f1c956", "03257f9f6577", "cdda-cl-batch2-port/retail-native-cdda-c-03257f9f6577.kui", "Lake Masters Pro"),
    ("v", "8a2a75445dff", "639839a7adba", None, "Viva Rock Vegas"),
    ("j", "4c43369e3437", "f9f17ea86b5e", "cdda-cl-batch2-port/retail-native-cdda-j-f9f17ea86b5e.kui", "Airforce Delta"),
]
def sha(d): return hashlib.sha256(d).hexdigest()
def read(p): return open(p, "rb").read()
def runtime(p): return json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", p], text=True))
def find(name):
    hits = [os.path.join(r, name) for r, _, fs in os.walk(EV) if name in fs]
    assert hits and len({sha(read(h)) for h in hits}) == 1, (name, hits); return hits[0]
# the accepted readers' SHA-256, as rebuilt from this tree
want = {}
for l in open(os.path.join(EV, "cdda-looney-tunes-l1-build/reader-builds-c3.txt")):
    if len(l.split()) == 2 and len(l.split()[1]) == 64: want[l.split()[0].lower()] = l.split()[1]
want["v"] = want["v2"]
pins = open(os.path.join(REPO, "src/apps/games_cdda_trials.inc")).read()
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-CD-Music-Other-Readers-Runs-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, GUI)
new_kui = os.path.join(E, "kui-runtime-%s.kui" % GUI); kn, ko = read(new_kui), read(old_kui); rn, ro = runtime(new_kui), runtime(old_kui)
assert rn["build"] == GUI and ro["build"] == OLDGUI and sha(ko) == OLDGUI_SHA
files, changed, kept, table = [], [], [], []
for top, d, r, rows in (("1-RUNS", kn, rn, changed), ("2-CURRENT", ko, ro, kept)):
    for f in ("boot.kui", "runtime.kui"):
        files.append(("%s/KUI/%s" % (top, f), d)); rows.append(dict(path=files[-1][0], card_path="KUI/" + f, bytes=len(d), sha256=sha(d), runtime=r))
for k, nb, ob, op, games in READERS:
    np = os.path.join(E, "retail-native-cdda-%s-%s.kui" % (k, nb)); op = os.path.join(EV, op) if op else find("retail-native-cdda-v-%s.kui" % ob)
    card = "KUI/apps/games/retail-native-cdda-%s.kui" % k
    for top, p, b, rows in (("1-RUNS", np, nb, changed), ("2-CURRENT", op, ob, kept)):
        d, r = read(p), runtime(p); assert r["build"] == b, (p, r)
        if top == "2-CURRENT": assert sha(d) == want[k], k
        if k != "cart": assert '"%s",%du,0x%su' % (b, r["payload_bytes"], r["crc32"]) in pins, (k, b)
        files.append((top + "/" + card, d)); rows.append(dict(path=files[-1][0], card_path=card, bytes=len(d), sha256=sha(d), runtime=r, games=games))
        if top == "1-RUNS": table.append("%-23s %s  %7s bytes\n   %s, payload CRC %s" % ("...cdda-%s.kui" % k, b, format(len(d), ","), games, r["crc32"].upper()))
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music runs for ten more readers (docs/cdda-run-readers.md). Run only after the standard runs reader 5feb45896865 has passed its four games",
    "packaged_at": subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip(),
    "gui": {"build": GUI, "replaced": True, "status": "replaces %s; accepts the current and the runs file of each pinned reader" % OLDGUI},
    "changed": changed, "current_files_to_go_back": kept,
    "retained": {"everything else": "the standard CD music reader, STREAM.TXT, every other reader, banks, settings, cards, saves and games"},
    "excluded": "KUPs, activation records, banks, settings, game and user data",
    "console": "not run on a console; host checks only"}
text = open(os.path.join(E, "README.template.txt")).read()
for k, v in {"@GUI@": GUI, "@OLDGUI@": OLDGUI, "@GUIBYTES@": format(len(kn), ","), "@TABLE@": "\n".join(table) + "\n"}.items():
    assert k in text, k; text = text.replace(k, v)
bad = [l for l in text.splitlines() if len(l) > 72]; assert "@" not in text and not bad, bad
inv = json.dumps(inventory, indent=2) + "\n"
files = [("README.txt", text.encode("ascii")), ("INVENTORY.json", inv.encode("ascii"))] + files
files.append(("SHA256SUMS.txt", "".join("%s  %s\n" % (sha(d), p) for p, d in files).encode("ascii")))
os.makedirs(out, exist_ok=True); zp = os.path.join(out, name)
with zipfile.ZipFile(zp, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for p, d in files:
        i = zipfile.ZipInfo(p, (now.year, now.month, now.day, now.hour, now.minute, 0)); i.compress_type = zipfile.ZIP_DEFLATED; i.external_attr = 0o644 << 16
        z.writestr(i, d)
with zipfile.ZipFile(zp) as z: assert z.namelist() == [p for p, _ in files] and all(z.read(p) == d for p, d in files)
for p, d in (files[0], files[1], files[-1]): open(os.path.join(E, "package-" + p), "wb").write(d)
z = read(zp); print(name, len(z), sha(z))
