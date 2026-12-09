#!/usr/bin/env python3
"""Assemble rule E1's manual-copy archive (docs/cdda-e1-allocator-spec.md section 6): the K-UI built in the clean
worktree of the delivered commit, the new CD music reader from build.sh's clean worktree, a blank report file, and in
CONTROL/ the installed K-UI 945f4e0a836c (round D-1's delivered bytes, the copy kept in this folder) and the installed
reader 201d5199b434 (H2-A's delivered bytes, docs/evidence/cdda-h2a/).
usage: package.py GUI_WORKTREE READER_BUILD_DIR READER_BUILD OUTDIR README_TEMPLATE STREAM_ID"""
import hashlib, json, os, struct, subprocess, sys, zipfile, datetime, zoneinfo
wt, built, READER, out, template, stream_id = sys.argv[1:7]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
OLD_GUI, OLD_GUI_SHA = "945f4e0a836c", "61698c309f7e34d8c2b164e77087b4c81bda099a358f926ee9ee61a1b83eada6"
OLD_READER, OLD_READER_SHA = "201d5199b434", "a9b589d4566782cdc53c6e8e12dcaa692d1562f70aa3eaad2bf0a34de4515365"
assert not subprocess.check_output(["git", "-C", wt, "status", "--porcelain", "--untracked-files=no"], text=True).strip()
commit = subprocess.check_output(["git", "-C", wt, "rev-parse", "HEAD"], text=True).strip()
reader_src = subprocess.check_output(["git", "-C", REPO, "rev-parse", READER], text=True).strip()
assert reader_src.startswith(READER) and len(READER) == 12
BUILD = commit[:12]
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-Allocator-201-%s-%s-%s.zip" % (stamp, BUILD, READER)
os.makedirs(out, exist_ok=True)
def sha(data): return hashlib.sha256(data).hexdigest()
def read(path): return open(path, "rb").read()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(wt, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
gui_path, boot_path = os.path.join(wt, "runtime.kui"), os.path.join(wt, "boot.kui")
old_gui_path = os.path.join(E, "kui-runtime-%s.kui" % OLD_GUI)
reader_path = os.path.join(built, "retail-toy-test-105.kui")
old_reader_path = os.path.join(REPO, "docs/evidence/cdda-h2a/retail-native-cdda-%s.kui" % OLD_READER)
stream_path = os.path.join(out, "STREAM.TXT")
subprocess.check_call([sys.executable, os.path.join(wt, "tools/toy_survey.py"), "blank", stream_path, "--slots", "100", "--id", stream_id])
gui, boot, old_gui, reader, old_reader, stream = (read(p) for p in (gui_path, boot_path, old_gui_path, reader_path,
                                                                    old_reader_path, stream_path))
# The K-UI: one file twice, this build, engine revision 3, the CD music route, earlier rounds' lines and this one's.
assert gui == boot
assert ("Running K-UI 3.0 RC1 SD runtime build " + BUILD).encode() in gui
assert gui.count(b"KUIENG3!" + struct.pack("<II", 3, 0xFFFFFFFC)) == 1 and (b"KUIENG2!" + struct.pack("<II", 2, 0xFFFFFFFD)) not in gui
assert gui.count(b"KUIBANK1" + struct.pack("<II", 1, 0xFFFFFFFE)) == 1
assert b"0:/KUI/apps/games/retail-native-cdda.kui" in gui
for line in (b"Native reader: allocator syMalloc 2.01", b"allocator syMalloc 2.01 1",
             b"Native reader: layout rule %s", b"layout rule D2 1", b"layout rule D1 1",
             b"Native reader: data-word proof", b"data-word proof 1", b"Native reader: exit rule family %u",
             b"CD music reader: music plays with MANATEE, NAMIHEI or AUDIO64 drivers only"):
    assert line in gui, line
# CONTROL's K-UI: the installed K-UI's delivered file (round D-1's archive), its recorded hash; no 2.01 rule.
assert sha(old_gui) == OLD_GUI_SHA and old_gui != gui and b"allocator syMalloc 2.01" not in old_gui
assert ("Running K-UI 3.0 RC1 SD runtime build " + OLD_GUI).encode() in old_gui
# The new reader: this build, KUIXRL01 version 1 with bit 31 and 0x3f; CONTROL's reader: H2-A's delivered file, 0x3f.
assert ("\nBUILD " + READER).encode() in reader
assert reader[64 + 0x150:64 + 0x150 + 16] == b"KUIXRL01" + struct.pack("<II", 1, 0x8000003F)
assert sha(old_reader) == OLD_READER_SHA and ("\nBUILD " + OLD_READER).encode() in old_reader
assert old_reader[64 + 0x150:64 + 0x150 + 16] == b"KUIXRL01" + struct.pack("<II", 1, 0x3F)
for module in (reader, old_reader):
    assert b"PAL 60 HZ ON TV: " in module and b"LOW AREA PUT BACK BEFORE HEAP HOOK" in module and b"HEAP RESTARTS" in module
rg, ro, rr, rq = runtime(gui_path), runtime(old_gui_path), runtime(reader_path), runtime(old_reader_path)
assert rg["build"] == BUILD and ro["build"] == OLD_GUI and rr["build"] == READER and rq["build"] == OLD_READER
assert rr["payload_bytes"] == rr["memory_bytes"] == len(reader) - 64
gui_recipe = ("at commit %s, from its clean checkout: bash tools/build_distribution_gui.sh --candidate, then python3 "
              "tools/runtime_package.py build build/kui-runtime.elf runtime.kui --build-id %s (docs/gui-lines.md, Building the owner's K-UI)"
              % (commit, BUILD))
switches = open(os.path.join(REPO, "docs/evidence/cdda-edc-study-2026-12-05/switches.txt")).read().strip()
reader_recipe = ("at commit %s: make -f Makefile.vmu-native-toy-suite %s TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 "
                 "TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 "
                 "TOY_MEMORY_FIT=1 TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 BUILD_ID=%s BUILD=build/new "
                 "build/new/retail-toy-test-105.kui, packaged as retail-native-cdda.kui" % (reader_src, switches, READER))
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music rule E1: K-UI and the CD music reader learn syMalloc 2.01 (docs/cdda-e1-allocator-spec.md; docs/cdda-e1-round.md)",
    "source_commit": commit,
    "source_commits": "dac0a612 (the reader's side), 36d3b303 (K-UI's rule), 2ef39f4e (the reader-inputs record)",
    "decisions": "the owner, 9 December 2026: Start building, and KOF Dream Match 1999 (US) as a control",
    "gui": {"build": BUILD, "replaced": True, "previous": OLD_GUI, "engine_revision": 3,
            "lines": "python3 tools/check_gui_lines.py from the clean checkout: every line in docs/gui-lines.json contained"},
    "changed": [
        {"path": "KUI/boot.kui", "bytes": len(boot), "sha256": sha(boot), "runtime": rg,
         "status": "replaced: K-UI %s; identical to KUI/runtime.kui" % BUILD, "recipe": gui_recipe},
        {"path": "KUI/runtime.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
         "status": "replaced: K-UI %s. Against K-UI %s: where every older check finds no allocator, and only for a CD music "
                   "reader that publishes bit 31 of KUIXRL01 with Virtual VMU Off, K-UI scans for syMalloc 2.01 and builds a "
                   "family-5 record (layout 3), stored under its own repeat-launch key; it logs 'Native reader: allocator "
                   "syMalloc 2.01'. No menu, start-up, branding or updater change" % (BUILD, OLD_GUI),
         "recipe": gui_recipe},
        {"path": "KUI/apps/games/retail-native-cdda.kui", "bytes": len(reader), "sha256": sha(reader), "runtime": rr,
         "status": "replaced: H2-A's reader %s with rule E1: it takes family-5 records (syMalloc 2.01) and publishes bit 31; "
                   "its release hook also gives back the saved mask in R5. Everything H2-A and earlier rounds did stays. "
                   "Report still TEST 105; manual copy only, no updater catalog entry" % OLD_READER,
         "recipe": reader_recipe},
        {"path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream), "sha256": sha(stream),
         "status": "replaced: a new blank report file of this round, 100 slots, ID %s; a report file, not software" % stream_id},
    ],
    "control": [
        {"path": "CONTROL/KUI/boot.kui and CONTROL/KUI/runtime.kui", "bytes": len(old_gui), "sha256": sha(old_gui), "runtime": ro,
         "status": "only to go back: K-UI %s, the one on the owner's card before this copy, its exact delivered bytes "
                   "(round D-1's archive), the same file twice" % OLD_GUI,
         "recipe": "not rebuilt: the copy kept in docs/evidence/cdda-e1-round/"},
        {"path": "CONTROL/KUI/apps/games/retail-native-cdda.kui", "bytes": len(old_reader), "sha256": sha(old_reader), "runtime": rq,
         "status": "only to go back: H2-A's reader %s, its exact delivered bytes (docs/cdda-h2a-delivery.md)" % OLD_READER,
         "recipe": "not rebuilt: the copy kept in docs/evidence/cdda-h2a/"},
    ],
    "retained": {
        "everything else": "every other reader, adapter and helper under KUI/apps, the Windows CE and Smash Pack modules, banks "
                           "and their selection records, settings, virtual VMU cards, saves and the games",
    },
    "excluded": "updater packages, activation records, banks, every other reader module and helper, game data and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % BUILD,
    "report_file": {"id": stream_id, "slots": 100},
    "console": "not run on a console",
}
text = read(template).decode("ascii")
for key, value in {"@BUILD@": BUILD, "@OLDGUI@": OLD_GUI, "@GUICRC@": rg["crc32"].upper(), "@GUIBYTES@": format(len(gui), ","),
                   "@OLDGUIBYTES@": format(len(old_gui), ","), "@OLDGUICRC@": ro["crc32"].upper(),
                   "@READER@": READER, "@READERCRC@": rr["crc32"].upper(), "@READERBYTES@": format(len(reader), ","),
                   "@OLDREADER@": OLD_READER, "@OLDREADERCRC@": rq["crc32"].upper(),
                   "@OLDREADERBYTES@": format(len(old_reader), ","),
                   "@STREAMBYTES@": format(len(stream), ","), "@STREAMID@": stream_id}.items():
    assert key in text, key
    text = text.replace(key, value)
assert "@" not in text
readme = text.encode("ascii")
inv = (json.dumps(inventory, indent=2) + "\n").encode("ascii")
files = [("README.txt", readme), ("INVENTORY.json", inv),
         ("KUI/boot.kui", boot), ("KUI/runtime.kui", gui), ("KUI/apps/games/retail-native-cdda.kui", reader),
         ("KUI/SURVEY/STREAM.TXT", stream),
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
open(os.path.join(out, "retail-native-cdda-%s.kui" % READER), "wb").write(reader)
z = read(zpath)
print(name, len(z), sha(z))
print(json.dumps({"gui": {"bytes": len(gui), "sha256": sha(gui), **rg},
                  "reader": {"bytes": len(reader), "sha256": sha(reader), **rr},
                  "control_gui": {"bytes": len(old_gui), "sha256": sha(old_gui), **ro},
                  "control_reader": {"bytes": len(old_reader), "sha256": sha(old_reader), **rq},
                  "stream": {"bytes": len(stream), "sha256": sha(stream), "id": stream_id}}, indent=1))
