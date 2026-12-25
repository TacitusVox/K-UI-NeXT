#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble stream ports round 1's manual-copy archive (docs/cdda-stream-ports-spec.md, 8):
the new CD music reader, a blank report file, and in CONTROL/ the CD music reader on the owner's card today
(99d6c6eb6b93, its delivered bytes as kept in docs/evidence/cdda-room-round-2-build). No K-UI.
usage: package.py NEW_READER OUTDIR STREAM_ID"""
import hashlib, json, os, struct, subprocess, sys, zipfile, datetime, zoneinfo
reader_path, out, stream_id = sys.argv[1:4]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
GUI = "70cec325e38a"
READER = "87b0cf7e4123"
OLD_READER, OLD_READER_SHA = "99d6c6eb6b93", "81a6e354487ccfff277b1e975f68922da288633afa01b2b17b399fca444ee1fd"
old_reader_path = os.path.join(REPO, "docs/evidence/cdda-room-round-2-build/retail-native-cdda-%s.kui" % OLD_READER)
commit = subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip()
reader_src = subprocess.check_output(["git", "-C", REPO, "rev-parse", READER], text=True).strip()
assert reader_src.startswith(READER)
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-Stream-Ports-%s-%s.zip" % (stamp, READER)
os.makedirs(out, exist_ok=True)
def sha(data): return hashlib.sha256(data).hexdigest()
def read(path): return open(path, "rb").read()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
stream_path = os.path.join(out, "STREAM.TXT")
subprocess.check_call([sys.executable, os.path.join(REPO, "tools/toy_survey.py"), "blank", stream_path, "--slots", "100", "--id", stream_id])
reader, old_reader, stream = read(reader_path), read(old_reader_path), read(stream_path)
# The new reader: this build, the build record's bytes; CONTROL: the delivered 99d6c6eb6b93.
assert sha(reader) == "971504bfa0cf78c7c17e742d6c57f4551696a17ce0d545518ae3acd76702a701"
assert ("\nBUILD " + READER).encode() in reader and reader != old_reader
assert sha(old_reader) == OLD_READER_SHA and ("\nBUILD " + OLD_READER).encode() in old_reader
for module in (reader, old_reader):
    for line in (b"PAL 60 HZ ON TV: ", b"LOW AREA PUT BACK BEFORE HEAP HOOK", b"HEAP RESTARTS", b"LOW AREA KEPT: "):
        assert line in module, line
assert b"CD MUSIC PORTS: " in reader and b"CD MUSIC PORTS: " not in old_reader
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
                 "TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1 TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 BUILD_ID=%s BUILD=build/ports-new build/ports-new/retail-toy-test-105.kui, packaged as "
                 "retail-native-cdda.kui (99d6c6eb6b93's recipe plus TOY_PORT_SPLIT=1; docs/evidence/cdda-stream-ports-round-1/build.sh)" % (reader_src, switches, READER))
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music: stream ports round 1, the port-split list for seven discs (docs/cdda-stream-ports-spec.md); Jet Coaster Dream on CONTROL first",
    "source_commit": reader_src,
    "source_commits": "948759b9 (A: four rows), 87b0cf7e (B: three Bangai-O rows), a74158d5 (linked checks), fbdac344 (the reader-inputs record)",
    "packaged_at": commit,
    "decisions": "the owner, 12 December 2026 (CST): 'Do commits A and B in one reader then run one independent read on Opus at high' and 'Yes, package on Opus medium'",
    "gui": {"build": GUI, "replaced": False,
            "needs": "python3 tools/check_gui_lines.py --installed-has 7b22fd20: PASS; K-UI %s's production admission "
                     "of this exact file (make test-games-native-cdda-route) and runtime_package verify: PASS" % GUI},
    "changed": [
        {"path": "KUI/apps/games/retail-native-cdda.kui", "bytes": len(reader), "sha256": sha(reader), "runtime": rr,
         "status": "replaced: the CD music reader %s with the port-split list (TOY_PORT_SPLIT): for seven exact programs (Coaster Works E and US, "
                   "Jet Coaster Dream 2 J, Boku no Tennis Jinsei J; Bangai-O E, US and Bakuretsu Muteki Bangaioh J) the stage rewrites the game's sound split "
                   "0/64/0 to 0/62/2 before the game starts, and for Bangai-O its engine's 29 voice pairs to 28. Stage only: +912 bytes, stage end 8CED55A8; "
                   "worker, auxiliary, low readers and VMU profile the baseline's apart from the label. Report still TEST 105; manual copy only, no updater catalog entry" % OLD_READER,
         "recipe": reader_recipe},
        {"path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream), "sha256": sha(stream),
         "status": "replaced: a new blank report file of this round, 100 slots, ID %s; a report file, not software" % stream_id},
    ],
    "control": [
        {"path": "CONTROL/KUI/apps/games/retail-native-cdda.kui", "bytes": len(old_reader), "sha256": sha(old_reader),
         "runtime": rq,
         "status": "only to go back: the CD music reader %s on the owner's card today, its exact delivered bytes "
                   "(docs/evidence/cdda-room-round-2-build); also the reader for Jet Coaster Dream's first run" % OLD_READER},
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
