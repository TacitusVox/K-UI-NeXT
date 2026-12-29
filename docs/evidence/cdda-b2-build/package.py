#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble K-UI with round B2's reader and Roadsters' reader without the crash page as one manual-copy archive: 1-COPY/ holds
K-UI and the two readers, 2-BACK/ the K-UI that the console ran before with the Roadsters reader that belongs to it.
usage: package.py OUTDIR KUI_RUNTIME   (from the repository root, clean tree; every file is read, checked and copied in)"""
import datetime, hashlib, json, os, re, struct, subprocess, sys, zipfile, zlib, zoneinfo
out, new_kui = sys.argv[1:]
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../.."))
LAST = os.path.join(REPO, "docs/evidence/cdda-roadsters-drawing-buffer")
OLDGUI = "8e4523f98fcf"; OLD = os.path.join(LAST, "kui-runtime-%s.kui" % OLDGUI)
B2, NEW, WAS = "ff76b427d4c2", "e4f2d9876aca", "e3ad7bb55cfe"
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
mb, mn, mo = (read(os.path.join(d, "retail-native-cdda-%s-%s.kui" % x)) for d, x in ((E, ("b2", B2)), (E, ("rd", NEW)), (LAST, ("rd", WAS))))
(bb, rowb), (bn, rown), (bo, rowo) = row(mb, "b2", GUI, kn), row(mn, "rd", GUI, kn), row(mo, "rd", OLDGUI, ko)
assert (bb, bn, bo) == (B2, NEW, WAS) and not any(b.encode() in ko for b in (B2, NEW)) and WAS.encode() not in kn
# Every other disc keeps its reader: without the new switch's two blocks, the table is the old one with Roadsters' new build.
blocks = re.findall(r"#ifdefined\(KUI_NATIVE_B2_ARENA\)&&KUI_NATIVE_B2_ARENA.*?#endif", table(GUI)); assert len(blocks) == 2
rest = table(GUI)
for b in blocks: rest = rest.replace(b, "", 1)
assert "trial_b2" not in rest and rest == table(OLDGUI).replace(rowo, rown) and "".join(blocks).count("&trial_b2}") == 4
assert b"Running K-UI 3.0 RC1 SD runtime build " + GUI.encode() in kn
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-CD-Music-Virtual-On-Fishing-Rally-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, GUI)
files, changed, back = [], [], []
def add(top, card, d, rows, **more):
    files.append(("%s/%s" % (top, card), d)); rows.append(dict(path=files[-1][0], card_path=card, bytes=len(d), sha256=sha(d), **more))
for f in ("boot.kui", "runtime.kui"): add("1-COPY", "KUI/" + f, kn, changed, runtime=rn)
A, RD = "KUI/apps/games/retail-native-cdda-b2.kui", "KUI/apps/games/retail-native-cdda-rd.kui"
add("1-COPY", A, mb, changed, build=B2, crc32="%08X" % reader(mb)[2], replaces=None)
add("1-COPY", RD, mn, changed, build=NEW, crc32="%08X" % reader(mn)[2], replaces=WAS)
for f in ("boot.kui", "runtime.kui"): add("2-BACK", "KUI/" + f, ko, back, runtime=ro)
add("2-BACK", RD, mo, back, build=WAS, crc32="%08X" % reader(mo)[2])
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music for Reel Fishing Wild (US), South Park Rally (US) and Virtual-On (US, Japan); Roadsters' reader without the crash page (docs/cdda-b2-build.md)",
    "packaged_at": git("rev-parse", "HEAD").strip(),
    "gui": {"build": GUI, "source": source, "replaced": True, "status": "replaces %s; four more discs take a reader of their own, Roadsters a new build" % OLDGUI},
    "changed": changed, "files_to_go_back": back,
    "retained": {"everything else": "every other reader, songs, STREAM.TXT, banks, settings, cards, saves and games"},
    "excluded": "KUPs, activation records, banks, settings, game and user data",
    "console": "not run on a console; host checks only"}
text = open(os.path.join(E, "README.template.txt")).read(); delta = len(kn) - len(ko)
for k, v in {"@GUI@": GUI, "@OLDGUI@": OLDGUI, "@GUIBYTES@": format(len(kn), ","), "@OLDBYTES@": format(len(ko), ","), "@DELTA@": "%+d bytes" % delta,
             "@B2BYTES@": format(len(mb), ","), "@RDBYTES@": format(len(mn), ","), "@PREPARED@": now.strftime("%d %B %Y, %H:%M ") + zone}.items():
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
