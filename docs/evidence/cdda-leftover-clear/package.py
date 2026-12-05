#!/usr/bin/env python3
"""Assemble the leftover-clear CD music reader's manual-copy archive (docs/cdda-leftover-memory-clear.md):
the new reader, a new blank report file, round 1's reader in CONTROL/.
usage: package.py REPO OUTDIR"""
import hashlib, json, os, subprocess, sys, zipfile, datetime, zoneinfo
repo, out = sys.argv[1:3]
GUI, CTRL = "f178e0bc09d5", "f178e0bc09d5"
CTRL_SHA = "1c64649e0c3b16c14fef4b1724795ac16e3ab5583453fb0857a121caf0451794"
D = "docs/evidence/cdda-leftover-clear"
commit = subprocess.check_output(["git", "-C", repo, "rev-parse", "HEAD"], text=True).strip()
src = subprocess.check_output(["git", "-C", repo, "log", "-1", "--format=%H", "--", "src/core/toy_survey.c"], text=True).strip()
BUILD = src[:12]
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-Leftover-Clear-%s-%s.zip" % (stamp, BUILD[:7])
def sha(b): return hashlib.sha256(b).hexdigest()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(repo, "tools/runtime_package.py"), "verify", path], text=True))
    return {"build": r["build"], "payload_bytes": r["payload_bytes"], "crc32": r["crc32"]}
main_path = os.path.join(repo, "build/lc-%s/retail-toy-test-105.kui" % BUILD)
ctrl_path = os.path.join(repo, "docs/evidence/cdda-b2-round-1/retail-native-cdda-%s.kui" % CTRL)
main, ctrl = open(main_path, "rb").read(), open(ctrl_path, "rb").read()
# The packaged file is the one the recipe's VGA check passed, and the committed evidence copy.
assert main == open(os.path.join(repo, "build/lc-%s/retail-maple-observe.kui" % BUILD), "rb").read()
assert main == open(os.path.join(repo, D, "retail-native-cdda-%s.kui" % BUILD), "rb").read()
assert ("\nBUILD " + BUILD).encode() in main and b"LEFTOVER CLEARED" in main and main != ctrl
assert sha(ctrl) == CTRL_SHA and ("\nBUILD " + CTRL).encode() in ctrl
rm, rc = runtime(main_path), runtime(ctrl_path)
assert rm["build"] == BUILD and rc["build"] == CTRL and rc["crc32"] == "abe8fa2e"
# A new blank report file of this round, 100 slots, a new ID.
stream_id = os.urandom(16).hex().upper()
os.makedirs(out, exist_ok=True)
stream_path = os.path.join(out, "STREAM.TXT")
subprocess.check_call([sys.executable, os.path.join(repo, "tools/toy_survey.py"), "blank", stream_path, "--slots", "100", "--id", stream_id])
stream = open(stream_path, "rb").read()
os.remove(stream_path)
switches = open(os.path.join(repo, "docs/evidence/cdda-edc-study-2026-12-05/switches.txt")).read().strip()
recipe = ("at commit %s: make -f Makefile.vmu-native-toy-suite %s TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 "
          "TOY_LEFTOVER_CLEAR=1 BUILD_ID=%s BUILD=build/lc-%s build/lc-%s/retail-toy-test-105.kui, packaged as "
          "retail-native-cdda.kui" % (src, switches, BUILD, BUILD, BUILD))
