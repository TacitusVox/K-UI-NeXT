#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the console round of docs/cdda-run-spec.md (13) as one module-only manual-copy archive:
1-RUNS/ holds the standard CD music reader on SCI3 with runs (KUI_CDDA_RUN=1, 5feb45896865) and a blank report
file; 2-CONTROL/ holds the delivered standard CD music reader 78b9fec622e6. No K-UI: it runs on the installed
8132389774cc.
usage: package.py OUTDIR STREAM_ID   (from the repository root)"""
import hashlib, json, os, subprocess, sys, zipfile, datetime, zoneinfo
out, stream_id = sys.argv[1:3]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
GUI = "8132389774cc"
NEW = (os.path.join(E, "retail-native-cdda-5feb45896865.kui"), "5feb45896865",
       "632029122ef80039a8f1cf0cccbb4c1df4bfa3a4c24ced5845995705a003fa31", "4969ca4f")
OLD = (os.path.join(REPO, "docs/evidence/cdda-r3-merge/retail-native-cdda-78b9fec622e6.kui"), "78b9fec622e6",
       "3d55f24fea397bf61829ac41559373767ed1a0f2e7c14fe276e6440cfcf84ec4", "cba66e0a")
commit = subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip()
src = subprocess.check_output(["git", "-C", REPO, "rev-parse", "5feb45896865"], text=True).strip()
assert src.startswith(NEW[1])
assert json.load(open(os.path.join(REPO, "docs/gui-lines.json")))["installed"]["build"] == GUI
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
name = "KUI-CD-Music-SCI3-Runs-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, NEW[1])
os.makedirs(out, exist_ok=True)
def sha(d): return hashlib.sha256(d).hexdigest()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
new = open(NEW[0], "rb").read(); rn = runtime(NEW[0])
assert sha(new) == NEW[2] and rn["build"] == NEW[1] and rn["crc32"] == NEW[3]
old = open(OLD[0], "rb").read(); ro = runtime(OLD[0])
assert sha(old) == OLD[2] and ro["build"] == OLD[1] and ro["crc32"] == OLD[3]
stream_path = os.path.join(out, "STREAM.TXT")
subprocess.check_call([sys.executable, os.path.join(REPO, "tools/toy_survey.py"), "blank", stream_path, "--slots", "100", "--id", stream_id])
stream = open(stream_path, "rb").read()
inventory = {
    "schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music runs: C1 (the standard CD music reader on SCI3) with runs and the call rule, "
             "KUI_CDDA_RUN=1 (docs/cdda-run-spec.md 13; docs/cdda-run-build.md). Run only after C1 has passed",
    "source_commit": src, "packaged_at": commit,
    "gui": {"build": GUI, "replaced": False,
            "status": "retained: K-UI %s (installed); it admits both readers with the same answers (spec 7.5); "
                      "check_gui_lines --installed-has 3b9385f0698b passes" % GUI},
    "changed": [
        {"path": "1-RUNS/KUI/apps/games/retail-native-cdda.kui", "card_path": "KUI/apps/games/retail-native-cdda.kui",
         "bytes": len(new), "sha256": NEW[2], "runtime": rn,
         "status": "replaced for R1-R3: the standard CD music reader with runs %s "
                   "(Makefile.vmu-native-toy-suite-sci3-test, KUI_SCI3=1 KUI_CDDA_RUN=1, C1's other arguments, "
                   "at commit %s)" % (NEW[1], src)},
        {"path": "1-RUNS/KUI/SURVEY/STREAM.TXT", "card_path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream),
         "sha256": sha(stream), "status": "replaced: a new blank report file of this round, 100 slots, ID %s; "
                                         "a report file, not software" % stream_id.upper()}],
    "retained_exact_copies": [
        {"path": "2-CONTROL/KUI/apps/games/retail-native-cdda.kui", "card_path": "KUI/apps/games/retail-native-cdda.kui",
         "bytes": len(old), "sha256": OLD[2], "runtime": ro,
         "status": "the delivered standard CD music reader %s; copied back for C1-C3, and it stays as the "
                   "accepted reader after the round" % OLD[1]}],
    "control": ["C1-C3, the same three games on %s: the reader played today, the baseline for freezes and loads "
                "(one video each), and the reader put back at the end" % OLD[1],
                "C1's own round (0c3dccf39d6a, the run switch off) on the same games and card: its report file is "
                "the second comparison; no new launches"],
    "retained": {"everything else": "K-UI, every other reader, banks, settings, cards, saves and games"},
    "excluded": "K-UI, KUPs, activation records, banks, settings, game and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "console": "not run on a console; host checks only",
    "runs": "Only after C1 has passed. Background loading New (X), CD music On, RAM patches Off, Virtual VMU Off, "
            "one launch each: R1 MagForce Racing (US, T40208N, FF1143D5), R2 Jet Coaster Dream (J, T40902M, 8075A988), "
            "R3 Toy Commander (US, executable CDC493B3) with runs; then C1-C3 the same on the control. Bring back "
            "launch-timing.txt first, then STREAM.TXT, one video per launch",
}
text = open(os.path.join(E, "README.template.txt")).read()
for k, v in {"@GUI@": GUI, "@NEW@": NEW[1], "@NEWCRC@": NEW[3].upper(), "@NEWBYTES@": format(len(new), ","),
             "@OLD@": OLD[1], "@OLDCRC@": OLD[3].upper(), "@OLDBYTES@": format(len(old), ",")}.items():
    assert k in text, k
    text = text.replace(k, v)
bad = [l for l in text.splitlines() if len(l) > 72]
assert "@" not in text and not bad, bad
inv = json.dumps(inventory, indent=2) + "\n"
for w in ("Claude", "Opus", "Sonnet", "Haiku", "Fable"):
    assert w not in text and w not in inv
files = [("README.txt", text.encode("ascii")), ("INVENTORY.json", inv.encode("ascii")),
         ("1-RUNS/KUI/apps/games/retail-native-cdda.kui", new), ("1-RUNS/KUI/SURVEY/STREAM.TXT", stream),
         ("2-CONTROL/KUI/apps/games/retail-native-cdda.kui", old)]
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
