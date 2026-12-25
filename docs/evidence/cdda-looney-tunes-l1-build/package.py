#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the Looney Tunes fix L1 round of 20 December 2026 (docs/cdda-looney-tunes-l1-delivery.md) as one
manual-copy archive: K-UI 8132389774cc (KUI/boot.kui and KUI/runtime.kui, identical; kept here as kui-boot- and
kui-runtime-8132389774cc.kui) with the T15108D trial row, the new trial reader S at
KUI/apps/games/retail-native-cdda-s.kui, and a blank report file. Every other trial reader (C, D, F, G, H, I, J, L,
M, V') stays on the card and is checked against K-UI's selector here.
usage: package.py OUTDIR STREAM_ID   (from the repository root)"""
import hashlib, json, os, subprocess, sys, zipfile, datetime, zoneinfo
out, stream_id = sys.argv[1:3]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
EV = os.path.join(REPO, "docs/evidence")
GUI, GUI_SRC = "8132389774cc", "81323897"
GUI_SHA, GUI_CRC = "e8b9a06e7cefc04bb601513a7aa0cfa66122b5db9b3087c2a2338030a80f34f2", "798849ca"
OLD_GUI = "cc6766ddcea1"
STD = "78b9fec622e6"
S = ("retail-native-cdda-s-08d46058a9ed.kui", "08d46058a9ed",
     "f49392c2a7b0c14d2c33831bd1280cc0d46246a7255d3eff5377121e17f182e4", "8ea2f36e")
B1 = os.path.join(EV, "cdda-cl-batch1-port")
B2 = os.path.join(EV, "cdda-cl-batch2-port")
AT = os.path.join(EV, "cdda-all-tests-19dec")
KEPT = {"d": (B1, "1926a68fb9b8"), "f": (B1, "0ccfad3329b7"), "g": (B1, "b3ece7eaa825"),
        "h": (B1, "b945d92b2d6a"), "i": (B1, "3a739b73687d"), "c": (B2, "03257f9f6577"),
        "j": (B2, "f9f17ea86b5e"), "l": (os.path.join(EV, "cdda-combined-19dec"), "c40c5bbee67a"),
        "m": (AT, "914a28b493c2"), "v": (AT, "639839a7adba")}
commit = subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip()
source = subprocess.check_output(["git", "-C", REPO, "rev-parse", GUI_SRC], text=True).strip()
assert source.startswith(GUI)
# Since the K-UI source commit only the merge into the delivery branch and docs: nothing outside docs/ differs.
assert subprocess.check_output(["git", "-C", REPO, "diff", "--name-only", source, "HEAD", "--", ".", ":!docs"],
                               text=True) == ""
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-Looney-Tunes-Fix-%s-%s-%s.zip" % (stamp, GUI, S[1])
os.makedirs(out, exist_ok=True)
def sha(data): return hashlib.sha256(data).hexdigest()
def read(path): return open(path, "rb").read()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
boot_path = os.path.join(E, "kui-boot-%s.kui" % GUI)
gui_path = os.path.join(E, "kui-runtime-%s.kui" % GUI)
stream_path = os.path.join(out, "STREAM.TXT")
subprocess.check_call([sys.executable, os.path.join(REPO, "tools/toy_survey.py"), "blank", stream_path, "--slots", "100", "--id", stream_id])
boot, gui, stream = read(boot_path), read(gui_path), read(stream_path)
assert boot == gui and sha(gui) == GUI_SHA
rg = runtime(gui_path)
assert rg["build"] == GUI and rg["crc32"] == GUI_CRC
assert b"Running K-UI 3.0 RC1 SD runtime build " + GUI.encode() in gui
trials = subprocess.check_output(["git", "-C", REPO, "show", source + ":src/apps/games_cdda_trials.inc"], text=True)
def bound(kit, path):
    r = runtime(path)
    row = '"0:/KUI/apps/games/retail-native-cdda-%s.kui","%s",%du,0x%su' % (kit, r["build"], r["payload_bytes"], r["crc32"])
    assert row in trials, kit
    assert r["build"].encode() in gui, kit
    return r
sdata = read(os.path.join(E, S[0]))
rs = bound("s", os.path.join(E, S[0]))
assert sha(sdata) == S[2] and rs["build"] == S[1] and rs["crc32"] == S[3]
assert b"T15108D" in sdata
kept = {}
for kit, (where, build) in KEPT.items():
    path = os.path.join(where, "retail-native-cdda-%s-%s.kui" % (kit, build))
    r = bound(kit, path)
    assert r["build"] == build, kit
    kept[kit] = (build, sha(read(path)), os.path.getsize(path))
gui_recipe = ("build ID %s = the source commit %s (K-UI %s plus Looney Tunes fix L1: branch lts-build, a no-change "
              "merge of Main fa292790, the memory-fit row, its reader-inputs pin, S's recipe and K-UI's trial row; "
              "merged into the delivery branch with docs), built in a clean worktree; boot.kui a copy of runtime.kui"
              % (GUI, source, OLD_GUI))
changed = [
    {"path": "KUI/boot.kui", "bytes": len(boot), "sha256": sha(boot), "runtime": rg,
     "status": "changed: K-UI %s; identical to KUI/runtime.kui" % GUI, "recipe": gui_recipe},
    {"path": "KUI/runtime.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
     "status": "changed: K-UI %s; identical to KUI/boot.kui" % GUI, "recipe": gui_recipe},
    {"path": "KUI/apps/games/retail-native-cdda-s.kui", "bytes": len(sdata), "sha256": S[2], "runtime": rs,
     "status": "added: trial reader S, the standard CD music reader plus the memory-fit row for Looney Tunes Space "
               "Race (EU) T15108D V1.001 (SPACERACE.BIN BDDED551)",
     "recipe": "docs/evidence/cdda-looney-tunes-l1-build/build_s.sh at 08d46058 (TOY_SPACE_RACE_FIT=1)"},
    {"path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream), "sha256": sha(stream),
     "status": "replaced: a new blank report file of this round, 100 slots, ID %s; a report file, not software" % stream_id},
]
retained = {"KUI/apps/games/retail-native-cdda-%s.kui" % kit:
            "trial reader %s %s (SHA-256 %s, %d bytes); not in this archive and not touched; K-UI %s binds the same "
            "build and CRC" % (kit.upper(), b, d, n, GUI) for kit, (b, d, n) in kept.items()}
retained.update({
    "KUI/apps/games/retail-native-cdda.kui": "the CD music reader %s; not touched" % STD,
    "KUI/apps/games/retail-native-standalone.kui": "whatever the card holds (the B1 map build 51494846b661 while "
                                                   "Part B is still running); not touched",
    "everything else": "every other reader, adapter and helper under KUI/apps, the Windows CE and Smash Pack modules, "
                       "banks and their selection records, settings, virtual VMU cards, saves and the games",
})
inventory = {
    "schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music: Looney Tunes Space Race (EU) fix L1, trial reader S (docs/cdda-looney-tunes-l1-spec.md)",
    "source_commit": source, "packaged_at": commit,
    "gui": {"build": GUI, "replaced": True,
            "status": "changed: K-UI %s replaces %s" % (GUI, OLD_GUI),
            "check_gui_lines": "python3 tools/check_gui_lines.py at %s and at the delivery merge: PASS" % GUI_SRC},
    "changed": changed, "retained_exact_copies": [], "control": [], "retained": retained,
    "excluded": "a CONTROL K-UI (the owner keeps a backup), the other trial readers, updater packages, activation "
                "records, banks, settings, every other reader module and helper, game data and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "report_file": {"id": stream_id, "slots": 100},
    "console": "not run on a console; host checks only",
    "controls": "none: only Looney Tunes Space Race (EU) takes reader S; host checks show every other program's "
                "route, record and reader bytes unchanged",
}
text = read(os.path.join(E, "README.template.txt")).decode("ascii")
for key, value in {"@GUI@": GUI, "@OLD@": OLD_GUI, "@STD@": STD, "@S@": S[1], "@SCRC@": S[3].upper(),
                   "@SBYTES@": format(len(sdata), ","), "@GUIBYTES@": format(len(gui), ","),
                   "@GUICRC@": rg["crc32"].upper(), "@STREAMBYTES@": format(len(stream), ","),
                   "@STREAMID@": stream_id}.items():
    assert key in text, key
    text = text.replace(key, value)
assert "@" not in text
assert all(len(l) <= 72 for l in text.splitlines()), [l for l in text.splitlines() if len(l) > 72]
for w in ("Claude", "Opus", "Sonnet", "Haiku", "Fable"):
    assert w not in text, w
readme = text.encode("ascii")
inv = (json.dumps(inventory, indent=2) + "\n").encode("ascii")
for w in (b"Claude", b"Opus", b"Sonnet", b"Haiku", b"Fable"):
    assert w not in inv, w
files = [("README.txt", readme), ("INVENTORY.json", inv), ("KUI/boot.kui", boot), ("KUI/runtime.kui", gui),
         ("KUI/apps/games/retail-native-cdda-s.kui", sdata), ("KUI/SURVEY/STREAM.TXT", stream)]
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
os.remove(stream_path)
z = read(zpath)
print(name, len(z), sha(z))
