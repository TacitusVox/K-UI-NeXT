#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the B1 RAM-map round's module-only archive (docs/cdda-b1-lease-home-study.md 6.2):
the Speed Devils map build 51494846b661 as KUI/apps/games/retail-native-standalone.kui, and the
installed standalone 116aa23527c4 in CONTROL/ (rebuilt by run.sh, equal to the delivered file).
usage: package.py REPO OUTDIR CONTROL"""
import hashlib, json, os, subprocess, sys, zipfile, datetime, zoneinfo
repo, out, control = sys.argv[1:4]
BUILD, GUI, CTRL = "51494846b661", "3b9385f0698b", "116aa23527c4"
MAIN_SHA = "1023d060f6e7de929b5aa74c97f84329c400a9fc12a66a2e3f611025a4d2b847"
CTRL_SHA = "108f52509a6357aec454ee49730e220386584179b5ee55b9351cd1d1b596c88d"
D = "docs/evidence/cdda-b1-map-round"
commit = subprocess.check_output(["git", "-C", repo, "rev-parse", "HEAD"], text=True).strip()
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-B1-RAM-Map-%s-%s.zip" % (stamp, BUILD)
def sha(b): return hashlib.sha256(b).hexdigest()
def read(path): return open(path, "rb").read()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(repo, "tools/runtime_package.py"), "verify", path], text=True))
    return {"build": r["build"], "payload_bytes": r["payload_bytes"], "crc32": r["crc32"]}
main_path = os.path.join(repo, "docs/evidence/cdda-speed-devils-ram-map/retail-native-standalone-%s.kui" % BUILD)
main, ctrl = read(main_path), read(control)
assert sha(main) == MAIN_SHA and len(main) == 74192 and sha(ctrl) == CTRL_SHA and len(ctrl) == 74476
assert b"RAM MAP TEST - FREE PAGES MARKED" in main and b"RAM MAP TEST" not in ctrl
assert b"LBA COUNT DEST" not in main and b"LBA COUNT DEST" in ctrl
rm, rc = runtime(main_path), runtime(control)
assert rm == {"build": BUILD, "payload_bytes": 74128, "crc32": "1ece2350"}
assert rc == {"build": CTRL, "payload_bytes": 74412, "crc32": "beca2782"}
adm = read(os.path.join(repo, D, "outputs/admission.txt")).decode()
assert "PASS K-UI %s admits" % GUI in adm and "answers that differ: none" in adm
for f in ("map-slots.tsv", "route.tsv"):
    last = read(os.path.join(repo, D, "outputs", f)).decode().strip().splitlines()[-1]
    assert last.endswith(": none"), (f, last)
gl = read(os.path.join(repo, D, "outputs/gui-lines.txt")).decode()
assert gl.count("PASS the installed K-UI %s contains" % GUI) == 3
inventory = {
    "schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music B1: the RAM-map round with CD music Off, 9 required and 4 optional discs "
             "(docs/cdda-b1-lease-home-study.md section 6; record docs/cdda-b1-map-round.md)",
    "packaged_at": commit,
    "gui": {"build": GUI, "replaced": False,
            "needs": "python3 tools/check_gui_lines.py --installed-has 3b9385f0698b, 618a538c14e8 (layout rule D1) and "
                     "6a3aecb173cf (the quarter rule): PASS. K-UI 3b9385f0698b's own admission functions admit the map "
                     "build on the standalone route with the installed standalone's answers (outputs/admission.txt)"},
    "changed": [{"path": "KUI/apps/games/retail-native-standalone.kui", "bytes": len(main), "sha256": sha(main), "runtime": rm,
                 "route": "Background loading On - New (X), CD music Off, Virtual VMU Off, when the combined module refuses "
                          "the game and its SDK SCI family is found (the 13 discs of this round)",
                 "status": "replaced, for this test only: the Speed Devils RAM-map build of 7 December 2026 "
                           "(docs/cdda-speed-devils-ram-map-delivery.md), unchanged. Before the game the stage marks free "
                           "RAM (RAM MAP TEST - FREE PAGES MARKED); its stop page shows a RAM row (128 KiB pages) and a "
                           "LOW row, and has no FN CMD or LBA COUNT DEST rows. It has no low-area keep list, which lists "
                           "only Freestyle Scooter (PAL), not one of the 13. Manual copy only, no updater catalog entry"}],
    "control": [{"path": "CONTROL/KUI/apps/games/retail-native-standalone.kui", "bytes": len(ctrl), "sha256": sha(ctrl),
                 "runtime": rc,
                 "status": "to go back: the installed standalone, the exact bytes of the Freestyle low-keep delivery "
                           "(9 December 2026), rebuilt with tools/build_startup_fixes.py at 116aa23527c4 and equal to its "
                           "delivered SHA-256; the same file name as the map build. Not loaded from CONTROL/"}],
    "retained": "KUI/boot.kui and KUI/runtime.kui (K-UI 3b9385f0698b), the combined module retail-native-dual.kui "
                "(116aa23527c4, 64 map slots), the CD music readers and kit files, every other reader, adapter and "
                "helper, banks and selection records, settings, report files, virtual VMU cards, saves and the games",
    "excluded": "K-UI, updater packages, activation records, banks, every other module, game data and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "console": "not run on a console in this round; the map build ran on the console for Speed Devils (7 December)",
}
text = read(os.path.join(repo, D, "README.template.txt")).decode()
for k, v in {"@BUILD@": BUILD, "@GUI@": GUI, "@CTRL@": CTRL,
             "@MAINBYTES@": format(len(main), ","), "@MAINCRC@": rm["crc32"].upper(),
             "@CTRLBYTES@": format(len(ctrl), ","), "@CTRLCRC@": rc["crc32"].upper()}.items():
    assert k in text, k
    text = text.replace(k, v)
assert "@" not in text and all(len(line) <= 72 for line in text.splitlines()), [l for l in text.splitlines() if len(l) > 72]
files = [("README.txt", text.encode("ascii")), ("INVENTORY.json", (json.dumps(inventory, indent=2) + "\n").encode("ascii")),
         ("KUI/apps/games/retail-native-standalone.kui", main), ("CONTROL/KUI/apps/games/retail-native-standalone.kui", ctrl)]
files.append(("SHA256SUMS.txt", "".join("%s  %s\n" % (sha(d), p) for p, d in files).encode("ascii")))
dt = (now.year, now.month, now.day, now.hour, now.minute, 0)
os.makedirs(out, exist_ok=True)
zpath = os.path.join(out, name)
with zipfile.ZipFile(zpath, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for p, d in files:
        info = zipfile.ZipInfo(p, dt); info.compress_type = zipfile.ZIP_DEFLATED; info.external_attr = 0o644 << 16
        z.writestr(info, d)
with zipfile.ZipFile(zpath) as z:
    assert z.namelist() == [p for p, _ in files] and all(z.read(p) == d for p, d in files)
for p, d in files[:2] + files[-1:]:
    open(os.path.join(repo, D, "package-" + p), "wb").write(d)
zb = read(zpath)
print(name, len(zb), sha(zb))
