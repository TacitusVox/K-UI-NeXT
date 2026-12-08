#!/usr/bin/env python3
"""Assemble round H1's manual-copy archive (docs/cdda-d1-spec-s-h1.md 3.8, docs/cdda-h2-spec.md 1):
the new CD music reader, and fix 5b's reader 5aeb3aa09710 in CONTROL/.
usage: package.py REPO OUTDIR BUILDDIR BUILD (BUILDDIR: build/new of build.sh's clean worktree)"""
import hashlib, json, os, subprocess, sys, zipfile, datetime, zoneinfo
repo, out, built, BUILD = sys.argv[1:5]
GUI, CTRL = "945f4e0a836c", "5aeb3aa09710"
CTRL_SHA = "4e491310b3450125859cb35e279fededa83e4a5d079f81919868ed3e04a3d1fd"
D = "docs/evidence/cdda-h1"
commit = subprocess.check_output(["git", "-C", repo, "rev-parse", "HEAD"], text=True).strip()
src = subprocess.check_output(["git", "-C", repo, "rev-parse", BUILD], text=True).strip()
assert src.startswith(BUILD) and len(BUILD) == 12
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-Heap-Routine-%s-%s.zip" % (stamp, BUILD)
def sha(b): return hashlib.sha256(b).hexdigest()
def read(path): return open(path, "rb").read()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(repo, "tools/runtime_package.py"), "verify", path], text=True))
    return {"build": r["build"], "payload_bytes": r["payload_bytes"], "crc32": r["crc32"]}
main_path = os.path.join(built, "retail-toy-test-105.kui")
ctrl_path = os.path.join(repo, "docs/evidence/cdda-speed-devils-5b/retail-native-cdda-%s.kui" % CTRL)
main, ctrl = read(main_path), read(ctrl_path)
assert main == read(os.path.join(built, "retail-maple-observe.kui"))
assert main == read(os.path.join(repo, D, "retail-native-cdda-%s.kui" % BUILD))
for module, build in ((main, BUILD), (ctrl, CTRL)):
    assert ("\nBUILD " + build).encode() in module
    assert b"PAL 60 HZ ON TV: " in module and b"LOW AREA PUT BACK BEFORE HEAP HOOK" in module
assert b"DRIVER RESTARTS" not in main and b"DRIVER RESTARTS" in ctrl
assert b"MEMORY FIT: NOT APPLIED - " in main and b"MEMORY FIT: NOT APPLIED - " in ctrl
assert b"HEAP RESTARTS" in main and b"HEAP RESTARTS" in ctrl
assert main != ctrl and sha(ctrl) == CTRL_SHA
rm, rc = runtime(main_path), runtime(ctrl_path)
assert rm["build"] == BUILD and rc["build"] == CTRL
switches = open(os.path.join(repo, "docs/evidence/cdda-edc-study-2026-12-05/switches.txt")).read().strip()
recipe = ("at commit %s: make -f Makefile.vmu-native-toy-suite %s TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 "
          "TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 TOY_HEAP_ROUTINE=1 BUILD_ID=%s BUILD=build/new "
          "build/new/retail-toy-test-105.kui, packaged as retail-native-cdda.kui" % (src, switches, BUILD))
inventory = {
    "schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "Round H1: the heap restart through a routine, Heisei Mahjong J and Spec Ops US (docs/cdda-d1-spec-s-h1.md 3, docs/cdda-h2-spec.md 1, docs/cdda-h1-delivery.md)",
    "source_commit": src, "packaged_at": commit,
    "gui": {"build": GUI, "replaced": False,
            "needs": "python3 tools/check_gui_lines.py --installed-has 618a538c: PASS (the installed K-UI 945f4e0a836c "
                     "contains 618a538c14e8, layout rule D1, after rule D2)"},
    "changed": [{"path": "KUI/apps/games/retail-native-cdda.kui", "bytes": len(main), "sha256": sha(main), "runtime": rm,
                 "status": "replaced: fix 5b's reader 5aeb3aa09710 with round H1: the DRIVER RESTARTS report row is "
                           "removed (its count stays), and UT's heap restart handler now also serves Heisei Mahjong J "
                           "(T2202M) and Spec Ops US (T41704N), which start their pool again through a routine. The stage "
                           "identifies each program by size and SHA-256, proves the routine, its two callers and the pool "
                           "(refusal 0x5A) and points the routine's word for the initializer at the handler. Every other "
                           "program: nothing written. Everything fix S and fix 5b did stays. Report still TEST 105; manual "
                           "copy only, no updater catalog entry", "recipe": recipe}],
    "control": [{"path": "CONTROL/KUI/apps/games/retail-native-cdda.kui", "bytes": len(ctrl), "sha256": sha(ctrl), "runtime": rc,
                 "status": "to go back: fix 5b's reader, its exact delivered bytes "
                           "(docs/cdda-speed-devils-5b-delivery.md); the same file name as the new reader"}],
    "retained": "KUI/boot.kui and KUI/runtime.kui (K-UI 945f4e0a836c), KUI/SURVEY/STREAM.TXT, every other reader, "
                "adapter and helper, banks and selection records, settings, virtual VMU cards, saves and the games",
    "excluded": "K-UI, updater packages, activation records, banks, every other module, game data and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "console": "not run on a console",
}
text = open(os.path.join(repo, D, "README.template.txt")).read()
for k, v in {"@BUILD@": BUILD, "@GUI@": GUI, "@CTRL@": CTRL,
             "@MAINBYTES@": format(len(main), ","), "@MAINCRC@": rm["crc32"].upper(),
             "@CTRLBYTES@": format(len(ctrl), ","), "@CTRLCRC@": rc["crc32"].upper()}.items():
    assert k in text, k
    text = text.replace(k, v)
assert "@" not in text and all(len(line) <= 72 for line in text.splitlines())
files = [("README.txt", text.encode("ascii")), ("INVENTORY.json", (json.dumps(inventory, indent=2) + "\n").encode("ascii")),
         ("KUI/apps/games/retail-native-cdda.kui", main), ("CONTROL/KUI/apps/games/retail-native-cdda.kui", ctrl)]
files.append(("SHA256SUMS.txt", "".join("%s  %s\n" % (sha(d), p) for p, d in files).encode("ascii")))
dt = (now.year, now.month, now.day, now.hour, now.minute, 0)
os.makedirs(out, exist_ok=True)
zpath = os.path.join(out, name)
with zipfile.ZipFile(zpath, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for p, d in files:
        info = zipfile.ZipInfo(p, dt); info.compress_type = zipfile.ZIP_DEFLATED; info.external_attr = 0o644 << 16
        z.writestr(info, d)
with zipfile.ZipFile(zpath) as z:
    assert z.namelist() == [p for p, _ in files] and all(z.read(p) == d for p, d in files)
for p, d in files[:2] + files[-1:]:
    open(os.path.join(repo, D, "package-" + p), "wb").write(d)
zb = read(zpath)
print(name, len(zb), sha(zb)); print(json.dumps({"main": {"sha256": sha(main), **rm}, "control": {"sha256": sha(ctrl), **rc}}))
