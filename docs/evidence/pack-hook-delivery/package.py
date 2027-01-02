#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the test ZIP of pack step A (docs/pack-hook-proof-spec.md, 9).
1-COPY/ holds K-UI, the reader of 11 December and both switch files (stop
wins while both are there), 2-AFTER/ the usual reader, 3-BACK/ K-UI 3.0 RC2.
usage: package.py OUTDIR KUI_RUNTIME READER RC2_SD_ZIP   (every file is read, checked and copied in)"""
import datetime, hashlib, json, os, struct, subprocess, sys, zipfile, zlib, zoneinfo
out, new_kui, reader, rc2 = sys.argv[1:]; os.makedirs(out, exist_ok=True)
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../.."))
G, OLDGUI, READER = "KUI/apps/games/", "a41ab75b56b9", "9e2427c951f6"
READER_SHA = "72c1e170155ca171c317d324c3ccaae0f1f8880b33ccf81bc59981ece3c57b78"
RC2_SHA = "d7bb7aa0ae5e1d485406ddffa1849372a188cbb22a3462e7489f3e52adabe1b4"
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
for line in ("fd3df5a0f801", OLDGUI): assert subprocess.call(["git", "-C", REPO, "merge-base", "--is-ancestor", line, GUI]) == 0
r = read(reader); assert sha(r) == READER_SHA and envelope(r) == (READER, "6A38D18E")
assert sha(read(rc2)) == RC2_SHA; z2 = zipfile.ZipFile(rc2); ko = z2.read("KUI/runtime.kui")
assert ko == z2.read("KUI/boot.kui") and envelope(ko)[0] == OLDGUI
usual = z2.read(G + "retail-physical.kui")
assert usual == read(os.path.join(REPO, "resources/distribution/apps/games/retail-physical.kui"))
files, changed, after, back = [], [], [], []
def add(top, card, d, rows, **more):
    files.append(("%s/%s" % (top, card), d)); rows.append(dict(path=files[-1][0], card_path=card, bytes=len(d), sha256=sha(d), **more))
for f in ("boot.kui", "runtime.kui"): add("1-COPY", "KUI/" + f, kn, changed, runtime=rn)
add("1-COPY", G + "retail-physical.kui", r, changed, build=READER, crc32="6A38D18E", note="the delivered bytes of 11 December 2026, retained")
add("1-COPY", G + "pack-hook-stop.txt", b"K-UI pack disc test, part 1 (stop mode). Delete this file for part 2.\r\n", changed)
add("1-COPY", G + "pack-hook-pass.txt", b"K-UI pack disc test, part 2 (pass mode). Delete this file after the test.\r\n", changed)
add("2-AFTER", G + "retail-physical.kui", usual, after, build=envelope(usual)[0])
for f in ("boot.kui", "runtime.kui"): add("3-BACK", "KUI/" + f, ko, back, build=OLDGUI)
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-Pack-Hook-Proof-%s-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, GUI, READER)
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name, "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "Pack discs, step A: proof of the hand-over hook (docs/pack-hook-proof-spec.md)", "packaged_at": git("rev-parse", "HEAD").strip(),
    "gui": {"build": GUI, "source": source, "replaced": True, "status": "contains fd3df5a0f801 and K-UI 3.0 RC2 " + OLDGUI},
    "changed": changed, "usual_reader_to_put_back": after, "files_to_go_back": back,
    "retained": {"everything else": "every other file on the card is left as it is"},
    "excluded": "KUPs, activation records, banks, settings, game and user data", "console": "not run on a console; host checks only"}
text = read(os.path.join(E, "README.template.txt")).decode()
for k, v in {"@GUI@": GUI, "@PREPARED@": now.strftime("%d %B %Y, %H:%M ") + zone, "@OLDBYTES@": format(len(ko), ","),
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
z = read(zp); print(name, len(z), sha(z)); print("K-UI %s: %d bytes (%+d against RC2)" % (GUI, len(kn), len(kn) - len(ko)))
