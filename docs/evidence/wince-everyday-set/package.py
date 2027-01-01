#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the manual-copy ZIP of the whole Windows CE reader set: 1-COPY/ holds the 62 files of tools/build_wince_set.py, 2-BACK/ the
reader last given to the owner for each game (53; Resident Evil 2 is the same file, eight games had none). No K-UI.
usage: package.py OUTDIR SET OLDER KITS   (from the repository root)
SET: build_wince_set.py's output. OLDER: compare_older.py's (the files of 96caf34c4214 and, in quartz/, 27923cdf4ae7).
KITS: the handoff's console kits, unpacked. Every file to go back is checked against a recorded SHA-256."""
import datetime, glob, hashlib, json, os, struct, subprocess, sys, zipfile, zlib, zoneinfo
out, SET, OLDER, KITS = sys.argv[1:]; os.makedirs(out, exist_ok=True)
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../.."))
LABEL, G = "d39d3920a6c8", "KUI/apps/games/"
RE2, RE2_SHA = "ce-cdda-65807058c3fb.kui", "0bca1c08e17aa52826e3dad6333174f389fb523614e9cdb05516dea623ba897c"
def sha(d): return hashlib.sha256(d).hexdigest()
def read(*p): return open(os.path.join(*p), "rb").read()
def load(*p): return json.loads(read(*p))
def git(*a): return subprocess.check_output(["git", "-C", REPO, *a], text=True)
def envelope(d):
    crc = struct.unpack_from("<I", d, 32)[0]; assert crc == zlib.crc32(d[64:]); return d[40:52].decode(), "%08X" % crc
source = git("rev-parse", LABEL).strip(); assert source.startswith(LABEL)
extra = [x for x in git("diff", "--name-only", source, "HEAD").split() if not x.startswith(("docs/", "tests/"))]; assert not extra, extra
table = {r["file"]: r for r in load(REPO, "config/wince-readers.json")["files"]}; built = load(SET, "build.json")["files"]
assert len(table) == 62 and set(table) == set(built) == {os.path.basename(f) for f in glob.glob(SET + "/*.kui")}
# The last reader given for each game, newest first: Surfer's, the 256 KiB kits, Quartz, the set of 28 December.
inv = load(REPO, "docs/evidence/wince-slow-window-2/package-INVENTORY.json")
december = {c["card_path"][len(G):]: c["sha256"] for c in inv["changed"] + inv["new_on_the_card"] if "ce-cdda" in c["path"]}; assert len(december) == 51
back = {}
for n, want in december.items():
    d = read(OLDER, n); assert sha(d) == want, n; back[n] = d
for kit in ("cf9c7e21b842", "f8aeff3c3a14"):
    for k in sorted(glob.glob(KITS + "/*-" + kit)):
        sums = dict(reversed(l.split(None, 1)) for l in read(k, "SHA256SUMS.txt").decode().splitlines())
        for p in glob.glob(k + "/" + G + "*.kui"):
            d = read(p); assert sums[G + os.path.basename(p)] == sha(d) and envelope(d)[0] in ("cf9c7e21b842", "f8aeff3c3a14"), p
            back[os.path.basename(p)] = d
d = read(OLDER, "quartz", "ce-boot.kui"); assert sha(d) == "f4df4239d16ded82a5f9b0ba03847567fd35a5ff6ed6d2c3d044a6d1794bb7a3"; back["ce-boot.kui"] = d
d = read(REPO, "docs/evidence/wince-surfer-own-player/ce-cdda-28ed98cbb3b9-abb301276619.kui"); assert envelope(d)[0] == "abb301276619"
back["ce-cdda-28ed98cbb3b9.kui"] = d
del back[RE2]; new = sorted(set(table) - set(back) - {RE2}); assert len(back) == 53 and len(new) == 8
files, copy, older, same = [], [], [], 0
def add(top, n, d, rows, **more):
    files.append(("%s/%s%s" % (top, G, n), d)); rows.append(dict(path=files[-1][0], card_path=G + n, bytes=len(d), sha256=sha(d), build=envelope(d)[0], crc32=envelope(d)[1], **more))
for n in sorted(table):
    d, r = read(SET, n), table[n]; assert sha(d) == built[n]["sha256"] and envelope(d)[0] == ("6cbe941db366" if n == RE2 else LABEL), n
    if n == RE2: assert sha(d) == RE2_SHA; change = "the owner's accepted file, unchanged"
    elif n in new: change = "new"
    elif n == "ce-boot.kui": change = "slow window 2 to 16 blocks, for 16 to 64"
    elif r["recipe"] == "music_small": change = "small music reader, slow window 2 to 16 blocks"
    elif "default" in {c["card_path"][len(G):]: c["slow_window"] for c in inv["new_on_the_card"]}.get(n, ""): change = "slow window 2 to 16 blocks, for 16 to 64"
    else: change = "build label only"; same += 1; assert len(d) == len(back[n]) and envelope(back[n])[0] == "96caf34c4214", n
    add("1-COPY", n, d, copy, game=r["game"], recipe=r["recipe"], change=change)
    if n in back: assert back[n] != d; add("2-BACK", n, back[n], older)
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-WinCE-Everyday-Readers-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, LABEL)
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name, "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "every Windows CE reader from one source (docs/wince-everyday-set.md)", "source": source, "packaged_at": git("rev-parse", "HEAD").strip(),
    "gui": {"replaced": False, "status": "K-UI stays as it is: 14a69ce948c1 or 62f1fa7166a0"}, "files": copy, "new_on_the_card": new, "files_to_go_back": older,
    "retained": "K-UI, every regular-game reader, ce-armada-all-on.kui, songs, STREAM.TXT, banks, settings, cards, saves and games",
    "console": "only Resident Evil 2's file has run on a console; host checks only for the rest"}
text = read(E, "README.template.txt").decode()
for k, v in {"@LABEL@": LABEL, "@PREPARED@": now.strftime("%d %B %Y, %H:%M ") + zone, "@COUNT@": str(len(copy)), "@SAME@": str(same)}.items():
    assert k in text, k; text = text.replace(k, v)
bad = [l for l in text.splitlines() if len(l) > 72]; assert "@" not in text and not bad, bad
files = [("README.txt", text.encode("ascii")), ("INVENTORY.json", (json.dumps(inventory, indent=1) + "\n").encode("ascii"))] + files
files.append(("2-BACK/NEW-FILES.txt", "".join("%s  %s\n" % (n, table[n]["game"]) for n in new).encode("ascii")))
files.append(("SHA256SUMS.txt", "".join("%s  %s\n" % (sha(d), p) for p, d in files).encode("ascii")))
zp = os.path.join(out, name)
with zipfile.ZipFile(zp, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for p, d in files:
        i = zipfile.ZipInfo(p, (now.year, now.month, now.day, now.hour, now.minute, 0)); i.compress_type = zipfile.ZIP_DEFLATED; i.external_attr = 0o644 << 16
        z.writestr(i, d)
with zipfile.ZipFile(zp) as z: assert z.namelist() == [p for p, _ in files] and all(z.read(p) == d for p, d in files)
for p, d in (files[0], files[1], files[-1]): open(os.path.join(E, "package-" + p), "wb").write(d)
z = read(zp); print(name, len(z), sha(z)); print(len(copy), "to copy,", len(older), "to go back,", len(new), "new,", same, "with a new label only")
