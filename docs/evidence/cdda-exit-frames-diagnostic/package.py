#!/usr/bin/env python3
"""Assemble the third exit diagnostic's manual-copy archive: one CD music reader file, round 1's reader in CONTROL/.
usage: package.py REPO OUTDIR"""
import hashlib, json, os, subprocess, sys, zipfile, datetime, zoneinfo
repo, out = sys.argv[1:3]
GUI, CTRL = "f178e0bc09d5", "f178e0bc09d5"
CTRL_SHA = "1c64649e0c3b16c14fef4b1724795ac16e3ab5583453fb0857a121caf0451794"
D = "docs/evidence/cdda-exit-frames-diagnostic"
commit = subprocess.check_output(["git", "-C", repo, "rev-parse", "HEAD"], text=True).strip()
src = subprocess.check_output(["git", "-C", repo, "log", "-1", "--format=%H", "--", "src/loader/vmu_native_passive.c"], text=True).strip()
BUILD = src[:12]
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-Exit-Diagnostic-3-%s-%s.zip" % (stamp, BUILD[:7])
def sha(b): return hashlib.sha256(b).hexdigest()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(repo, "tools/runtime_package.py"), "verify", path], text=True))
    return {"build": r["build"], "payload_bytes": r["payload_bytes"], "crc32": r["crc32"]}
main_path = os.path.join(repo, "build/dx-%s/retail-toy-test-105.kui" % BUILD)
ctrl_path = os.path.join(repo, "docs/evidence/cdda-b2-round-1/retail-native-cdda-%s.kui" % CTRL)
main, ctrl = open(main_path, "rb").read(), open(ctrl_path, "rb").read()
# The packaged file is the one the recipe's VGA check passed, and the committed evidence copy.
assert main == open(os.path.join(repo, "build/dx-%s/retail-maple-observe.kui" % BUILD), "rb").read()
assert main == open(os.path.join(repo, D, "retail-native-cdda-%s.kui" % BUILD), "rb").read()
assert ("\nBUILD " + BUILD).encode() in main and main != ctrl
assert sha(ctrl) == CTRL_SHA and ("\nBUILD " + CTRL).encode() in ctrl
rm, rc = runtime(main_path), runtime(ctrl_path)
assert rm["build"] == BUILD and rc["build"] == CTRL and rc["crc32"] == "abe8fa2e"
switches = open(os.path.join(repo, "docs/evidence/cdda-edc-study-2026-12-05/switches.txt")).read().strip()
recipe = ("at commit %s: make -f Makefile.vmu-native-toy-suite %s TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 "
          "BUILD_ID=%s BUILD=build/dx-%s build/dx-%s/retail-toy-test-105.kui, packaged as retail-native-cdda.kui" % (src, switches, BUILD, BUILD, BUILD))
inventory = {
    "schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "third exit diagnostic for Kanon (docs/cdda-kanon-monaco-diagnosis.md)",
    "source_commit": src, "packaged_at": commit,
    "gui": {"build": GUI, "replaced": False,
            "needs": "python3 tools/check_gui_lines.py --installed-has f7ebaa8e and 37157824: PASS (installed K-UI f178e0bc09d5)"},
    "changed": [{"path": "KUI/apps/games/retail-native-cdda.kui", "bytes": len(main), "sha256": sha(main), "runtime": rm,
                 "status": "replaced: round 1's CD music reader with TOY_EXIT_STACK (second diagnostic ff94e8353a22 plus one page change): "
                           "for a caught exit (0x100) on the low resident's hook stack, page 1 shows 128 bytes from the game's r12+0x410 "
                           "(Kanon's error and layout frames) and page 2 128 bytes from the text line named at r12+0x42C, starting at its "
                           "heap block header; FROM is the address shown. Worker page only; auxiliary, both low readers (apart from the "
                           "build ID) as before; with the switch off the source gives round 1's file byte for byte. Report still TEST 105; "
                           "manual copy only, no updater catalog entry", "recipe": recipe}],
    "control": [{"path": "CONTROL/KUI/apps/games/retail-native-cdda.kui", "bytes": len(ctrl), "sha256": sha(ctrl), "runtime": rc,
                 "status": "to go back: round 1's delivered reader, its exact bytes (docs/evidence/cdda-b2-round-1/)"}],
    "retained": "KUI/boot.kui and KUI/runtime.kui (K-UI f178e0bc09d5), KUI/SURVEY/STREAM.TXT, every other reader, adapter and helper, "
                "banks and selection records, settings, virtual VMU cards, saves and the games",
    "excluded": "K-UI, updater packages, activation records, banks, every other module, game data and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "console": "not run on a console",
}
text = open(os.path.join(repo, D, "README.template.txt")).read()
for k, v in {"@BUILD@": BUILD, "@GUI@": GUI, "@CTRL@": CTRL, "@MAINBYTES@": format(len(main), ","), "@MAINCRC@": rm["crc32"].upper(),
             "@CTRLBYTES@": format(len(ctrl), ","), "@CTRLCRC@": rc["crc32"].upper()}.items():
    assert k in text, k
    text = text.replace(k, v)
assert "@" not in text
files = [("README.txt", text.encode("ascii")), ("INVENTORY.json", (json.dumps(inventory, indent=2) + "\n").encode("ascii")),
         ("KUI/apps/games/retail-native-cdda.kui", main), ("CONTROL/KUI/apps/games/retail-native-cdda.kui", ctrl)]
files.append(("SHA256SUMS.txt", "".join("%s  %s\n" % (sha(d), p) for p, d in files).encode("ascii")))
os.makedirs(out, exist_ok=True)
dt = (now.year, now.month, now.day, now.hour, now.minute, 0)
zpath = os.path.join(out, name)
with zipfile.ZipFile(zpath, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for p, d in files:
        info = zipfile.ZipInfo(p, dt); info.compress_type = zipfile.ZIP_DEFLATED; info.external_attr = 0o644 << 16
        z.writestr(info, d)
for p, d in files[:2] + files[-1:]:
    open(os.path.join(repo, D, "package-" + p), "wb").write(d)
zb = open(zpath, "rb").read()
print(name, len(zb), sha(zb)); print(json.dumps({"main": {"sha256": sha(main), **rm}, "control": {"sha256": sha(ctrl), **rc}}))
