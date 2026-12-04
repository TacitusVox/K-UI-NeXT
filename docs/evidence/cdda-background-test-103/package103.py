#!/usr/bin/env python3
"""Assemble Test 103's module-only manual-copy archive from two clean worktrees' builds:
the delivered file from commit 2's (both switches), CONTROL/'s from commit 1's (SLIM only).
usage: package103.py WORKTREE_PAGE WORKTREE_SLIM OUTDIR README_TEMPLATE STREAM_ID"""
import hashlib, json, os, subprocess, sys, zipfile, datetime, zoneinfo, tempfile
wt, wt_slim, out, template, stream_id = sys.argv[1:6]
GUI = "8e1161da2808"
def head(tree):
    assert not subprocess.check_output(["git", "-C", tree, "status", "--porcelain", "--untracked-files=no"], text=True).strip()
    return subprocess.check_output(["git", "-C", tree, "rev-parse", "HEAD"], text=True).strip()
commit, commit_slim = head(wt), head(wt_slim)
BUILD, CTRL = commit[:12], commit_slim[:12]
# CONTROL's commit is the delivered file's parent: the delivered file is that plus PAGE.
assert subprocess.check_output(["git", "-C", wt, "rev-parse", "HEAD^"], text=True).strip() == commit_slim
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-Reader-Test-103-%s-%s.zip" % (stamp, BUILD[:7])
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
ev = os.path.join(wt, "docs/evidence/cdda-background-test-91")
gui_path = os.path.join(ev, "kui-runtime-%s.kui" % GUI)
main_path = os.path.join(wt, "build/t103/retail-toy-test-103.kui")
control_path = os.path.join(wt_slim, "build/t103/retail-toy-test-103.kui")
stream_path = os.path.join(out, "STREAM.TXT")
subprocess.check_call([sys.executable, os.path.join(wt, "tools/toy_survey.py"), "blank", stream_path, "--slots", "100", "--id", stream_id])
gui, main, control, stream = (open(p, "rb").read() for p in (gui_path, main_path, control_path, stream_path))
# The running K-UI the owner must have: Test 91's, which routes to the CD music reader.
assert sha(gui) == "6c70b800306b53d0a84df0d6ceafc3bb5a117c12a13c5d2a85e7d8face6560fa"
assert ("Running K-UI 3.0 RC1 SD runtime build " + GUI).encode() in gui
assert b"0:/KUI/apps/games/retail-native-cdda.kui" in gui
# The packaged module is the file the recipe's VGA check passed, and names this build.
for tree, data, label in ((wt, main, BUILD), (wt_slim, control, CTRL)):
    observed = open(os.path.join(tree, "build/t103/retail-maple-observe.kui"), "rb").read()
    assert data == observed, "a packaged module is not the VGA-checked file"
    assert ("\nBUILD " + label).encode() in data
assert main != control
rg, rm, rc = runtime(gui_path), runtime(main_path), runtime(control_path)
assert rg["build"] == GUI and rm["build"] == BUILD and rc["build"] == CTRL
SWITCHES = ("TOY_SUITE_MODE=66 TOY_WIRE_STREAM=1 TOY_WIRE_CACHED=1 TOY_WIRE_WORDS=1 TOY_WIRE_PACE=1 "
            "TOY_WIRE_IDLE=1 TOY_WIRE_LEAN=1 TOY_WIRE_STEADY=1 TOY_WIRE_FLUID=1 TOY_WIRE_SEQ=1 TOY_WIRE_ANY=1 TOY_WIRE_TITLES=1 TOY_WIRE_QUERY=1 "
            "TOY_WIRE_TIMER=1 TOY_WIRE_STAND=1 TOY_WIRE_SAVE=1 KUI_NATIVE_BACKGROUND_MAP160=1 TOY_SURVEY_MIXED_PAD=1 TOY_CDDA_ROOM=1 TOY_CDDA_HOOK=1 "
            "TOY_CDDA_DRIVE=1 TOY_CDDA_KEEP=1 TOY_CDDA_SURVEY=0 TOY_CDDA_CARD=1 TOY_CDDA_YIELD=1 TOY_CDDA_OUTPUT=1 TOY_CDDA_VOLUME=1 "
            "TOY_CDDA_ADPCM=1 TOY_CDDA_SPARE=1 TOY_CDDA_AUDIO64=1 TOY_CDDA_RETURN=1 TOY_CDDA_LEND=1 TOY_CDDA_RESERVE=1 TOY_CDDA_WAIT=1 TOY_CDDA_PICKUP=1 "
            "TOY_CDDA_SLIM=1")
