#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble K-UI 7a8042b1d4e0 as a manual-copy archive (docs/cdda-ab-r3-port.md, "SD menu release"): the K-UI
(KUI/boot.kui and KUI/runtime.kui, identical; kept here as kui-boot- and kui-runtime-7a8042b1d4e0.kui, built by
../cdda-group-e-round-1/kui_build.sh) and a blank report file. One change from K-UI 85eb1c0e71b1: an SD game
launch frees the cached menu songs before its preparation (commit 7a8042b1). Every reader stays on the card.
usage: package.py OUTDIR STREAM_ID   (from the repository root)"""
import hashlib, json, os, subprocess, sys, zipfile, datetime, zoneinfo
out, stream_id = sys.argv[1:3]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
GUI, GUI_SHA, GUI_CRC = "7a8042b1d4e0", "c311d475155d86e9191ebb7f114c1f48341cbd22a811b26209923d249435adc9", "85b6c1e5"
OLD_GUI = "85eb1c0e71b1"
GEN = "d485bb93f67b"
EXP = "1ad3ccc4bb61"
commit = subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip()
source = subprocess.check_output(["git", "-C", REPO, "rev-parse", GUI], text=True).strip()
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-SD-menu-release-%s-%s.zip" % (stamp, GUI)
os.makedirs(out, exist_ok=True)
def sha(data): return hashlib.sha256(data).hexdigest()
def read(path): return open(path, "rb").read()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
boot_path = os.path.join(E, "kui-boot-%s.kui" % GUI)
gui_path = os.path.join(E, "kui-runtime-%s.kui" % GUI)
stream_path = os.path.join(out, "STREAM.TXT")
subprocess.check_call([sys.executable, os.path.join(REPO, "tools/toy_survey.py"), "blank", stream_path, "--slots", "100", "--id", stream_id])
boot, gui, stream = read(boot_path), read(gui_path), read(stream_path)
assert boot == gui and sha(gui) == GUI_SHA and source.startswith(GUI)
rg = runtime(gui_path)
assert rg["build"] == GUI and rg["crc32"] == GUI_CRC
assert b"Running K-UI 3.0 RC1 SD runtime build " + GUI.encode() in gui and b"CD music A+B R3" in gui
assert b"SD game preparation before menu cache release" in gui
gui_recipe = ("build ID %s = the source commit %s (K-UI %s plus one change, 7a8042b1: an SD game launch frees the "
              "cached menu songs before its preparation), built in a clean worktree by "
              "docs/evidence/cdda-group-e-round-1/kui_build.sh: tools/build_distribution_gui.sh --candidate's make "
              "line with BUILD_ID and KUI_CLEAN_HEAD set to it, tools/runtime_package.py build; boot.kui a copy of "
              "runtime.kui" % (GUI, source, OLD_GUI))
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "K-UI: an SD game launch frees the cached menu songs before its preparation, so the whole-program "
             "check of Expendable and Millennium Soldier (4.9 MB) can hold the program (docs/cdda-ab-r3-port.md)",
    "source_commit": source,
    "packaged_at": commit,
    "decisions": "the owner, 18 December: build the K-UI fix",
    "gui": {"build": GUI, "replaced": True,
            "status": "changed: K-UI %s replaces K-UI %s" % (GUI, OLD_GUI),
            "check_gui_lines": "python3 tools/check_gui_lines.py at %s: PASS (every active line contained)" % GUI},
    "changed": [
        {"path": "KUI/boot.kui", "bytes": len(boot), "sha256": sha(boot), "runtime": rg,
         "status": "changed: K-UI %s; identical to KUI/runtime.kui" % GUI, "recipe": gui_recipe},
        {"path": "KUI/runtime.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
         "status": "changed: K-UI %s; identical to KUI/boot.kui" % GUI, "recipe": gui_recipe},
        {"path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream), "sha256": sha(stream),
         "status": "replaced: a new blank report file of this round, 100 slots, ID %s; a report file, not software"
                   % stream_id},
    ],
    "retained_exact_copies": [],
    "control": [],
    "retained": {
        "KUI/apps/games/retail-native-cdda*.kui": "the CD music reader %s, the CART reader and the three A+B R3 "
            "trial readers (a3, b3, exp3) delivered with K-UI %s; not in this archive and not touched" % (GEN, OLD_GUI),
        "everything else": "every other reader, adapter and helper under KUI/apps, the Windows CE and Smash Pack modules, "
                           "banks and their selection records, settings, virtual VMU cards, saves and the games",
    },
    "excluded": "every reader module, updater packages, activation records, banks, settings, game data and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "report_file": {"id": stream_id, "slots": 100},
    "console": "not run on a console; host checks only",
    "runs": "Background loading New (X), CD music On, RAM patches Off, Virtual VMU Off, menu music On; one launch "
            "each: A2 Expendable (US, T15104N, 593BB9E7); A4 Millennium Soldier (EU, T15101D-50, BE13080C); C1 "
            "Re-Volt (US, T-8109N, 070F7850), the control",
    "controls": "C1 Re-Volt US, the one control; its reason is in README.txt",
}
text = read(os.path.join(E, "README.template.txt")).decode("ascii")
for key, value in {"@GUI@": GUI, "@OLD@": OLD_GUI, "@GEN@": GEN, "@EXP@": EXP, "@GUIBYTES@": format(len(gui), ","),
                   "@GUICRC@": rg["crc32"].upper(), "@STREAMBYTES@": format(len(stream), ","),
                   "@STREAMID@": stream_id}.items():
    assert key in text, key
    text = text.replace(key, value)
assert "@" not in text
assert all(len(l) <= 72 for l in text.splitlines()), [l for l in text.splitlines() if len(l) > 72]
for word in ("Claude", "Opus", "Sonnet", "Haiku", "Fable"):
    assert word not in text, word
readme = text.encode("ascii")
inv = (json.dumps(inventory, indent=2) + "\n").encode("ascii")
for word in (b"Claude", b"Opus", b"Sonnet", b"Haiku", b"Fable"):
    assert word not in inv, word
files = [("README.txt", readme), ("INVENTORY.json", inv),
         ("KUI/boot.kui", boot), ("KUI/runtime.kui", gui), ("KUI/SURVEY/STREAM.TXT", stream)]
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
os.remove(stream_path)
z = read(zpath)
print(name, len(z), sha(z))
print(json.dumps({"kui": {"bytes": len(gui), "sha256": sha(gui), **rg},
                  "stream": {"bytes": len(stream), "sha256": sha(stream), "id": stream_id}}, indent=1))
