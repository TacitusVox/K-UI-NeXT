#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble K-UI with Fire Pro Wrestling D's own reader and Roadsters' diagnostic reader as one manual-copy archive:
1-COPY/ holds K-UI and the two new readers, 2-BACK/ the K-UI that the console ran before (its readers are still on the card).
usage: package.py OUTDIR KUI_RUNTIME   (from the repository root, clean tree; every file is read, checked and copied in)"""
import datetime, hashlib, json, os, re, struct, subprocess, sys, zipfile, zlib, zoneinfo
out, new_kui = sys.argv[1:]
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../.."))
OLDGUI = "a4a604100142"; OLD = os.path.join(REPO, "docs/evidence/cdda-b1-fire-pro/kui-runtime-%s.kui" % OLDGUI)
NEW = {"fp": "9f98ffd68fd3", "rd": "1f7932f2ca10"}
KEPT = {"b1": ("cdda-b1-fire-pro", "f4515fbd0d9d"), "sm": ("cdda-sound-memory-build", "1b8a1fb3dd39")}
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
table = re.sub(r"/\*.*?\*/", "", git("show", GUI + ":src/apps/games_cdda_trials.inc"), flags=re.S)
def row(k, m, gui):
    build, size, crc = reader(m); assert build.encode() in gui
    assert '"0:/KUI/apps/games/retail-native-cdda-%s.kui","%s",%du,0x%08xu}' % (k, build, size, crc) in re.sub(r"\s+", "", table), k
    return build
mods = {k: read(os.path.join(E, "retail-native-cdda-%s-%s.kui" % (k, b))) for k, b in NEW.items()}
for k, m in mods.items(): assert row(k, m, kn) == NEW[k] and NEW[k].encode() not in ko
for k, (d, b) in KEPT.items():  # both K-UIs still take the card's files for the other discs of these two readers
    m = read(os.path.join(REPO, "docs/evidence", d, "retail-native-cdda-%s-%s.kui" % (k, b))); assert row(k, m, kn) == b and b.encode() in ko
assert b"Running K-UI 3.0 RC1 SD runtime build " + GUI.encode() in kn
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-Fire-Pro-Fix-Roadsters-Diag-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, GUI)
files, changed, back = [], [], []
def add(top, card, d, rows, **more):
    files.append(("%s/%s" % (top, card), d)); rows.append(dict(path=files[-1][0], card_path=card, bytes=len(d), sha256=sha(d), **more))
for f in ("boot.kui", "runtime.kui"): add("1-COPY", "KUI/" + f, kn, changed, runtime=rn)
for k, m in mods.items(): add("1-COPY", "KUI/apps/games/retail-native-cdda-%s.kui" % k, m, changed, build=NEW[k], crc32="%08X" % reader(m)[2], new_file=True)
for f in ("boot.kui", "runtime.kui"): add("2-BACK", "KUI/" + f, ko, back, runtime=ro)
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "Fire Pro Wrestling D: the music's gaps (docs/cdda-fire-pro-wrestling-d.md). Roadsters: a page in place of the reboot (docs/cdda-roadsters-reboot.md)",
    "packaged_at": git("rev-parse", "HEAD").strip(),
    "gui": {"build": GUI, "source": source, "replaced": True, "status": "replaces %s; Fire Pro Wrestling D and Roadsters take a reader file of their own" % OLDGUI},
    "changed": changed, "files_to_go_back": back,
    "retained": {"retail-native-cdda-b1.kui": "f4515fbd0d9d, for its other five discs", "retail-native-cdda-sm.kui": "1b8a1fb3dd39, for Hydro Thunder and Centipede",
                 "everything else": "every other reader, songs, STREAM.TXT, banks, settings, cards, saves and games"},
    "excluded": "KUPs, activation records, banks, settings, game and user data",
    "console": "not run on a console; host checks only"}
text = open(os.path.join(E, "README.template.txt")).read(); delta = len(kn) - len(ko)
for k, v in {"@GUI@": GUI, "@OLDGUI@": OLDGUI, "@GUIBYTES@": format(len(kn), ","), "@OLDBYTES@": format(len(ko), ","), "@DELTA@": "%+d bytes" % delta,
             "@FPBYTES@": format(len(mods["fp"]), ","), "@RDBYTES@": format(len(mods["rd"]), ","), "@PREPARED@": now.strftime("%d %B %Y, %H:%M ") + zone}.items():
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
