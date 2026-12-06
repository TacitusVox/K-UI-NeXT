#!/usr/bin/env python3
"""Assemble the pool-watch run's manual-copy archive (docs/cdda-sakatsuku-pool-watch.md): B1's K-UI 389f5acbe5d2 (its
delivered bytes, kept in ../cdda-sakatsuku-b1/) and the pool-watch test reader built at its commit, with CONTROL/'s
K-UI 0d54cb6e4771 (A2) and reader b3fd7835b486, both their exact delivered bytes.
usage: package.py WORKTREE OUTDIR README_TEMPLATE READER A2_GUI_FILE
WORKTREE is the clean worktree of the pool-watch commit the reader was built at."""
import hashlib, json, os, struct, subprocess, sys, zipfile, datetime, zoneinfo
wt, out, template, reader_path, old_gui_path = sys.argv[1:6]
GUI = "389f5acbe5d2"
GUI_SHA = "15ba72fcb82ca4b4608b43179c13a54e13dbb825d1caa26a2111f7b805ba948d"
OLD_GUI = "0d54cb6e4771"
OLD_GUI_SHA = "73ad8bf7204c6135e1c25b6b6dbc9ffcbbc8dded5e604ad0f66bf629e609de07"
OLD_READER = "b3fd7835b486"
OLD_READER_SHA = "35b1e0a319dd69f6ac52a34968b2dc6909d24caffefd1ff85b089f2114e268a1"
assert not subprocess.check_output(["git", "-C", wt, "status", "--porcelain", "--untracked-files=no"], text=True).strip()
commit = subprocess.check_output(["git", "-C", wt, "rev-parse", "HEAD"], text=True).strip()
READER = commit[:12]
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-Sakatsuku-Pool-Watch-%s-%s-%s.zip" % (stamp, GUI[:7], READER[:7])
os.makedirs(out, exist_ok=True)
def sha(data): return hashlib.sha256(data).hexdigest()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(wt, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
ev = os.path.join(wt, "docs/evidence")
gui_path = os.path.join(ev, "cdda-sakatsuku-b1/kui-runtime-%s.kui" % GUI)
old_reader_path = os.path.join(ev, "pal-60hz-tv/retail-native-cdda-%s.kui" % OLD_READER)
gui, old_gui, reader, old_reader = (open(p, "rb").read() for p in (gui_path, old_gui_path, reader_path, old_reader_path))
# The K-UI: B1's delivered bytes; engine revision 3; it reads the reader's KUISTL01 record.
assert sha(gui) == GUI_SHA and ("Running K-UI 3.0 RC1 SD runtime build " + GUI).encode() in gui
assert gui.count(b"KUIENG3!" + struct.pack("<II", 3, 0xFFFFFFFC)) == 1
assert b"0:/KUI/apps/games/retail-native-cdda.kui" in gui and b"(8CE00000-8CF00000)" not in gui
# CONTROL's K-UI: A2's delivered bytes; the whole-window line.
assert sha(old_gui) == OLD_GUI_SHA and old_gui != gui and b"(8CE00000-8CF00000)" in old_gui
assert ("Running K-UI 3.0 RC1 SD runtime build " + OLD_GUI).encode() in old_gui
# The test reader: its build, the live-limit record (0x140) and the exit-rule record (0x150) as B1's, the watch's lines.
assert ("\nBUILD " + READER).encode() in reader
assert reader[64 + 0x140:64 + 0x150] == b"KUISTL01" + struct.pack("<II", 1, 0x8ce80000)
assert reader[64 + 0x150:64 + 0x160] == b"KUIXRL01" + struct.pack("<II", 1, 0x3f)
assert b"POOL WATCH READY FREE BIG" in reader and b"POOL WATCH / ALLOCATION FAILED" in reader
# CONTROL's reader: b3fd7835b486's delivered bytes, no live-limit record.
assert sha(old_reader) == OLD_READER_SHA and ("\nBUILD " + OLD_READER).encode() in old_reader
assert old_reader[64 + 0x140:64 + 0x148] != b"KUISTL01"
rg, ro, rr, rq = runtime(gui_path), runtime(old_gui_path), runtime(reader_path), runtime(old_reader_path)
assert rg["build"] == GUI and ro["build"] == OLD_GUI and rr["build"] == READER and rq["build"] == OLD_READER
here = os.path.dirname(os.path.abspath(__file__))
reader_recipe = ("at commit %s: B1's recipe (../cdda-sakatsuku-b1/recipe.txt) with TOY_POOL_WATCH=1 and BUILD_ID=%s; "
                 "build.sh here" % (commit, READER))
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music, Sakatsuku with CD music On: the pool-watch run, one test run (docs/cdda-sakatsuku-pool-watch.md)",
    "source_commit": commit,
    "source_commits": "2cd718eb and 24c176ea (B1's reader commits 57a44eac and 41d5b94a reapplied), %s (the pool watch)" % commit[:8],
    "gui": {"build": GUI, "replaced": True, "previous": OLD_GUI, "engine_revision": 3,
            "lines": "python3 tools/check_gui_lines.py --commit 389f5acb: Main 31279870 and the Windows CE line 3f757bc2 "
                     "contained; this line's missing commits are only B1's own withdrawal (its reverts and record)"},
    "changed": [
        {"path": "KUI/boot.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
         "status": "replaced: K-UI %s (B1's, its delivered bytes); identical to KUI/runtime.kui" % GUI,
         "recipe": "the B1 delivery's bytes, kept in docs/evidence/cdda-sakatsuku-b1/kui-runtime-%s.kui" % GUI},
        {"path": "KUI/runtime.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
         "status": "replaced: K-UI %s, the K-UI of the failing B1 run. Against A2 %s: for an SDK pool on a reader module "
                   "that records a stage live limit, the stage window ends at that limit" % (GUI, OLD_GUI),
         "recipe": "the B1 delivery's bytes, kept in docs/evidence/cdda-sakatsuku-b1/kui-runtime-%s.kui" % GUI},
        {"path": "KUI/apps/games/retail-native-cdda.kui", "bytes": len(reader), "sha256": sha(reader), "runtime": rr,
         "status": "replaced: the pool-watch test reader %s, B1's reader 41d5b94ad737 with TOY_POOL_WATCH on: a veneer over "
                   "the tail32 allocator's failure tail stops the game on a page at its first failed allocation; a "
                   "self-test at install; POOL WATCH READY after the install's last line. A test for Sakatsuku only"
                   % READER,
         "recipe": reader_recipe},
    ],
    "control": [
        {"path": "CONTROL/KUI/boot.kui and CONTROL/KUI/runtime.kui", "bytes": len(old_gui), "sha256": sha(old_gui), "runtime": ro,
         "status": "only to go back: K-UI %s (A2), its exact delivered bytes, the same file twice" % OLD_GUI,
         "recipe": "the CONTROL copy of the B1 archive (../cdda-sakatsuku-b1/package-INVENTORY.json)"},
        {"path": "CONTROL/KUI/apps/games/retail-native-cdda.kui", "bytes": len(old_reader), "sha256": sha(old_reader), "runtime": rq,
         "status": "only to go back: the CD music reader %s, its exact delivered bytes" % OLD_READER,
         "recipe": "the copy kept in docs/evidence/pal-60hz-tv/ (its recipe rebuilds the same bytes at %s with both "
                   "switches off)" % commit[:8]},
    ],
    "retained": {
        "KUI/SURVEY/STREAM.TXT": "the report file on the card, unchanged, not in this archive",
        "everything else": "every other reader, adapter and helper under KUI/apps, the Windows CE and Smash Pack modules, banks "
                           "and their selection records, settings, virtual VMU cards, saves and the games",
    },
    "excluded": "updater packages, activation records, banks, every other module and helper, report files, game data and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "console": "not run on a console",
}
text = open(template).read()
for key, value in {"@BUILD@": GUI, "@OLDGUI@": OLD_GUI, "@GUICRC@": rg["crc32"].upper(), "@GUIBYTES@": format(len(gui), ","),
                   "@OLDGUIBYTES@": format(len(old_gui), ","), "@OLDGUICRC@": ro["crc32"].upper(),
                   "@READER@": READER, "@READERCRC@": rr["crc32"].upper(), "@READERBYTES@": format(len(reader), ","),
                   "@OLDREADER@": OLD_READER, "@OLDREADERCRC@": rq["crc32"].upper(), "@OLDREADERBYTES@": format(len(old_reader), ","),
                   }.items():
    assert key in text, key
    text = text.replace(key, value)
assert "@" not in text
readme = text.encode("ascii")
inv = (json.dumps(inventory, indent=2) + "\n").encode("ascii")
files = [("README.txt", readme), ("INVENTORY.json", inv),
         ("KUI/boot.kui", gui), ("KUI/runtime.kui", gui), ("KUI/apps/games/retail-native-cdda.kui", reader),
         ("CONTROL/KUI/boot.kui", old_gui), ("CONTROL/KUI/runtime.kui", old_gui),
         ("CONTROL/KUI/apps/games/retail-native-cdda.kui", old_reader)]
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
for path, data in files[:2] + files[-1:]:
    open(os.path.join(out, "package-" + path), "wb").write(data)
z = open(zpath, "rb").read()
print(name, len(z), sha(z))
print(json.dumps({"gui": {"bytes": len(gui), "sha256": sha(gui), **rg}, "reader": {"bytes": len(reader), "sha256": sha(reader), **rr},
                  "control_gui": {"bytes": len(old_gui), "sha256": sha(old_gui), **ro},
                  "control_reader": {"bytes": len(old_reader), "sha256": sha(old_reader), **rq}}, indent=1))
