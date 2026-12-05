#!/usr/bin/env python3
"""Assemble round 1's manual-copy archive: the K-UI and the CD music reader built in the clean
worktree of the delivered commit; CONTROL/'s reader from Test 105's evidence and CONTROL/'s K-UI from
Test 91's (their delivered bytes).
usage: package.py WORKTREE OUTDIR README_TEMPLATE STREAM_ID SWITCHES_FILE"""
import hashlib, json, os, struct, subprocess, sys, zipfile, datetime, zoneinfo, tempfile
wt, out, template, stream_id, switches_file = sys.argv[1:6]
OLD_GUI = "8e1161da2808"
CTRL = "0b7ba38f8142"
CTRL_SHA = "2729962b517cfb8ced7dacf897e28c1fd5f438de2eec58df30b3dfd979bdf677"
assert not subprocess.check_output(["git", "-C", wt, "status", "--porcelain", "--untracked-files=no"], text=True).strip()
commit = subprocess.check_output(["git", "-C", wt, "rev-parse", "HEAD"], text=True).strip()
BUILD = commit[:12]
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-Round-1-%s-%s.zip" % (stamp, BUILD[:7])
os.makedirs(out, exist_ok=True)
def sha(data): return hashlib.sha256(data).hexdigest()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(wt, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
def identity_of(data):
    with tempfile.NamedTemporaryFile(suffix=".kui") as f:
        f.write(data); f.flush()
        r = runtime(f.name)
    return {"bytes": len(data), "sha256": sha(data), "build": r["build"], "payload_crc32": r["crc32"]}
def git_blob(path):
    return subprocess.check_output(["git", "-C", wt, "show", "HEAD:%s" % path])
gui_path = os.path.join(wt, "runtime.kui")
boot_path = os.path.join(wt, "boot.kui")
main_path = os.path.join(wt, "build/new/retail-toy-test-105.kui")
control_path = os.path.join(wt, "docs/evidence/cdda-background-test-105/retail-native-cdda-%s.kui" % CTRL)
old_gui_path = os.path.join(wt, "docs/evidence/cdda-background-test-91/kui-runtime-%s.kui" % OLD_GUI)
stream_path = os.path.join(out, "STREAM.TXT")
subprocess.check_call([sys.executable, os.path.join(wt, "tools/toy_survey.py"), "blank", stream_path, "--slots", "100", "--id", stream_id])
gui, boot, main, control, stream, old_gui = (open(p, "rb").read() for p in (gui_path, boot_path, main_path, control_path, stream_path, old_gui_path))
# The K-UI: one file twice, this build, engine revision 3, the CD music reader's route and this round's lines.
assert gui == boot
assert ("Running K-UI 3.0 RC1 SD runtime build " + BUILD).encode() in gui
# The updater engine's own rule (kui_update_engine_level): exactly one initialized marker, level 3.
assert gui.count(b"KUIENG3!" + struct.pack("<II", 3, 0xFFFFFFFC)) == 1 and (b"KUIENG2!" + struct.pack("<II", 2, 0xFFFFFFFD)) not in gui
assert gui.count(b"KUIBANK1" + struct.pack("<II", 1, 0xFFFFFFFE)) == 1
assert b"0:/KUI/apps/games/retail-native-cdda.kui" in gui
for line in (b"Native reader: exit rule family %u", b"CD music: the US Toy Commander takes the CD music reader",
             b"CD music reader: music plays with MANATEE, NAMIHEI or AUDIO64 drivers only"):
    assert line in gui, line
assert b"MANATEE or NAMIHEI drivers only" not in gui
# The packaged reader is the file the recipe's VGA check passed, names this build, and publishes the six families.
observed = open(os.path.join(wt, "build/new/retail-maple-observe.kui"), "rb").read()
assert main == observed, "the packaged module is not the VGA-checked file"
assert ("\nBUILD " + BUILD).encode() in main and b"REPORT\nTEST " in main
record = main[64 + 0x150:64 + 0x150 + 16]
assert record == b"KUIXRL01" + struct.pack("<II", 1, 0x3f), record
# CONTROL is Test 105's delivered file: the committed evidence copy, its recorded hash, and no such record.
assert control == git_blob("docs/evidence/cdda-background-test-105/retail-native-cdda-%s.kui" % CTRL)
assert sha(control) == CTRL_SHA and len(control) == 353260 and ("\nBUILD " + CTRL).encode() in control
assert b"KUIXRL01" not in control and main != control
# CONTROL's K-UI is the installed one: Test 91's delivered file, the committed evidence copy.
assert old_gui == git_blob("docs/evidence/cdda-background-test-91/kui-runtime-%s.kui" % OLD_GUI)
assert sha(old_gui) == "6c70b800306b53d0a84df0d6ceafc3bb5a117c12a13c5d2a85e7d8face6560fa" and old_gui != gui
assert ("Running K-UI 3.0 RC1 SD runtime build " + OLD_GUI).encode() in old_gui
rg, rm, rc, ro = runtime(gui_path), runtime(main_path), runtime(control_path), runtime(old_gui_path)
assert rg["build"] == BUILD and rm["build"] == BUILD and rc["build"] == CTRL and rc["crc32"] == "078f71a7"
assert ro["build"] == OLD_GUI and ro["crc32"] == "5a44a8e5"
SWITCHES = open(switches_file).read().strip()
assert SWITCHES.endswith("TOY_CDDA_SLIM=1 TOY_CDDA_PAGE=1 TOY_WIRE_WHOSE=1") and "\n" not in SWITCHES
recipe = ("at commit %s: make -f Makefile.vmu-native-toy-suite %s TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 BUILD_ID=%s BUILD=build/new "
          "build/new/retail-toy-test-105.kui, packaged as retail-native-cdda.kui (never the recipe's intermediate "
          "build/new/retail-native-dual.kui)" % (commit, SWITCHES, BUILD))
gui_recipe = ("at commit %s, from its clean checkout: bash tools/build_distribution_gui.sh --candidate, then python3 "
              "tools/runtime_package.py build build/kui-runtime.elf runtime.kui --build-id %s (docs/gui-lines.md, Building the owner's K-UI)"
              % (commit, BUILD))
def kept(path, role):
    return dict(role=role, expected={"this line's resource": identity_of(git_blob("resources/distribution/" + path[4:]))})
retained = {
    "KUI/apps/games/retail-native-dual.kui": dict(role="the owner's own New reader, for CD music Off; never replaced or read for CD music On",
        expected="290,104 bytes (f8807cb16561, installed) or 313,696 bytes (Main's VGA build)"),
    "KUI/apps/games/cdda-toy-raw.kui": kept("KUI/apps/games/cdda-toy-raw.kui",
        "Toy Commander's exact CD music adapter: still the US Toy Commander's file with Virtual VMU On, and with Background loading Off or Legacy (Y)"),
    "KUI/apps/games/retail-cdda-mdk2.kui": kept("KUI/apps/games/retail-cdda-mdk2.kui", "MDK2's exact CD music adapter, as before"),
    "everything else": "every other reader, adapter and helper under KUI/apps, the Windows CE and Smash Pack modules, banks and their selection records, settings, virtual VMU cards, saves and the games",
}
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music round 1 (docs/cdda-group-b-exit-study.md, Round 1's spec; docs/cdda-b2-round-1.md)",
    "source_commit": commit,
    "source_commits": "54e34656 (the record forms and the second pass, no rule), cb13bcf7, 6bfaef80, 34f5d2c4, 71756d50, 5d4f451a, 37157824 "
                      "(exit rules a to f, families 12 to 17), a148f332 (the US Toy Commander's route), f7ebaa8e (the driver line); "
                      "the delivered commit adds the distribution's reader-input record only",
    "gui": {"build": BUILD, "replaced": True, "previous": OLD_GUI,
            "engine_revision": 3,
            "lines": "python3 tools/check_gui_lines.py from the clean checkout: Main 31279870, this line and the Windows CE line 3f757bc2 contained"},
    "changed": [
        {"path": "KUI/boot.kui", "bytes": len(boot), "sha256": sha(boot), "runtime": rg,
         "status": "replaced: K-UI %s; identical to KUI/runtime.kui" % BUILD, "recipe": gui_recipe},
        {"path": "KUI/runtime.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
         "status": "replaced: K-UI %s. Against K-UI %s: for a program whose exit check fails, and only when the selected reader publishes "
                   "the record KUIXRL01, the exit check runs once more with six exit rules (families 12 to 17); a result must come through "
                   "exactly one rule. The US Toy Commander with CD music On, Background loading New (X) and Virtual VMU Off takes the CD music "
                   "reader. One Diagnostics line names AUDIO64. No menu, start-up, branding or updater change" % (BUILD, OLD_GUI),
         "recipe": gui_recipe},
        {"path": "KUI/apps/games/retail-native-cdda.kui", "bytes": len(main), "sha256": sha(main), "runtime": rm,
         "status": "replaced: the CD music reader, Test 105's reader with the record forms of exit families 12 to 17: its stage's record "
                   "decoding and its worker's shape check take them, and its entry publishes KUIXRL01 (version 1, bits 0x3f) at payload "
                   "0x150. It holds no rule code. Both low readers, the VMU profile and the auxiliary are Test 105's bytes at one label; built "
                   "without TOY_EXIT_RULE_FORMS at Test 105's label it is Test 105's delivered file. Report: TEST 105 still; manual copy "
                   "only, no updater catalog entry", "recipe": recipe},
        {"path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream), "sha256": sha(stream),
         "status": "replaced: a new blank report file of this round, 100 slots, ID %s; a report file, not software" % stream_id},
    ],
    "control": [
        {"path": "CONTROL/KUI/apps/games/retail-native-cdda.kui", "bytes": len(control), "sha256": sha(control), "runtime": rc,
         "status": "only if one of the three known games differs: Test 105's delivered file, its exact bytes (the file on the owner's card "
                   "before this copy); works with either K-UI; with it the fourteen programs are refused again",
         "recipe": "not rebuilt: the copy kept in docs/evidence/cdda-background-test-105/; its recipe is in that test's inventory. "
                   "The delivered source built with TOY_EXIT_RULE_FORMS off at label %s gives the same bytes" % CTRL},
        {"path": "CONTROL/KUI/boot.kui and CONTROL/KUI/runtime.kui", "bytes": len(old_gui), "sha256": sha(old_gui), "runtime": ro,
         "status": "only to go back: K-UI %s, the one on the owner's card before this copy, its exact delivered bytes (Test 91's "
                   "archive), the same file twice" % OLD_GUI,
         "recipe": "not rebuilt: the copy kept in docs/evidence/cdda-background-test-91/"},
    ],
    "retained": retained,
    "excluded": "updater packages, activation records, banks, every other reader module and helper, game data and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % BUILD,
    "report_file": {"id": stream_id, "slots": 100},
    "console": "not run on a console",
}
text = open(template).read()
for key, value in {"@BUILD@": BUILD, "@OLDGUI@": OLD_GUI, "@GUICRC@": rg["crc32"].upper(), "@GUIBYTES@": format(len(gui), ","),
                   "@MAINCRC@": rm["crc32"].upper(), "@MAINBYTES@": format(len(main), ","),
                   "@OLDGUIBYTES@": format(len(old_gui), ","), "@OLDGUICRC@": ro["crc32"].upper(),
                   "@CTRL@": CTRL, "@CTRLCRC@": rc["crc32"].upper(), "@CTRLBYTES@": format(len(control), ","),
                   "@STREAMBYTES@": format(len(stream), ","), "@STREAMID@": stream_id}.items():
    assert key in text, key
    text = text.replace(key, value)
assert "@" not in text
readme = text.encode("ascii")
inv = (json.dumps(inventory, indent=2) + "\n").encode("ascii")
files = [("README.txt", readme), ("INVENTORY.json", inv),
         ("KUI/boot.kui", boot), ("KUI/runtime.kui", gui),
         ("KUI/apps/games/retail-native-cdda.kui", main), ("KUI/SURVEY/STREAM.TXT", stream),
         ("CONTROL/KUI/apps/games/retail-native-cdda.kui", control),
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
                  "main": {"bytes": len(main), "sha256": sha(main), **rm},
                  "control": {"bytes": len(control), "sha256": sha(control), **rc},
                  "control_gui": {"bytes": len(old_gui), "sha256": sha(old_gui), **ro},
                  "stream": {"bytes": len(stream), "sha256": sha(stream), "id": stream_id}}, indent=1))
