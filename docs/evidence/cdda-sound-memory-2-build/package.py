#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the test ZIP of reader sm2 (docs/cdda-few-tracks-failures.md): 1-COPY/ holds K-UI and the new reader, 4-BACK/ the
K-UI it replaces. usage: package.py OUTDIR KUI_RUNTIME OLD_KUI_RUNTIME   (every file is read, checked and copied in)"""
import datetime, hashlib, json, os, struct, subprocess, sys, zipfile, zlib, zoneinfo
out, new_kui, old_kui = sys.argv[1:]; os.makedirs(out, exist_ok=True)
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../.."))
G, OLDGUI, READER = "KUI/apps/games/", "a7c675bbcd79", "9f5c2a7d1a29"
READER_SHA = "359dd73b2c8fb6411e6a27b904dc7a8438c7dc0220f8ae30de1951874bbffc82"
OLD_SHA = "539b8129f589fb77b69756fd42e3a09b7cabe460a696d1f345fbbbf1f4c65244"
def sha(d): return hashlib.sha256(d).hexdigest()
def read(p): return open(p, "rb").read()
def git(*a): return subprocess.check_output(["git", "-C", REPO, *a], text=True)
def envelope(d):
    crc = struct.unpack_from("<I", d, 32)[0]; assert crc == zlib.crc32(d[64:]); return d[40:52].decode(), "%08X" % crc
def runtime(p): return json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", p], text=True))
kn = read(new_kui); rn = runtime(new_kui); GUI = rn["build"]; source = git("rev-parse", GUI).strip(); assert source.startswith(GUI)
# Only documentation may follow the commit K-UI was built from.
extra = [x for x in git("diff", "--name-only", source, "HEAD").split() if not x.startswith("docs/")]
assert not extra, extra
for line in (READER, OLDGUI): assert subprocess.call(["git", "-C", REPO, "merge-base", "--is-ancestor", line, GUI]) == 0
r = read(os.path.join(E, "retail-native-cdda-sm2-%s.kui" % READER)); assert sha(r) == READER_SHA and envelope(r) == (READER, "BAEF57DD") and len(r) == 378228
pin = '"0:/KUI/apps/games/retail-native-cdda-sm2.kui","%s",%du,0x%su}' % (READER, len(r) - 64, "baef57dd")
assert git("show", source + ":src/apps/games_cdda_trials.inc").count(pin) == 1 and kn.count(b"retail-native-cdda-sm2.kui") >= 1
ko = read(old_kui); assert sha(ko) == OLD_SHA and envelope(ko)[0] == OLDGUI
files, changed, back = [], [], []
def add(top, card, d, rows, **more):
    files.append(("%s/%s" % (top, card), d)); rows.append(dict(path=files[-1][0], card_path=card, bytes=len(d), sha256=sha(d), **more))
for f in ("boot.kui", "runtime.kui"): add("1-COPY", "KUI/" + f, kn, changed, runtime=rn)
add("1-COPY", G + "retail-native-cdda-sm2.kui", r, changed, build=READER, crc32="BAEF57DD", note="new; NFL Blitz 2000 and 2001, Arabian Nights, Record of Lodoss War (Japan)")
for f in ("boot.kui", "runtime.kui"): add("4-BACK", "KUI/" + f, ko, back, build=OLDGUI)
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-CD-Music-Blitz-Arabian-Lodoss-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, GUI)
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name, "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music reader sm2: five programs that load sounds into sound memory, and one that is short of memory (docs/cdda-few-tracks-failures.md)",
    "packaged_at": git("rev-parse", "HEAD").strip(),
    "gui": {"build": GUI, "source": source, "replaced": True, "status": "contains " + OLDGUI},
    "changed": changed, "files_to_go_back": back,
    "retained": {"everything else": "every other file on the card is left as it is"},
    "excluded": "KUPs, activation records, banks, settings, game and user data", "console": "not run on a console; host checks only"}
text = read(os.path.join(E, "README.template.txt")).decode()
for k, v in {"@GUI@": GUI, "@OLDGUI@": OLDGUI, "@PREPARED@": now.strftime("%d %B %Y, %H:%M ") + zone, "@OLDBYTES@": format(len(ko), ","),
             "@GUIBYTES@": format(len(kn), ","), "@SM2BYTES@": format(len(r), ","), "@DELTA@": "%+d bytes" % (len(kn) - len(ko))}.items():
    assert k in text, k; text = text.replace(k, v)
bad = [l for l in text.splitlines() if len(l) > 72]; assert "@" not in text and not bad, bad
files = [("README.txt", text.encode("ascii")), ("INVENTORY.json", (json.dumps(inventory, indent=2) + "\n").encode("ascii"))] + files
files.append(("SHA256SUMS.txt", "".join("%s  %s\n" % (sha(d), p) for p, d in files).encode("ascii")))
zp = os.path.join(out, name)
with zipfile.ZipFile(zp, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for p, d in files:
        i = zipfile.ZipInfo(p, (now.year, now.month, now.day, now.hour, now.minute, 0)); i.compress_type = zipfile.ZIP_DEFLATED; i.external_attr = 0o644 << 16
        z.writestr(i, d)
with zipfile.ZipFile(zp) as z: assert z.namelist() == [p for p, _ in files] and all(z.read(p) == d for p, d in files)
for p, d in (files[0], files[1], files[-1]): open(os.path.join(E, "package-" + p), "wb").write(d)
z = read(zp); print(name, len(z), sha(z)); print("K-UI %s: %d bytes (%+d against the installed one)" % (GUI, len(kn), len(kn) - len(ko)))
