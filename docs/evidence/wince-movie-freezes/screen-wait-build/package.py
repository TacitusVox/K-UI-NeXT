#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The manual-copy ZIP: Resident Evil 2's reader with KUI_CE_SCREEN_WAIT=1 KUI_CE_REPORT_TICK=1, and the file it replaces.
usage: package.py OUTDIR MODULE BACK LABEL   (every file is read, checked and copied in)"""
import datetime, hashlib, json, os, struct, subprocess, sys, zipfile, zlib, zoneinfo
out, module, before, LABEL = sys.argv[1:]; os.makedirs(out, exist_ok=True)
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../../..")); N = "KUI/apps/games/ce-cdda-65807058c3fb.kui"
OLD = "9f5e6d76321c73f87ed76562c764bd4cab12b54b813ea3dd55c85fe674699e35"
def sha(d): return hashlib.sha256(d).hexdigest()
def read(p): return open(p, "rb").read()
def git(*a): return subprocess.check_output(["git", "-C", REPO, *a], text=True)
def envelope(d):
    crc = struct.unpack_from("<I", d, 32)[0]; assert crc == zlib.crc32(d[64:]); return d[40:52].decode(), "%08X" % crc
source = git("rev-parse", LABEL).strip(); assert source.startswith(LABEL)
extra = [x for x in git("diff", "--name-only", source).split() if not x.startswith(("docs/", "tests/"))]; assert not extra, extra
d, old = read(module), read(before); build, crc = envelope(d)
assert build == LABEL and sha(old) == OLD and envelope(old)[0] == "96caf34c4214"
assert all(x in d for x in (b"MOVIE FIX: ON", b"REPORT SAVED TO SD - POWER OFF"))
# The table's entry with the two instructions, and not the failed build's.
assert d.count(bytes.fromhex("48e0926442622e020b4202e50820f78b00e6826442622b520b4200e5")) >= 1 and bytes.fromhex("0fe501e60b408364107f264f0b00f668") not in d
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-WinCE-RE2-Movies-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, LABEL)
game = "Resident Evil 2 (US T1205N and Europe T7004D 50, both discs)"
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name, "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone,
    "round": "Resident Evil 2 sleeps while it waits for the screen (docs/evidence/wince-movie-freezes/screen-wait-build/README.md)", "source": source,
    "changed": [dict(path="1-COPY/" + N, card_path=N, game=game, bytes=len(d), sha256=sha(d), build=build, crc32=crc)],
    "files_to_go_back": [dict(path="2-BACK/" + N, card_path=N, game=game, bytes=len(old), sha256=OLD, build="96caf34c4214")],
    "retained": "K-UI (14a69ce948c1), every other reader, STREAM.TXT, settings, saves and games",
    "excluded": "KUPs, banks, settings, game and user data", "console": "not run on a console; host and emulator checks only"}
text = read(os.path.join(E, "README.template.txt")).decode().replace("@LABEL@", LABEL).replace("@PREPARED@", now.strftime("%d %B %Y, %H:%M ") + zone)
assert "@" not in text and all(len(l) <= 72 for l in text.splitlines()), [l for l in text.splitlines() if len(l) > 72]
files = [("README.txt", text.encode("ascii")), ("INVENTORY.json", (json.dumps(inventory, indent=2) + "\n").encode("ascii")), ("1-COPY/" + N, d), ("2-BACK/" + N, old)]
files.append(("SHA256SUMS.txt", "".join("%s  %s\n" % (sha(d), p) for p, d in files).encode("ascii")))
zp = os.path.join(out, name)
with zipfile.ZipFile(zp, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for p, d in files:
        i = zipfile.ZipInfo(p, (now.year, now.month, now.day, now.hour, now.minute, 0)); i.compress_type = zipfile.ZIP_DEFLATED; i.external_attr = 0o644 << 16
        z.writestr(i, d)
with zipfile.ZipFile(zp) as z: assert z.namelist() == [p for p, _ in files] and all(z.read(p) == d for p, d in files)
for p, d in (files[0], files[1], files[-1]): open(os.path.join(E, "package-" + p), "wb").write(d)
z = read(zp); print(name, len(z), sha(z))
