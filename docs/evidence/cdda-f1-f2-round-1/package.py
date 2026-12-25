#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble F-1 and F-2 round 1's manual-copy archive (docs/cdda-f1-pool-table.md 7.7; docs/cdda-f2-handover-spec.md
5.7): the one K-UI 70cec325e38a built by ../cdda-f2-round-1/gui.sh in a clean worktree of 70cec325 (kept here as
kui-runtime-70cec325e38a.kui), a blank report file, and in CONTROL/ the K-UI on the owner's card today, 1ea24df141e9,
its exact delivered bytes (../cdda-bd-round/kui-runtime-1ea24df141e9.kui). No reader.
usage: package.py OUTDIR STREAM_ID   (from the repository root)"""
import hashlib, json, os, struct, subprocess, sys, zipfile, datetime, zoneinfo
out, stream_id = sys.argv[1:3]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
BUILD, GUI_SHA = "70cec325e38a", "890b59429fffb6982d1f4388b72c285315e322bb76483d52985695d1ce60ae0d"
OLD_GUI, OLD_GUI_SHA = "1ea24df141e9", "27152435197c28ca1a1381a07a96c26d22523f8464ea0b5a2d8e3297b7bad7a1"
READER = "2169b7ca8619"
commit = subprocess.check_output(["git", "-C", REPO, "rev-parse", BUILD], text=True).strip()
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-F1-F2-Round-1-%s-%s.zip" % (stamp, BUILD)
os.makedirs(out, exist_ok=True)
def sha(data): return hashlib.sha256(data).hexdigest()
def read(path): return open(path, "rb").read()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
gui_path = os.path.join(E, "kui-runtime-%s.kui" % BUILD)
old_gui_path = os.path.join(REPO, "docs/evidence/cdda-bd-round/kui-runtime-%s.kui" % OLD_GUI)
stream_path = os.path.join(out, "STREAM.TXT")
subprocess.check_call([sys.executable, os.path.join(REPO, "tools/toy_survey.py"), "blank", stream_path, "--slots", "100", "--id", stream_id])
gui, old_gui, stream = read(gui_path), read(old_gui_path), read(stream_path)
# The K-UI: the checked build, engine revision 3, the CD music route, round 3's lines and this round's two.
assert sha(gui) == GUI_SHA and len(gui) == 3866924
assert ("Running K-UI 3.0 RC1 SD runtime build " + BUILD).encode() in gui
assert gui.count(b"KUIENG3!" + struct.pack("<II", 3, 0xFFFFFFFC)) == 1 and (b"KUIENG2!" + struct.pack("<II", 2, 0xFFFFFFFD)) not in gui
assert gui.count(b"KUIBANK1" + struct.pack("<II", 1, 0xFFFFFFFE)) == 1
assert b"0:/KUI/apps/games/retail-native-cdda.kui" in gui
for line in (b"layout rule D3 1", b"layout rule D4 1", b"Native reader: data-word proof",
             b"Native reader: reviewed start-up pool", b"CD music: this disc's launcher is skipped; starting %s",
             b"CD music: this launcher is not the reviewed one; it starts as it is",
             b"RAM patches require a native game with CD music Off"):
    assert line in gui, line
# CONTROL's K-UI: round 3's delivered bytes, without this round's lines.
assert sha(old_gui) == OLD_GUI_SHA and old_gui != gui
assert b"reviewed start-up pool" not in old_gui and b"launcher is skipped" not in old_gui
assert ("Running K-UI 3.0 RC1 SD runtime build " + OLD_GUI).encode() in old_gui
rg, ro = runtime(gui_path), runtime(old_gui_path)
assert rg["build"] == BUILD and ro["build"] == OLD_GUI and rg["crc32"] == "2cda6d64" and ro["crc32"] == "7a9b4f30"
gui_recipe = ("at commit %s, from its clean checkout (docs/evidence/cdda-f2-round-1/gui.sh): bash "
              "tools/build_distribution_gui.sh --candidate, then python3 tools/runtime_package.py build "
              "build/kui-runtime.elf runtime.kui --build-id %s (docs/gui-lines.md, Building the owner's K-UI)" % (commit, BUILD))
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "F-1 round 1, the start-up pool rows (docs/cdda-f1-pool-table.md, 7) and F-2 round 1, direct start "
             "(docs/cdda-f2-handover-spec.md, 5), in one K-UI (docs/cdda-f1-f2-round-1-delivery.md)",
    "source_commit": commit,
    "source_commits": "b11dd6bf (F-1: the rows), f22538ee (its reader-inputs record), 85556a4d (F-2: the direct start), "
                      "88487137 (its reader-inputs record), 70cec325 (merge of remote Main 4e721153, documentation only)",
    "decisions": "the owner, 11 December 2026 (CST): accept the existing refusal of RAM patches with CD music On ('RAM "
                 "patches require a native game with CD music Off') in place of F-2's text A",
    "gui": {"build": BUILD, "replaced": True, "previous": OLD_GUI, "engine_revision": 3,
            "lines": "python3 tools/check_gui_lines.py from the clean checkout: every line in docs/gui-lines.json contained"},
    "changed": [
        {"path": "KUI/boot.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
         "status": "replaced: K-UI %s; identical to KUI/runtime.kui" % BUILD, "recipe": gui_recipe},
        {"path": "KUI/runtime.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
         "status": "replaced: K-UI %s. Against K-UI %s: only with the CD music reader and Virtual VMU Off, K-UI admits "
                   "six programs by a reviewed start-up pool row (Hydro Thunder E, Monaco Grand Prix U, Monaco Grand Prix "
                   "Racing Simulation 2 E, PenPen E, PenPen TriIcelon U, NFL Blitz 2001 U), logging 'Native reader: "
                   "reviewed start-up pool'; and for Unreal Tournament (US, T15125N) it starts the game program UTDC.BIN "
                   "in place of the launcher 1ST_READ.BIN, logging 'CD music: this disc's launcher is skipped; starting "
                   "UTDC.BIN'. No reader, menu, start-up, branding or updater change" % (BUILD, OLD_GUI),
         "recipe": gui_recipe},
        {"path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream), "sha256": sha(stream),
         "status": "replaced: a new blank report file of this round, 100 slots, ID %s; a report file, not software" % stream_id},
    ],
    "control": [
        {"path": "CONTROL/KUI/boot.kui and CONTROL/KUI/runtime.kui", "bytes": len(old_gui), "sha256": sha(old_gui), "runtime": ro,
         "status": "only to go back: K-UI %s, the one on the owner's card before this copy, its exact delivered bytes "
                   "(round 3's archive), the same file twice" % OLD_GUI,
         "recipe": "docs/evidence/cdda-bd-round/kui-runtime-1ea24df141e9.kui; rebuilt from its commit by "
                   "docs/evidence/cdda-f2-round-1/gui.sh and equal to the delivered SHA-256"},
    ],
    "retained": {
        "KUI/apps/games/retail-native-cdda.kui": "the CD music reader %s on the owner's card, unchanged and not in this "
                                                 "archive" % READER,
        "everything else": "every other reader, adapter and helper under KUI/apps, the Windows CE and Smash Pack modules, banks "
                           "and their selection records, settings, virtual VMU cards, saves and the games",
    },
    "excluded": "readers, updater packages, activation records, banks, every module and helper, game data and user data",
    "owner_checks": "the first line of Diagnostics before the copy: Running K-UI 3.0 RC1 SD runtime build %s; after the "
                    "cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % (OLD_GUI, BUILD),
    "report_file": {"id": stream_id, "slots": 100},
    "console": "not run on a console",
}
text = read(os.path.join(E, "README.template.txt")).decode("ascii")
for key, value in {"@BUILD@": BUILD, "@OLDGUI@": OLD_GUI, "@GUICRC@": rg["crc32"].upper(), "@GUIBYTES@": format(len(gui), ","),
                   "@OLDGUIBYTES@": format(len(old_gui), ","), "@OLDGUICRC@": ro["crc32"].upper(), "@READER@": READER,
                   "@STREAMBYTES@": format(len(stream), ","), "@STREAMID@": stream_id}.items():
    assert key in text, key
    text = text.replace(key, value)
assert "@" not in text
readme = text.encode("ascii")
inv = (json.dumps(inventory, indent=2) + "\n").encode("ascii")
files = [("README.txt", readme), ("INVENTORY.json", inv),
         ("KUI/boot.kui", gui), ("KUI/runtime.kui", gui), ("KUI/SURVEY/STREAM.TXT", stream),
         ("CONTROL/KUI/boot.kui", old_gui), ("CONTROL/KUI/runtime.kui", old_gui)]
sums = "".join("%s  %s\n" % (sha(data), path) for path, data in files).encode("ascii")
files.append(("SHA256SUMS.txt", sums))
date_time = (now.year, now.month, now.day, now.hour, now.minute, 0)
zpath = os.path.join(out, name)
with zipfile.ZipFile(zpath, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for path, data in files:
        info = zipfile.ZipInfo(path, date_time)
        info.compress_type = zipfile.ZIP_DEFLATED
        info.external_attr = 0o644 << 16
        z.writestr(info, data)
with zipfile.ZipFile(zpath) as z:
    assert z.namelist() == [p for p, _ in files] and all(z.read(p) == d for p, d in files)
for path, data in files[:2] + files[-1:]:
    open(os.path.join(E, "package-" + path), "wb").write(data)
z = read(zpath)
print(name, len(z), sha(z))
print(json.dumps({"gui": {"bytes": len(gui), "sha256": sha(gui), **rg},
                  "control_gui": {"bytes": len(old_gui), "sha256": sha(old_gui), **ro},
                  "stream": {"bytes": len(stream), "sha256": sha(stream), "id": stream_id}}, indent=1))
