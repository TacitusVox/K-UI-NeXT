#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble early SDK round 1's manual-copy archive (docs/cdda-early-sdk-spec.md, 6): the new K-UI daa1ec0316e1 and
the new CD music reader 2e92c839c1aa (both built by this folder's gui.sh and build.sh and kept here), a blank report
file, and in CONTROL/ the K-UI and reader on the owner's card today: K-UI 70cec325e38a, its exact delivered bytes
(docs/evidence/cdda-f1-f2-round-1/kui-runtime-70cec325e38a.kui), and the reader 87b0cf7e4123, its exact delivered
bytes (docs/evidence/cdda-stream-ports-round-1/retail-native-cdda-87b0cf7e4123.kui). Nothing is rebuilt here.
usage: package.py OUTDIR STREAM_ID   (from the repository root)"""
import hashlib, json, os, struct, subprocess, sys, zipfile, datetime, zoneinfo
out, stream_id = sys.argv[1:3]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
GUI, GUI_SHA = "daa1ec0316e1", "c68262f3509a04b893ebc52abf97984390c18b63e4c23483f3f57ed3176dacec"
READER, READER_SHA = "2e92c839c1aa", "2fa4d805807f88316d35b7fa9492612622e71b3c95e0d31545d1eb309a702865"
OLD_GUI, OLD_GUI_SHA = "70cec325e38a", "890b59429fffb6982d1f4388b72c285315e322bb76483d52985695d1ce60ae0d"
OLD_READER, OLD_READER_SHA = "87b0cf7e4123", "971504bfa0cf78c7c17e742d6c57f4551696a17ce0d545518ae3acd76702a701"
gui_src = subprocess.check_output(["git", "-C", REPO, "rev-parse", GUI], text=True).strip()
reader_src = subprocess.check_output(["git", "-C", REPO, "rev-parse", READER], text=True).strip()
built_at = subprocess.check_output(["git", "-C", REPO, "rev-parse", "c0f17b54"], text=True).strip()
commit = subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip()
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-Early-SDK-%s-%s-%s.zip" % (stamp, GUI, READER)
os.makedirs(out, exist_ok=True)
def sha(data): return hashlib.sha256(data).hexdigest()
def read(path): return open(path, "rb").read()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
gui_path = os.path.join(E, "kui-runtime-%s.kui" % GUI)
boot_path = os.path.join(E, "kui-boot-%s.kui" % GUI)
reader_path = os.path.join(E, "retail-native-cdda-%s.kui" % READER)
old_gui_path = os.path.join(REPO, "docs/evidence/cdda-f1-f2-round-1/kui-runtime-%s.kui" % OLD_GUI)
old_reader_path = os.path.join(REPO, "docs/evidence/cdda-stream-ports-round-1/retail-native-cdda-%s.kui" % OLD_READER)
stream_path = os.path.join(out, "STREAM.TXT")
subprocess.check_call([sys.executable, os.path.join(REPO, "tools/toy_survey.py"), "blank", stream_path, "--slots", "100", "--id", stream_id])
gui, boot, reader, old_gui, old_reader, stream = (read(p) for p in (gui_path, boot_path, reader_path, old_gui_path, old_reader_path, stream_path))
# The new K-UI: the build record's bytes, boot and runtime identical, engine revision 3, the pd 1.09 line.
assert sha(gui) == GUI_SHA and boot == gui
assert ("Running K-UI 3.0 RC1 SD runtime build " + GUI).encode() in gui
assert gui.count(b"KUIENG3!" + struct.pack("<II", 3, 0xFFFFFFFC)) == 1 and (b"KUIENG2!" + struct.pack("<II", 2, 0xFFFFFFFD)) not in gui
assert gui.count(b"KUIBANK1" + struct.pack("<II", 1, 0xFFFFFFFE)) == 1
assert b"0:/KUI/apps/games/retail-native-cdda.kui" in gui and b"Native reader: controller pd 1.09" in gui
# CONTROL's K-UI: F-1/F-2 round 1's delivered bytes (docs/gui-lines.json 'installed'), without the pd 1.09 line.
assert sha(old_gui) == OLD_GUI_SHA and old_gui != gui
assert ("Running K-UI 3.0 RC1 SD runtime build " + OLD_GUI).encode() in old_gui and b"controller pd 1.09" not in old_gui
# The new reader: the build record's bytes; CONTROL: the accepted, delivered 87b0cf7e4123.
assert sha(reader) == READER_SHA and ("\nBUILD " + READER).encode() in reader
assert sha(old_reader) == OLD_READER_SHA and ("\nBUILD " + OLD_READER).encode() in old_reader and old_reader != reader
for module in (reader, old_reader):
    for line in (b"PAL 60 HZ ON TV: ", b"LOW AREA PUT BACK BEFORE HEAP HOOK", b"HEAP RESTARTS", b"LOW AREA KEPT: ", b"CD MUSIC PORTS: "):
        assert line in module, line
rg, rb, rr, ro, rq = (runtime(p) for p in (gui_path, boot_path, reader_path, old_gui_path, old_reader_path))
assert rg == rb and rg["build"] == GUI and rg["crc32"] == "4703a32c"
assert rr["build"] == READER and rr["crc32"] == "0afe03d3" and rr["payload_bytes"] == rr["memory_bytes"] == len(reader) - 64
assert ro["build"] == OLD_GUI and ro["crc32"] == "2cda6d64"
assert rq["build"] == OLD_READER and rq["crc32"] == "941d4d47"
gui_recipe = ("at commit %s, from its clean checkout (docs/evidence/cdda-early-sdk-round-1/gui.sh): bash "
              "tools/build_distribution_gui.sh --candidate, then python3 tools/runtime_package.py build "
              "build/kui-runtime.elf runtime.kui --build-id %s; boot.kui a copy of runtime.kui (docs/gui-lines.md, "
              "Building the owner's K-UI)" % (gui_src, GUI))
reader_recipe = ("label %s (source %s), built in a clean worktree at %s by docs/evidence/cdda-early-sdk-round-1/build.sh: "
                 "87b0cf7e4123's recipe plus TOY_EARLY_SDK=1; packaged as retail-native-cdda.kui. K-UI's commit "
                 "c0f17b54 changes no reader byte" % (READER, reader_src, built_at))
pd109 = ("Wetrix+ (E T40504D 50, U T8111N), Super Speed Racing (J HDR-0013), CART Flag to Flag (U MK-51007), "
         "Pro Yakyuu Team de Asobou Tokubetsuban (J 6107350), Pro Yakyuu Team wo Tsukurou (J HDR-0022), "
         "Demolition Racer: No Exit free demo (U T15112N)")
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music: early SDK round 1, syInt 1.05's table and pd 1.09's controller driver (docs/cdda-early-sdk-spec.md); "
             "a new K-UI and a new CD music reader together (docs/cdda-early-sdk-round-1-delivery.md)",
    "source_commit": gui_src,
    "source_commits": "2e92c839 (the reader's side), c0f17b54 (K-UI's side), daa1ec03 (the reader-inputs record), "
                      "e2508fc4 (build evidence)",
    "packaged_at": commit,
    "decisions": "the owner: 'package it on Opus medium when it's done'",
    "gui": {"build": GUI, "replaced": True, "previous": OLD_GUI, "engine_revision": 3,
            "lines": "python3 tools/check_gui_lines.py at daa1ec0316e1: PASS (outputs/gui/check-gui-lines.log)"},
    "changed": [
        {"path": "KUI/boot.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rb,
         "status": "replaced: K-UI %s; identical to KUI/runtime.kui" % GUI, "recipe": gui_recipe},
        {"path": "KUI/runtime.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
         "status": "replaced: K-UI %s. Against K-UI %s: pd 1.09's driver discovery and layout, the gate, the family-4 "
                   "record, its admission and key (spec 3.3, 3.4). Only for a reader that publishes bit 29, only with "
                   "Virtual VMU Off, and only where today's driver and layout check fails, K-UI admits seven programs "
                   "(%s), logging 'Native reader: controller pd 1.09'. Six pd 1.09 programs refused today (Star Gladiator 2 "
                   "x2, Plasma Sword x2, Pro Yakyuu 922 and 924) stay refused with the pool refusal's text instead of "
                   "the SDK refusal's. No menu, start-up, branding or updater change" % (GUI, OLD_GUI, pd109),
         "recipe": gui_recipe},
        {"path": "KUI/apps/games/retail-native-cdda.kui", "bytes": len(reader), "sha256": sha(reader), "runtime": rr,
         "status": "replaced: the CD music reader %s with syInt 1.05's loop-built table (spec 3.1) and pd 1.09 as "
                   "controller family 4 (spec 3.2, 3.5 to 3.8), publishing bit 29. With TOY_EARLY_SDK=0 it is %s byte "
                   "for byte. Stage +1,068 bytes, stage end 8CED59E8; worker +672 bytes, 3,940 free to its stack. "
                   "Report still TEST 105; manual copy only, no updater catalog entry" % (READER, OLD_READER),
         "recipe": reader_recipe},
        {"path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream), "sha256": sha(stream),
         "status": "replaced: a new blank report file of this round, 100 slots, ID %s; a report file, not software" % stream_id},
    ],
    "control": [
        {"path": "CONTROL/KUI/boot.kui and CONTROL/KUI/runtime.kui", "bytes": len(old_gui), "sha256": sha(old_gui), "runtime": ro,
         "status": "only to go back: K-UI %s, the one on the owner's card today, its exact delivered bytes "
                   "(F-1 and F-2 round 1's archive), the same file twice" % OLD_GUI,
         "recipe": "docs/evidence/cdda-f1-f2-round-1/kui-runtime-70cec325e38a.kui, equal to docs/gui-lines.json "
                   "'installed' and that archive's SHA256SUMS"},
        {"path": "CONTROL/KUI/apps/games/retail-native-cdda.kui", "bytes": len(old_reader), "sha256": sha(old_reader), "runtime": rq,
         "status": "only to go back: the accepted CD music reader %s on the owner's card today, its exact delivered "
                   "bytes (docs/evidence/cdda-stream-ports-round-1)" % OLD_READER},
    ],
    "retained": {
        "everything else": "every other reader, adapter and helper under KUI/apps, the Windows CE and Smash Pack modules, "
                           "banks and their selection records, settings, virtual VMU cards, saves and the games",
    },
    "excluded": "updater packages, activation records, banks, every other reader module and helper, game data and user data",
    "owner_checks": "the first line of Diagnostics after the copy and cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "report_file": {"id": stream_id, "slots": 100},
    "console": "not run on a console",
}
text = read(os.path.join(E, "README.template.txt")).decode("ascii")
for key, value in {"@GUI@": GUI, "@GUIBYTES@": format(len(gui), ","), "@GUICRC@": rg["crc32"].upper(),
                   "@READER@": READER, "@READERCRC@": rr["crc32"].upper(), "@READERBYTES@": format(len(reader), ","),
                   "@OLDGUI@": OLD_GUI, "@OLDGUIBYTES@": format(len(old_gui), ","), "@OLDGUICRC@": ro["crc32"].upper(),
                   "@OLDREADER@": OLD_READER, "@OLDREADERCRC@": rq["crc32"].upper(),
                   "@OLDREADERBYTES@": format(len(old_reader), ","),
                   "@STREAMBYTES@": format(len(stream), ","), "@STREAMID@": stream_id}.items():
    assert key in text, key
    text = text.replace(key, value)
assert "@" not in text
assert all(len(l) <= 72 for l in text.splitlines()), [l for l in text.splitlines() if len(l) > 72]
readme = text.encode("ascii")
inv = (json.dumps(inventory, indent=2) + "\n").encode("ascii")
files = [("README.txt", readme), ("INVENTORY.json", inv),
         ("KUI/boot.kui", gui), ("KUI/runtime.kui", gui), ("KUI/apps/games/retail-native-cdda.kui", reader),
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
with zipfile.ZipFile(zpath) as z:
    assert z.namelist() == [p for p, _ in files] and all(z.read(p) == d for p, d in files)
for path, data in files[:2] + files[-1:]:
    open(os.path.join(E, "package-" + path), "wb").write(data)
z = read(zpath)
print(name, len(z), sha(z))
print(json.dumps({"gui": {"bytes": len(gui), "sha256": sha(gui), **rg},
                  "reader": {"bytes": len(reader), "sha256": sha(reader), **rr},
                  "control_gui": {"bytes": len(old_gui), "sha256": sha(old_gui), **ro},
                  "control_reader": {"bytes": len(old_reader), "sha256": sha(old_reader), **rq},
                  "stream": {"bytes": len(stream), "sha256": sha(stream), "id": stream_id}}, indent=1))
