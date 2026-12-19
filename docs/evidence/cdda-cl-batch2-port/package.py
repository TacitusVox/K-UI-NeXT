#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the C-L batch 2 port (docs/cdda-cl-batch2-port.md) as a manual-copy archive: K-UI 0bc8f83d42a4
(KUI/boot.kui and KUI/runtime.kui, identical; kept here as kui-boot- and kui-runtime-0bc8f83d42a4.kui), the three
kit trial readers C, J, L at KUI/apps/games/retail-native-cdda-<kit>.kui (each rebuilt from its own kit commit, byte
for byte the kit's delivered reader), and a blank report file. Batch 1's five kit readers (D, F, G, H, I) stay on
the card unchanged and are checked against K-UI's selector here; the standard, Expendable and CART readers stay.
usage: package.py OUTDIR STREAM_ID   (from the repository root)"""
import hashlib, json, os, re, struct, subprocess, sys, zipfile, datetime, zoneinfo
out, stream_id = sys.argv[1:3]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
B1 = os.path.join(E, "../cdda-cl-batch1-port")
GUI, GUI_SHA, GUI_CRC = "0bc8f83d42a4", "ccd5deab163ea848ae7e1be97ff93f8e3a3ad7f6267597aed7ea70ea67fe8320", "3fb25aae"
OLD_GUI = "91be66b004e8"
REBASED = "b83e285f15e4"
STD, EXP, CART = "78b9fec622e6", "1ad3ccc4bb61", "be05b52800ec"
# kit: (build = kit reader commit, SHA-256 = KITS.tsv reader_sha256, payload CRC32, published word, targets)
KITS = {
    "c": ("03257f9f6577", "1eb44b166f6caf331f466e5e6523482b06887361399a94db26434ccc8ce6156f", "f5f03156", 0xffa043ff,
          "Lake Masters Pro J T42401M C3C62BFC"),
    "j": ("f9f17ea86b5e", "54f8a8c70fc23b573a3ffe0a5eb7ae95e5cbb70125eb5b3d3e49545941d232b6", "8f2f8357", 0xffa003ff,
          "Airforce Delta J T9502M 29AC1786; US T9501N AE3D4807; Deadly Skies EU T9501N-50 59A75104"),
    "l": ("273f0f6037af", "6eb27c49f8ed149301fb6b8489e151d08757486756dd7c8d63b1277816bbe153", "d8e7b67e", 0xffa00bff,
          "Redline Racer J T15002M 48F9DCCB"),
}
# Batch 1's readers: on the card since 18 December, not in this archive; K-UI must still bind them unchanged.
KEPT = {"d": ("1926a68fb9b8", "41932b1edba70d3e3d6fafa00d444b2ba046f054bc49e0064b5333642ad5b12e", "6729e20c"),
        "f": ("0ccfad3329b7", "d77d97b3f4f44a52ef88af2092b9d74fa972f39ec2b04d92087a16ad27e187bc", "e87b4ddf"),
        "g": ("b3ece7eaa825", "9214cc5007058238776d2036c49d97ed83fbccb6792dba054197d63a54b0e1b3", "ac340624"),
        "h": ("b945d92b2d6a", "9984385cbe223a88304b507b4c986ab8ab1294d89878929530f516fad7a48637", "6485dba2"),
        "i": ("3a739b73687d", "02421a43a7bef085c5d16e76a35c457ef7ea03b12854227b84adfe5e0d72ffde", "85293ad3")}
SRC = {"review": "59a5f340", "C": "d8cce075", "J": "197e3bd0", "L": "08462737", "selector": "6e3adf79",
       "pin": "b83e285f", "merge": "0bc8f83d"}
commit = subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip()
source = subprocess.check_output(["git", "-C", REPO, "rev-parse", GUI], text=True).strip()
# The merge brought docs only on top of the rebased tree: no file outside docs/ differs.
assert subprocess.check_output(["git", "-C", REPO, "diff", "--name-only", REBASED, GUI, "--", ".", ":!docs"],
                               text=True) == ""
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-CL-batch2-%s-%s.zip" % (stamp, GUI)
os.makedirs(out, exist_ok=True)
def sha(data): return hashlib.sha256(data).hexdigest()
def read(path): return open(path, "rb").read()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
def word(module):
    at = module.index(b"KUIXRL01")
    assert module.find(b"KUIXRL01", at + 1) < 0
    return struct.unpack_from("<8I", module, at)[3]
boot_path = os.path.join(E, "kui-boot-%s.kui" % GUI)
gui_path = os.path.join(E, "kui-runtime-%s.kui" % GUI)
stream_path = os.path.join(out, "STREAM.TXT")
subprocess.check_call([sys.executable, os.path.join(REPO, "tools/toy_survey.py"), "blank", stream_path, "--slots", "100", "--id", stream_id])
boot, gui, stream = read(boot_path), read(gui_path), read(stream_path)
# K-UI: both files identical, the recorded SHA-256, build = the source commit's first 12 digits.
assert boot == gui and sha(gui) == GUI_SHA and source.startswith(GUI)
rg = runtime(gui_path)
assert rg["build"] == GUI and rg["crc32"] == GUI_CRC
assert b"Running K-UI 3.0 RC1 SD runtime build " + GUI.encode() in gui
assert b"C-L trial reader missing or unreadable" in gui
# K-UI's selector binds each kit file's path, build, payload size and CRC (src/apps/games_cdda_trials.inc).
trials = subprocess.check_output(["git", "-C", REPO, "show", GUI + ":src/apps/games_cdda_trials.inc"], text=True)
def bound(kit, path):
    r = runtime(path)
    row = '"0:/KUI/apps/games/retail-native-cdda-%s.kui","%s",%du,0x%su' % (kit, r["build"], r["payload_bytes"], r["crc32"])
    assert row in trials, kit
    return r
readers = {}
for kit, (build, digest, crc, pub, targets) in KITS.items():
    path = os.path.join(E, "retail-native-cdda-%s-%s.kui" % (kit, build))
    data = read(path)
    r = bound(kit, path)
    assert sha(data) == digest and r["build"] == build and r["crc32"] == crc and word(data) == pub, kit
    readers[kit] = (data, r)
for kit, (build, digest, crc) in KEPT.items():
    path = os.path.join(B1, "retail-native-cdda-%s-%s.kui" % (kit, build))
    r = bound(kit, path)
    assert sha(read(path)) == digest and r["build"] == build and r["crc32"] == crc, kit
assert len(re.findall(r'"0:/KUI/apps/games/retail-native-cdda-[a-z]\.kui"', trials)) == len(KITS) + len(KEPT)
gui_recipe = ("build ID %s = the source commit %s (the rebased C-L batch 2 tree %s: K-UI %s plus the batch 2 review "
              "%s, the GUI ports C %s, J %s, L %s, the trial selector %s and the reader-inputs record %s; merged with "
              "docs-only commits), built in a clean worktree by docs/evidence/cdda-group-e-round-1/kui_build.sh; "
              "boot.kui a copy of runtime.kui; differs from the rebased build %s only in the build ID and the header "
              "checksum" % (GUI, source, REBASED, OLD_GUI, SRC["review"], SRC["C"], SRC["J"], SRC["L"], SRC["selector"],
                            SRC["pin"], REBASED))
changed = [
    {"path": "KUI/boot.kui", "bytes": len(boot), "sha256": sha(boot), "runtime": rg,
     "status": "changed: K-UI %s; identical to KUI/runtime.kui" % GUI, "recipe": gui_recipe},
    {"path": "KUI/runtime.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
     "status": "changed: K-UI %s; identical to KUI/boot.kui" % GUI, "recipe": gui_recipe},
]
for kit, (data, r) in readers.items():
    build, _, _, pub, targets = KITS[kit]
    changed.append({"path": "KUI/apps/games/retail-native-cdda-%s.kui" % kit, "bytes": len(data), "sha256": sha(data),
                    "runtime": r, "status": "added: C-L kit %s's trial reader for %s" % (kit.upper(), targets),
                    "recipe": "build label %s = the kit commit, rebuilt from that commit by the kit's own recipe; "
                              "byte for byte KITS.tsv's reader_sha256; published word 0x%08X" % (build, pub)})
changed.append({"path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream), "sha256": sha(stream),
                "status": "replaced: a new blank report file of this round, 100 slots, ID %s; a report file, not "
                          "software" % stream_id})
retained = {"KUI/apps/games/retail-native-cdda-%s.kui" % kit:
            "C-L kit %s's reader %s (SHA-256 %s), delivered 18 December; not in this archive and not touched; "
            "K-UI %s binds the same build and CRC" % (kit.upper(), build, digest, GUI)
            for kit, (build, digest, crc) in KEPT.items()}
retained.update({
    "KUI/apps/games/retail-native-cdda.kui": "the CD music reader %s; not in this archive and not touched" % STD,
    "KUI/apps/games/retail-native-cdda-exp.kui": "the Expendable reader %s; not touched" % EXP,
    "KUI/apps/games/retail-native-cdda-cart.kui": "the CART reader %s; not touched" % CART,
    "everything else": "every other reader, adapter and helper under KUI/apps, the Windows CE and Smash Pack modules, "
                       "banks and their selection records, settings, virtual VMU cards, saves and the games",
})
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music: C-L batch 2, kits C, J, L as trial readers (docs/cdda-cl-batch2-port.md)",
    "source_commit": source,
    "source_commits": "review %s, C %s, J %s, L %s, selector %s, reader-inputs record %s, merge %s"
                      % (SRC["review"], SRC["C"], SRC["J"], SRC["L"], SRC["selector"], SRC["pin"], SRC["merge"]),
    "packaged_at": commit,
    "decisions": "the owner, 19 December: rebase batch 2, then package it; Yamazaki and Rogue Spear with CD music "
                 "Off in the same round",
    "gui": {"build": GUI, "replaced": True,
            "status": "changed: K-UI %s replaces K-UI %s" % (GUI, OLD_GUI),
            "check_gui_lines": "python3 tools/check_gui_lines.py at %s: PASS (every active line contained)" % GUI},
    "changed": changed,
    "retained_exact_copies": [],
    "control": [],
    "retained": retained,
    "excluded": "a CONTROL K-UI (the owner keeps a backup of the card's K-UI), batch 1's readers (already on the "
                "card), updater packages, activation records, banks, settings, every other reader module and helper, "
                "game data and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "report_file": {"id": stream_id, "slots": 100},
    "console": "not run on a console; host checks only",
    "runs": "Background loading New (X), RAM patches Off, Virtual VMU Off, one launch each. CD music On: 1 Lake "
            "Masters Pro (J, T42401M, C3C62BFC); 2 Airforce Delta (J, T9502M, 29AC1786); 3 Airforce Delta (US, "
            "T9501N, AE3D4807); 4 Deadly Skies (EU, T9501N-50, 59A75104); 5 Redline Racer (J, T15002M, 48F9DCCB); "
            "C Re-Volt (US, T-8109N, 070F7850), the control. CD music Off: 6 Yamazaki (J, HDR-0050, D6A1CBD6); "
            "7 Rogue Spear (EU, T45002D-05, 6FD4BAEC). Bring back KUI/SURVEY/STREAM.TXT and "
            "KUI/apps/games/launch-timing.txt",
    "controls": "C Re-Volt US, the one control; its reason is in README.txt",
}
text = read(os.path.join(E, "README.template.txt")).decode("ascii")
for key, value in {"@GUI@": GUI, "@OLD@": OLD_GUI, "@CART@": CART, "@STD@": STD, "@EXP@": EXP,
                   "@GUIBYTES@": format(len(gui), ","), "@GUICRC@": rg["crc32"].upper(),
                   "@STREAMBYTES@": format(len(stream), ","), "@STREAMID@": stream_id}.items():
    assert key in text, key
    text = text.replace(key, value)
assert "@" not in text
assert all(len(l) <= 72 for l in text.splitlines()), [l for l in text.splitlines() if len(l) > 72]
for w in ("Claude", "Opus", "Sonnet", "Haiku", "Fable"):
    assert w not in text, w
readme = text.encode("ascii")
inv = (json.dumps(inventory, indent=2) + "\n").encode("ascii")
for w in (b"Claude", b"Opus", b"Sonnet", b"Haiku", b"Fable"):
    assert w not in inv, w
files = [("README.txt", readme), ("INVENTORY.json", inv), ("KUI/boot.kui", boot), ("KUI/runtime.kui", gui)]
files += [("KUI/apps/games/retail-native-cdda-%s.kui" % kit, data) for kit, (data, _) in readers.items()]
files.append(("KUI/SURVEY/STREAM.TXT", stream))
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
