#!/usr/bin/env python3
"""Assemble Test 105's module-only manual-copy archive: the delivered file and the forced
launch's file from the clean worktree of the delivered commit, CONTROL/'s from Test 104's
evidence (its delivered bytes).
usage: package105.py WORKTREE OUTDIR README_TEMPLATE STREAM_ID SWITCHES_FILE"""
import hashlib, json, os, subprocess, sys, zipfile, datetime, zoneinfo, tempfile
wt, out, template, stream_id, switches_file = sys.argv[1:6]
GUI = "8e1161da2808"
CTRL = "1693ca28a8cd"
CTRL_SHA = "b2e4db4ae0699638108d8b05f1bc309866b1985ba5e62435a913ed84ff4b28f2"
assert not subprocess.check_output(["git", "-C", wt, "status", "--porcelain", "--untracked-files=no"], text=True).strip()
commit = subprocess.check_output(["git", "-C", wt, "rev-parse", "HEAD"], text=True).strip()
BUILD = commit[:12]
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-Reader-Test-105-%s-%s.zip" % (stamp, BUILD[:7])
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
gui_path = os.path.join(wt, "docs/evidence/cdda-background-test-91/kui-runtime-%s.kui" % GUI)
main_path = os.path.join(wt, "build/t105/retail-toy-test-105.kui")
forced_path = os.path.join(wt, "build/t105f/retail-toy-test-105.kui")
control_path = os.path.join(wt, "docs/evidence/cdda-background-test-104/retail-native-cdda-%s.kui" % CTRL)
stream_path = os.path.join(out, "STREAM.TXT")
subprocess.check_call([sys.executable, os.path.join(wt, "tools/toy_survey.py"), "blank", stream_path, "--slots", "100", "--id", stream_id])
gui, main, forced, control, stream = (open(p, "rb").read() for p in (gui_path, main_path, forced_path, control_path, stream_path))
# The running K-UI the owner must have: Test 91's, which routes to the CD music reader.
assert sha(gui) == "6c70b800306b53d0a84df0d6ceafc3bb5a117c12a13c5d2a85e7d8face6560fa"
assert ("Running K-UI 3.0 RC1 SD runtime build " + GUI).encode() in gui
assert b"0:/KUI/apps/games/retail-native-cdda.kui" in gui
# The packaged module is the file the recipe's VGA check passed, and names this build.
for built, folder, what in ((main, "t105", "the packaged module"), (forced, "t105f", "the forced launch's module")):
    observed = open(os.path.join(wt, "build/%s/retail-maple-observe.kui" % folder), "rb").read()
    assert built == observed, what + " is not the VGA-checked file"
    assert ("\nBUILD " + BUILD).encode() in built
# The row's label tells the two apart: CD E in the delivered file, CD EC in the forced one.
assert b"CD E OW ER WT BAD ST SRC" in main and b"CD EC OW ER WT BAD ST SRC" not in main
assert b"CD EC OW ER WT BAD ST SRC" in forced and b"CD E OW ER WT BAD ST SRC" not in forced
# CONTROL is Test 104's delivered file: the committed evidence copy, its recorded hash.
assert control == git_blob("docs/evidence/cdda-background-test-104/retail-native-cdda-%s.kui" % CTRL)
assert sha(control) == CTRL_SHA and len(control) == 353068 and ("\nBUILD " + CTRL).encode() in control
assert main != control and main != forced
rg, rm, rf, rc = runtime(gui_path), runtime(main_path), runtime(forced_path), runtime(control_path)
assert rg["build"] == GUI and rm["build"] == BUILD and rf["build"] == BUILD and rc["build"] == CTRL and rc["crc32"] == "0bbc8915"
assert rm["crc32"] != rf["crc32"]
SWITCHES = open(switches_file).read().strip()
assert SWITCHES.endswith("TOY_CDDA_SLIM=1 TOY_CDDA_PAGE=1 TOY_WIRE_WHOSE=1") and "\n" not in SWITCHES
recipe = ("at commit %s: make -f Makefile.vmu-native-toy-suite %s TOY_WIRE_SHUT=1 BUILD_ID=%s BUILD=build/t105 build/t105/retail-toy-test-105.kui, "
          "packaged as retail-native-cdda.kui (never the recipe's intermediate build/t105/retail-native-dual.kui)"
          % (commit, SWITCHES, BUILD))
forced_recipe = recipe.replace("TOY_WIRE_SHUT=1 BUILD_ID", "TOY_WIRE_SHUT=1 TOY_WIRE_SHUT_CONTROL=1 BUILD_ID").replace("build/t105", "build/t105f")
def kept(path, role):
    return dict(role=role, expected={"this line's resource": identity_of(git_blob("resources/distribution/" + path[4:]))})
