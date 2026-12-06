#!/usr/bin/env python3
"""Assemble B1's manual-copy archive (docs/cdda-sakatsuku-option-b.md, design B1): the K-UI built in the clean worktree
of its commit and the B1 CD music reader, with CONTROL/'s installed K-UI 0d54cb6e4771 (A2's delivered bytes, rebuilt)
and reader b3fd7835b486 (its delivered bytes, the copy in docs/evidence/pal-60hz-tv/).
usage: package.py WORKTREE OUTDIR README_TEMPLATE B1_READER OLD_GUI_FILE"""
import hashlib, json, os, struct, subprocess, sys, zipfile, datetime, zoneinfo
wt, out, template, reader_path, old_gui_path = sys.argv[1:6]
OLD_GUI = "0d54cb6e4771"
OLD_GUI_SHA = "73ad8bf7204c6135e1c25b6b6dbc9ffcbbc8dded5e604ad0f66bf629e609de07"
OLD_READER = "b3fd7835b486"
OLD_READER_SHA = "35b1e0a319dd69f6ac52a34968b2dc6909d24caffefd1ff85b089f2114e268a1"
READER = "41d5b94ad737"
assert not subprocess.check_output(["git", "-C", wt, "status", "--porcelain", "--untracked-files=no"], text=True).strip()
commit = subprocess.check_output(["git", "-C", wt, "rev-parse", "HEAD"], text=True).strip()
BUILD = commit[:12]
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-Sakatsuku-B1-%s-%s-%s.zip" % (stamp, BUILD[:7], READER[:7])
os.makedirs(out, exist_ok=True)
def sha(data): return hashlib.sha256(data).hexdigest()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(wt, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
gui_path = os.path.join(wt, "runtime.kui")
boot_path = os.path.join(wt, "boot.kui")
old_reader_path = os.path.join(wt, "docs/evidence/pal-60hz-tv/retail-native-cdda-%s.kui" % OLD_READER)
gui, boot, old_gui, reader, old_reader = (open(p, "rb").read() for p in (gui_path, boot_path, old_gui_path, reader_path, old_reader_path))
# The K-UI: one file twice, this build, engine revision 3, the CD music reader's route, earlier rounds' lines and B1's.
assert gui == boot
assert ("Running K-UI 3.0 RC1 SD runtime build " + BUILD).encode() in gui
assert gui.count(b"KUIENG3!" + struct.pack("<II", 3, 0xFFFFFFFC)) == 1 and (b"KUIENG2!" + struct.pack("<II", 2, 0xFFFFFFFD)) not in gui
assert gui.count(b"KUIBANK1" + struct.pack("<II", 1, 0xFFFFFFFE)) == 1
assert b"0:/KUI/apps/games/retail-native-cdda.kui" in gui
for line in (b"Native reader: SDK pool at %08X meets the reader's memory (8CE00000-%08X)",
             b"This game's SDK pool lies where the Background reader must run.",
             b"This game's SDK pool lies where the CD music reader has to run.",
             b"Native reader: data-word proof", b"data-word proof 1", b"Native reader: exit rule family %u",
             b"CD music: the US Toy Commander takes the CD music reader",
             b"CD music reader: music plays with MANATEE, NAMIHEI or AUDIO64 drivers only"):
    assert line in gui, line
assert b"(8CE00000-8CF00000)" not in gui
# CONTROL's K-UI: A2's delivered bytes; the whole-window line, no window end.
assert sha(old_gui) == OLD_GUI_SHA and old_gui != gui and b"(8CE00000-8CF00000)" in old_gui
assert ("Running K-UI 3.0 RC1 SD runtime build " + OLD_GUI).encode() in old_gui
# The B1 reader: its build, the exit-rule record (0x150) and the live-limit record (0x140).
assert ("\nBUILD " + READER).encode() in reader
assert reader[64 + 0x140:64 + 0x150] == b"KUISTL01" + struct.pack("<II", 1, 0x8ce80000)
assert reader[64 + 0x150:64 + 0x160] == b"KUIXRL01" + struct.pack("<II", 1, 0x3f)
# CONTROL's reader: b3fd7835b486's delivered bytes, no live-limit record.
assert sha(old_reader) == OLD_READER_SHA and ("\nBUILD " + OLD_READER).encode() in old_reader
assert old_reader[64 + 0x140:64 + 0x148] != b"KUISTL01"
rg, ro, rr, rq = runtime(gui_path), runtime(old_gui_path), runtime(reader_path), runtime(old_reader_path)
assert rg["build"] == BUILD and ro["build"] == OLD_GUI and rr["build"] == READER and rq["build"] == OLD_READER
gui_recipe = ("at commit %s, from its clean checkout: bash tools/build_distribution_gui.sh --candidate, then python3 "
              "tools/runtime_package.py build build/kui-runtime.elf runtime.kui --build-id %s (docs/gui-lines.md, Building the owner's K-UI)"
              % (commit, BUILD))
reader_recipe = ("at commit 41d5b94ad737, b3fd7835b486's recipe (docs/evidence/pal-60hz-tv/package-INVENTORY.json) with "
                 "TOY_STAGE_LIVE_LIMIT=0x8ce80000 and BUILD_ID=41d5b94ad737: "
                 + open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "recipe.txt")).read().strip())
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music, option B (design B1): Sakatsuku Tokudaigo 1 and 2 with CD music On "
             "(docs/cdda-sakatsuku-option-b.md; docs/cdda-sakatsuku-b1-delivery.md)",
    "source_commit": commit,
    "source_commits": "57a44eac (the switch, the five marks, the linker check), 41d5b94a (the bottom placement at the limit, "
                      "the KUISTL01 record), ac07d57f (K-UI reads the record), and the reader-inputs record",
    "gui": {"build": BUILD, "replaced": True, "previous": OLD_GUI, "engine_revision": 3,
            "lines": "python3 tools/check_gui_lines.py from the clean checkout: Main 31279870, this line and the Windows CE line 3f757bc2 contained"},
    "changed": [
        {"path": "KUI/boot.kui", "bytes": len(boot), "sha256": sha(boot), "runtime": rg,
         "status": "replaced: K-UI %s; identical to KUI/runtime.kui" % BUILD, "recipe": gui_recipe},
        {"path": "KUI/runtime.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
         "status": "replaced: K-UI %s. Against K-UI %s: for an SDK pool on a reader module that records a stage live limit "
                   "(KUISTL01 at payload 0x140), the stage window ends at that limit instead of 8CF00000; an arena lease and a "
                   "module without the record keep the whole window. No menu, start-up, branding or updater change" % (BUILD, OLD_GUI),
         "recipe": gui_recipe},
        {"path": "KUI/apps/games/retail-native-cdda.kui", "bytes": len(reader), "sha256": sha(reader), "runtime": rr,
         "status": "replaced: the CD music reader %s. Against %s: the five buffers only the relay uses lie after the rest of "
                   "the stage's memory, which ends at 8CE6F6E8, below the live limit 8CE80000; the bottom placement check uses "
                   "the limit as the stage's end; the KUISTL01 record says so. Everything else as %s" % (READER, OLD_READER, OLD_READER),
         "recipe": reader_recipe},
    ],
    "control": [
        {"path": "CONTROL/KUI/boot.kui and CONTROL/KUI/runtime.kui", "bytes": len(old_gui), "sha256": sha(old_gui), "runtime": ro,
         "status": "only to go back: K-UI %s (A2), the one on the owner's card before this copy, its exact delivered bytes, "
                   "the same file twice" % OLD_GUI,
         "recipe": "rebuilt at 0d54cb6e from its clean checkout (gui.sh's wtI); the same bytes as delivered "
                   "(../cdda-a2/package-INVENTORY.json)"},
        {"path": "CONTROL/KUI/apps/games/retail-native-cdda.kui", "bytes": len(old_reader), "sha256": sha(old_reader), "runtime": rq,
         "status": "only to go back: the CD music reader %s, the one on the owner's card before this copy, its exact delivered "
                   "bytes" % OLD_READER,
         "recipe": "the copy kept in docs/evidence/pal-60hz-tv/ (its recipe rebuilds the same bytes after B1 with the switch off)"},
    ],
    "retained": {
        "KUI/SURVEY/STREAM.TXT": "the report file on the card, unchanged, not in this archive",
        "everything else": "every other reader, adapter and helper under KUI/apps, the Windows CE and Smash Pack modules, banks "
                           "and their selection records, settings, virtual VMU cards, saves and the games",
    },
    "excluded": "updater packages, activation records, banks, every other module and helper, report files, game data and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % BUILD,
    "pairing": "both files go together: the B1 K-UI with the installed reader, or A2 with the B1 reader, still refuses "
               "Sakatsuku before launch",
    "console": "not run on a console",
}
text = open(template).read()
for key, value in {"@BUILD@": BUILD, "@OLDGUI@": OLD_GUI, "@GUICRC@": rg["crc32"].upper(), "@GUIBYTES@": format(len(gui), ","),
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
         ("KUI/boot.kui", boot), ("KUI/runtime.kui", gui), ("KUI/apps/games/retail-native-cdda.kui", reader),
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
