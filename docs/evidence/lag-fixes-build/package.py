#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the test ZIP of the three lag fixes (docs/lag-study-2027-01-02.md), which also takes the place of three ZIPs
that have not run yet: KUI-Smash-Pack deb300738a2a and KUI-Stragglers-1 and -2. 1-COPY/ holds K-UI, the two new readers and
those ZIPs' files; 4-BACK/ the last K-UI that ran on the owner's console, with the Smash Pack files it came with.
usage: package.py OUTDIR KUI_RUNTIME SMASH_ZIP STRAGGLERS_1_ZIP"""
import datetime, hashlib, json, os, struct, subprocess, sys, zipfile, zlib, zoneinfo
out, new_kui, smash_zip, stragglers_zip = sys.argv[1:]; os.makedirs(out, exist_ok=True)
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../.."))
BEFORE, OLDGUI = "deb300738a2a", "985db8db993a"
G = "KUI/apps/games/"
def sha(d): return hashlib.sha256(d).hexdigest()
def read(p): return open(p, "rb").read()
def git(*a): return subprocess.check_output(["git", "-C", REPO, *a], text=True)
def envelope(d):
    crc = struct.unpack_from("<I", d, 32)[0]; assert crc == zlib.crc32(d[64:]); return d[40:52].decode(), "%08X" % crc
def runtime(p): return json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", p], text=True))
def members(path, want):
    with zipfile.ZipFile(path) as z: names = z.namelist(); d = {n: z.read(n) for n in names if want(n)}
    return d
kn = read(new_kui); rn = runtime(new_kui); GUI = rn["build"]; source = git("rev-parse", GUI).strip(); assert source.startswith(GUI)
extra = [x for x in git("diff", "--name-only", source, "HEAD").split() if not x.startswith(("docs/", "tests/"))]
assert not extra, extra
for old in (BEFORE, OLDGUI): assert subprocess.call(["git", "-C", REPO, "merge-base", "--is-ancestor", old, GUI]) == 0, old
smash = members(smash_zip, lambda n: n.startswith(("1-COPY/", "4-BACK/")))
listed = json.load(open(os.path.join(E, "../smash-genesis-start/INVENTORY.json")))["files"]
assert {n: sha(d) for n, d in smash.items()} == {n: f["sha256"] for n, f in listed.items()}, "not the delivered Smash Pack ZIP"
before = smash["1-COPY/KUI/runtime.kui"]; assert envelope(before)[0] == BEFORE
back_kui = members(stragglers_zip, lambda n: n.startswith("4-BACK/"))
assert set(back_kui) == {"4-BACK/KUI/boot.kui", "4-BACK/KUI/runtime.kui"} and len(set(back_kui.values())) == 1
ko = back_kui["4-BACK/KUI/runtime.kui"]; assert envelope(ko)[0] == OLDGUI
files, changed, back = [], [], []
def add(top, card, d, rows, **more):
    files.append(("%s/%s" % (top, card), d)); rows.append(dict(path=files[-1][0], card_path=card, bytes=len(d), sha256=sha(d), **more))
def module(d): return dict(zip(("build", "crc32"), envelope(d))) if d[:3] == b"KUI" else {}
for f in ("boot.kui", "runtime.kui"): add("1-COPY", "KUI/" + f, kn, changed, runtime=rn)
trials = read(os.path.join(REPO, "src/apps/games_cdda_trials.inc")).decode()
for name, note in (("ht", "new; Hydro Thunder (Europe, and US V1.020)"),
                          ("v8", "new; Vigilante 8: Second Battle (J) and Second Offense (E), Star Wars Demolition (E)")):
    [path] = [p for p in os.listdir(E) if p.startswith("retail-native-cdda-%s-" % name)]; d = read(os.path.join(E, path)); b, crc = envelope(d)
    assert path == "retail-native-cdda-%s-%s.kui" % (name, b)
    assert 'retail-native-cdda-%s.kui","%s",%du,0x%su}' % (name, b, len(d) - 64, crc.lower()) in trials, name
    add("1-COPY", G + "retail-native-cdda-%s.kui" % name, d, changed, build=b, crc32=crc, note=note)
for n, d in smash.items():
    card = n.split("/", 1)[1]
    if n.startswith("1-COPY/") and card.startswith(G): add("1-COPY", card, d, changed, note="as in KUI-Smash-Pack " + BEFORE, **module(d))
for f in ("boot.kui", "runtime.kui"): add("4-BACK", "KUI/" + f, ko, back, build=OLDGUI)
for n, d in smash.items():
    card = n.split("/", 1)[1]
    if n.startswith("4-BACK/") and card.startswith(G): add("4-BACK", card, d, back, note="the files " + OLDGUI + " came with", **module(d))
assert len(changed) == 14 and len({r["card_path"] for r in changed}) == 14 and len(back) == 8, (len(changed), len(back))
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-All-Tests-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, GUI)
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name, "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "three lag fixes (docs/lag-study-2027-01-02.md), with everything of KUI-Smash-Pack " + BEFORE + " and KUI-Stragglers-1 and -2",
    "packaged_at": git("rev-parse", "HEAD").strip(),
    "gui": {"build": GUI, "source": source, "replaced": True, "status": "contains " + BEFORE},
    "changed": changed, "files_to_go_back": back,
    "retained": {"everything else": "every other file on the card is left as it is"},
    "excluded": "KUPs, activation records, banks, settings, game and user data", "console": "not run on a console; host checks only"}
text = read(os.path.join(E, "README.template.txt")).decode()
for k, v in {"@GUI@": GUI, "@OLDGUI@": OLDGUI, "@PREPARED@": now.strftime("%d %B %Y, %H:%M ") + zone, "@OLDBYTES@": format(len(before), ","),
             "@GUIBYTES@": format(len(kn), ","), "@DELTA@": "%+d bytes" % (len(kn) - len(before))}.items():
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
z = read(zp); print(name, len(z), sha(z)); print("K-UI %s: %d bytes (%+d against %s)" % (GUI, len(kn), len(kn) - len(before), BEFORE))