def recipe_of(extra, label, commit_id):
    return ("at commit %s: make -f Makefile.vmu-native-toy-suite %s%s BUILD_ID=%s BUILD=build/t103 build/t103/retail-toy-test-103.kui, "
            "packaged as retail-native-cdda.kui (never the recipe's intermediate build/t103/retail-native-dual.kui)"
            % (commit_id, SWITCHES, extra, label))
recipe, recipe_control = recipe_of(" TOY_CDDA_PAGE=1", BUILD, commit), recipe_of("", CTRL, commit_slim)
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
    "test": 103,
    "source_commit": commit,
    "control_source_commit": commit_slim,
    "gui": {"build": GUI, "replaced": False,
            "required": "the running K-UI %s (Test 91's, seen in the owner's launch reports of 29 November 2026); "
                        "check_gui_lines.py --installed-has 72ffad13 passed: it carries the CD music reader route" % GUI},
    "changed": [
        {"path": "KUI/apps/games/retail-native-cdda.kui", "bytes": len(main), "sha256": sha(main), "runtime": rm,
         "status": "replaced: the CD music reader, Test 103: Test 102's reader with room made and no change in what it does for a game. "
                   "SLIM: the worker's two memory blocks for the virtual VMU, which this reader only clears and reads, are stand-ins of 20 and 96 bytes. "
                   "PAGE: the worker's end, the map of the disc and the shared state lie one 4 KiB page lower; the freed page is a front page of the "
                   "auxiliary, for code; the stage calls a twelve-byte routine there once per launch and stops with phase 11, detail 0x103 on a wrong answer. "
                   "Both low readers differ from Test 102's in six layout words each; the lease stays 0x47000; report: TEST 103; "
                   "manual copy only, no updater catalog entry", "recipe": recipe},
        {"path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream), "sha256": sha(stream),
         "status": "replaced: a new blank report file of this test, 100 slots, ID %s; no software" % stream_id},
    ],
    "control": [
        {"path": "CONTROL/KUI/apps/games/retail-native-cdda.kui", "bytes": len(control), "sha256": sha(control), "runtime": rc,
         "status": "only if something differs: Test 103 with SLIM only (commit 1), the worker changed and every other part Test 102's bytes "
                   "but for the build label; its report says TEST 103 too, and the build label in each launch record tells the two files apart. "
                   "The way back to the measured baseline is Test 102's archive (docs/evidence/cdda-background-test-102/)",
         "recipe": recipe_control},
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
                   "@STREAMBYTES@": format(len(stream), ","), "@STREAMID@": stream_id}.items():
    assert key in text, key
    text = text.replace(key, value)
assert "@" not in text
readme = text.encode("ascii")
inv = (json.dumps(inventory, indent=2) + "\n").encode("ascii")
files = [("README.txt", readme), ("INVENTORY.json", inv),
         ("KUI/apps/games/retail-native-cdda.kui", main), ("KUI/SURVEY/STREAM.TXT", stream),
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
                  "control": {"bytes": len(control), "sha256": sha(control), **rc},
                  "stream": {"bytes": len(stream), "sha256": sha(stream), "id": stream_id}}, indent=1))
