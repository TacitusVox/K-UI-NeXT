#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble K-UI 080868ab4032 as a manual-copy archive (docs/kui-splash-music.md): the K-UI (KUI/boot.kui and
KUI/runtime.kui, identical; kept here as kui-boot- and kui-runtime-080868ab4032.kui, built by
../cdda-group-e-round-1/kui_build.sh). Two changes from K-UI a95d29752500: a cancelled menu song read continues
from its bytes (26589805), and the first song is read before the Games page's background card work (080868ab).
Every reader stays on the card. No report file.
usage: package.py OUTDIR   (from the repository root)"""
import hashlib, json, os, subprocess, sys, zipfile, datetime, zoneinfo
out = sys.argv[1]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
GUI, GUI_SHA, GUI_CRC = "080868ab4032", "61f849dbdab4563b34fa869dddc593cc52373b08816a27e11eb7475baa8027ea", "9bda5f85"
OLD_GUI = "a95d29752500"
STD = "78b9fec622e6"
EXP = "1ad3ccc4bb61"
commit = subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip()
source = subprocess.check_output(["git", "-C", REPO, "rev-parse", GUI], text=True).strip()
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-splash-music-%s-%s.zip" % (stamp, GUI)
os.makedirs(out, exist_ok=True)
def sha(data): return hashlib.sha256(data).hexdigest()
def read(path): return open(path, "rb").read()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
boot_path = os.path.join(E, "kui-boot-%s.kui" % GUI)
gui_path = os.path.join(E, "kui-runtime-%s.kui" % GUI)
boot, gui = read(boot_path), read(gui_path)
assert boot == gui and sha(gui) == GUI_SHA and source.startswith(GUI)
rg = runtime(gui_path)
assert rg["build"] == GUI and rg["crc32"] == GUI_CRC
assert b"Running K-UI 3.0 RC1 SD runtime build " + GUI.encode() in gui
assert b"does not fit; freeing the menu music" in gui and b"Expendable reader missing or unreadable" in gui
gui_recipe = ("build ID %s = the source commit %s (K-UI %s plus two changes: a cancelled menu song read continues "
              "from its bytes, 26589805; the first song is read before the Games page's background card work, "
              "080868ab), built in a clean worktree by "
              "docs/evidence/cdda-group-e-round-1/kui_build.sh: tools/build_distribution_gui.sh --candidate's make "
              "line with BUILD_ID and KUI_CLEAN_HEAD set to it, tools/runtime_package.py build; boot.kui a copy of "
              "runtime.kui" % (GUI, source, OLD_GUI))
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "K-UI: the menu music starts on time after the splash; a cancelled song read continues and the first "
             "song goes before Games' background card work (docs/kui-splash-music.md)",
    "source_commit": source,
    "packaged_at": commit,
    "decisions": "the owner, 19 December: fix the splash music",
    "gui": {"build": GUI, "replaced": True,
            "status": "changed: K-UI %s replaces K-UI %s" % (GUI, OLD_GUI),
            "check_gui_lines": "python3 tools/check_gui_lines.py at %s: PASS (every active line contained)" % GUI},
    "changed": [
        {"path": "KUI/boot.kui", "bytes": len(boot), "sha256": sha(boot), "runtime": rg,
         "status": "changed: K-UI %s; identical to KUI/runtime.kui" % GUI, "recipe": gui_recipe},
        {"path": "KUI/runtime.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
         "status": "changed: K-UI %s; identical to KUI/boot.kui" % GUI, "recipe": gui_recipe},
    ],
    "retained_exact_copies": [],
    "control": [],
    "retained": {
        "KUI/apps/games/retail-native-cdda*.kui": "the CD music reader %s, the Expendable reader %s, the CART reader "
            "and the R3 trial files; not in this archive and not touched" % (STD, EXP),
        "everything else": "every other reader, adapter and helper under KUI/apps, the Windows CE and Smash Pack modules, "
                           "banks and their selection records, settings, virtual VMU cards, saves and the games",
    },
    "excluded": "every reader module, the report file, updater packages, activation records, banks, settings, game "
                "data and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "console": "not run on a console; host checks only",
    "runs": "menu music On, cold boot each: 1 B at the splash then straight into Games; 2 the same while doing "
            "actions; 3 the splash played out; C Re-Volt (US, T-8109N, 070F7850) with Background loading New (X), CD "
            "music On, RAM patches Off, Virtual VMU Off, the control",
    "controls": "C Re-Volt US, the one control; its reason is in README.txt",
}
text = read(os.path.join(E, "README.template.txt")).decode("ascii")
for key, value in {"@GUI@": GUI, "@OLD@": OLD_GUI, "@STD@": STD, "@EXP@": EXP, "@GUIBYTES@": format(len(gui), ","),
                   "@GUICRC@": rg["crc32"].upper()}.items():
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
         ("KUI/boot.kui", boot), ("KUI/runtime.kui", gui)]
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
print(json.dumps({"kui": {"bytes": len(gui), "sha256": sha(gui), **rg}}, indent=1))
