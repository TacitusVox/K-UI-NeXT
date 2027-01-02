#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the Windows CE CD music test ZIP: 1-COPY/ holds K-UI, the 49 CD music readers and the regular loader, 2-BACK/ K-UI 3.0 RC2 and the
accepted Windows CE files, 3-IF-NO-STREAM-FILE/ a blank report file.
usage: package.py OUTDIR KUI_RUNTIME MODULE_DIR RC2_SD_ZIP LABEL LAST_ZIP   (from the repository root; every file is read, checked and copied in)"""
import datetime, hashlib, json, os, re, struct, subprocess, sys, zipfile, zlib, zoneinfo
out, new_kui, modules, rc2, LABEL, last = sys.argv[1:]; os.makedirs(out, exist_ok=True)
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../.."))
OLDGUI, G = "a41ab75b56b9", "KUI/apps/games/"
LAST_SHA = "017cfe2b35ab94e3abff077718dffad133239889522fd7170c77f1b1d3661d52"
RC2_SHA = "d7bb7aa0ae5e1d485406ddffa1849372a188cbb22a3462e7489f3e52adabe1b4"
def sha(d): return hashlib.sha256(d).hexdigest()
def read(p): return open(p, "rb").read()
def git(*a): return subprocess.check_output(["git", "-C", REPO, *a], text=True)
def envelope(d):
    crc = struct.unpack_from("<I", d, 32)[0]; assert crc == zlib.crc32(d[64:]); return d[40:52].decode(), "%08X" % crc
def runtime(p): return json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", p], text=True))
kn = read(new_kui); rn = runtime(new_kui); GUI = rn["build"]; source = git("rev-parse", GUI).strip(); assert source.startswith(GUI)
# K-UI is the last ZIP's file. What follows the commit it was built from: documentation, tests, tools and the readers' own sources.
READERS = {"Makefile", "Makefile.armada-stream", "Makefile.armada-stream-controller", "config/distribution.json",
    "include/kui/armada_ce_stream_report.h", "include/kui/armada_ce_stream_transport.h", "src/loader/armada_ce_report_stage.inc",
    "src/loader/armada_ce_stream_player.c", "src/loader/armada_ce_stream_report.c", "src/loader/armada_ce_stream_trace.c",
    "src/loader/armada_ce_stream_transport.c", "src/loader/retail_stage.c", "src/loader/sci_sd_bus.c"}
extra = [x for x in git("diff", "--name-only", source, "HEAD").split() if not x.startswith(("docs/", "tests/", "tools/")) and x not in READERS]
assert not extra, extra
extra = [x for x in git("diff", "--name-only", git("rev-parse", LABEL).strip(), "HEAD").split() if not x.startswith(("docs/", "tests/", "config/"))]
assert not extra, extra
assert sha(read(last)) == LAST_SHA; zl = zipfile.ZipFile(last); assert zl.read("1-COPY/KUI/runtime.kui") == kn
assert sha(read(rc2)) == RC2_SHA; z2 = zipfile.ZipFile(rc2); ko = z2.read("KUI/runtime.kui")
assert ko == z2.read("KUI/boot.kui") and envelope(ko)[0] == OLDGUI
assert subprocess.call(["git", "-C", REPO, "merge-base", "--is-ancestor", OLDGUI, GUI]) == 0
record = {m[1]: (m[2], int(m[3].replace(",", "")), m[4], m[5]) for m in re.finditer(
    r"^\| `(ce-[\w-]+\.kui)` \| (.*?) \| ([\d,]+) \| `(\w{8})` \| `(\w{64})` \|", read(os.path.join(REPO, "docs/wince-cdda-all-games-test.md")).decode(), re.M)}
assert len(record) == 50 and sorted(record) == sorted(os.listdir(modules))
files, changed, back, new = [], [], [], []
def add(top, card, d, rows, **more):
    files.append(("%s/%s" % (top, card), d)); rows.append(dict(path=files[-1][0], card_path=card, bytes=len(d), sha256=sha(d), **more))
for f in ("boot.kui", "runtime.kui"): add("1-COPY", "KUI/" + f, kn, changed, runtime=rn)
for f in ("boot.kui", "runtime.kui"): add("2-BACK", "KUI/" + f, ko, back)
held = set(z2.namelist())
for n in sorted(record):
    d = read(os.path.join(modules, n)); game, size, crc, digest = record[n]
    before = zl.read("1-COPY/" + G + n); assert (len(before), sha(before)) == (size, digest), n
    if n == "ce-boot.kui": assert d == before
    else: assert envelope(d)[0] == LABEL and b"REPORT SAVES TO SLOT" in d and b"REPORT SAVED TO SD - POWER OFF" in d, n
    build, crc = envelope(d)
    old = z2.read(G + n) if G + n in held else None
    add("1-COPY", G + n, d, changed, build=build, crc32=crc, game=game, last_zip=sha(before), replaces=old and dict(build=envelope(old)[0], sha256=sha(old)))
    if old is None: new.append((n, game))
    else:
        assert old == read(os.path.join(REPO, "resources/distribution/apps/games", n)); add("2-BACK", G + n, old, back, build=envelope(old)[0])
assert len(new) == 27 and len(back) == 25
names = "".join("%s  %s\n" % x for x in new).encode("ascii")
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
optional, sf = [], os.path.join(out, "STREAM.TXT")
subprocess.run([sys.executable, os.path.join(REPO, "tools/toy_survey.py"), "blank", sf, "--slots", "100"], check=True)
add("3-IF-NO-STREAM-FILE", "KUI/SURVEY/STREAM.TXT", read(sf), optional); os.remove(sf)
name = "KUI-WinCE-CD-Music-Report-Saving-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, GUI)
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name, "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "Windows CE CD music with its report saved to the card (docs/evidence/wince-cd-music-report-save/README.md)", "packaged_at": git("rev-parse", "HEAD").strip(),
    "gui": {"build": GUI, "source": source, "replaced": True, "status": "replaces K-UI 3.0 RC2 " + OLDGUI},
    "changed": changed, "files_to_go_back": back, "only_if_the_card_has_none": optional, "new_on_the_card": [n for n, _ in new],
    "retained": {"everything else": "every regular-game reader, ce-armada-all-on.kui, songs, a STREAM.TXT already on the card, banks, settings, cards, saves and games"},
    "excluded": "KUPs, activation records, banks, settings, game and user data", "console": "not run on a console; host checks only"}
games = [("Greatest Arcade Hits 2", "T-9714N V1.001", "49755325", ["CD music OFF. It stopped at its first picture before. This is", "also the one run of the new regular loader. It cannot save: at", "its end press A+B+X+Y+Start and take one photo."]),
 ("Sega Rally 2", "MK-51019 V1.003", "B289DDEF", ["It had music but no engine or voice sounds before. Drive a", "race or two."]),
 ("Super Runabout", "T12509N V1.005", "A24BB3E1", ["First game of the kind that has no DirectSound: listen for", "gaps in the music."]),
 ("Nightmare Creatures II", "T9504M V1.000", "D0731343", ["K-UI's one change is for this game: does it start at all?"]),
 ("Spirit of Speed 1937", "T-8118N V1.001", "7093D810", ["Is there music in a race?"]),
 ("KISS Psycho Circus", "T41901N V1.000", "C1F334DC", ["Little memory is left beside the music: play through a level", "change."])]
lines = []
for i, (g, disc, crc, notes) in enumerate(games, 1): lines += ["  %d. %s  %s  %s" % (i, g, disc, crc)] + ["     " + x for x in notes]
text = read(os.path.join(E, "README.template.txt")).decode()
for k, v in {"@GUI@": GUI, "@LABEL@": LABEL, "@PREPARED@": now.strftime("%d %B %Y, %H:%M ") + zone, "@OLDBYTES@": format(len(ko), ","), "@GUIBYTES@": format(len(kn), ","),
             "@DELTA@": "%+d bytes" % (len(kn) - len(ko)), "@GAMES@": "\n".join(lines)}.items():
    assert k in text, k; text = text.replace(k, v)
bad = [l for l in text.splitlines() if len(l) > 72]; assert "@" not in text and not bad, bad
files = [("README.txt", text.encode("ascii")), ("INVENTORY.json", (json.dumps(inventory, indent=2) + "\n").encode("ascii"))] + files + [("2-BACK/NEW-FILES.txt", names)]
files.append(("SHA256SUMS.txt", "".join("%s  %s\n" % (sha(d), p) for p, d in files).encode("ascii")))
zp = os.path.join(out, name)
with zipfile.ZipFile(zp, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for p, d in files:
        i = zipfile.ZipInfo(p, (now.year, now.month, now.day, now.hour, now.minute, 0)); i.compress_type = zipfile.ZIP_DEFLATED; i.external_attr = 0o644 << 16
        z.writestr(i, d)
with zipfile.ZipFile(zp) as z: assert z.namelist() == [p for p, _ in files] and all(z.read(p) == d for p, d in files)
for p, d in (files[0], files[1], files[-1]): open(os.path.join(E, "package-" + p), "wb").write(d)
z = read(zp); print(name, len(z), sha(z)); print("K-UI %s: %d bytes (%+d against RC2)" % (GUI, len(kn), len(kn) - len(ko)))
