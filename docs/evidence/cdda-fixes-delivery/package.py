#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble Cleopatra Fortune and the fixes of the fifteen studies as one manual-copy archive: 1-NEW/ holds the K-UI, the
eight new readers, the three readers of the earlier ZIPs of 24 December and the everyday CD music reader, unchanged;
2-BACK/ holds K-UI 9697e21d4a05, the last one the owner's console has run, and the older reader M that it names.
usage: package.py OUTDIR KUI_RUNTIME   (from the repository root; every file is read, checked and copied in)"""
import datetime, hashlib, json, os, re, subprocess, sys, zipfile, zoneinfo
out, new_kui = sys.argv[1:]
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../.."))
D, G = os.path.join(REPO, "docs/evidence"), "KUI/apps/games/retail-native-cdda"
OLD, OLDGUI = "cdda-run-fix/kui-runtime-9697e21d4a05.kui", "9697e21d4a05"
NEW = [("rows", "cdda-rows-build", "4f931ddd3515", "Speed Devils x3, Jet Coaster Dream 2, Freestyle Scooter, Stunt GP, Incoming x2, Expendable (Japan)"),
       ("sm", "cdda-sound-memory-build", "1b8a1fb3dd39", "Hydro Thunder x2, Centipede, Roadsters x2"),
       ("m", "cdda-nine-mb-build", "9279b5b7d51b", "Star Gladiator 2 and its trial disc, Plasma Sword x2; replaces 914a28b493c2"),
       ("w", "cdda-hidden-start-build", "f82e93563063", "Marionette Handler, Seventh Cross Evolution"),
       ("t", "cdda-shutokou-trial-build", "2d1c156bc592", "Shutokou Battle, trial disc"),
       ("r", "cdda-rogue-spear-build", "1a35e65b2b25", "Rogue Spear (Europe)"),
       ("vr", "cdda-v-rally-build", "597176e37754", "Test Drive V-Rally (US), V-Rally 2 Expert Edition (Europe)"),
       ("pd202", "cdda-cleopatra-build", "2109d2a0ef78", "Cleopatra Fortune (Japan)")]
SAME = [("", "cdda-run-fix", "1897440c59f4", "the everyday CD music reader; here for 4 Wheel Thunder x2, L.O.L. and Speed Devils Online (US)"),
        ("s", "cdda-run-fix", "5708ddc599b8", "Looney Tunes Space Race (Europe); the file of its ZIP of 24 December"),
        ("b1", "cdda-b1-build", "9b45e89e94cc", "the six games of round B1; the file of the six-game ZIP"),
        ("y", "cdda-yamazaki-build", "091554d03891", "Yamazaki (Japan); the file of its ZIP")]
OLDM = ("m", "cdda-all-tests-19dec", "914a28b493c2", "the older file m, for the older K-UI")
def sha(d): return hashlib.sha256(d).hexdigest()
def read(p): return open(p, "rb").read()
def runtime(p): return json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", p], text=True))
def git(*a): return subprocess.check_output(["git", "-C", REPO, *a], text=True)
def flat(t): return "".join(t.split())
def suffix(x): return "-" + x if x else ""
def load(row):
    x, folder, build, games = row
    p = os.path.join(D, folder, "retail-native-cdda%s-%s.kui" % (suffix(x), build)); d, r = read(p), runtime(p)
    assert r["build"] == build, (p, r)
    # The bytes are the committed ones, and every folder that lists its own files names the same SHA-256.
    assert git("hash-object", p).strip() == git("rev-parse", "HEAD:" + os.path.relpath(p, REPO)).strip(), p
    sums = os.path.join(D, folder, "SHA256SUMS")
    if os.path.exists(sums) and os.path.basename(p) in open(sums).read(): assert sha(d) in open(sums).read(), p
    return "%s%s.kui" % (G, suffix(x)), d, r, games
kn, ko = read(new_kui), read(os.path.join(D, OLD)); rn, ro = runtime(new_kui), runtime(os.path.join(D, OLD)); GUI = rn["build"]
assert ro["build"] == OLDGUI and kn != ko
# Each file must be the one the K-UI names: the table by path, build, payload size and CRC-32 (or a build "with runs" of
# the same reader). K-UI pins no build of the everyday reader: it takes the file by what the file says about itself. So
# here: the path is in the K-UI, and K-UI's launch check ran on this build for every disc that uses it.
def table(commit): return flat(git("show", commit + ":src/apps/games_cdda_trials.inc"))
def named(src, card, r, x):
    pin = '"0:/%s","%s",%du,0x%su' % (card, r["build"], r["payload_bytes"], r["crc32"])
    runs = '{&trial_%s,{"%s",%du,0x%su}}' % (x, r["build"], r["payload_bytes"], r["crc32"])
    return flat(pin) in src or flat(runs) in src
new, same, oldm = [load(r) for r in NEW], [load(r) for r in SAME], load(OLDM)
src, before = table(GUI), table(OLDGUI)
for row, f in list(zip(NEW, new)) + list(zip(SAME, same))[1:]:
    assert named(src, f[0], f[2], row[0]), f[0]
    assert os.path.basename(f[0]).encode() in kn and f[2]["build"].encode() in kn, f[0]
everyday = os.path.basename(same[0][0]).encode(); assert everyday in kn and everyday in ko
checked = open(os.path.join(E, "results/own-readers.txt")).read()
for disc in ("007", "008", "662", "launcher-sdo"):
    assert re.search(r"^ok +%s reader everyday %s READY and READY again" % (disc, same[0][2]["build"]), checked, re.M), disc
assert named(before, oldm[0], oldm[2], "m") and not named(src, oldm[0], oldm[2], "m")
earlier = {}
for p in ("cdda-b1-delivery", "cdda-yamazaki-delivery", "cdda-looney-tunes-run", "cdda-run-fix"):
    for r in json.load(open(os.path.join(D, p, "package-INVENTORY.json")))["changed"]: earlier.setdefault(r["card_path"], set()).add(r["sha256"])
for f in same: assert sha(f[1]) in earlier[f[0]], ("not the file of an earlier ZIP", f[0])
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-CD-Music-All-Fixes-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, GUI)
files, changed, keep, back = [], [], [], []
def add(top, card, d, r, rows, **more):
    files.append(("%s/%s" % (top, card), d)); rows.append(dict(path=files[-1][0], card_path=card, bytes=len(d), sha256=sha(d), runtime=r, **more))
for f in ("boot.kui", "runtime.kui"): add("1-NEW", "KUI/" + f, kn, rn, changed)
for f in new: add("1-NEW", f[0], f[1], f[2], changed, games=f[3])
for f in same: add("1-NEW", f[0], f[1], f[2], keep, games=f[3])
for f in ("boot.kui", "runtime.kui"): add("2-BACK", "KUI/" + f, ko, ro, back)
add("2-BACK", oldm[0], oldm[1], oldm[2], back, games=oldm[3])
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music: Cleopatra Fortune and the fixes of the studies of 24 December (docs/cdda-fixes-delivery.md)",
    "packaged_at": git("rev-parse", "HEAD").strip(),
    "gui": {"build": GUI, "replaced": True, "status": "replaces 805766aa1783; every disc that is not in the README keeps its reader and its route"},
    "changed": changed, "included_unchanged": keep, "files_to_go_back": back,
    "retained": {"everything else": "every other reader, STREAM.TXT, banks, settings, cards, saves and games"},
    "excluded": "KUPs, activation records, banks, settings, game and user data",
    "console": "not run on a console; host checks only"}
def sizes(fs): return "\n".join("      %-32s%s bytes" % (os.path.basename(f[0]), format(len(f[1]), ",")) for f in fs)
text = open(os.path.join(E, "README.template.txt")).read()
control = open(os.path.join(E, "CONTROL.txt")).read().strip("\n")
for k, v in {"@GUI@": GUI, "@OLDGUI@": OLDGUI, "@GUIBYTES@": format(len(kn), ","), "@NEWFILES@": sizes(new), "@SAMEFILES@": sizes(same),
             "@CONTROL@": control}.items():
    assert k in text, k; text = text.replace(k, v)
bad = [l for l in text.splitlines() if len(l) > 72]; assert "@" not in text and not bad, bad
# Every disc with a reader of its own in the README is one the table sends there, by product, version and CRC-32.
rows = re.findall(r'\{"([^"]+)","(V[0-9.]+)","[A-Z]+",\d+u,0x([0-9a-f]{8})u,[^&]*&trial_([a-z0-9]+)\}', git("show", GUI + ":src/apps/games_cdda_trials.inc").replace("\n", " "))
mine = {(p, v, c.upper()) for p, v, c, x in rows if x in [r[0] for r in NEW + SAME] and (p, v) != ("T-9702N", "V1.020")}
games = re.split(r"\n(?=[ 1-3]\d [A-Z0-9])", text[text.index("ROUND 1"):text.index("CONTROL: NONE")])
got = {}
for g in games[1:]:
    m = re.match(r"([ \d]\d) (.*?) \(([^)]*)\)", g.replace("\n   ", " ")); body = m.group(3)
    p, v, c = re.search(r"([A-Z0-9-]+(?: +50)?) (V[0-9.]+)", body.split(", ", 1)[1]).group(1), re.search(r"V[0-9.]+", body).group(0), re.search(r"CRC-32 ([0-9A-F]{8})", body).group(1)
    got[int(m.group(1))] = (p, v, c, "%s (%s)" % (m.group(2), body.split(", ", 1)[0]))
assert sorted(got) == list(range(1, 37)), sorted(got)
std = {("T-9708N", "V1.002", "F2B0FA3C"), ("T-9706D-50", "V1.002", "E20F1DC8"), ("T2106M", "V1.001", "B71E6D11")}
assert {g[:3] for g in got.values()} == mine | std, ({g[:3] for g in got.values()} ^ (mine | std))
fit = git("show", GUI + ":include/kui/game_memory_fit_catalog.inc")
for line in re.findall(r"MEMORY FIT: (.+?)(?: and CD MUSIC PORTS.*)?$", text, re.M): assert '{"%s", "V' % line in fit, line
results = "RESULTS, K-UI %s. One line for each disc: picture, music, how it felt, how far.\nLeave a disc empty if you did not run it.\n\n" % GUI
results += "".join("%2d %s:\n\n" % (n, got[n][3]) for n in sorted(got))
files = [("README.txt", text.encode("ascii")), ("RESULTS.txt", results.replace("\n", "\r\n").encode("ascii")),
         ("INVENTORY.json", (json.dumps(inventory, indent=2) + "\n").encode("ascii"))] + files
files.append(("SHA256SUMS.txt", "".join("%s  %s\n" % (sha(d), p) for p, d in files).encode("ascii")))
os.makedirs(out, exist_ok=True); zp = os.path.join(out, name)
with zipfile.ZipFile(zp, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for p, d in files:
        i = zipfile.ZipInfo(p, (now.year, now.month, now.day, now.hour, now.minute, 0)); i.compress_type = zipfile.ZIP_DEFLATED; i.external_attr = 0o644 << 16
        z.writestr(i, d)
with zipfile.ZipFile(zp) as z: assert z.namelist() == [p for p, _ in files] and all(z.read(p) == d for p, d in files)
for p, d in (files[0], files[1], files[2], files[-1]): open(os.path.join(E, "package-" + p), "wb").write(d)
z = read(zp); print(name, len(z), sha(z)); print("discs in the README: %d, each on the reader the K-UI names" % len(got))
