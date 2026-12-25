#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the CART GD stop page's manual-copy archive (docs/cdda-early-sdk-cart-stop-page-spec.md, 5.9): the new CD
music reader 990176ee5645 (built by this folder's build.sh and kept here), a blank report file, and in CONTROL/ the
accepted reader 2e92c839c1aa, its exact delivered bytes (docs/evidence/cdda-early-sdk-round-1).
No K-UI: K-UI daa1ec0316e1 stays. Nothing is rebuilt here.
usage: package.py OUTDIR STREAM_ID   (from the repository root)"""
import hashlib, json, os, subprocess, sys, zipfile, datetime, zoneinfo
out, stream_id = sys.argv[1:3]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
GUI = "daa1ec0316e1"
READER, READER_SHA = "990176ee5645", "9b3b42a8ddfaddd99f305e79621327b7d175014a6ee3c0080dfbbc337b06274c"
OLD_READER, OLD_READER_SHA = "2e92c839c1aa", "2fa4d805807f88316d35b7fa9492612622e71b3c95e0d31545d1eb309a702865"
reader_src = subprocess.check_output(["git", "-C", REPO, "rev-parse", READER], text=True).strip()
commit = subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip()
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-CART-Stop-Page-%s-%s.zip" % (stamp, READER)
os.makedirs(out, exist_ok=True)
def sha(data): return hashlib.sha256(data).hexdigest()
def read(path): return open(path, "rb").read()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
reader_path = os.path.join(E, "retail-native-cdda-%s.kui" % READER)
old_reader_path = os.path.join(REPO, "docs/evidence/cdda-early-sdk-round-1/retail-native-cdda-%s.kui" % OLD_READER)
stream_path = os.path.join(out, "STREAM.TXT")
subprocess.check_call([sys.executable, os.path.join(REPO, "tools/toy_survey.py"), "blank", stream_path, "--slots", "100", "--id", stream_id])
reader, old_reader, stream = read(reader_path), read(old_reader_path), read(stream_path)
# The new reader: the build record's bytes; CONTROL: the accepted, delivered 2e92c839c1aa.
assert sha(reader) == READER_SHA and len(reader) == 367428 and ("\nBUILD " + READER).encode() in reader
assert sha(old_reader) == OLD_READER_SHA and ("\nBUILD " + OLD_READER).encode() in old_reader and old_reader != reader
for module in (reader, old_reader):
    for line in (b"PAL 60 HZ ON TV: ", b"LOW AREA PUT BACK BEFORE HEAP HOOK", b"HEAP RESTARTS", b"LOW AREA KEPT: ", b"CD MUSIC PORTS: "):
        assert line in module, line
# Only the new reader has the page's rows.
for line in (b"WHICH FN CMD RESULT ERROR", b"HOOK STACK FROM SP", b"GAME FRAME THEN GAME STACK"):
    assert line in reader and line not in old_reader, line
rr, rq = runtime(reader_path), runtime(old_reader_path)
assert rr["build"] == READER and rr["crc32"] == "83e41818" and rr["payload_bytes"] == rr["memory_bytes"] == len(reader) - 64
assert rq["build"] == OLD_READER and rq["crc32"] == "0afe03d3"
reader_recipe = ("label %s (source %s), built in a clean worktree at that commit by "
                 "docs/evidence/cdda-early-sdk-cart-stop-page/build.sh stop: the CART round's recipe (the stream-ports "
                 "recipe with TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1) with TOY_GD_STOP_PAGE=1; packaged as "
                 "retail-native-cdda.kui. The reader-inputs commit 05c6ee60 changes no build input" % (READER, reader_src))
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music: CART GD stop page, a diagnostic page naming which GD service check stopped CART "
             "(docs/cdda-early-sdk-cart-stop-page-spec.md); a new CD music reader only "
             "(docs/cdda-early-sdk-cart-stop-page-delivery.md)",
    "source_commit": reader_src,
    "source_commits": "990176ee (the switch, the page and its host test), 05c6ee60 (the reader-inputs record), "
                      "ba7f6d93 (build evidence)",
    "packaged_at": commit,
    "decisions": "the owner: 'build and package on Opus high'",
    "gui": {"build": GUI, "replaced": False,
            "needs": "python3 tools/check_gui_lines.py --installed-has c0f17b54: PASS (gui-lines.txt); K-UI %s's "
                     "production admission of this exact file (make test-games-native-cdda-route) and runtime_package "
                     "verify: PASS (docs/evidence/cdda-early-sdk-cart-stop-page/outputs/check9-admission.txt)" % GUI},
    "changed": [
        {"path": "KUI/apps/games/retail-native-cdda.kui", "bytes": len(reader), "sha256": sha(reader), "runtime": rr,
         "status": "replaced: the CD music reader %s, diagnostic. Against 8f3c7caca525 (the CART round's reader): "
                   "under KUI_TOY_GD_STOP_PAGE, when the low resident's GD dispatch stops the game, the worker's "
                   "fault page prints which of the three stop checks held, the GD service's words, the engine, "
                   "cursor and stream state, the hook stack and the game frame, in place of the stale register "
                   "rows. Worker only: +960 bytes, 2,980 free to its stack; low resident, read-ahead aux and SD "
                   "profile byte-identical apart from the label; stage +1,056 bytes (the worker blob). With the "
                   "switch off the build is 8f3c7caca525 byte for byte. Not a fix. Report still TEST 105; manual "
                   "copy only, no updater catalog entry" % READER,
         "recipe": reader_recipe},
        {"path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream), "sha256": sha(stream),
         "status": "replaced: a new blank report file of this round, 100 slots, ID %s; a report file, not software" % stream_id},
    ],
    "control": [
        {"path": "CONTROL/KUI/apps/games/retail-native-cdda.kui", "bytes": len(old_reader), "sha256": sha(old_reader),
         "runtime": rq,
         "status": "only to go back: the accepted CD music reader %s (the accepted pair with K-UI %s), its exact "
                   "delivered bytes (docs/evidence/cdda-early-sdk-round-1)" % (OLD_READER, GUI)},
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
assert all(len(l) <= 72 for l in text.splitlines()), [l for l in text.splitlines() if len(l) > 72]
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
