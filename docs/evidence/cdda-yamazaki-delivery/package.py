#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble Yamazaki's round (docs/cdda-yamazaki-study.md, section 7) as one manual-copy archive: 1-NEW/ holds the K-UI
that routes the disc, its reader, and round B1's reader unchanged, so that this archive also stands in for the six-game
one; 2-BACK/ holds K-UI 9697e21d4a05, the last one the owner's console has run.
usage: package.py OUTDIR KUI_RUNTIME READER   (from the repository root; both files are read, checked and copied in)"""
import datetime, hashlib, json, os, subprocess, sys, zipfile, zoneinfo
out, new_kui, reader = sys.argv[1:]
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../.."))
OLD = os.path.join(REPO, "docs/evidence/cdda-run-fix/kui-runtime-9697e21d4a05.kui"); OLDGUI = "9697e21d4a05"
SIX = os.path.join(REPO, "docs/evidence/cdda-b1-build/retail-native-cdda-b1-9b45e89e94cc.kui")
SIXSHA = json.load(open(os.path.join(REPO, "docs/evidence/cdda-b1-delivery/package-INVENTORY.json")))["changed"][2]["sha256"]
CARD, SIXCARD = "KUI/apps/games/retail-native-cdda-y.kui", "KUI/apps/games/retail-native-cdda-b1.kui"
def sha(d): return hashlib.sha256(d).hexdigest()
def read(p): return open(p, "rb").read()
def runtime(p): return json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", p], text=True))
installed = json.load(open(os.path.join(REPO, "docs/gui-lines.json")))["installed"]
kn, ko, rd, sx = read(new_kui), read(OLD), read(reader), read(SIX)
rn, ro, rr, rs = runtime(new_kui), runtime(OLD), runtime(reader), runtime(SIX)
GUI = rn["build"]
assert ro["build"] == OLDGUI and installed["build"] in ("24bbf42dda98", GUI), installed["build"]
assert sha(sx) == SIXSHA and rs["build"] == "9b45e89e94cc"
# K-UI knows a reader by its path, build, size and CRC alone: each packaged file must be the one it names.
src = "".join(subprocess.check_output(["git", "-C", REPO, "show", GUI + ":src/apps/games_cdda_trials.inc"], text=True).split())
for card, r in ((CARD, rr), (SIXCARD, rs)):
    pin = '"0:/%s","%s",%du,0x%su' % (card, r["build"], r["payload_bytes"], r["crc32"])
    assert "".join(pin.split()) in src, pin
    assert os.path.basename(card).encode() in kn and r["build"].encode() in kn and os.path.basename(card).encode() not in ko
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-CD-Music-Yamazaki-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, GUI)
files, changed, same, back = [], [], [], []
def add(top, card, d, r, rows, **more):
    files.append(("%s/%s" % (top, card), d)); rows.append(dict(path=files[-1][0], card_path=card, bytes=len(d), sha256=sha(d), runtime=r, **more))
for f in ("boot.kui", "runtime.kui"): add("1-NEW", "KUI/" + f, kn, rn, changed)
add("1-NEW", CARD, rd, rr, changed, games="Yamazaki (Japan), no other")
add("1-NEW", SIXCARD, sx, rs, same, games="the six games of round B1; the file of the six-game ZIP, byte for byte")
for f in ("boot.kui", "runtime.kui"): add("2-BACK", "KUI/" + f, ko, ro, back)
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music: Yamazaki (Japan) asks for less memory (docs/cdda-yamazaki-study.md)",
    "packaged_at": subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip(),
    "gui": {"build": GUI, "replaced": True, "status": "replaces 24bbf42dda98; every other game keeps its reader and its route"},
    "changed": changed, "included_unchanged": same, "files_to_go_back": back,
    "retained": {"everything else": "every other reader, STREAM.TXT, banks, settings, cards, saves and games"},
    "excluded": "KUPs, activation records, banks, settings, game and user data",
    "console": "not run on a console; host checks only"}
text = open(os.path.join(E, "README.template.txt")).read()
for k, v in {"@GUI@": GUI, "@OLDGUI@": OLDGUI, "@GUIBYTES@": format(len(kn), ","), "@YBYTES@": format(len(rd), ","),
             "@B1BYTES@": format(len(sx), ","), "@Y@": rr["build"], "@YCRC@": rr["crc32"].upper()}.items():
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