inventory = {
    "schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "the reader that clears K-UI's leftover memory (docs/cdda-leftover-memory-clear.md)",
    "source_commit": src, "packaged_at": commit,
    "gui": {"build": GUI, "replaced": False,
            "needs": "python3 tools/check_gui_lines.py --installed-has f7ebaa8e --installed-has 37157824: PASS (installed K-UI f178e0bc09d5)"},
    "changed": [{"path": "KUI/apps/games/retail-native-cdda.kui", "bytes": len(main), "sha256": sha(main), "runtime": rm,
                 "status": "replaced: the third exit diagnostic c6cac9e5d0d9 with TOY_LEFTOVER_CLEAR: right after the program's "
                           "checksum the stage zeroes the program's end up to 8CE00000 through the uncached alias, shows "
                           "LEFTOVER CLEARED BEGIN END VB and records CLEAR <begin> <end> VB <n> in the launch record. Stage "
                           "only: worker, auxiliary, both low residents the same bytes as the same-label build without the "
                           "switch; with the switch off the source gives round 1's and the third diagnostic's files byte for "
                           "byte. Report still TEST 105; manual copy only, no updater catalog entry", "recipe": recipe},
                {"path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream), "sha256": sha(stream),
                 "status": "replaced: a new blank report file of this round, 100 slots, ID %s; a report file, not software" % stream_id}],
    "control": [{"path": "CONTROL/KUI/apps/games/retail-native-cdda.kui", "bytes": len(ctrl), "sha256": sha(ctrl), "runtime": rc,
                 "status": "to go back: round 1's delivered reader, its exact bytes (docs/cdda-checkpoint-round-1.md)"}],
    "retained": "KUI/boot.kui and KUI/runtime.kui (K-UI f178e0bc09d5), every other reader, adapter and helper, "
                "banks and selection records, settings, virtual VMU cards, saves and the games",
    "excluded": "K-UI, updater packages, activation records, banks, every other module, game data and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "console": "not run on a console",
}
text = open(os.path.join(repo, D, "README.template.txt")).read()
for k, v in {"@BUILD@": BUILD, "@GUI@": GUI, "@CTRL@": CTRL, "@MAINBYTES@": format(len(main), ","), "@MAINCRC@": rm["crc32"].upper(),
             "@CTRLBYTES@": format(len(ctrl), ","), "@CTRLCRC@": rc["crc32"].upper(),
             "@STREAMBYTES@": format(len(stream), ","), "@STREAMID@": stream_id}.items():
    assert k in text, k
    text = text.replace(k, v)
assert "@" not in text
files = [("README.txt", text.encode("ascii")), ("INVENTORY.json", (json.dumps(inventory, indent=2) + "\n").encode("ascii")),
         ("KUI/apps/games/retail-native-cdda.kui", main), ("KUI/SURVEY/STREAM.TXT", stream),
         ("CONTROL/KUI/apps/games/retail-native-cdda.kui", ctrl)]
files.append(("SHA256SUMS.txt", "".join("%s  %s\n" % (sha(d), p) for p, d in files).encode("ascii")))
dt = (now.year, now.month, now.day, now.hour, now.minute, 0)
zpath = os.path.join(out, name)
with zipfile.ZipFile(zpath, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for p, d in files:
        info = zipfile.ZipInfo(p, dt); info.compress_type = zipfile.ZIP_DEFLATED; info.external_attr = 0o644 << 16
        z.writestr(info, d)
# Read the archive back: every file, its bytes, and the report file blank with this round's ID.
with zipfile.ZipFile(zpath) as z:
    assert z.namelist() == [p for p, _ in files] and all(z.read(p) == d for p, d in files)
check_path = os.path.join(out, "STREAM.TXT")
open(check_path, "wb").write(stream)
listed = subprocess.check_output([sys.executable, os.path.join(repo, "tools/toy_survey.py"), "read", check_path], text=True)
os.remove(check_path)
assert listed.startswith(check_path + ": ID %s, 0 of 100 slots used" % stream_id), listed
for p, d in files[:2] + files[-1:]:
    open(os.path.join(repo, D, "package-" + p), "wb").write(d)
zb = open(zpath, "rb").read()
print(name, len(zb), sha(zb)); print(json.dumps({"main": {"sha256": sha(main), **rm}, "control": {"sha256": sha(ctrl), **rc},
                                                 "stream": {"sha256": sha(stream), "id": stream_id, "bytes": len(stream)}}))
