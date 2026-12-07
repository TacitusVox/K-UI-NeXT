#!/usr/bin/env python3
"""Assemble the RAM-map LOW archive (docs/cdda-speed-devils-ram-map.md, The package):
the map build of retail-native-standalone.kui, and the installed standalone
848e0346084c (start-up fixes round 1) in CONTROL/.
usage: package.py REPO OUTDIR BUILDDIR CONTROL (BUILDDIR: build/low of build.sh's clean worktree)"""
import hashlib, json, os, subprocess, sys, zipfile, datetime, zoneinfo
repo, out, built, control = sys.argv[1:5]
BUILD, GUI, SCREEN_CTRL = "51494846b661", "945f4e0a836c", "e5af01888606"
CTRL_SHA = "848e0346084c99cf3105a4781e3acefb1d125705a34a122e7161a3d2bb7d2a77"
RESIDENT_CTRL = "240fdcbdab1edcad9e17bf0e525399d9d910629d25e6032ca3e24078e204d7ab"
D = "docs/evidence/cdda-speed-devils-ram-map"
commit = subprocess.check_output(["git", "-C", repo, "rev-parse", "HEAD"], text=True).strip()
src = subprocess.check_output(["git", "-C", repo, "rev-parse", BUILD], text=True).strip()
assert src.startswith(BUILD) and len(BUILD) == 12
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-RAM-Map-Low-Speed-Devils-%s-%s.zip" % (stamp, BUILD)
def sha(b): return hashlib.sha256(b).hexdigest()
def read(path): return open(path, "rb").read()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(repo, "tools/runtime_package.py"), "verify", path], text=True))
    return {"build": r["build"], "payload_bytes": r["payload_bytes"], "crc32": r["crc32"]}
main_path = os.path.join(built, "retail-native-standalone.kui")
main, ctrl = read(main_path), read(control)
assert main == read(os.path.join(repo, D, "retail-native-standalone-%s.kui" % BUILD))
assert sha(ctrl) == CTRL_SHA and main != ctrl
assert ("\nBUILD " + BUILD).encode() in main or ("BUILD " + BUILD).encode() in main
assert ("BUILD " + SCREEN_CTRL).encode() in ctrl
assert b"RAM MAP TEST - FREE PAGES MARKED" in main and b"RAM MAP TEST" not in ctrl
assert b"LOW\0" in main and b"LBA COUNT DEST" not in main and b"LBA COUNT DEST" in ctrl
for module in (main, ctrl):
    assert b"PAL 60 HZ ON TV: " in module and b"LEFTOVER CLEARED BEGIN END VB" in module
rm, rc = runtime(main_path), runtime(control)
assert rm["build"] == BUILD and rc["build"] == "6df3ccca1988"
recipe = ("at commit %s: make -f Makefile.native-standalone-ram-map-low BUILD_ID=%s BUILD=build/low "
          "build/low/retail-native-standalone.kui" % (src, BUILD))
inventory = {
    "schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "Speed Devils option 2: the RAM-map reader with the LOW row (docs/cdda-speed-devils-ram-map.md)",
    "source_commit": src, "packaged_at": commit,
    "gui": {"build": GUI, "replaced": False,
            "needs": "python3 tools/check_gui_lines.py --installed-has 618a538c: PASS (the installed K-UI 945f4e0a836c "
                     "contains 618a538c14e8, layout rule D1); the installed K-UI's own admission functions admit the map "
                     "file on the standalone route with the installed standalone's answers (admission.txt)"},
    "changed": [{"path": "KUI/apps/games/retail-native-standalone.kui", "bytes": len(main), "sha256": sha(main), "runtime": rm,
                 "route": "Background loading On - New (X), Virtual VMU Off, when the Background reader cannot take the game (Speed Devils)",
                 "status": "replaced, for this test only: the installed standalone 848e0346084c with the RAM map. Before "
                           "the game the stage marks free RAM (RAM MAP TEST - FREE PAGES MARKED). On its stop or return "
                           "page the reader shows two rows: RAM (128 KiB pages from 8C000000) and LOW (8 KiB pages from "
                           "8C370000). The page has no FN CMD or LBA COUNT DEST rows (the owner's choice: their bytes "
                           "pay for LOW). The resident is otherwise the installed standalone's source at the same layout; "
                           "current source rebuilds the installed resident and stage byte for byte at its label "
                           "e5af01888606. Manual copy only, no updater catalog entry", "recipe": recipe}],
    "control": [{"path": "CONTROL/KUI/apps/games/retail-native-standalone.kui", "bytes": len(ctrl), "sha256": sha(ctrl), "runtime": rc,
                 "screen_build": SCREEN_CTRL,
                 "status": "to go back: the installed standalone, the exact bytes of start-up fixes round 1 "
                           "(docs/startup-fixes-every-reader.md); the same file name as the map build"}],
    "retained": "KUI/boot.kui and KUI/runtime.kui (K-UI 945f4e0a836c), the CD music reader, every other reader, "
                "adapter and helper, banks and selection records, settings, virtual VMU cards, saves and the games",
    "excluded": "K-UI, updater packages, activation records, banks, every other module, game data and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "console": "not run on a console",
}
text = open(os.path.join(repo, D, "README.template.txt")).read()
for k, v in {"@BUILD@": BUILD, "@GUI@": GUI, "@CTRL@": SCREEN_CTRL,
             "@MAINBYTES@": format(len(main), ","), "@MAINCRC@": rm["crc32"].upper(),
             "@CTRLBYTES@": format(len(ctrl), ","), "@CTRLCRC@": rc["crc32"].upper()}.items():
    assert k in text, k
    text = text.replace(k, v)
assert "@" not in text and all(len(line) <= 72 for line in text.splitlines())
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
print(name, len(zb), sha(zb)); print(json.dumps({"main": {"sha256": sha(main), **rm}, "control": {"sha256": sha(ctrl), **rc}}))
