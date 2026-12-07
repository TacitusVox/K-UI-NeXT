#!/usr/bin/env python3
"""Assemble the UT stack fix's manual-copy archive (docs/cdda-unreal-stack.md):
the new CD music reader, and the TV 60 Hz catalog reader in CONTROL/.
usage: package.py REPO OUTDIR BUILDDIR (BUILDDIR: build/top of build.sh's clean worktree)"""
import hashlib, json, os, subprocess, sys, zipfile, datetime, zoneinfo
repo, out, built = sys.argv[1:4]
BUILD, GUI, CTRL = "0cdf4e4cd875", "f6210a1bc96f", "b3fd7835b486"
CTRL_SHA = "35b1e0a319dd69f6ac52a34968b2dc6909d24caffefd1ff85b089f2114e268a1"
D = "docs/evidence/cdda-unreal-stack"
commit = subprocess.check_output(["git", "-C", repo, "rev-parse", "HEAD"], text=True).strip()
src = subprocess.check_output(["git", "-C", repo, "rev-parse", BUILD], text=True).strip()
assert src.startswith(BUILD) and len(BUILD) == 12
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-Unreal-Stack-%s-%s.zip" % (stamp, BUILD[:7])
def sha(b): return hashlib.sha256(b).hexdigest()
def read(path): return open(path, "rb").read()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(repo, "tools/runtime_package.py"), "verify", path], text=True))
    return {"build": r["build"], "payload_bytes": r["payload_bytes"], "crc32": r["crc32"]}
main_path = os.path.join(built, "retail-toy-test-105.kui")
ctrl_path = os.path.join(repo, "docs/evidence/pal-60hz-tv/retail-native-cdda-%s.kui" % CTRL)
main, ctrl = read(main_path), read(ctrl_path)
assert main == read(os.path.join(built, "retail-maple-observe.kui"))
assert main == read(os.path.join(repo, D, "retail-native-cdda-%s.kui" % BUILD))
for module, build in ((main, BUILD), (ctrl, CTRL)):
    assert ("\nBUILD " + build).encode() in module
    assert b"PAL 60 HZ ON TV: " in module and b"LOW AREA PUT BACK BEFORE HEAP HOOK" in module
assert main != ctrl and sha(ctrl) == CTRL_SHA
rm, rc = runtime(main_path), runtime(ctrl_path)
assert rm["build"] == BUILD and rc["build"] == CTRL and rc["crc32"].lower() == "6f3c8087"
switches = open(os.path.join(repo, "docs/evidence/cdda-edc-study-2026-12-05/switches.txt")).read().strip()
recipe = ("at commit %s: make -f Makefile.vmu-native-toy-suite %s TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 "
          "TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 TOY_TOP_STACK=1 BUILD_ID=%s BUILD=build/top "
          "build/top/retail-toy-test-105.kui, packaged as retail-native-cdda.kui" % (src, switches, BUILD))
inventory = {
    "schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "Unreal Tournament: the game's stack at the top of RAM (docs/cdda-unreal-stack.md)",
    "source_commit": src, "packaged_at": commit,
    "gui": {"build": GUI, "replaced": False,
            "needs": "python3 tools/check_gui_lines.py --installed-has 431ea8de: PASS (installed K-UI f6210a1bc96f "
                     "contains 431ea8de01e0)"},
    "changed": [{"path": "KUI/apps/games/retail-native-cdda.kui", "bytes": len(main), "sha256": sha(main), "runtime": rm,
                 "status": "replaced: the TV 60 Hz catalog reader b3fd7835b486 with TOY_TOP_STACK: the SCI low "
                           "reader's heap hook and the stage's two installer checks also admit a first heap call "
                           "whose stack is in physical 0CFF0100-0D000000 (the installers only when the recorded "
                           "pool ends at or below 0CFF0000; PAL UT's calls on 0CFFFE6C, its pool ends 0CFDD000), "
                           "and the put-back uses the window that holds the caller's stack. Outside both windows "
                           "the hook still stops with fault 11. With the switch off the source gives "
                           "b3fd7835b486's file byte for byte. Report still TEST 105; manual copy only, no "
                           "updater catalog entry", "recipe": recipe}],
    "control": [{"path": "CONTROL/KUI/apps/games/retail-native-cdda.kui", "bytes": len(ctrl), "sha256": sha(ctrl), "runtime": rc,
                 "status": "to go back: the TV 60 Hz catalog reader, its exact delivered bytes "
                           "(docs/pal-60hz-tv-catalog.md); the same file name as the new reader"}],
    "retained": "KUI/boot.kui and KUI/runtime.kui (K-UI f6210a1bc96f), KUI/SURVEY/STREAM.TXT, every other reader, "
                "adapter and helper, banks and selection records, settings, virtual VMU cards, saves and the games",
    "excluded": "K-UI, updater packages, activation records, banks, every other module, game data and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "console": "not run on a console",
}
text = open(os.path.join(repo, D, "README.template.txt")).read()
for k, v in {"@BUILDUPPER@": BUILD.upper(), "@CTRLUPPER@": CTRL.upper(), "@BUILD@": BUILD, "@GUI@": GUI, "@CTRL@": CTRL,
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
