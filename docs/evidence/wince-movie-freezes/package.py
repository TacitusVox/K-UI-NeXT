#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The manual-copy ZIP: three readers with KUI_CE_SOFDEC_CLOCK=1 KUI_CE_REPORT_TICK=1, and the files they replace.
usage: package.py OUTDIR MODULE_DIR BACK_DIR LABEL   (every file is read, checked and copied in)"""
import datetime, hashlib, json, os, struct, subprocess, sys, zipfile, zlib, zoneinfo
out, modules, backs, LABEL = sys.argv[1:]; os.makedirs(out, exist_ok=True)
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../..")); G = "KUI/apps/games/"
GAMES = {"ce-cdda-65807058c3fb.kui": ("Resident Evil 2", "9f5e6d76321c73f87ed76562c764bd4cab12b54b813ea3dd55c85fe674699e35"),
         "ce-cdda-0fe894cfd697.kui": ("KISS Psycho Circus (US)", "03f443858c6236356a64f06b1bcfbbd17f70f8c59067c747de13cc7aeda53c03"),
         "ce-cdda-f75dcac5de8c.kui": ("KISS Psycho Circus (Europe)", "f54cce641a9dc22f9956d0f4f420e509a1a2c550d3a66414c6100791ae38061f")}
def sha(d): return hashlib.sha256(d).hexdigest()
def read(p): return open(p, "rb").read()
def git(*a): return subprocess.check_output(["git", "-C", REPO, *a], text=True)
def envelope(d):
    crc = struct.unpack_from("<I", d, 32)[0]; assert crc == zlib.crc32(d[64:]); return d[40:52].decode(), "%08X" % crc
source = git("rev-parse", LABEL).strip(); assert source.startswith(LABEL)
extra = [x for x in git("diff", "--name-only", source).split() if not x.startswith(("docs/", "tests/"))]; assert not extra, extra
files, changed, back = [], [], []
for n, (game, old_sha) in GAMES.items():
    d, old = read(os.path.join(modules, n)), read(os.path.join(backs, n)); build, crc = envelope(d)
    assert build == LABEL and sha(old) == old_sha and envelope(old)[0] == "96caf34c4214"
    assert all(x in d for x in (b"MOVIES WILL FOLLOW THEIR SOUND", b"REPORT SAVED TO SD - POWER OFF")), n
    files += [("1-COPY/" + G + n, d), ("2-BACK/" + G + n, old)]
    changed.append(dict(path="1-COPY/" + G + n, card_path=G + n, game=game, bytes=len(d), sha256=sha(d), build=build, crc32=crc))
    back.append(dict(path="2-BACK/" + G + n, card_path=G + n, game=game, bytes=len(old), sha256=old_sha, build="96caf34c4214"))
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-WinCE-Movie-Freezes-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, LABEL)
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name, "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone,
    "round": "Windows CE movies follow their sound; a report at any time (docs/evidence/wince-movie-freezes/README.md)", "source": source,
    "changed": changed, "files_to_go_back": back, "retained": "K-UI, every other reader, STREAM.TXT, settings, saves and games",
    "excluded": "KUPs, banks, settings, game and user data", "console": "not run on a console; host and emulator checks only"}
text = read(os.path.join(E, "README.template.txt")).decode().replace("@LABEL@", LABEL).replace("@PREPARED@", now.strftime("%d %B %Y, %H:%M ") + zone)
assert "@" not in text and all(len(l) <= 72 for l in text.splitlines()), [l for l in text.splitlines() if len(l) > 72]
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
