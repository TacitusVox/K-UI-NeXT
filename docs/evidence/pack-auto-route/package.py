#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the test ZIP of pack step D (docs/pack-auto-route-spec.md, 7). 1-COPY/ holds K-UI, the pack reader under its own
name and CD music reader sm2, 4-BACK/ the K-UI it replaces.
usage: package.py OUTDIR KUI_RUNTIME OLD_KUI_RUNTIME SM2_READER   (every file is read, checked and copied in)"""
import datetime, hashlib, json, os, struct, subprocess, sys, zipfile, zlib, zoneinfo
out, new_kui, old_kui, sm2 = sys.argv[1:]; os.makedirs(out, exist_ok=True)
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../.."))
G, OLDGUI, READER = "KUI/apps/games/", "e6383b4df9b7", "9e2427c951f6"
READER_SHA = "72c1e170155ca171c317d324c3ccaae0f1f8880b33ccf81bc59981ece3c57b78"
OLD_SHA = "f86d91f41bbd3435a03d7db35b114d3d5a5afe639286ebf948e1a4a09c983332"
def sha(d): return hashlib.sha256(d).hexdigest()
def read(p): return open(p, "rb").read()
def git(*a): return subprocess.check_output(["git", "-C", REPO, *a], text=True)
def envelope(d):
    crc = struct.unpack_from("<I", d, 32)[0]; assert crc == zlib.crc32(d[64:]); return d[40:52].decode(), "%08X" % crc
def runtime(p): return json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", p], text=True))
kn = read(new_kui); rn = runtime(new_kui); GUI = rn["build"]; source = git("rev-parse", GUI).strip(); assert source.startswith(GUI)
# Only documentation may follow the commit K-UI was built from.
extra = [x for x in git("diff", "--name-only", source, "HEAD").split() if not x.startswith(("docs/", "tests/"))]
assert not extra, extra
for line in (READER, OLDGUI): assert subprocess.call(["git", "-C", REPO, "merge-base", "--is-ancestor", line, GUI]) == 0
r = read(os.path.join(E, "retail-native-foreground-%s.kui" % READER)); assert sha(r) == READER_SHA and envelope(r) == (READER, "6A38D18E") and len(r) == 73728
ko = read(old_kui); assert sha(ko) == OLD_SHA and envelope(ko)[0] == OLDGUI
# The reader file that the replaced K-UI already needs, as its own ZIP's record names it.
m = read(sm2); M = [x for x in json.loads(read(os.path.join(E, "..", "cdda-sound-memory-2-build", "package-INVENTORY.json")))["changed"] if x["path"].endswith("-sm2.kui")]
assert len(M) == 1 and sha(m) == M[0]["sha256"] and len(m) == M[0]["bytes"]
files, changed, back = [], [], []
def add(top, card, d, rows, **more):
    files.append(("%s/%s" % (top, card), d)); rows.append(dict(path=files[-1][0], card_path=card, bytes=len(d), sha256=sha(d), **more))
for f in ("boot.kui", "runtime.kui"): add("1-COPY", "KUI/" + f, kn, changed, runtime=rn)
add("1-COPY", G + "retail-native-foreground.kui", r, changed, build=READER, crc32="6A38D18E", note="new name; the bytes of 11 December's retail-physical.kui")
add("1-COPY", G + "retail-native-cdda-sm2.kui", m, changed, build=envelope(m)[0], crc32=envelope(m)[1], note="as in the ZIP of K-UI " + OLDGUI)
for f in ("boot.kui", "runtime.kui"): add("4-BACK", "KUI/" + f, ko, back, build=OLDGUI)
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-Pack-Games-Automatic-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, GUI)
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name, "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "Pack discs, step D: K-UI chooses the reader (docs/pack-auto-route-spec.md)", "packaged_at": git("rev-parse", "HEAD").strip(),
    "gui": {"build": GUI, "source": source, "replaced": True, "status": "contains " + OLDGUI},
    "changed": changed, "files_to_go_back": back,
    "retained": {"everything else": "every other file on the card is left as it is"},
    "excluded": "KUPs, activation records, banks, settings, game and user data", "console": "not run on a console; host checks only"}
text = read(os.path.join(E, "README.template.txt")).decode()
for k, v in {"@GUI@": GUI, "@OLD@": OLDGUI, "@PREPARED@": now.strftime("%d %B %Y, %H:%M ") + zone, "@OLDBYTES@": format(len(ko), ","),
             "@GUIBYTES@": format(len(kn), ","), "@DELTA@": "%+d bytes" % (len(kn) - len(ko))}.items():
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
