#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble round 2's test ZIP of the stragglers (docs/stragglers-for-3.0-build.md). 1-COPY/ holds K-UI, the reader
of NBA Hoopz and the soccer games and, so that one copy is enough, round 1's files; 4-BACK/ the K-UI it replaces.
usage: package2.py OUTDIR KUI_RUNTIME OLD_KUI_RUNTIME"""
import datetime, hashlib, json, os, struct, subprocess, sys, zipfile, zlib, zoneinfo
out, new_kui, old_kui = sys.argv[1:]; os.makedirs(out, exist_ok=True)
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../.."))
OLDGUI = "4c01e6aa9a88"
READERS = (
    ("KUI/apps/games/retail-native-cdda-hs.kui", os.path.join(E, "retail-native-cdda-hs-4681e129be1d.kui"),
     "d36695df7da065082c6b1e0486c70b2a7182d71b98b455ac7de817b3ff887b66", "new; NBA Hoopz and Sega Worldwide Soccer 2000"),
    ("KUI/apps/games/retail-native-cdda-r2r.kui", os.path.join(E, "retail-native-cdda-r2r-8a32bd833a64.kui"),
     "a6aec989792b97040f551e70bf294c6902d061e10442b59f49197f46d3ca1e8b", "as in KUI-Stragglers-1; Ready 2 Rumble Boxing"),
    ("KUI/apps/games/retail-native-pack.kui", os.path.join(E, "../pack-new/retail-native-pack-e721601c9dd6.kui"),
     "9b82e9a9e1dbe9fbbe97de85f49754bda60611a10537f74a65e0535d9413b3de", "as in KUI-Pack-Games-2"),
    ("KUI/apps/games/retail-native-foreground.kui", os.path.join(E, "../pack-auto-route/retail-native-foreground-9e2427c951f6.kui"),
     "72c1e170155ca171c317d324c3ccaae0f1f8880b33ccf81bc59981ece3c57b78", "as in the first pack ZIP"),
    ("KUI/apps/games/retail-smash-menu.kui", os.path.join(E, "../smash-menu-music/retail-smash-menu-5e8eaa8f7b3e.kui"),
     "1a5139188f32bc06c2046d4a264a1f358c1b7332924ac1c9ec99a424811dfd01", "as in KUI-Smash-Menu-Music 985db8db993a; K-UI is linked with it"),
)
def sha(d): return hashlib.sha256(d).hexdigest()
def read(p): return open(p, "rb").read()
def git(*a): return subprocess.check_output(["git", "-C", REPO, *a], text=True)
def envelope(d):
    crc = struct.unpack_from("<I", d, 32)[0]; assert crc == zlib.crc32(d[64:]); return d[40:52].decode(), "%08X" % crc
def runtime(p): return json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", p], text=True))
kn = read(new_kui); rn = runtime(new_kui); GUI = rn["build"]; source = git("rev-parse", GUI).strip(); assert source.startswith(GUI)
extra = [x for x in git("diff", "--name-only", source, "HEAD").split() if not x.startswith(("docs/", "tests/"))]
assert not extra, extra
assert subprocess.call(["git", "-C", REPO, "merge-base", "--is-ancestor", OLDGUI, GUI]) == 0
ko = read(old_kui); assert envelope(ko)[0] == OLDGUI
files, changed, back = [], [], []
def add(top, card, d, rows, **more):
    files.append(("%s/%s" % (top, card), d)); rows.append(dict(path=files[-1][0], card_path=card, bytes=len(d), sha256=sha(d), **more))
for f in ("boot.kui", "runtime.kui"): add("1-COPY", "KUI/" + f, kn, changed, runtime=rn)
for card, path, want, note in READERS:
    d = read(path); assert sha(d) == want, path; add("1-COPY", card, d, changed, build=envelope(d)[0], crc32=envelope(d)[1], note=note)
for f in ("boot.kui", "runtime.kui"): add("4-BACK", "KUI/" + f, ko, back, build=OLDGUI)
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-Stragglers-2-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, GUI)
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name, "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "NBA Hoopz and Sega Worldwide Soccer 2000 (docs/stragglers-for-3.0-build.md)",
    "packaged_at": git("rev-parse", "HEAD").strip(),
    "gui": {"build": GUI, "source": source, "replaced": True, "status": "contains " + OLDGUI},
    "changed": changed, "files_to_go_back": back,
    "retained": {"everything else": "every other file on the card is left as it is"},
    "excluded": "KUPs, activation records, banks, settings, game and user data", "console": "not run on a console; host checks only"}
text = read(os.path.join(E, "README-2.template.txt")).decode()
for k, v in {"@GUI@": GUI, "@OLDGUI@": OLDGUI, "@PREPARED@": now.strftime("%d %B %Y, %H:%M ") + zone, "@OLDBYTES@": format(len(ko), ","),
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
for p, d in (files[0], files[1], files[-1]): open(os.path.join(E, "package2-" + p), "wb").write(d)
z = read(zp); print(name, len(z), sha(z)); print("K-UI %s: %d bytes (%+d against the installed one)" % (GUI, len(kn), len(kn) - len(ko)))
