#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the K-UI with the shared CD music reader that has Speed Devils' shutdown proof
(docs/cdda-speed-devils-pal-stop.md) as one manual-copy archive: 1-COPY/ holds the K-UI and the reader, 2-BACK/ the
K-UI and the reader that the console ran before.
usage: package.py OUTDIR KUI_RUNTIME   (from the repository root, clean tree; every file is read, checked and copied in)"""
import datetime, hashlib, json, os, re, struct, subprocess, sys, zipfile, zlib, zoneinfo
out, new_kui = sys.argv[1:]
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../.."))
OLD, OLDGUI = os.path.join(REPO, "docs/evidence/cdda-sg2-room-build/kui-runtime-91586fca9239.kui"), "91586fca9239"
NEWR, OLDR = "1d2c1d1df3ee", "4f931ddd3515"
def sha(d): return hashlib.sha256(d).hexdigest()
def read(p): return open(p, "rb").read()
def reader(d):
    crc = struct.unpack_from("<I", d, 32)[0]; assert crc == zlib.crc32(d[64:]); return d[40:52].decode(), len(d) - 64, crc
def runtime(p): return json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", p], text=True))
def git(*a): return subprocess.check_output(["git", "-C", REPO, *a], text=True)
kn, ko = read(new_kui), read(OLD); rn, ro = runtime(new_kui), runtime(OLD); GUI = rn["build"]
assert ro["build"] == OLDGUI and kn != ko
source = git("rev-parse", GUI).strip(); assert source.startswith(GUI)
assert subprocess.call(["git", "-C", REPO, "merge-base", "--is-ancestor", OLDGUI, GUI]) == 0
sys.path.insert(0, os.path.join(REPO, "tools")); import stage_distribution
assert stage_distribution.reader_digest() == json.load(open(os.path.join(REPO, "config/distribution.json")))["reader_inputs_sha256"]
# K-UI's only change is this reader's row: build, size and CRC-32.
code = lambda c: [l for l in re.sub(r"/\*.*?\*/", "", git("show", c + ":src/apps/games_cdda_trials.inc"), flags=re.S).splitlines() if l.strip()]
a, b = code(OLDGUI), code(GUI); assert len(a) == len(b); d = [(x, y) for x, y in zip(a, b) if x != y]; assert len(d) == 1
mn = read(os.path.join(E, "retail-native-cdda-rows-%s.kui" % NEWR)); mo = read(os.path.join(REPO, "docs/evidence/cdda-rows-build/retail-native-cdda-rows-%s.kui" % OLDR))
for m, line, name_, k in ((mo, d[0][0], OLDR, ko), (mn, d[0][1], NEWR, kn)):
    build, size, crc = reader(m); assert build == name_ and line.endswith('"0:/KUI/apps/games/retail-native-cdda-rows.kui","%s",%du,0x%08xu};' % (build, size, crc))
    assert build.encode() in k
assert OLDR.encode() not in kn and NEWR.encode() not in ko
assert b"Running K-UI 3.0 RC1 SD runtime build " + GUI.encode() in kn
M = "KUI/apps/games/retail-native-cdda-rows.kui"
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-Speed-Devils-Fix-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, GUI)
files, changed, back = [], [], []
def add(top, card, d, rows, **more):
    files.append(("%s/%s" % (top, card), d)); rows.append(dict(path=files[-1][0], card_path=card, bytes=len(d), sha256=sha(d), **more))
for f in ("boot.kui", "runtime.kui"): add("1-COPY", "KUI/" + f, kn, changed, runtime=rn)
add("1-COPY", M, mn, changed, build=NEWR, crc32="%08X" % reader(mn)[2])
for f in ("boot.kui", "runtime.kui"): add("2-BACK", "KUI/" + f, ko, back, runtime=ro)
add("2-BACK", M, mo, back, build=OLDR, crc32="%08X" % reader(mo)[2])
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "Speed Devils (Europe): a frame between the controller driver's shutdown and restart (docs/cdda-speed-devils-pal-stop.md)",
    "packaged_at": git("rev-parse", "HEAD").strip(),
    "gui": {"build": GUI, "source": source, "replaced": True, "status": "replaces %s; its only change is the name of this reader" % OLDGUI},
    "changed": changed, "files_to_go_back": back,
    "retained": {"everything else": "every other reader (reader M 38a776620a43 among them), songs, STREAM.TXT, banks, settings, cards, saves and games"},
    "excluded": "KUPs, activation records, banks, settings, game and user data",
    "console": "not run on a console; host checks only"}
text = open(os.path.join(E, "README.template.txt")).read(); delta = len(kn) - len(ko)
for k, v in {"@GUI@": GUI, "@OLDGUI@": OLDGUI, "@GUIBYTES@": format(len(kn), ","), "@OLDBYTES@": format(len(ko), ","),
             "@DELTA@": "%+d bytes" % delta if delta else "no change", "@MBYTES@": format(len(mn), ","), "@OLDMBYTES@": format(len(mo), ","),
             "@PREPARED@": now.strftime("%d %B %Y, %H:%M ") + zone}.items():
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
z = read(zp); print(name, len(z), sha(z)); print("K-UI %s: %d bytes (%+d against %s)" % (GUI, len(kn), delta, OLDGUI))
