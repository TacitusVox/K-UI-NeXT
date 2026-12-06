#!/usr/bin/env python3
"""Assemble the hook put-back CD music reader's manual-copy archive
(docs/cdda-hook-putback.md): the new reader and the leftover-clear reader in CONTROL/.
usage: package.py REPO OUTDIR BUILD"""
import hashlib, json, os, subprocess, sys, zipfile, datetime, zoneinfo
repo, out, BUILD = sys.argv[1:4]
GUI, CTRL = "f178e0bc09d5", "da41b0f76480"
CTRL_SHA = "b2bd8ea702c2b341f425748eb7b9abfc796ab90b5d6b88b87e35fc028d556e1f"
D = "docs/evidence/cdda-hook-putback"
commit = subprocess.check_output(["git", "-C", repo, "rev-parse", "HEAD"], text=True).strip()
src = subprocess.check_output(["git", "-C", repo, "rev-parse", BUILD], text=True).strip()
assert src.startswith(BUILD) and len(BUILD) == 12
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-Hook-Putback-%s-%s.zip" % (stamp, BUILD[:7])
def sha(b): return hashlib.sha256(b).hexdigest()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(repo, "tools/runtime_package.py"), "verify", path], text=True))
    return {"build": r["build"], "payload_bytes": r["payload_bytes"], "crc32": r["crc32"]}
main_path = os.path.join(repo, "build/hp-%s/retail-toy-test-105.kui" % BUILD)
ctrl_path = os.path.join(repo, "docs/evidence/cdda-leftover-clear/retail-native-cdda-%s.kui" % CTRL)
main, ctrl = open(main_path, "rb").read(), open(ctrl_path, "rb").read()
assert main == open(os.path.join(repo, "build/hp-%s/retail-maple-observe.kui" % BUILD), "rb").read()
assert main == open(os.path.join(repo, D, "retail-native-cdda-%s.kui" % BUILD), "rb").read()
assert ("\nBUILD " + BUILD).encode() in main and b"LOW AREA PUT BACK BEFORE HEAP HOOK" in main and b"LOW AREA CHANGED" not in main and main != ctrl
assert sha(ctrl) == CTRL_SHA and ("\nBUILD " + CTRL).encode() in ctrl
rm, rc = runtime(main_path), runtime(ctrl_path)
assert rm["build"] == BUILD and rc["build"] == CTRL and rc["crc32"] == "307800fa"
switches = open(os.path.join(repo, "docs/evidence/cdda-edc-study-2026-12-05/switches.txt")).read().strip()
recipe = ("at commit %s: make -f Makefile.vmu-native-toy-suite %s TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 "
          "TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 BUILD_ID=%s BUILD=build/hp-%s build/hp-%s/retail-toy-test-105.kui, "
          "packaged as retail-native-cdda.kui" % (src, switches, BUILD, BUILD, BUILD))
inventory = {
    "schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "the low reader put back at the heap hook (docs/cdda-hook-putback.md)",
    "source_commit": src, "packaged_at": commit,
    "gui": {"build": GUI, "replaced": False,
            "needs": "python3 tools/check_gui_lines.py --installed-has f7ebaa8e --installed-has 37157824: PASS (installed K-UI f178e0bc09d5)"},
    "changed": [{"path": "KUI/apps/games/retail-native-cdda.kui", "bytes": len(main), "sha256": sha(main), "runtime": rm,
                 "status": "replaced: the leftover-clear reader da41b0f76480 with TOY_HOOK_PUTBACK: the relay's last statement "
                           "copies 8C004000-8C007E8F with its CRC; the hooked slot (or the fixed-call trampoline's "
                           "second call) leads to a stage entry that writes the reader's heap hook back into the slot "
                           "and, within the reader's stack window, puts back every changed code, constant, padding and "
                           "guard word, and the variables only when an armed word changed; after a put-back it "
                           "publishes 8C004000-8C007E90, compares again, shows two lines for 60 frames, then enters "
                           "the reader's heap hook. Stage only: worker, auxiliary, both low residents and the maple "
                           "worker the same bytes as the same-label build without the switch; with the switch off the "
                           "source gives da41b0f76480's file byte for byte. Report still TEST 105; manual copy only, "
                           "no updater catalog entry", "recipe": recipe}],
    "control": [{"path": "CONTROL/KUI/apps/games/retail-native-cdda.kui", "bytes": len(ctrl), "sha256": sha(ctrl), "runtime": rc,
                 "status": "to go back: the leftover-clear reader, its exact delivered bytes (docs/cdda-leftover-memory-clear.md)"}],
    "retained": "KUI/boot.kui and KUI/runtime.kui (K-UI f178e0bc09d5), KUI/SURVEY/STREAM.TXT, every other reader, adapter "
                "and helper, banks and selection records, settings, virtual VMU cards, saves and the games",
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
zb = open(zpath, "rb").read()
print(name, len(zb), sha(zb)); print(json.dumps({"main": {"sha256": sha(main), **rm}, "control": {"sha256": sha(ctrl), **rc}}))
