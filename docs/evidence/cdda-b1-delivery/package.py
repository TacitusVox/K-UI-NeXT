#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble round B1 (docs/cdda-b1-build-spec.md) as one manual-copy archive: 1-NEW/ holds the K-UI that routes the six
games and their reader; 2-BACK/ holds K-UI 9697e21d4a05, the one on the owner's card.
usage: package.py OUTDIR KUI_RUNTIME READER   (from the repository root; both files are read, checked and copied in)"""
import datetime, hashlib, json, os, subprocess, sys, zipfile, zoneinfo
out, new_kui, reader = sys.argv[1:]
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../.."))
OLD = os.path.join(REPO, "docs/evidence/cdda-run-fix/kui-runtime-9697e21d4a05.kui"); OLDGUI = "9697e21d4a05"
CARD = "KUI/apps/games/retail-native-cdda-b1.kui"
def sha(d): return hashlib.sha256(d).hexdigest()
def read(p): return open(p, "rb").read()
def runtime(p): return json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", p], text=True))
installed = json.load(open(os.path.join(REPO, "docs/gui-lines.json")))["installed"]
kn, ko, rd = read(new_kui), read(OLD), read(reader); rn, ro, rr = runtime(new_kui), runtime(OLD), runtime(reader)
GUI = rn["build"]
assert ro["build"] == OLDGUI and installed["build"] in (OLDGUI, GUI), installed["build"]
# K-UI knows this reader by its path, build, size and CRC alone: the packaged file must be the one it names.
pin = '"0:/%s","%s",%du,0x%su' % (CARD, rr["build"], rr["payload_bytes"], rr["crc32"])
src = subprocess.check_output(["git", "-C", REPO, "show", GUI + ":src/apps/games_cdda_trials.inc"], text=True)
assert "".join(pin.split()) in "".join(src.split()), pin
assert b"retail-native-cdda-b1.kui" in kn and rr["build"].encode() in kn and b"retail-native-cdda-b1.kui" not in ko
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-CD-Music-Six-Games-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, GUI)
files, changed, back = [], [], []
def add(top, card, d, r, rows, **more):
    files.append(("%s/%s" % (top, card), d)); rows.append(dict(path=files[-1][0], card_path=card, bytes=len(d), sha256=sha(d), runtime=r, **more))
for f in ("boot.kui", "runtime.kui"): add("1-NEW", "KUI/" + f, kn, rn, changed)
add("1-NEW", CARD, rd, rr, changed, games="the six games of this round, no other")
for f in ("boot.kui", "runtime.kui"): add("2-BACK", "KUI/" + f, ko, ro, back)
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music: a fixed home for the reader in six refused games (docs/cdda-b1-build-spec.md)",
    "packaged_at": subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip(),
    "gui": {"build": GUI, "replaced": True, "status": "replaces %s; every other game keeps its reader and its route" % OLDGUI},
    "changed": changed, "files_to_go_back": back,
    "retained": {"everything else": "every other reader, STREAM.TXT, banks, settings, cards, saves and games"},
    "excluded": "KUPs, activation records, banks, settings, game and user data",
    "console": "not run on a console; host checks only"}
text = open(os.path.join(E, "README.template.txt")).read()
for k, v in {"@GUI@": GUI, "@OLDGUI@": OLDGUI, "@GUIBYTES@": format(len(kn), ","), "@B1BYTES@": format(len(rd), ","),
             "@B1@": rr["build"], "@B1CRC@": rr["crc32"].upper()}.items():
    assert k in text, k; text = text.replace(k, v)
bad = [l for l in text.splitlines() if len(l) > 72]; assert "@" not in text and not bad, bad
files = [("README.txt", text.encode("ascii")), ("INVENTORY.json", (json.dumps(inventory, indent=2) + "\n").encode("ascii"))] + files
files.append(("SHA256SUMS.txt", "".join("%s  %s\n" % (sha(d), p) for p, d in files).encode("ascii")))
os.makedirs(out, exist_ok=True); zp = os.path.join(out, name)
with zipfile.ZipFile(zp, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for p, d in files:
        i = zipfile.ZipInfo(p, (now.year, now.month, now.day, now.hour, now.minute, 0)); i.compress_type = zipfile.ZIP_DEFLATED; i.external_attr = 0o644 << 16
        z.writestr(i, d)
with zipfile.ZipFile(zp) as z: assert z.namelist() == [p for p, _ in files] and all(z.read(p) == d for p, d in files)
for p, d in (files[0], files[1], files[-1]): open(os.path.join(E, "package-" + p), "wb").write(d)
z = read(zp); print(name, len(z), sha(z))
