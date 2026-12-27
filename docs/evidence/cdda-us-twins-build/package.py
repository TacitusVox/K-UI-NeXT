#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble K-UI and the reader for Looney Tunes Space Race (US) and Razor Freestyle Scooter (US) as one manual-copy archive: 1-COPY/ holds K-UI and the reader
file, 2-BACK/ the K-UI of the last console round (it does not use this reader file).
usage: package.py OUTDIR KUI_RUNTIME   (from the repository root, clean tree; every file is read, checked and copied in)"""
import datetime, hashlib, json, os, re, struct, subprocess, sys, zipfile, zlib, zoneinfo
out, new_kui = sys.argv[1:]
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../.."))
LAST = os.path.join(REPO, "docs/evidence/cdda-speed-devils-online-us-build")
OLDGUI = "9c99ac4544a2"; OLD = os.path.join(LAST, "kui-runtime-%s.kui" % OLDGUI)
NEW = {"us": "81bc89e6b7a3"}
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
d = {n: read(os.path.join(E, "retail-native-cdda-%s-%s.kui" % (n, b))) for n, b in NEW.items()}
# Every other disc keeps its reader: the table without this reader and the two discs' rows is the last round's K-UI's.
t = table(GUI); crcs = {}
build, size, crcs["us"] = reader(d["us"]); assert build == NEW["us"] and build.encode() in kn and build.encode() not in ko
own = 'staticconststructcdda_trial_readertrial_us={"0:/KUI/apps/games/retail-native-cdda-us.kui","%s",%du,0x%08xu};' % (build, size, crcs["us"])
assert t.count(own) == 1; t = t.replace(own, "")
rows = re.findall(r'\{"T15116N","V1\.000","U",108344u,0xd530f1a4u,\{[0-9a-fx,]*\},&trial_us\},|\{"T40219N","V1\.000","U",849824u,0xe3bbd1f1u,\{[0-9a-fx,]*\},&trial_us\},', t)
assert len(rows) == 2 == t.count("trial_us")
for x in rows: t = t.replace(x, "")
assert t == table(OLDGUI)
assert b"Running K-UI 3.0 RC1 SD runtime build " + GUI.encode() in kn
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-CD-Music-Looney-Tunes-and-Razor-US-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, GUI)
files, changed, back = [], [], []
def add(top, card, d, rows, **more):
    files.append(("%s/%s" % (top, card), d)); rows.append(dict(path=files[-1][0], card_path=card, bytes=len(d), sha256=sha(d), **more))
for f in ("boot.kui", "runtime.kui"): add("1-COPY", "KUI/" + f, kn, changed, runtime=rn)
add("1-COPY", "KUI/apps/games/retail-native-cdda-us.kui", d["us"], changed, build=NEW["us"], crc32="%08X" % crcs["us"], replaces=None)
for f in ("boot.kui", "runtime.kui"): add("2-BACK", "KUI/" + f, ko, back, runtime=ro)
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "Looney Tunes Space Race (US, T15116N V1.000) and Razor Freestyle Scooter (US, T40219N V1.000): CD music (docs/evidence/cdda-us-twins-build/README.md)",
    "packaged_at": git("rev-parse", "HEAD").strip(),
    "gui": {"build": GUI, "source": source, "replaced": True, "status": "replaces 9c99ac4544a2; the only one that names this reader build"},
    "changed": changed, "files_to_go_back": back,
    "retained": {"everything else": "every other reader, 46dd1d7d0211 for Speed Devils Online (US) and 5708ddc599b8 for Looney Tunes Space Race (Europe) among them, songs, STREAM.TXT, banks, settings, cards, saves and games"},
    "excluded": "KUPs, activation records, banks, settings, game and user data",
    "console": "not run on a console; host checks only"}
text = open(os.path.join(E, "README.template.txt")).read(); delta = len(kn) - len(ko)
for k, v in {"@GUI@": GUI, "@OLDGUI@": OLDGUI, "@GUIBYTES@": format(len(kn), ","), "@OLDBYTES@": format(len(ko), ","), "@DELTA@": "%+d bytes" % delta,
             "@USBYTES@": format(len(d["us"]), ","), "@PREPARED@": now.strftime("%d %B %Y, %H:%M ") + zone}.items():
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
