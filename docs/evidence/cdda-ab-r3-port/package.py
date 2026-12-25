#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the port of ChatGPT's CD music A+B revision 3 (codex/cdda-ab-r3, AB-gui 07f863a119b8) as a manual-copy
archive (docs/cdda-ab-r3-port.md): the new K-UI 85eb1c0e71b1 (KUI/boot.kui and KUI/runtime.kui, identical; kept here
as kui-boot- and kui-runtime-85eb1c0e71b1.kui, built by ../cdda-group-e-round-1/kui_build.sh), the three trial
readers at their private paths (each rebuilt from its own R3 source commit with its R3 recipe and label, byte for
byte ChatGPT's recorded file), and a blank report file. The standard CD music reader d485bb93f67b (accepted 18
December) and the CART reader stay on the card. No CONTROL K-UI: the owner keeps a backup of the card's K-UI.
usage: package.py OUTDIR STREAM_ID   (from the repository root)"""
import hashlib, json, os, struct, subprocess, sys, zipfile, datetime, zoneinfo
out, stream_id = sys.argv[1:3]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
EV = os.path.join(REPO, "docs/evidence")
GUI, GUI_SHA, GUI_CRC = "85eb1c0e71b1", "96ed41ea0cd3f0d2d5b12e609884103ef2d5fbc3b056e3f0303aaf0da93e379c", "7a026ecc"
OLD_GUI = "fc488c22a2ff"
GEN, GEN_SHA = "d485bb93f67b", "a721a646df472e3daa0389ee377ec371e608a8f11cc00f635e667b8d252551a2"
CART = "be05b52800ec"
# (path on the card, build, SHA-256, payload CRC32, payload bytes, published word, R3 source ref, extra switches)
TRIALS = [
    ("KUI/apps/games/retail-native-cdda-a3.kui", "1523735084fd",
     "f4ea267273f5e7820dcbc896e1c8ddcbcbdee207241e748eacee5e6cd7490f7d", "faf01299", 378884, 0xffb803ff,
     "cdda-r3/A-reader 1523735084fd", "TOY_VIVA_START=1 TOY_DIRECT_TAIL=1"),
    ("KUI/apps/games/retail-native-cdda-b3.kui", "65376f42d237",
     "e394ef4f4071fe3cecf136e1f4c6299153c05553d7ec18cfdce0f5b0cbd284bb", "7de5171c", 379904, 0xffa407ff,
     "cdda-r3/B-reader 65376f42d237", "TOY_EXIT_J=1"),
    ("KUI/apps/games/retail-native-cdda-exp3.kui", "1ad3ccc4bb61",
     "4d968122785d7e9dcb1dbb3bc36e2e8c4fb03e208448e55360f0b9471ec53c36", "87521bd2", 378720, 0xffa803ff,
     "cdda-r3/A-compact 1ad3ccc4bb61", "TOY_DIRECT_TAIL=1 TOY_CART_LEASE=1 TOY_EXP_LEASE=1"),
]
SRC = {"port": "7c7b3055", "gate": "45d8fcdb", "pin": "85eb1c0e"}
commit = subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip()
source = subprocess.check_output(["git", "-C", REPO, "rev-parse", GUI], text=True).strip()
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-AB-R3-port-%s-%s.zip" % (stamp, GUI)
os.makedirs(out, exist_ok=True)
def sha(data): return hashlib.sha256(data).hexdigest()
def read(path): return open(path, "rb").read()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
def words(module, tag):
    at = module.index(tag)
    assert module.find(tag, at + 1) < 0, tag
    return struct.unpack_from("<8I", module, at)
boot_path = os.path.join(E, "kui-boot-%s.kui" % GUI)
gui_path = os.path.join(E, "kui-runtime-%s.kui" % GUI)
gen_path = os.path.join(EV, "cdda-group-e-round-1b-port/retail-native-cdda-%s.kui" % GEN)
stream_path = os.path.join(out, "STREAM.TXT")
subprocess.check_call([sys.executable, os.path.join(REPO, "tools/toy_survey.py"), "blank", stream_path, "--slots", "100", "--id", stream_id])
boot, gui, gen, stream = read(boot_path), read(gui_path), read(gen_path), read(stream_path)
# The new K-UI: both files identical, the recorded SHA-256, build 85eb1c0e71b1 (the source commit's first 12 digits).
assert boot == gui and sha(gui) == GUI_SHA and source.startswith(GUI)
rg = runtime(gui_path)
assert rg["build"] == GUI and rg["crc32"] == GUI_CRC
assert b"Running K-UI 3.0 RC1 SD runtime build " + GUI.encode() in gui and b"CD music A+B R3" in gui and b"layout rule D9 1" in gui
# Each trial path, build, size and CRC is the one K-UI's selector (src/apps/games_cdda_trials.inc) requires.
selector = read(os.path.join(REPO, "src/apps/games_cdda_trials.inc")).decode()
trials = []
for path, build, want, crc, payload, word, ref, extra in TRIALS:
    leaf = path.split("/")[-1]
    data = read(os.path.join(E, leaf.replace(".kui", "-%s.kui" % build)))
    assert sha(data) == want and words(data, b"KUIXRL01")[3] == word, leaf
    r = runtime(os.path.join(E, leaf.replace(".kui", "-%s.kui" % build)))
    assert r["build"] == build and r["crc32"] == crc and r["payload_bytes"] == payload
    assert '"0:/%s","%s",%uu,0x%su' % (path, build, payload, crc) in selector, leaf
    trials.append((path, data, r, ref, extra))
assert sha(gen) == GEN_SHA
gui_recipe = ("build ID %s = the source commit %s (R3's AB-gui work ported as is %s, the MH2 port-split row gated to "
              "the direct-tail readers %s, the reader-inputs record %s), built in a clean worktree by "
              "docs/evidence/cdda-group-e-round-1/kui_build.sh: tools/build_distribution_gui.sh --candidate's make "
              "line with BUILD_ID and KUI_CLEAN_HEAD set to it (R3's GUI switches on by Makefile.dc's defaults), "
              "tools/runtime_package.py build; boot.kui a copy of runtime.kui" % (GUI, source, SRC["port"], SRC["gate"], SRC["pin"]))
def trial_recipe(build, ref, extra):
    return ("build label %s, rebuilt from R3's own source commit (%s) in a clean worktree with "
            "docs/evidence/cdda-stream-ports-round-1/build.sh, R3's base switches and %s; byte for byte the file "
            "ChatGPT recorded" % (build, ref, extra))
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music: ChatGPT's A+B revision 3 ported as is: trial readers A, B and compact selected per pressing "
             "by the new K-UI (docs/cdda-ab-r3-port.md)",
    "source_commit": source,
    "source_commits": "%s (R3 AB-gui ported as is), %s (MH2 row gated so the E1b reader keeps its bytes), %s "
                      "(reader-inputs record)" % (SRC["port"], SRC["gate"], SRC["pin"]),
    "packaged_at": commit,
    "decisions": "the owner, 18 December: port R3 as is",
    "gui": {"build": GUI, "replaced": True,
            "status": "changed: K-UI %s replaces K-UI %s" % (GUI, OLD_GUI),
            "check_gui_lines": "python3 tools/check_gui_lines.py at %s: PASS (every active line contained)" % GUI},
    "changed": [
        {"path": "KUI/boot.kui", "bytes": len(boot), "sha256": sha(boot), "runtime": rg,
         "status": "changed: K-UI %s; identical to KUI/runtime.kui" % GUI, "recipe": gui_recipe},
        {"path": "KUI/runtime.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
         "status": "changed: K-UI %s; identical to KUI/boot.kui" % GUI, "recipe": gui_recipe},
    ] + [
        {"path": path, "bytes": len(data), "sha256": sha(data), "runtime": r,
         "status": "added: R3 trial reader %s at its private path" % r["build"], "recipe": trial_recipe(r["build"], ref, extra)}
        for path, data, r, ref, extra in trials
    ] + [
        {"path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream), "sha256": sha(stream),
         "status": "replaced: a new blank report file of this round, 100 slots, ID %s; a report file, not software"
                   % stream_id},
    ],
    "retained_exact_copies": [],
    "control": [],
    "retained": {
        "KUI/apps/games/retail-native-cdda.kui": "the CD music reader %s (377,960 bytes, SHA-256 %s), accepted on "
            "18 December; not in this archive and not touched" % (GEN, GEN_SHA),
        "KUI/apps/games/retail-native-cdda-cart.kui": "the CART lease title reader %s; not in this archive and not "
            "touched" % CART,
        "everything else": "every other reader, adapter and helper under KUI/apps, the Windows CE and Smash Pack modules, "
                           "banks and their selection records, settings, virtual VMU cards, saves and the games",
    },
    "excluded": "a CONTROL K-UI (the owner keeps a backup of the card's K-UI), updater packages, activation records, "
                "banks, settings, every other reader module and helper, game data and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "report_file": {"id": stream_id, "slots": 100},
    "console": "not run on a console; host checks only",
    "runs": "Background loading New (X), CD music On, RAM patches Off, Virtual VMU Off; one launch each: A1 Marionette "
            "Handler 2 (J, T2204M, 0C19FAEA); B1 UEFA Dream Soccer (EU, MK-5109505, 8F9E3F5F); A2 Expendable (US, "
            "T15104N, 593BB9E7); B2 Rush 2049 (EU beta, 9D-0800-50, 4567201C); A3 MagForce Racing (US, T40208N, "
            "FF1143D5); A4 Millennium Soldier (EU, T15101D-50, BE13080C, optional); C1 Re-Volt (US, T-8109N, "
            "070F7850), the control; bring back KUI/SURVEY/STREAM.TXT and KUI/apps/games/launch-timing.txt",
    "controls": "C1 Re-Volt US, the one control; its reason is in README.txt",
}
(a_path, a, ra, _, _), (b_path, b, rb, _, _), (x_path, x, rx, _, _) = trials
text = read(os.path.join(E, "README.template.txt")).decode("ascii")
for key, value in {"@GUI@": GUI, "@GEN@": GEN, "@CART@": CART, "@GUIBYTES@": format(len(gui), ","),
                   "@GUICRC@": rg["crc32"].upper(), "@ACRC@": ra["crc32"].upper(), "@BCRC@": rb["crc32"].upper(),
                   "@EXPCRC@": rx["crc32"].upper(), "@EXP@": rx["build"], "@A@": ra["build"], "@B@": rb["build"],
                   "@STREAMBYTES@": format(len(stream), ","), "@STREAMID@": stream_id}.items():
    assert key in text, key
    text = text.replace(key, value)
assert "@" not in text
assert all(len(l) <= 72 for l in text.splitlines()), [l for l in text.splitlines() if len(l) > 72]
for word in ("Claude", "Opus", "Sonnet", "Haiku", "Fable", "model name"):
    assert word not in text, word
readme = text.encode("ascii")
inv = (json.dumps(inventory, indent=2) + "\n").encode("ascii")
for word in (b"Claude", b"Opus", b"Sonnet", b"Haiku", b"Fable"):
    assert word not in inv, word
files = [("README.txt", readme), ("INVENTORY.json", inv),
         ("KUI/boot.kui", boot), ("KUI/runtime.kui", gui),
         (a_path, a), (b_path, b), (x_path, x), ("KUI/SURVEY/STREAM.TXT", stream)]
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
os.remove(stream_path)
z = read(zpath)
print(name, len(z), sha(z))
print(json.dumps({"kui": {"bytes": len(gui), "sha256": sha(gui), **rg},
                  "trials": {r["build"]: {"bytes": len(d), "sha256": sha(d), **r} for _, d, r, _, _ in trials},
                  "stream": {"bytes": len(stream), "sha256": sha(stream), "id": stream_id}}, indent=1))
