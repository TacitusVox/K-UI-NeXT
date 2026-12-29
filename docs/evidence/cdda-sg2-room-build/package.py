#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the K-UI with reader M's room for the Capcom logo (docs/cdda-sg2-logo-memory.md) and the menu work of
25 December (../kui-menu-songs, whose own ZIP was not sent; this one takes its place) as one manual-copy archive: 1-COPY/
holds the K-UI, reader M and the six songs, 2-BACK/ the K-UI and the reader M that the console ran before.
usage: package.py OUTDIR KUI_RUNTIME   (from the repository root, clean tree; every file is read, checked and copied in)"""
import datetime, hashlib, json, os, re, subprocess, sys, zipfile, zoneinfo
out, new_kui = sys.argv[1:]
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../.."))
OLD, OLDGUI = os.path.join(REPO, "docs/evidence/cdda-fixes-delivery/kui-runtime-e842d183f6c4.kui"), "e842d183f6c4"
NEWM, OLDM = "38a776620a43", "9279b5b7d51b"
SONGS = ["breakwater", "player-two", "rain-check", "afterimage", "daybreak-run", "glass-elevator"]
def sha(d): return hashlib.sha256(d).hexdigest()
def read(p): return open(p, "rb").read()
def reader(d):
    import struct, zlib
    crc = struct.unpack_from("<I", d, 32)[0]; assert crc == zlib.crc32(d[64:]); return d[40:52].decode(), len(d) - 64, crc
def runtime(p): return json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", p], text=True))
def git(*a): return subprocess.check_output(["git", "-C", REPO, *a], text=True)
kn, ko = read(new_kui), read(OLD); rn, ro = runtime(new_kui), runtime(OLD); GUI = rn["build"]
assert ro["build"] == OLDGUI and kn != ko
# The K-UI is built from a commit of this branch, and nothing a reader is built from differs from the older K-UI's.
source = git("rev-parse", GUI).strip(); assert source.startswith(GUI)
assert subprocess.call(["git", "-C", REPO, "merge-base", "--is-ancestor", OLDGUI, GUI]) == 0
sys.path.insert(0, os.path.join(REPO, "tools")); import stage_distribution
assert stage_distribution.reader_digest() == json.load(open(os.path.join(REPO, "config/distribution.json")))["reader_inputs_sha256"]
# K-UI's only launch change is reader M's row: build, size and CRC-32 (and the comment beside it).
code = lambda c: [l for l in re.sub(r"/\*.*?\*/", "", git("show", c + ":src/apps/games_cdda_trials.inc"), flags=re.S).splitlines() if l.strip()]
a, b = code(OLDGUI), code(GUI); assert len(a) == len(b); d = [(x, y) for x, y in zip(a, b) if x != y]; assert len(d) == 1
mn, mo = (read(p) for p in (os.path.join(E, "retail-native-cdda-m-%s.kui" % NEWM), os.path.join(REPO, "docs/evidence/cdda-nine-mb-build/retail-native-cdda-m-%s.kui" % OLDM)))
for m, line, name_, k in ((mo, d[0][0], OLDM, ko), (mn, d[0][1], NEWM, kn)):
    build, size, crc = reader(m); assert build == name_ and line.endswith('"0:/KUI/apps/games/retail-native-cdda-m.kui","%s",%du,0x%08xu};' % (build, size, crc))
    assert build.encode() in k
assert OLDM.encode() not in kn and NEWM.encode() not in ko
M = "KUI/apps/games/retail-native-cdda-m.kui"
for text in (b"Get game art and info", b"Scans the discs, then the internet, for game content.", b"glass-elevator-aica.wav", b"Glass Elevator"):
    assert text in kn and text not in ko, text
assert b"Scan games" not in kn and b"Running K-UI 3.0 RC1 SD runtime build " + GUI.encode() in kn
# The songs are the committed files, pinned by the manifest; the K-UI holds each one's size and checksum.
manifest = {t["adpcm"]["file"]: t["adpcm"] for t in json.load(open(os.path.join(REPO, "resources/music/manifest.json")))["tracks"]}
songs = []
for s in SONGS:
    n = s + "-aica.wav"; p = os.path.join(REPO, "resources/music", n); d = read(p); m = manifest[n]
    assert len(d) == m["bytes"] and sha(d) == m["sha256"], n
    assert git("hash-object", p).strip() == git("rev-parse", GUI + ":resources/music/" + n).strip(), n
    assert (m["bytes"].to_bytes(4, "little") + bytes.fromhex(m["crc32"])[::-1]) in kn, n   # two little-endian words
    songs.append(("KUI/apps/music/" + n, d))
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-Logo-Fix-Menu-Songs-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, GUI)
files, changed, back = [], [], []
def add(top, card, d, rows, **more):
    files.append(("%s/%s" % (top, card), d)); rows.append(dict(path=files[-1][0], card_path=card, bytes=len(d), sha256=sha(d), **more))
for f in ("boot.kui", "runtime.kui"): add("1-COPY", "KUI/" + f, kn, changed, runtime=rn)
add("1-COPY", M, mn, changed, build=NEWM, crc32="%08X" % reader(mn)[2])
for card, d in songs: add("1-COPY", card, d, changed, new_file=True)
for f in ("boot.kui", "runtime.kui"): add("2-BACK", "KUI/" + f, ko, back, runtime=ro)
add("2-BACK", M, mo, back, build=OLDM, crc32="%08X" % reader(mo)[2])
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "Star Gladiator 2 and Plasma Sword: room for the Capcom logo (docs/cdda-sg2-logo-memory.md); K-UI: menu order, six more songs, a random first song (docs/menu-changes-2026-12-25.md)",
    "packaged_at": git("rev-parse", "HEAD").strip(),
    "gui": {"build": GUI, "source": source, "replaced": True, "status": "replaces %s; its only launch change is the name of reader M" % OLDGUI},
    "changed": changed, "files_to_go_back": back,
    "retained": {"everything else": "every other reader, the fourteen older songs, STREAM.TXT, banks, settings, cards, saves and games"},
    "excluded": "KUPs, activation records, banks, settings, game and user data",
    "console": "not run on a console; host checks only"}
text = open(os.path.join(E, "README.template.txt")).read()
delta = len(kn) - len(ko)
for k, v in {"@GUI@": GUI, "@OLDGUI@": OLDGUI, "@GUIBYTES@": format(len(kn), ","), "@OLDBYTES@": format(len(ko), ","),
             "@DELTA@": "%s%s bytes" % ("+" if delta >= 0 else "-", format(abs(delta), ",")),
             "@MBYTES@": format(len(mn), ","), "@SONGBYTES@": format(sum(len(d) for _, d in songs), ","),
             "@SONGS@": "\n".join("      %-40s%s bytes" % (c, format(len(d), ",")) for c, d in songs),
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
