#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the MagForce stack round 1's manual-copy archive (docs/cdda-magforce-stack-spec.md, section 5.1):
the new CD music reader, a blank report file, and in CONTROL/ the CD music reader on the owner's card today
(f44a296bc308, its delivered bytes as kept in docs/evidence/cdda-wait-all-round-1). No K-UI.
usage: package.py NEW_READER OUTDIR STREAM_ID"""
import hashlib, json, os, struct, subprocess, sys, zipfile, datetime, zoneinfo
reader_path, out, stream_id = sys.argv[1:4]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
GUI = "70cec325e38a"
READER = "4cb9553b3834"
OLD_READER, OLD_READER_SHA = "f44a296bc308", "dc73195526d9288cf8ab27ca2866236447670cfeff89371db1632572466d60db"
old_reader_path = os.path.join(REPO, "docs/evidence/cdda-wait-all-round-1/retail-native-cdda-%s.kui" % OLD_READER)
commit = subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip()
reader_src = subprocess.check_output(["git", "-C", REPO, "rev-parse", READER], text=True).strip()
assert reader_src.startswith(READER)
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-MagForce-Stack-Round-1-%s-%s.zip" % (stamp, READER)
os.makedirs(out, exist_ok=True)
def sha(data): return hashlib.sha256(data).hexdigest()
def read(path): return open(path, "rb").read()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
stream_path = os.path.join(out, "STREAM.TXT")
subprocess.check_call([sys.executable, os.path.join(REPO, "tools/toy_survey.py"), "blank", stream_path, "--slots", "100", "--id", stream_id])
reader, old_reader, stream = read(reader_path), read(old_reader_path), read(stream_path)
# The new reader: this build, the build record's bytes; CONTROL: the delivered f44a296bc308.
assert sha(reader) == "6b6f3400959d5545448f6301bb9bbeb881f175c4f7fb8f179a875d1e3770182f"
assert ("\nBUILD " + READER).encode() in reader and reader != old_reader
assert sha(old_reader) == OLD_READER_SHA and ("\nBUILD " + OLD_READER).encode() in old_reader
for module in (reader, old_reader):
    for line in (b"PAL 60 HZ ON TV: ", b"LOW AREA PUT BACK BEFORE HEAP HOOK", b"HEAP RESTARTS", b"LOW AREA KEPT: "):
        assert line in module, line
rr, rq = runtime(reader_path), runtime(old_reader_path)
assert rr["build"] == READER and rq["build"] == OLD_READER
assert rr["payload_bytes"] == rr["memory_bytes"] == len(reader) - 64
kept = os.path.join(E, "retail-native-cdda-%s.kui" % READER)
if not os.path.exists(kept):
    open(kept, "wb").write(reader)
assert read(kept) == reader
switches = open(os.path.join(REPO, "docs/evidence/cdda-edc-study-2026-12-05/switches.txt")).read().strip()
reader_recipe = ("at commit %s: make -f Makefile.vmu-native-toy-suite %s TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 "
                 "TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 "
                 "TOY_MEMORY_FIT=1 TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 TOY_ROUTE_REBIND=1 "
                 "TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 BUILD_ID=%s BUILD=build/magforce-new build/magforce-new/retail-toy-test-105.kui, packaged as "
                 "retail-native-cdda.kui (f44a296bc308's recipe plus TOY_GAME_STACK=1)" % (reader_src, switches, READER))
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music: the game window for a first heap call on a stack in the game's own RAM (MagForce Racing), round 1 (docs/cdda-magforce-stack-spec.md)",
    "source_commit": reader_src,
    "source_commits": "4cb9553b (the game window), e57cdd70 (the reader-inputs record)",
    "packaged_at": commit,
    "decisions": "the owner, 11 December 2026 (CST): build the MagForce stack fix on Opus high and package the ZIP",
    "gui": {"build": GUI, "replaced": False,
            "needs": "python3 tools/check_gui_lines.py --installed-has 7b22fd20: PASS; K-UI %s's production admission "
                     "of this exact file (make test-games-native-cdda-route) and runtime_package verify: PASS" % GUI},
    "changed": [
        {"path": "KUI/apps/games/retail-native-cdda.kui", "bytes": len(reader), "sha256": sha(reader), "runtime": rr,
         "status": "replaced: the CD music reader %s with the game window: at the first heap call, a caller's stack "
                   "between the loaded file's end + 0x100 and the pool's start is admitted by setting the SCI low hook's "
                   "two second-window words, put back by the pool installer. Stage only. Low readers and worker identical "
                   "apart from the build label; the worker's relocation header differs in its hash words; auxiliary "
                   "identical; stage end 8CED5228. Report still TEST 105; manual copy only, no updater catalog entry" % OLD_READER,
         "recipe": reader_recipe},
        {"path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream), "sha256": sha(stream),
         "status": "replaced: a new blank report file of this round, 100 slots, ID %s; a report file, not software" % stream_id},
    ],
    "control": [
        {"path": "CONTROL/KUI/apps/games/retail-native-cdda.kui", "bytes": len(old_reader), "sha256": sha(old_reader),
         "runtime": rq,
         "status": "only to go back: the CD music reader %s on the owner's card today, its exact delivered bytes "
                   "(docs/evidence/cdda-wait-all-round-1)" % OLD_READER},
    ],
    "retained": {
        "everything else": "K-UI %s (KUI/boot.kui and KUI/runtime.kui), every other reader, adapter and helper under "
                           "KUI/apps, the Windows CE and Smash Pack modules, banks and their selection records, settings, "
                           "virtual VMU cards, saves and the games" % GUI,
    },
    "excluded": "K-UI, updater packages, activation records, banks, every other reader module and helper, game data and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "report_file": {"id": stream_id, "slots": 100},
    "console": "not run on a console",
}
text = read(os.path.join(E, "README.template.txt")).decode("ascii")
for key, value in {"@GUI@": GUI, "@READER@": READER, "@READERCRC@": rr["crc32"].upper(),
                   "@READERBYTES@": format(len(reader), ","), "@OLDREADER@": OLD_READER,
                   "@OLDREADERCRC@": rq["crc32"].upper(), "@OLDREADERBYTES@": format(len(old_reader), ","),
                   "@STREAMBYTES@": format(len(stream), ","), "@STREAMID@": stream_id}.items():
    assert key in text, key
    text = text.replace(key, value)
assert "@" not in text
readme = text.encode("ascii")
inv = (json.dumps(inventory, indent=2) + "\n").encode("ascii")
files = [("README.txt", readme), ("INVENTORY.json", inv),
         ("KUI/apps/games/retail-native-cdda.kui", reader), ("KUI/SURVEY/STREAM.TXT", stream),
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
print(json.dumps({"reader": {"bytes": len(reader), "sha256": sha(reader), **rr},
                  "control_reader": {"bytes": len(old_reader), "sha256": sha(old_reader), **rq},
                  "stream": {"bytes": len(stream), "sha256": sha(stream), "id": stream_id}}, indent=1))
