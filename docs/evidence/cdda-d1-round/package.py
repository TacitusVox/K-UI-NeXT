#!/usr/bin/env python3
"""Assemble round D-1's manual-copy archive (docs/cdda-groups-c-d-study.md, "Round D-1: the written spec"): the
K-UI built in the clean worktree of the delivered commit, a blank report file, and CONTROL/'s K-UI f6210a1bc96f (the
installed K-UI: Unreal Tournament round 1's delivered bytes, the copy kept in docs/evidence/cdda-d1-round/). No
reader file: the CD music reader stays 1d6ac3d0ead4.
usage: package.py WORKTREE OUTDIR README_TEMPLATE STREAM_ID EVIDENCE_DIR"""
import hashlib, json, os, struct, subprocess, sys, zipfile, datetime, zoneinfo
wt, out, template, stream_id, evidence = sys.argv[1:6]
OLD_GUI = "f6210a1bc96f"
OLD_GUI_SHA = "828e467a252080a7fe4b281c27848a0411b830facd67b9753c2fc27334e33c2c"
READER = "1d6ac3d0ead4"
READER_SHA = "acd495d5a06e9f075539cbdcf0684aca48f4604904569de167f41624e1825b2c"
assert not subprocess.check_output(["git", "-C", wt, "status", "--porcelain", "--untracked-files=no"], text=True).strip()
commit = subprocess.check_output(["git", "-C", wt, "rev-parse", "HEAD"], text=True).strip()
BUILD = commit[:12]
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-Round-D1-%s-%s.zip" % (stamp, BUILD[:7])
os.makedirs(out, exist_ok=True)
def sha(data): return hashlib.sha256(data).hexdigest()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(wt, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
def git_blob(path):
    return subprocess.check_output(["git", "-C", wt, "show", "HEAD:%s" % path])
gui_path = os.path.join(wt, "runtime.kui")
boot_path = os.path.join(wt, "boot.kui")
old_gui_path = os.path.join(evidence, "kui-runtime-%s.kui" % OLD_GUI)
reader_path = os.path.join(wt, "docs/evidence/cdda-unreal-round-3/retail-native-cdda-%s.kui" % READER)
stream_path = os.path.join(out, "STREAM.TXT")
subprocess.check_call([sys.executable, os.path.join(wt, "tools/toy_survey.py"), "blank", stream_path, "--slots", "100", "--id", stream_id])
gui, boot, old_gui, stream, reader = (open(p, "rb").read() for p in (gui_path, boot_path, old_gui_path, stream_path, reader_path))
# The K-UI: one file twice, this build, engine revision 3, the CD music reader's route, earlier rounds' lines and this one's.
assert gui == boot
assert ("Running K-UI 3.0 RC1 SD runtime build " + BUILD).encode() in gui
assert gui.count(b"KUIENG3!" + struct.pack("<II", 3, 0xFFFFFFFC)) == 1 and (b"KUIENG2!" + struct.pack("<II", 2, 0xFFFFFFFD)) not in gui
assert gui.count(b"KUIBANK1" + struct.pack("<II", 1, 0xFFFFFFFE)) == 1
assert b"0:/KUI/apps/games/retail-native-cdda.kui" in gui
for line in (b"Native reader: layout rule %s", b"layout rule D2 1", b"layout rule D1 1",
             b"Native reader: data-word proof", b"data-word proof 1", b"Native reader: exit rule family %u",
             b"CD music: the US Toy Commander takes the CD music reader",
             b"CD music reader: music plays with MANATEE, NAMIHEI or AUDIO64 drivers only"):
    assert line in gui, line
# CONTROL's K-UI is the installed K-UI's delivered file, the committed copy, its recorded hash; it has no layout rule.
assert sha(old_gui) == OLD_GUI_SHA and old_gui != gui and b"layout rule" not in old_gui
assert ("Running K-UI 3.0 RC1 SD runtime build " + OLD_GUI).encode() in old_gui
# The reader this K-UI is for (not in the archive): the delivered file, KUIXRL01 version 1 with bits 0x3f.
assert sha(reader) == READER_SHA and ("\nBUILD " + READER).encode() in reader
assert reader[64 + 0x150:64 + 0x150 + 16] == b"KUIXRL01" + struct.pack("<II", 1, 0x3f)
rg, ro, rr = runtime(gui_path), runtime(old_gui_path), runtime(reader_path)
assert rg["build"] == BUILD and ro["build"] == OLD_GUI and ro["crc32"] == "99eb646e" and rr["build"] == READER
gui_recipe = ("at commit %s, from its clean checkout: bash tools/build_distribution_gui.sh --candidate, then python3 "
              "tools/runtime_package.py build build/kui-runtime.elf runtime.kui --build-id %s (docs/gui-lines.md, Building the owner's K-UI)"
              % (commit, BUILD))
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music round D-1: layout rules D2 and D1 (docs/cdda-groups-c-d-study.md, Round D-1: the written spec; docs/cdda-d1-round.md)",
    "source_commit": commit,
    "source_commits": "9633dfdc (rule D2, the switch, gating, key and log line), 618a538c (rule D1), then the reader-input record",
    "decisions": "the owner, 7 December 2026: Build Round D-1 with D2 and D1 (D5 not built)",
    "gui": {"build": BUILD, "replaced": True, "previous": OLD_GUI, "engine_revision": 3,
            "lines": "python3 tools/check_gui_lines.py from the clean checkout: every line in docs/gui-lines.json contained"},
    "changed": [
        {"path": "KUI/boot.kui", "bytes": len(boot), "sha256": sha(boot), "runtime": rg,
         "status": "replaced: K-UI %s; identical to KUI/runtime.kui" % BUILD, "recipe": gui_recipe},
        {"path": "KUI/runtime.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
         "status": "replaced: K-UI %s. Against K-UI %s: where no reviewed pass of the layout proof finds the controller root, and "
                   "only where the data-word proof may run (the selected reader publishes KUIXRL01, K-UI's proof bit beside a rule "
                   "bit, Virtual VMU Off), two final passes: D2 (the uniform root after a call whose delay slot is mov.l Rm,@Rn) and "
                   "D1 (the variable root with call through R2 and count in R3, after a call with a no-op delay slot). A record "
                   "through a rule is stored under its own repeat-launch key naming the rule, never in the saved-proof file, and logs "
                   "'Native reader: layout rule D2' or 'D1'. No menu, start-up, branding or updater change" % (BUILD, OLD_GUI),
         "recipe": gui_recipe},
        {"path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream), "sha256": sha(stream),
         "status": "replaced: a new blank report file of this round, 100 slots, ID %s; a report file, not software" % stream_id},
    ],
    "control": [
        {"path": "CONTROL/KUI/boot.kui and CONTROL/KUI/runtime.kui", "bytes": len(old_gui), "sha256": sha(old_gui), "runtime": ro,
         "status": "only to go back: K-UI %s, the one on the owner's card before this copy, its exact delivered bytes (Unreal "
                   "Tournament round 1's archive), the same file twice; with it the newly offered games are refused again" % OLD_GUI,
         "recipe": "not rebuilt: the copy kept in docs/evidence/cdda-d1-round/"},
    ],
    "retained": {
        "KUI/apps/games/retail-native-cdda.kui": {"role": "the CD music reader, unchanged, not in this archive",
            "expected": {"bytes": len(reader), "sha256": sha(reader), "runtime": rr}},
        "everything else": "every other reader, adapter and helper under KUI/apps, the Windows CE and Smash Pack modules, banks "
                           "and their selection records, settings, virtual VMU cards, saves and the games",
    },
    "excluded": "updater packages, activation records, banks, every reader module and helper, game data and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % BUILD,
    "report_file": {"id": stream_id, "slots": 100},
    "console": "not run on a console",
}
text = open(template).read()
for key, value in {"@BUILD@": BUILD, "@OLDGUI@": OLD_GUI, "@GUICRC@": rg["crc32"].upper(), "@GUIBYTES@": format(len(gui), ","),
                   "@OLDGUIBYTES@": format(len(old_gui), ","), "@OLDGUICRC@": ro["crc32"].upper(), "@READER@": READER,
                   "@READERCRC@": rr["crc32"].upper(), "@READERBYTES@": format(len(reader), ","),
                   "@STREAMBYTES@": format(len(stream), ","), "@STREAMID@": stream_id}.items():
    assert key in text, key
    text = text.replace(key, value)
assert "@" not in text
readme = text.encode("ascii")
inv = (json.dumps(inventory, indent=2) + "\n").encode("ascii")
files = [("README.txt", readme), ("INVENTORY.json", inv),
         ("KUI/boot.kui", boot), ("KUI/runtime.kui", gui), ("KUI/SURVEY/STREAM.TXT", stream),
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
                  "control_gui": {"bytes": len(old_gui), "sha256": sha(old_gui), **ro},
                  "stream": {"bytes": len(stream), "sha256": sha(stream), "id": stream_id}}, indent=1))
