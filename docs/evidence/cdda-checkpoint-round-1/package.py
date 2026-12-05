#!/usr/bin/env python3
"""Assemble the checkpoint archive: round 1's K-UI and CD music reader, their exact delivered bytes.
usage: package.py REPO OUTDIR"""
import hashlib, json, os, subprocess, sys, zipfile, datetime, zoneinfo
repo, out = sys.argv[1:3]
BUILD = "f178e0bc09d5"
SOURCE = "f178e0bc09d5c8974bdd30aa32d643dea3229bf3"
GUI_SHA = "df546ca83e47cd20326e4718b1dba61e0317676a245e2a03f4d6e8a75b669194"
READER_SHA = "1c64649e0c3b16c14fef4b1724795ac16e3ab5583453fb0857a121caf0451794"
DELIVERED = ("KUI-CD-Music-Round-1-05DEC2026-0948-CST-f178e0b.zip",
             "c1b9168d1ff1dfd0dbd2b208efb0a48d82306a1371716af2d4391127b2018fe1")
RECORD = "docs/cdda-checkpoint-round-1.md"
E, D = "docs/evidence/cdda-b2-round-1", "docs/evidence/cdda-checkpoint-round-1"
commit = subprocess.check_output(["git", "-C", repo, "rev-parse", "HEAD"], text=True).strip()
subprocess.check_call(["git", "-C", repo, "merge-base", "--is-ancestor", SOURCE, "HEAD"])
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-Checkpoint-Round-1-%s-%s.zip" % (stamp, BUILD[:7])
def sha(b): return hashlib.sha256(b).hexdigest()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(repo, "tools/runtime_package.py"), "verify", path], text=True))
    return {"build": r["build"], "payload_bytes": r["payload_bytes"], "crc32": r["crc32"]}
gui_path = os.path.join(repo, E, "kui-runtime-%s.kui" % BUILD)
reader_path = os.path.join(repo, E, "retail-native-cdda-%s.kui" % BUILD)
gui, reader = open(gui_path, "rb").read(), open(reader_path, "rb").read()
# The very bytes round 1 delivered and the owner ran on 5 December 2026.
assert sha(gui) == GUI_SHA and sha(reader) == READER_SHA
sums = open(os.path.join(repo, E, "package-SHA256SUMS.txt")).read()
for p, h in (("KUI/boot.kui", GUI_SHA), ("KUI/runtime.kui", GUI_SHA), ("KUI/apps/games/retail-native-cdda.kui", READER_SHA)):
    assert "%s  %s\n" % (h, p) in sums, p
assert ("\nBUILD " + BUILD).encode() in reader
rg, rr = runtime(gui_path), runtime(reader_path)
assert rg == {"build": BUILD, "payload_bytes": 3847796, "crc32": "addf6248"}, rg
assert rr == {"build": BUILD, "payload_bytes": 353400, "crc32": "abe8fa2e"}, rr
recipe_gui = ("at commit %s, from its clean checkout: bash tools/build_distribution_gui.sh --candidate, then python3 "
              "tools/runtime_package.py build build/kui-runtime.elf runtime.kui --build-id %s" % (SOURCE, BUILD))
switches = open(os.path.join(repo, "docs/evidence/cdda-edc-study-2026-12-05/switches.txt")).read().strip()
recipe_reader = ("at commit %s: make -f Makefile.vmu-native-toy-suite %s TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 BUILD_ID=%s "
                 "BUILD=build/<dir> build/<dir>/retail-toy-test-105.kui, packaged as retail-native-cdda.kui" % (SOURCE, switches, BUILD))
inventory = {
    "schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "checkpoint: CD music round 1, to go back to at any time (docs/cdda-checkpoint-round-1.md)",
    "source_commit": SOURCE, "packaged_at": commit, "record": RECORD,
    "first_delivered_as": {"package": DELIVERED[0], "sha256": DELIVERED[1]},
    "gui": {"build": BUILD, "replaced": "only if the Diagnostics first line names another build, and only after asking: a newer K-UI may carry other work"},
    "restore": [
        {"path": "KUI/apps/games/retail-native-cdda.kui", "bytes": len(reader), "sha256": sha(reader), "runtime": rr,
         "status": "round 1's CD music reader, its exact delivered bytes (docs/evidence/cdda-b2-round-1/); report still TEST 105; "
                   "manual copy only, no updater catalog entry", "recipe": recipe_reader},
        {"path": "KUI/boot.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
         "status": "K-UI %s, its exact delivered bytes; identical to KUI/runtime.kui" % BUILD, "recipe": recipe_gui},
        {"path": "KUI/runtime.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
         "status": "K-UI %s, its exact delivered bytes; identical to KUI/boot.kui" % BUILD, "recipe": recipe_gui}],
    "retained": "KUI/SURVEY/STREAM.TXT (the test report file: round 1's reader writes no report into a different one and runs "
                "the same), every other reader, adapter and helper, banks and selection records, settings, virtual VMU cards, saves and the games",
    "excluded": "the report file, CONTROL files, updater packages, activation records, banks, every other module, game data and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % BUILD,
    "console": "not run again: the same bytes as round 1's delivered files, which the owner ran on 5 December 2026",
}
text = open(os.path.join(repo, D, "README.template.txt")).read()
for k, v in {"@BUILD@": BUILD, "@READERBYTES@": format(len(reader), ","), "@READERCRC@": rr["crc32"].upper(),
             "@GUIBYTES@": format(len(gui), ","), "@GUICRC@": rg["crc32"].upper(), "@RECORD@": RECORD}.items():
    assert k in text, k
    text = text.replace(k, v)
assert "@" not in text
files = [("README.txt", text.encode("ascii")), ("INVENTORY.json", (json.dumps(inventory, indent=2) + "\n").encode("ascii")),
         ("KUI/apps/games/retail-native-cdda.kui", reader), ("KUI/boot.kui", gui), ("KUI/runtime.kui", gui)]
files.append(("SHA256SUMS.txt", "".join("%s  %s\n" % (sha(d), p) for p, d in files).encode("ascii")))
os.makedirs(out, exist_ok=True)
dt = (now.year, now.month, now.day, now.hour, now.minute, 0)
zpath = os.path.join(out, name)
with zipfile.ZipFile(zpath, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for p, d in files:
        info = zipfile.ZipInfo(p, dt); info.compress_type = zipfile.ZIP_DEFLATED; info.external_attr = 0o644 << 16
        z.writestr(info, d)
with zipfile.ZipFile(zpath) as z:
    assert [i.filename for i in z.infolist()] == [p for p, _ in files]
    for p, d in files: assert z.read(p) == d, p
for p, d in files[:2] + files[-1:]:
    open(os.path.join(repo, D, "package-" + p), "wb").write(d)
zb = open(zpath, "rb").read()
print(name, len(zb), sha(zb)); print(json.dumps({"reader": {"sha256": sha(reader), **rr}, "gui": {"sha256": sha(gui), **rg}}))
