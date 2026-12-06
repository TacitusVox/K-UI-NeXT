#!/usr/bin/env python3
"""Assemble option A2's manual-copy archive (docs/cdda-sakatsuku-diagnosis.md, Option A2): the K-UI built in the
clean worktree of the code commit, and CONTROL/'s K-UI f7ed1419c4bc (round 2's delivered bytes, the copy kept in
docs/evidence/cdda-data-word-round-2/). No reader file and no report file: the CD music reader stays b3fd7835b486.
usage: package.py WORKTREE OUTDIR README_TEMPLATE"""
import hashlib, json, os, struct, subprocess, sys, zipfile, datetime, zoneinfo
wt, out, template = sys.argv[1:4]
OLD_GUI = "f7ed1419c4bc"
OLD_GUI_SHA = "c04a8cc3afcc1de040b9145ebdb991a37bfbcf68f61cce21ca964ba2c33fd4df"
READER = "b3fd7835b486"
READER_SHA = "35b1e0a319dd69f6ac52a34968b2dc6909d24caffefd1ff85b089f2114e268a1"
assert not subprocess.check_output(["git", "-C", wt, "status", "--porcelain", "--untracked-files=no"], text=True).strip()
commit = subprocess.check_output(["git", "-C", wt, "rev-parse", "HEAD"], text=True).strip()
BUILD = commit[:12]
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-Sakatsuku-A2-%s-%s.zip" % (stamp, BUILD[:7])
os.makedirs(out, exist_ok=True)
def sha(data): return hashlib.sha256(data).hexdigest()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(wt, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
def git_blob(path):
    return subprocess.check_output(["git", "-C", wt, "show", "HEAD:%s" % path])
gui_path = os.path.join(wt, "runtime.kui")
boot_path = os.path.join(wt, "boot.kui")
old_gui_path = os.path.join(wt, "docs/evidence/cdda-data-word-round-2/kui-runtime-%s.kui" % OLD_GUI)
reader_path = os.path.join(wt, "docs/evidence/pal-60hz-tv/retail-native-cdda-%s.kui" % READER)
gui, boot, old_gui, reader = (open(p, "rb").read() for p in (gui_path, boot_path, old_gui_path, reader_path))
# The K-UI: one file twice, this build, engine revision 3, the CD music reader's route, rounds 1 and 2's lines and A2's.
assert gui == boot
assert ("Running K-UI 3.0 RC1 SD runtime build " + BUILD).encode() in gui
assert gui.count(b"KUIENG3!" + struct.pack("<II", 3, 0xFFFFFFFC)) == 1 and (b"KUIENG2!" + struct.pack("<II", 2, 0xFFFFFFFD)) not in gui
assert gui.count(b"KUIBANK1" + struct.pack("<II", 1, 0xFFFFFFFE)) == 1
assert b"0:/KUI/apps/games/retail-native-cdda.kui" in gui
for line in (b"Native reader: SDK pool at %08X meets the reader's memory (8CE00000-8CF00000)",
             b"This game's SDK pool lies where the Background reader must run.",
             b"This game's SDK pool lies where the CD music reader has to run.",
             b"Native reader: data-word proof", b"data-word proof 1", b"Native reader: exit rule family %u",
             b"CD music: the US Toy Commander takes the CD music reader",
             b"CD music reader: music plays with MANATEE, NAMIHEI or AUDIO64 drivers only"):
    assert line in gui, line
# CONTROL's K-UI is round 2's delivered file, the committed copy, its recorded hash; it has no stage-window check.
assert old_gui == git_blob("docs/evidence/cdda-data-word-round-2/kui-runtime-%s.kui" % OLD_GUI)
assert sha(old_gui) == OLD_GUI_SHA and old_gui != gui and b"meets the reader's memory" not in old_gui
assert ("Running K-UI 3.0 RC1 SD runtime build " + OLD_GUI).encode() in old_gui
# The reader this K-UI is for (not in the archive): the delivered file, KUIXRL01 version 1 with bits 0x3f.
assert sha(reader) == READER_SHA and ("\nBUILD " + READER).encode() in reader
assert reader[64 + 0x150:64 + 0x150 + 16] == b"KUIXRL01" + struct.pack("<II", 1, 0x3f)
rg, ro, rr = runtime(gui_path), runtime(old_gui_path), runtime(reader_path)
assert rg["build"] == BUILD and ro["build"] == OLD_GUI and rr["build"] == READER
gui_recipe = ("at commit %s, from its clean checkout: bash tools/build_distribution_gui.sh --candidate, then python3 "
              "tools/runtime_package.py build build/kui-runtime.elf runtime.kui --build-id %s (docs/gui-lines.md, Building the owner's K-UI)"
              % (commit, BUILD))
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music, option A2: K-UI refuses before launch a pool whose lease meets the reader stage "
             "(docs/cdda-sakatsuku-diagnosis.md, Option A2; docs/cdda-a2-delivery.md)",
    "source_commit": commit,
    "source_commits": "0d54cb6e (the stage-window check, its refusal lines, the saved-proof and mapping-hint exclusions, tests)",
    "gui": {"build": BUILD, "replaced": True, "previous": OLD_GUI, "engine_revision": 3,
            "lines": "python3 tools/check_gui_lines.py from the clean checkout: Main 31279870, this line and the Windows CE line 3f757bc2 contained"},
    "changed": [
        {"path": "KUI/boot.kui", "bytes": len(boot), "sha256": sha(boot), "runtime": rg,
         "status": "replaced: K-UI %s; identical to KUI/runtime.kui" % BUILD, "recipe": gui_recipe},
        {"path": "KUI/runtime.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
         "status": "replaced: K-UI %s. Against K-UI %s: for either Background reader, after the pool-overlap and pool-size "
                   "checks, a pool whose stage lease (lease plus two 32-byte headers from the bottom, or the whole arena) "
                   "meets 8CE00000..8CF00000 in any RAM alias is refused before launch with a line naming the setting that "
                   "starts the game, as for a small pool; no saved proof is published and no mapping hint used for it. "
                   "No menu, start-up, branding or updater change" % (BUILD, OLD_GUI),
         "recipe": gui_recipe},
    ],
    "control": [
        {"path": "CONTROL/KUI/boot.kui and CONTROL/KUI/runtime.kui", "bytes": len(old_gui), "sha256": sha(old_gui), "runtime": ro,
         "status": "only to go back: K-UI %s, the one on the owner's card before this copy, its exact delivered bytes (round 2's "
                   "archive), the same file twice" % OLD_GUI,
         "recipe": "not rebuilt for the archive: the copy kept in docs/evidence/cdda-data-word-round-2/ (a rebuild at f7ed1419 "
                   "gives the same bytes, docs/evidence/cdda-a2/gui.txt)"},
    ],
    "retained": {
        "KUI/apps/games/retail-native-cdda.kui": {"role": "the CD music reader, unchanged, not in this archive",
            "expected": {"bytes": len(reader), "sha256": sha(reader), "runtime": rr}},
        "KUI/SURVEY/STREAM.TXT": "the report file on the card, unchanged, not in this archive",
        "everything else": "every other reader, adapter and helper under KUI/apps, the Windows CE and Smash Pack modules, banks "
                           "and their selection records, settings, virtual VMU cards, saves and the games",
    },
    "excluded": "updater packages, activation records, banks, every reader module and helper, report files, game data and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % BUILD,
    "console": "not run on a console",
}
text = open(template).read()
for key, value in {"@BUILD@": BUILD, "@OLDGUI@": OLD_GUI, "@GUICRC@": rg["crc32"].upper(), "@GUIBYTES@": format(len(gui), ","),
                   "@OLDGUIBYTES@": format(len(old_gui), ","), "@OLDGUICRC@": ro["crc32"].upper(), "@READER@": READER,
                   "@READERCRC@": rr["crc32"].upper(), "@READERBYTES@": format(len(reader), ","),
                   }.items():
    assert key in text, key
    text = text.replace(key, value)
assert "@" not in text
readme = text.encode("ascii")
inv = (json.dumps(inventory, indent=2) + "\n").encode("ascii")
files = [("README.txt", readme), ("INVENTORY.json", inv),
         ("KUI/boot.kui", boot), ("KUI/runtime.kui", gui),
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
for path, data in files[:2] + files[-1:]:
    open(os.path.join(out, "package-" + path), "wb").write(data)
z = open(zpath, "rb").read()
print(name, len(z), sha(z))
print(json.dumps({"gui": {"bytes": len(gui), "sha256": sha(gui), **rg},
                  "control_gui": {"bytes": len(old_gui), "sha256": sha(old_gui), **ro}}, indent=1))
