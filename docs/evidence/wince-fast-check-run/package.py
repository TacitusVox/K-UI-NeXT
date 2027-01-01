#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the manual-copy ZIP of the faster block check's run: 1-COPY/ holds the measuring ce-boot.kui and a blank data
file, 2-BACK/ the normal ce-boot.kui of the ZIP of 28 December 20:29. No K-UI.
usage: package.py OUTDIR MODULE LABEL REPORT_SAVING_ZIP   (every file is read, checked and copied in)"""
import datetime, hashlib, json, os, struct, subprocess, sys, tempfile, zipfile, zlib, zoneinfo
out, module, LABEL, last = sys.argv[1:]; os.makedirs(out, exist_ok=True)
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../.."))
sys.path.insert(0, os.path.join(REPO, "tools")); import wce_probe_data
GUI, CARD, DATA, SLOTS = "fd3df5a0f801", "KUI/apps/games/ce-boot.kui", "KUI/WCEDATA/WCEDATA.BIN", 8
LAST_SHA = "5372e4cc23c1dbebbd74047fab6891d3359a799c7a7cb4cf70f35ce153082857"
def sha(d): return hashlib.sha256(d).hexdigest()
def read(p): return open(p, "rb").read()
def git(*a): return subprocess.check_output(["git", "-C", REPO, *a], text=True)
def envelope(d):
    crc = struct.unpack_from("<I", d, 32)[0]; assert crc == zlib.crc32(d[64:]); return dict(build=d[40:52].decode(), crc32="%08X" % crc)
source = git("rev-parse", LABEL).strip(); assert source.startswith(LABEL)
extra = [x for x in git("diff", "--name-only", source, "HEAD").split() if not x.startswith(("docs/", "tests/", "config/", "tools/"))]
assert not extra, extra
assert sha(read(last)) == LAST_SHA; old = zipfile.ZipFile(last).read("1-COPY/" + CARD)
new = read(module); assert envelope(new)["build"] == LABEL and new != old
with tempfile.TemporaryDirectory() as t:
    p = os.path.join(t, "blank"); wce_probe_data.blank(p, SLOTS, "WinCE fast check run " + LABEL); blank = read(p)
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-WinCE-Faster-Check-Test-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, LABEL)
def row(top, card, d, **more): return dict(path="%s/%s" % (top, card), card_path=card, bytes=len(d), sha256=sha(d), **more)
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name, "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "Windows CE card reading, step 1: the faster block check (docs/wince-card-stream-spec.md)", "packaged_at": git("rev-parse", "HEAD").strip(),
    "gui": {"build": GUI, "replaced": False, "status": "needed on the card; in the ZIP of 28 December 2026 20:29"},
    "changed": [row("1-COPY", CARD, new, **envelope(new), role="test build: Windows CE games with CD music Off")],
    "new_on_the_card": [row("1-COPY", DATA, blank, slots=SLOTS)], "files_to_go_back": [row("2-BACK", CARD, old, **envelope(old))],
    "retained": {"everything else": "K-UI, every CD music and regular-game reader, songs, STREAM.TXT, banks, settings, cards, saves and games"},
    "excluded": "KUPs, activation records, banks, settings, game and user data", "console": "not run on a console; host checks only"}
def rows(l): return "\n".join(x for i, (g, disc, crc, notes) in l for x in ["  %d. %s  %s  %s" % (i, g, disc, crc)] + ["     " + n for n in notes])
tests = [("Maximum Pool (US)", "T11010N V1.004", "AE900B00", ["Let the whole intro play, then end it there. Does the sound still", "clip? Is the picture smoother?"]),
 ("Sno-Cross (US)", "T40207N V1.000", "EEF7C104", ["Let its movie play, then end it. Does it still chug? Tell me if", "the picture stands still for some seconds."])]
control = [("Bust-A-Move 4 (US)", "T-8117N V1.001", "3F910BA6", ["It ran smoothly last time and must still. A minute of play, then", "end it."])]
text = read(os.path.join(E, "README.template.txt")).decode()
for k, v in {"@GUI@": GUI, "@LABEL@": LABEL, "@PREPARED@": now.strftime("%d %B %Y, %H:%M ") + zone, "@GAMES@": rows(list(enumerate(tests, 1))),
             "@CONTROL@": rows([(3, control[0])])}.items():
    assert k in text, k; text = text.replace(k, v)
bad = [l for l in text.splitlines() if len(l) > 72]; assert "@" not in text and not bad, bad
files = [("README.txt", text.encode("ascii")), ("INVENTORY.json", (json.dumps(inventory, indent=2) + "\n").encode("ascii")),
         ("1-COPY/" + CARD, new), ("1-COPY/" + DATA, blank), ("2-BACK/" + CARD, old)]
files.append(("SHA256SUMS.txt", "".join("%s  %s\n" % (sha(d), p) for p, d in files).encode("ascii")))
zp = os.path.join(out, name)
with zipfile.ZipFile(zp, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for p, d in files:
        i = zipfile.ZipInfo(p, (now.year, now.month, now.day, now.hour, now.minute, 0)); i.compress_type = zipfile.ZIP_DEFLATED; i.external_attr = 0o644 << 16
        z.writestr(i, d)
with zipfile.ZipFile(zp) as z: assert z.namelist() == [p for p, _ in files] and all(z.read(p) == d for p, d in files)
for p, d in (files[0], files[1], files[-1]): open(os.path.join(E, "package-" + p), "wb").write(d)
z = read(zp); print(name, len(z), sha(z))
