#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble K-UI with the reader for Mortal Kombat Gold (US) and South Park Rally (US) as one manual-copy archive: 1-COPY/ holds K-UI
and the reader, 2-BACK/ the K-UI that the console ran before.
usage: package.py OUTDIR KUI_RUNTIME   (from the repository root, clean tree; every file is read, checked and copied in)"""
import datetime, hashlib, json, os, re, struct, subprocess, sys, zipfile, zlib, zoneinfo
out, new_kui = sys.argv[1:]
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../.."))
LAST = os.path.join(REPO, "docs/evidence/cdda-b2-build")
OLDGUI = "34d0631a92ed"; OLD = os.path.join(LAST, "kui-runtime-%s.kui" % OLDGUI)
MK, WAS = "8ad13adec18f", "ff76b427d4c2"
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
def table(gui): return re.sub(r"\s+", "", re.sub(r"/\*.*?\*/", "", git("show", gui + ":src/apps/games_cdda_trials.inc"), flags=re.S))
def row(m, name, gui, kui):
    build, size, crc = reader(m); assert build.encode() in kui
    r = '"0:/KUI/apps/games/retail-native-cdda-%s.kui","%s",%du,0x%08xu}' % (name, build, size, crc); assert table(gui).count(r) == 1
    return build, r
mk = read(os.path.join(E, "retail-native-cdda-mk-%s.kui" % MK)); b2 = read(os.path.join(LAST, "retail-native-cdda-b2-%s.kui" % WAS))
bk, rowk = row(mk, "mk", GUI, kn); row(b2, "b2", GUI, kn); row(b2, "b2", OLDGUI, ko)
assert bk == MK and MK.encode() not in ko
# Every other disc keeps its reader: the table is the old one with the new file's row, Mortal Kombat Gold's two and South Park Rally's change.
def rows(gui): return re.findall(r'\{"[^"]+","V[^"]+",.*?&trial_\w+\}', table(gui))
gone, new = [r for r in rows(OLDGUI) if r not in rows(GUI)], [r for r in rows(GUI) if r not in rows(OLDGUI)]
assert len(rows(OLDGUI)) >= 50 and len(new) >= 2 and all(r.endswith("&trial_mk}") for r in new) and not [r for r in gone if "T-8116N" not in r], (gone, new)
assert sorted(re.search(r'"(T-?\w+)","(V[\d.]+)"', r).groups() for r in new) == [("T-8116N", "V1.001"), ("T-9701N", "V1.001"), ("T-9701N", "V1.006")], new
assert b"Running K-UI 3.0 RC1 SD runtime build " + GUI.encode() in kn
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-CD-Music-Mortal-Kombat-Gold-South-Park-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, GUI)
files, changed, back = [], [], []
def add(top, card, d, rows, **more):
    files.append(("%s/%s" % (top, card), d)); rows.append(dict(path=files[-1][0], card_path=card, bytes=len(d), sha256=sha(d), **more))
for f in ("boot.kui", "runtime.kui"): add("1-COPY", "KUI/" + f, kn, changed, runtime=rn)
add("1-COPY", "KUI/apps/games/retail-native-cdda-mk.kui", mk, changed, build=MK, crc32="%08X" % reader(mk)[2], replaces=None)
for f in ("boot.kui", "runtime.kui"): add("2-BACK", "KUI/" + f, ko, back, runtime=ro)
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music for Mortal Kombat Gold (US, V1.006 and V1.001) and the fix for South Park Rally (US) (docs/cdda-mk-gold-study.md, docs/cdda-south-park-lock.md)",
    "packaged_at": git("rev-parse", "HEAD").strip(),
    "gui": {"build": GUI, "source": source, "replaced": True, "status": "replaces %s; Mortal Kombat Gold (US) and South Park Rally (US) take the new reader file" % OLDGUI},
    "changed": changed, "files_to_go_back": back,
    "retained": {"everything else": "every other reader, the b2 file for Reel Fishing Wild and Virtual-On among them, songs, STREAM.TXT, banks, settings, cards, saves and games"},
    "excluded": "KUPs, activation records, banks, settings, game and user data",
    "console": "not run on a console; host checks only"}
text = open(os.path.join(E, "README.template.txt")).read(); delta = len(kn) - len(ko)
for k, v in {"@GUI@": GUI, "@OLDGUI@": OLDGUI, "@GUIBYTES@": format(len(kn), ","), "@OLDBYTES@": format(len(ko), ","), "@DELTA@": "%+d bytes" % delta,
             "@MKBYTES@": format(len(mk), ","), "@PREPARED@": now.strftime("%d %B %Y, %H:%M ") + zone}.items():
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
