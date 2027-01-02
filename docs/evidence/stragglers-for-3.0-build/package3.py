#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the test ZIP with NBA Hoopz's start put right: K-UI All-Tests bf49d4932a9a with a new K-UI and reader hs.
1-COPY/ holds every file of that ZIP, those three replaced; 4-BACK/ that K-UI and its reader hs.
usage: package3.py OUTDIR KUI_RUNTIME ALL_TESTS_ZIP"""
import datetime, hashlib, json, os, struct, subprocess, sys, zipfile, zlib, zoneinfo
out, new_kui, old_zip = sys.argv[1:]; os.makedirs(out, exist_ok=True)
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../.."))
BEFORE, OLDHS, HS = "bf49d4932a9a", "4681e129be1d", "073694024ec2"
G = "KUI/apps/games/"; CARD = G + "retail-native-cdda-hs.kui"
def sha(d): return hashlib.sha256(d).hexdigest()
def read(p): return open(p, "rb").read()
def git(*a): return subprocess.check_output(["git", "-C", REPO, *a], text=True)
def envelope(d):
    crc = struct.unpack_from("<I", d, 32)[0]; assert crc == zlib.crc32(d[64:]); return d[40:52].decode(), "%08X" % crc
rn = json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", new_kui], text=True))
kn = read(new_kui); GUI = rn["build"]; source = git("rev-parse", GUI).strip(); assert source.startswith(GUI)
extra = [x for x in git("diff", "--name-only", source, "HEAD").split() if not x.startswith(("docs/", "tests/"))]
assert not extra, extra
assert subprocess.call(["git", "-C", REPO, "merge-base", "--is-ancestor", BEFORE, GUI]) == 0
with zipfile.ZipFile(old_zip) as z: old = {n: z.read(n) for n in z.namelist()}
listed = json.load(open(os.path.join(E, "../smash-vc2-music/INVENTORY.json")))["files"]
assert {n: sha(d) for n, d in old.items() if "/KUI/" in n} == {n: f["sha256"] for n, f in listed.items()}, "not the delivered ZIP"
before = old["1-COPY/KUI/runtime.kui"]; assert envelope(before)[0] == BEFORE and before == old["1-COPY/KUI/boot.kui"]
hs = read(os.path.join(E, "retail-native-cdda-hs-%s.kui" % HS)); old_hs = old["1-COPY/" + CARD]
assert envelope(hs)[0] == HS and envelope(old_hs)[0] == OLDHS
trials = read(os.path.join(REPO, "src/apps/games_cdda_trials.inc")).decode()
assert 'retail-native-cdda-hs.kui","%s",%du,0x%su}' % (HS, len(hs) - 64, envelope(hs)[1].lower()) in trials
new = {"KUI/boot.kui": kn, "KUI/runtime.kui": kn, CARD: hs}
files, changed, back = [], [], []
def add(top, card, d, rows, **more):
    if card.startswith(G) and d[:3] == b"KUI": more.update(zip(("build", "crc32"), envelope(d)))
    files.append(("%s/%s" % (top, card), d)); rows.append(dict(path=files[-1][0], card_path=card, bytes=len(d), sha256=sha(d), **more))
for n, d in old.items():
    top, _, card = n.partition("/")
    if top == "1-COPY": add(top, card, new.get(card, d), changed, note="new" if card in new else "as in KUI-All-Tests " + BEFORE)
for card, d in (("KUI/boot.kui", before), ("KUI/runtime.kui", before), (CARD, old_hs)): add("4-BACK", card, d, back)
assert len(changed) == 14 and sum(r["note"] == "new" for r in changed) == 3, len(changed)
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-All-Tests-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, GUI)
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name, "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "NBA Hoopz's start (docs/stragglers-for-3.0-build.md), with everything of KUI-All-Tests " + BEFORE,
    "packaged_at": git("rev-parse", "HEAD").strip(),
    "gui": {"build": GUI, "source": source, "replaced": True, "status": "contains " + BEFORE, "runtime": rn},
    "changed": changed, "files_to_go_back": back,
    "retained": {"everything else": "every other file on the card is left as it is"},
    "excluded": "KUPs, activation records, banks, settings, game and user data", "console": "not run on a console; host checks only"}
text = read(os.path.join(E, "README-3.template.txt")).decode()
for k, v in {"@GUI@": GUI, "@PREPARED@": now.strftime("%d %B %Y, %H:%M ") + zone, "@OLDBYTES@": format(len(before), ","),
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
for p, d in (files[0], files[1], files[-1]): open(os.path.join(E, "package3-" + p), "wb").write(d)
z = read(zp); print(name, len(z), sha(z)); print("K-UI %s: %d bytes (%+d against %s)" % (GUI, len(kn), len(kn) - len(before), BEFORE))