retained = {
    "KUI/boot.kui and KUI/runtime.kui": dict(role="the running K-UI, which this round does not replace; it must be Test 91's",
        expected={GUI: {"bytes": len(gui), "sha256": sha(gui), "build": GUI, "payload_crc32": rg["crc32"]}}),
    "KUI/apps/games/retail-native-dual.kui": dict(role="the owner's own New reader, for CD music Off; never replaced or read for CD music On",
        expected="290,104 bytes (f8807cb16561, installed) or 313,696 bytes (Main's VGA build)"),
    "KUI/apps/games/cdda-toy-raw.kui": kept("KUI/apps/games/cdda-toy-raw.kui", "Toy Commander's exact CD music adapter, kept by the K-UI for CD music On"),
    "KUI/apps/games/retail-cdda-mdk2.kui": kept("KUI/apps/games/retail-cdda-mdk2.kui", "MDK2's exact CD music adapter"),
    "everything else": "every other reader, adapter and helper under KUI/apps, the Windows CE and Smash Pack modules, banks and their selection records, settings, virtual VMU cards, saves and the games",
}
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "test": 105,
    "source_commit": commit,
    "source_commits": "892c9f9a (the rule, TOY_WIRE_SHUT), 38ffba75 (the report: TEST 105 and the windows' row), 0b7ba38f (the forced launch's build, TOY_WIRE_SHUT_CONTROL)",
    "gui": {"build": GUI, "replaced": False,
            "required": "the running K-UI %s (Test 91's, named in the owner's reports); "
                        "check_gui_lines.py --installed-has 72ffad13 passed: it carries the CD music reader route" % GUI},
    "changed": [
        {"path": "KUI/apps/games/retail-native-cdda.kui", "bytes": len(main), "sha256": sha(main), "runtime": rm,
         "status": "replaced: the CD music reader, Test 105: Test 104's reader with the rule for images whose sectors fail the read-ahead's "
                   "check as stored (TOY_WIRE_SHUT). A window that holds nothing for the game is given up when its next sector fails its check a "
                   "second time, read whole by the low reader; after three such windows in a row, with no sector accepted between them, no window "
                   "is opened for the rest of the session and every read takes the plain path. The check itself is unchanged. One function of the "
                   "auxiliary changes; both low readers and the VMU profile are Test 104's bytes; the lease stays 0x47000; report: TEST 105 with "
                   "one new row (CD E OW ER WT BAD ST SRC); manual copy only, no updater catalog entry", "recipe": recipe},
        {"path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream), "sha256": sha(stream),
         "status": "replaced: a new blank report file of this test, 100 slots, ID %s; a report file, not software" % stream_id},
    ],
    "forced": [
        {"path": "FORCED/KUI/apps/games/retail-native-cdda.kui", "bytes": len(forced), "sha256": sha(forced), "runtime": rf,
         "status": "for one launch only, never left on the card: the same source built with TOY_WIRE_SHUT_CONTROL=1, which answers every "
                   "sector that takes the window's full check as failed, as an image whose sectors fail as stored would; its report's row is "
                   "labelled CD EC", "recipe": forced_recipe},
    ],
    "control": [
        {"path": "CONTROL/KUI/apps/games/retail-native-cdda.kui", "bytes": len(control), "sha256": sha(control), "runtime": rc,
         "status": "only if something differs: Test 104's delivered file, its exact bytes (the file on the owner's card before this copy); "
                   "its report says TEST 104",
         "recipe": "not rebuilt: the copy kept in docs/evidence/cdda-background-test-104/; its recipe is in that test's inventory. "
                   "The delivered source built with TOY_WIRE_SHUT off at label %s gives the same bytes" % CTRL},
    ],
    "retained": retained,
    "excluded": "the K-UI (boot.kui, runtime.kui), updater packages, activation records, banks, every other reader module and helper, game data and user data",
    "owner_checks": "the first line of Diagnostics before copying and after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "report_file": {"id": stream_id, "slots": 100},
    "console": "not run on a console",
}
text = open(template).read()
for key, value in {"@BUILD@": BUILD, "@GUI@": GUI, "@MAINCRC@": rm["crc32"].upper(), "@MAINBYTES@": format(len(main), ","),
                   "@CTRL@": CTRL, "@CTRLCRC@": rc["crc32"].upper(), "@CTRLBYTES@": format(len(control), ","),
                   "@FORCEDCRC@": rf["crc32"].upper(), "@FORCEDBYTES@": format(len(forced), ","),
                   "@STREAMBYTES@": format(len(stream), ","), "@STREAMID@": stream_id}.items():
    assert key in text, key
    text = text.replace(key, value)
assert "@" not in text
readme = text.encode("ascii")
inv = (json.dumps(inventory, indent=2) + "\n").encode("ascii")
files = [("README.txt", readme), ("INVENTORY.json", inv),
         ("KUI/apps/games/retail-native-cdda.kui", main), ("KUI/SURVEY/STREAM.TXT", stream),
         ("FORCED/KUI/apps/games/retail-native-cdda.kui", forced),
         ("CONTROL/KUI/apps/games/retail-native-cdda.kui", control)]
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
print(json.dumps({"main": {"bytes": len(main), "sha256": sha(main), **rm},
                  "forced": {"bytes": len(forced), "sha256": sha(forced), **rf},
                  "control": {"bytes": len(control), "sha256": sha(control), **rc},
                  "stream": {"bytes": len(stream), "sha256": sha(stream), "id": stream_id}}, indent=1))
