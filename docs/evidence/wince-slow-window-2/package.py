#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the manual-copy ZIP of the shorter slowdown: 1-COPY/ holds the 49 CD music readers and ce-boot.kui with KUI_CE_SLOW_WINDOW=2
KUI_CE_SLOW_ADAPT=3 and the two European readers with the defaults, 2-BACK/ the 50 files of the last ZIP. No K-UI.
usage: package.py OUTDIR MODULE_DIR LABEL LAST_ZIP   (from the repository root; every file is read, checked and copied in)"""
import datetime, hashlib, json, os, struct, subprocess, sys, zipfile, zlib, zoneinfo
out, modules, LABEL, last = sys.argv[1:]; os.makedirs(out, exist_ok=True)
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../.."))
GUI, G = "fd3df5a0f801", "KUI/apps/games/"
LAST_SHA = "5372e4cc23c1dbebbd74047fab6891d3359a799c7a7cb4cf70f35ce153082857"
PAL = {"ce-cdda-f75dcac5de8c.kui": "KISS Psycho Circus (Europe)", "ce-cdda-1955aeed9d30.kui": "Nightmare Creatures II (Europe)"}
def sha(d): return hashlib.sha256(d).hexdigest()
def read(p): return open(p, "rb").read()
def git(*a): return subprocess.check_output(["git", "-C", REPO, *a], text=True)
def envelope(d):
    crc = struct.unpack_from("<I", d, 32)[0]; assert crc == zlib.crc32(d[64:]); return d[40:52].decode(), "%08X" % crc
source = git("rev-parse", LABEL).strip(); assert source.startswith(LABEL)
extra = [x for x in git("diff", "--name-only", source, "HEAD").split() if not x.startswith(("docs/", "tests/", "config/"))]
assert not extra, extra
assert sha(read(last)) == LAST_SHA; zl = zipfile.ZipFile(last)
before = {n[len("1-COPY/" + G):]: zl.read(n) for n in zl.namelist() if n.startswith("1-COPY/" + G + "ce-")}
games = {r["card_path"][len(G):]: r["game"] for r in json.loads(zl.read("INVENTORY.json"))["changed"] if r["card_path"].startswith(G)}
assert len(before) == 50 and sorted(games) == sorted(before) and not set(PAL) & set(before)
assert sorted(os.listdir(modules)) == sorted([*before, *PAL])
files, changed, new, back = [], [], [], []
def add(top, card, d, rows, **more):
    files.append(("%s/%s" % (top, card), d)); rows.append(dict(path=files[-1][0], card_path=card, bytes=len(d), sha256=sha(d), **more))
for n in sorted([*before, *PAL]):
    d = read(os.path.join(modules, n)); build, crc = envelope(d); assert build == LABEL, n
    assert n == "ce-boot.kui" or b"REPORT SAVES TO SLOT" in d and b"REPORT SAVED TO SD - POWER OFF" in d, n
    if n in PAL: add("1-COPY", G + n, d, new, build=build, crc32=crc, game=PAL[n], slow_window="16 to 64 blocks (default)")
    else:
        old = before[n]; assert len(old) == len(d) and old != d, n
        add("1-COPY", G + n, d, changed, build=build, crc32=crc, game=games[n], slow_window="2 to 16 blocks",
            replaces=dict(build=envelope(old)[0], crc32=envelope(old)[1], sha256=sha(old)))
        add("2-BACK", G + n, old, back, build=envelope(old)[0])
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-WinCE-Shorter-Slowdown-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, LABEL)
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name, "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "Windows CE readers: a shorter slow window after a lost byte, and readers for two European discs (docs/evidence/wince-slow-window-2/README.md)",
    "packaged_at": git("rev-parse", "HEAD").strip(), "gui": {"build": GUI, "replaced": False, "status": "needed on the card; in the ZIP of 28 December 2026 20:29"},
    "changed": changed, "new_on_the_card": new, "files_to_go_back": back,
    "retained": {"everything else": "K-UI, every regular-game reader, ce-armada-all-on.kui, songs, STREAM.TXT, banks, settings, cards, saves and games"},
    "excluded": "KUPs, activation records, banks, settings, game and user data", "console": "not run on a console; host checks only"}
def rows(l): return "\n".join(x for i, (g, disc, crc, notes) in l for x in ["  %d. %s  %s  %s" % (i, g, disc, crc)] + ["     " + n for n in notes])
tests = [("Maximum Pool (US)", "T11010N V1.004", "CRC not on record", ["CD music OFF (it has no CD music). It runs on ce-boot.kui. Is the", "opening smoother, are the menus quicker? At the end press",
    "A+B+X+Y+Start and take one photo of the page."]),
 ("Super Runabout (US)", "T12509N V1.005", "A24BB3E1", ["It loses the most bytes. Loading and the music: quicker, the", "same or worse? Any gap in the music?"]),
 ("KISS Psycho Circus (Europe)", "T40506D 50 V1.100", "808D6C27", ["New reader. Does it start, with music and the right sounds?"]),
 ("Nightmare Creatures II (Europe)", "T-9502D-50 V1.004", "2D849D78", ["New reader. Does it start, with music and the right sounds?", "If K-UI refuses it, copy the disc's files to the card afresh:",
    "its data files may lie there in at most @PIECES@ pieces."])]
control = [("Worms World Party (US)", "T22904N V1.001", "AC855330", ["It played as normal on the last ZIP. Every Windows CE reader", "you have is replaced here; this shows whether they still work."])]
text = read(os.path.join(E, "README.template.txt")).decode()
for k, v in {"@GUI@": GUI, "@LABEL@": LABEL, "@PREPARED@": now.strftime("%d %B %Y, %H:%M ") + zone, "@GAMES@": rows(list(enumerate(tests, 1))),
             "@CONTROL@": rows([(5, control[0])]), "@PIECES@": "6"}.items():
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
z = read(zp); print(name, len(z), sha(z))
