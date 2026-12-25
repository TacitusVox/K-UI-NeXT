#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble Looney Tunes Space Race's launch on the reader with runs (docs/cdda-looney-tunes-run-delivery.md) as one
manual-copy archive: reader S 5708ddc599b8 in KUI/, and S as delivered on 19 December 2026 (08d46058a9ed) in IF-NEEDED/.
No K-UI: the installed 9697e21d4a05 pins both files.
usage: package.py OUTDIR   (from the repository root)"""
import datetime, hashlib, json, os, subprocess, sys, zipfile, zoneinfo
out = sys.argv[1]
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../.."))
EV = os.path.join(REPO, "docs/evidence")
GUI, CARD = "9697e21d4a05", "KUI/apps/games/retail-native-cdda-s.kui"
FILES = [  # folder in the archive, file here, build, payload CRC, SHA-256, role
    ("", "cdda-run-fix/retail-native-cdda-s-5708ddc599b8.kui", "5708ddc599b8", "23b04c67",
     "2aefc249cc0c2c19998a246ff9232c48019a1e22751eb9475c475ed67e482521", "added or replaced"),
    ("IF-NEEDED/", "cdda-looney-tunes-l1-build/retail-native-cdda-s-08d46058a9ed.kui", "08d46058a9ed", "8ea2f36e",
     "f49392c2a7b0c14d2c33831bd1280cc0d46246a7255d3eff5377121e17f182e4", "only if the first file fails"),
]
def sha(d): return hashlib.sha256(d).hexdigest()
def git(*a): return subprocess.check_output(["git", "-C", REPO, *a], text=True)
installed = json.load(open(os.path.join(REPO, "docs/gui-lines.json")))["installed"]
assert installed["build"] == GUI
subprocess.check_call([sys.executable, os.path.join(REPO, "tools/check_gui_lines.py"), "--installed-has", "d910a409"])
pins = git("show", installed["source"] + ":src/apps/games_cdda_trials.inc")
gui = open(os.path.join(EV, "cdda-run-fix/kui-runtime-%s.kui" % GUI), "rb").read()
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-CD-Music-Looney-Tunes-Runs-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, FILES[0][2])
members, rows = [], []
for top, rel, build, crc, digest, role in FILES:
    p = os.path.join(EV, rel); d = open(p, "rb").read()
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", p], text=True))
    assert (r["build"], r["crc32"], sha(d)) == (build, crc, digest), r
    # The installed K-UI's source pins this build, size and CRC at this path, and its bytes hold the build name.
    assert '"%s",%du,0x%su' % (build, r["payload_bytes"], crc) in pins and build.encode() in gui, build
    members.append((top + CARD, d)); rows.append(dict(path=top + CARD, card_path=CARD, bytes=len(d), sha256=sha(d), runtime=r, role=role))
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "Looney Tunes Space Race (EU) on its CD music reader with SCI3 and runs (docs/cdda-looney-tunes-run-delivery.md)",
    "packaged_at": git("rev-parse", "HEAD").strip(),
    "gui": {"build": GUI, "replaced": False, "status": "installed; not in this archive; pins both files"},
    "changed": rows[:1], "if_needed": rows[1:],
    "retained": {"everything else": "K-UI, every other reader, STREAM.TXT, banks, settings, cards, saves and games"},
    "excluded": "K-UI, KUPs, activation records, banks, settings, game and user data",
    "console": "not run on a console; host checks only"}
text = open(os.path.join(E, "README.template.txt")).read()
for k, v in {"@GUI@": GUI, "@NEWBYTES@": format(rows[0]["bytes"], ","), "@OLDBYTES@": format(rows[1]["bytes"], ","),
             "@NEW@": FILES[0][2], "@NEWCRC@": FILES[0][3].upper()}.items():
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
