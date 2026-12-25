#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble Deep Fighter diag A (docs/cdda-deep-fighter-diag-a-delivery.md) as one module-only manual-copy archive:
the diagnostic standalone New reader a23c0014c59d at KUI/apps/games/retail-native-standalone.kui, and fix A
2397bf1951ca (the standalone the owner ran on 19 December) under RESTORE/. No K-UI: it runs on the installed 8132389774cc.
usage: package.py OUTDIR   (from the repository root)"""
import hashlib, json, os, subprocess, sys, zipfile, datetime, zoneinfo
out = sys.argv[1]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
GUI = "8132389774cc"
NEW = ("retail-native-standalone-a23c0014c59d.kui", "a23c0014c59d",
       "765c265dfa396925e1e4eaf4954d0fa69a6b15ca567b33580604c4e3050b5da0", "f6e10287")
OLD = (os.path.join(E, "retail-native-standalone-2397bf1951ca.kui"), "2397bf1951ca",
       "194f92e692fec899bd108212910ffb62c97eea40921e9c9e028527cf3d8be54b", "26862e0f")
commit = subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip()
src = subprocess.check_output(["git", "-C", REPO, "rev-parse", "a23c0014"], text=True).strip()
assert src.startswith(NEW[1])
assert subprocess.check_output(["git", "-C", REPO, "diff", "--name-only", src, "HEAD", "--", ".", ":!docs"], text=True) == ""
# The installed K-UI must be the one this module was admitted by (H10).
assert json.load(open(os.path.join(REPO, "docs/gui-lines.json")))["installed"]["build"] == GUI
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
name = "KUI-Deep-Fighter-Diag-A-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, NEW[1])
os.makedirs(out, exist_ok=True)
def sha(d): return hashlib.sha256(d).hexdigest()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
newp = os.path.join(E, NEW[0]); new = open(newp, "rb").read(); rn = runtime(newp)
assert sha(new) == NEW[2] and rn["build"] == NEW[1] and rn["crc32"] == NEW[3]
old = open(OLD[0], "rb").read(); ro = runtime(OLD[0])
assert sha(old) == OLD[2] and ro["build"] == OLD[1] and ro["crc32"] == OLD[3]
inventory = {
    "schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "Deep Fighter diag A: the standalone New reader's GD STOP page names the step that ended a failed "
             "image read, plus the card stream totals (docs/cdda-deep-fighter-diag-a-spec.md)",
    "source_commit": src, "packaged_at": commit,
    "gui": {"build": GUI, "replaced": False,
            "status": "retained: K-UI %s (installed); check_gui_lines --installed-has %s passes" % (GUI, GUI)},
    "changed": [
        {"path": "KUI/apps/games/retail-native-standalone.kui", "bytes": len(new), "sha256": NEW[2], "runtime": rn,
         "status": "replaced: diagnostic standalone New reader %s = fix A %s plus diag A (KUI_NATIVE_STOP_STEP with "
                   "KUI_NATIVE_STREAM_REPORT); replaces whatever the card holds" % (NEW[1], OLD[1]),
         "recipe": "tools/build_standalone_stop_step.py at a23c0014 (replay of bcbd183b plus Main's VGA lines, "
                   "fix A, diag A; STANDALONE_DISC_HEADER=1 STANDALONE_STOP_STEP=1)"}],
    "retained_exact_copies": [
        {"path": "RESTORE/KUI/apps/games/retail-native-standalone.kui", "bytes": len(old), "sha256": OLD[2],
         "runtime": ro, "status": "not for copying now: fix A %s, the standalone of the owner's 19 December runs, "
                                  "to put back after the test if wanted" % OLD[1]}],
    "control": [], "retained": {"everything else": "K-UI, every other reader, banks, settings, report files, cards, "
                                                   "saves and games"},
    "excluded": "K-UI, report files, KUPs, activation records, banks, settings, game and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "console": "not run on a console; host checks only",
    "controls": "one: Speed Devils (US) T17702N 5CC79176, played on the standalone on 7 December; it covers the "
                "read-start clear, the removed counters and the moved resident layout",
}
text = open(os.path.join(E, "README.template.txt")).read()
for k, v in {"@GUI@": GUI, "@NEW@": NEW[1], "@NEWCRC@": NEW[3].upper(), "@NEWBYTES@": format(len(new), ","),
             "@OLD@": OLD[1], "@OLDBYTES@": format(len(old), ",")}.items():
    assert k in text, k
    text = text.replace(k, v)
assert "@" not in text and all(len(l) <= 72 for l in text.splitlines())
for w in ("Claude", "Opus", "Sonnet", "Haiku", "Fable"):
    assert w not in text
inv = json.dumps(inventory, indent=2) + "\n"
for w in ("Claude", "Opus", "Sonnet", "Haiku", "Fable"):
    assert w not in inv
files = [("README.txt", text.encode("ascii")), ("INVENTORY.json", inv.encode("ascii")),
         ("KUI/apps/games/retail-native-standalone.kui", new),
         ("RESTORE/KUI/apps/games/retail-native-standalone.kui", old)]
files.append(("SHA256SUMS.txt", "".join("%s  %s\n" % (sha(d), p) for p, d in files).encode("ascii")))
dt = (now.year, now.month, now.day, now.hour, now.minute, 0)
zp = os.path.join(out, name)
with zipfile.ZipFile(zp, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for p, d in files:
        i = zipfile.ZipInfo(p, dt); i.compress_type = zipfile.ZIP_DEFLATED; i.external_attr = 0o644 << 16
        z.writestr(i, d)
with zipfile.ZipFile(zp) as z:
    assert z.namelist() == [p for p, _ in files] and all(z.read(p) == d for p, d in files)
for p, d in [files[0], files[1], files[-1]]:
    open(os.path.join(E, "package-" + p), "wb").write(d)
z = open(zp, "rb").read()
print(name, len(z), sha(z))
