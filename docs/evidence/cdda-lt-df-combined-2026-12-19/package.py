#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""One manual-copy ZIP holding the Looney Tunes fix L1 and Deep Fighter fix A deliveries of 19 December 2026,
byte for byte (docs/cdda-lt-df-combined-delivery.md). Takes its files from the two delivered ZIPs, checks each
ZIP's SHA-256 and each file against that ZIP's own INVENTORY.json and SHA256SUMS.txt, and checks the K-UI,
reader S and the standalone reader against the copies kept in the evidence folders.
usage: package.py LT_ZIP DF_ZIP OUTDIR   (from the repository root)"""
import hashlib, json, os, subprocess, sys, zipfile, datetime, zoneinfo
lt_zip, df_zip, out = sys.argv[1:4]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
LT_SHA = "3066ef0f09d2f0a73abbd98a99a9d0bd1d11923510107b230b6fe5b6ccf507c4"
DF_SHA = "9b4c264d3de9babc8bb8c9c518bc854bcdce3f72bfa1ca0d3f7bbb46206a9dc6"
def sha(d): return hashlib.sha256(d).hexdigest()
def load(path, want):
    raw = open(path, "rb").read(); assert sha(raw) == want, path
    z = zipfile.ZipFile(path); files = {n: z.read(n) for n in z.namelist()}
    inv = json.loads(files["INVENTORY.json"])
    sums = dict((l.split()[1], l.split()[0]) for l in files["SHA256SUMS.txt"].decode().splitlines() if l.strip())
    entries = {e["path"]: e for k in ("changed", "retained_exact_copies") for e in inv.get(k, [])}
    for n, d in files.items():
        if n in ("SHA256SUMS.txt",): continue
        assert sums[n] == sha(d), n
        if n in entries: assert entries[n]["sha256"] == sha(d) and entries[n]["bytes"] == len(d), n
    return files, inv, entries
lt, lt_inv, lt_e = load(lt_zip, LT_SHA)
df, df_inv, df_e = load(df_zip, DF_SHA)
KEEP_LT = ["KUI/boot.kui", "KUI/runtime.kui", "KUI/apps/games/retail-native-cdda-s.kui", "KUI/SURVEY/STREAM.TXT"]
KEEP_DF = ["KUI/apps/games/retail-native-standalone.kui", "RESTORE/KUI/apps/games/retail-native-standalone.kui"]
assert set(KEEP_LT) | {"README.txt", "INVENTORY.json", "SHA256SUMS.txt"} == set(lt)
assert set(KEEP_DF) | {"README.txt", "INVENTORY.json", "SHA256SUMS.txt"} == set(df)
assert lt["KUI/boot.kui"] == lt["KUI/runtime.kui"]
# The same bytes as the copies kept with each build's evidence.
L = os.path.join(REPO, "docs/evidence/cdda-looney-tunes-l1-build")
D = os.path.join(REPO, "docs/evidence/cdda-deep-fighter-fix-a-build")
assert open(os.path.join(L, "kui-runtime-8132389774cc.kui"), "rb").read() == lt["KUI/runtime.kui"]
assert open(os.path.join(L, "kui-boot-8132389774cc.kui"), "rb").read() == lt["KUI/boot.kui"]
assert open(os.path.join(L, "retail-native-cdda-s-08d46058a9ed.kui"), "rb").read() == lt["KUI/apps/games/retail-native-cdda-s.kui"]
assert open(os.path.join(D, "retail-native-standalone-2397bf1951ca.kui"), "rb").read() == df["KUI/apps/games/retail-native-standalone.kui"]
assert open(os.path.join(REPO, "resources/distribution/apps/games/retail-native-standalone.kui"), "rb").read() == \
    df["RESTORE/KUI/apps/games/retail-native-standalone.kui"]
gl = json.load(open(os.path.join(REPO, "docs/gui-lines.json")))
assert gl["installed"]["build"] == "8132389774cc"
commit = subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip()
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-Looney-Tunes-and-Deep-Fighter-Fixes-%s-%s-8132389774cc-08d46058a9ed-2397bf1951ca.zip" % (
    now.strftime("%d%b%Y-%H%M").upper(), zone)
inventory = {
    "schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "Looney Tunes fix L1 (reader S, docs/cdda-looney-tunes-l1-delivery.md) and Deep Fighter fix A "
             "(standalone 2397bf1951ca, docs/cdda-deep-fighter-fix-a-delivery.md) in one ZIP; the same file bytes "
             "as the two delivered ZIPs",
    "sources": {os.path.basename(lt_zip): LT_SHA, os.path.basename(df_zip): DF_SHA},
    "packaged_at": commit,
    "gui": lt_inv["gui"],
    "changed": [lt_e[p] if p in lt_e else None for p in KEEP_LT[:3]] + [df_e[KEEP_DF[0]]],
    "report_files": [lt_e.get("KUI/SURVEY/STREAM.TXT")],
    "retained_exact_copies": [df_e[KEEP_DF[1]]],
    "control": [],
    "retained": {"everything else": "every other reader (standard 78b9fec622e6, trial readers C, D, F, G, H, I, J, L, "
                 "M and V'), the combined module, banks, settings, cards, saves and games"},
    "excluded": "KUPs, activation records, banks, settings, game and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build 8132389774cc",
    "console": "not run on a console; host checks only",
    "controls": "one: Speed Devils (US) T17702N 5CC79176 on the standalone reader (its moved resident layout); "
                "reader S needs none (only Space Race EU routes to it; host checks cover every other program)",
}
assert all(inventory["changed"]) and all(inventory["report_files"])
readme = open(os.path.join(E, "README.template.txt")).read()
assert all(len(l) <= 72 for l in readme.splitlines())
files = [("README.txt", readme.encode()), ("INVENTORY.json", (json.dumps(inventory, indent=2) + "\n").encode())]
files += [(p, lt[p]) for p in KEEP_LT] + [(p, df[p]) for p in KEEP_DF]
sums = "".join("%s  %s\n" % (sha(d), p) for p, d in files)
files.append(("SHA256SUMS.txt", sums.encode()))
os.makedirs(out, exist_ok=True)
zp = os.path.join(out, name)
with zipfile.ZipFile(zp, "w", zipfile.ZIP_DEFLATED) as z:
    for p, d in files:
        zi = zipfile.ZipInfo(p, now.timetuple()[:6]); zi.compress_type = zipfile.ZIP_DEFLATED; zi.external_attr = 0o644 << 16
        z.writestr(zi, d)
for p, d in files[:2] + files[-1:]:
    open(os.path.join(E, "package-" + p), "wb").write(d)
raw = open(zp, "rb").read()
print(name, len(raw), sha(raw))
