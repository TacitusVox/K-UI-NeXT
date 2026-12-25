#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the C-L batch 1 port (docs/cdda-cl-batch1-port.md) as a manual-copy archive: K-UI 91be66b004e8
(KUI/boot.kui and KUI/runtime.kui, identical; kept here as kui-boot- and kui-runtime-91be66b004e8.kui), the five kit
trial readers D, F, G, H, I at KUI/apps/games/retail-native-cdda-<kit>.kui (each rebuilt from its own kit commit, byte
for byte the kit's delivered reader), and a blank report file. The standard, Expendable and CART readers stay.
usage: package.py OUTDIR STREAM_ID   (from the repository root)"""
import hashlib, json, os, re, struct, subprocess, sys, zipfile, datetime, zoneinfo
out, stream_id = sys.argv[1:3]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
GUI, GUI_SHA, GUI_CRC = "91be66b004e8", "c02d602485b354bf09492b7c3379e47d7930d4cd8c2fd04967725d4dea10723d", "54c30849"
OLD_GUI = "080868ab4032"
STD, EXP, CART = "78b9fec622e6", "1ad3ccc4bb61", "be05b52800ec"
# kit: (build = kit reader commit, SHA-256 = KITS.tsv reader_sha256, payload CRC32, published word, targets)
KITS = {
    "d": ("1926a68fb9b8", "41932b1edba70d3e3d6fafa00d444b2ba046f054bc49e0064b5333642ad5b12e", "6729e20c", 0xffa003ff,
          "Yamazaki J HDR-0050 D6A1CBD6; Rogue Spear EU T45002D-05 6FD4BAEC (launch-only)"),
    "f": ("0ccfad3329b7", "d77d97b3f4f44a52ef88af2092b9d74fa972f39ec2b04d92087a16ad27e187bc", "e87b4ddf", 0xffa203ff,
          "Vanishing Point US T-8110N 417459B1; EU T-8110D-50 B0499FC2"),
    "g": ("b3ece7eaa825", "9214cc5007058238776d2036c49d97ed83fbccb6792dba054197d63a54b0e1b3", "ac340624", 0xffa093ff,
          "Cool Boarders Burrrn! J T36901M 9807B549"),
    "h": ("b945d92b2d6a", "9984385cbe223a88304b507b4c986ab8ab1294d89878929530f516fad7a48637", "6485dba2", 0xffa023ff,
          "Vigilante 8 Second Battle J T36501M 6F076661"),
    "i": ("3a739b73687d", "02421a43a7bef085c5d16e76a35c457ef7ea03b12854227b84adfe5e0d72ffde", "85293ad3", 0xffa103ff,
          "Disney Magical Racing US T36804N F3C7105E; EU T36809D 50 35B5983A; Centipede US T40602N 711A898A"),
}
SRC = {"D": "005e413c", "F": "efb0b6d8", "G": "c7535963", "H": "438ff47b", "I": "7b0ed011",
       "selector": "c574e564", "pin": "91be66b0", "guard": "036302cd"}
commit = subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip()
source = subprocess.check_output(["git", "-C", REPO, "rev-parse", GUI], text=True).strip()
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-CL-batch1-%s-%s.zip" % (stamp, GUI)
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
trials = read(os.path.join(REPO, "src/apps/games_cdda_trials.inc")).decode()
readers = {}
for kit, (build, digest, crc, pub, targets) in KITS.items():
    path = os.path.join(E, "retail-native-cdda-%s-%s.kui" % (kit, build))
    data = read(path)
    r = runtime(path)
    assert sha(data) == digest and r["build"] == build and r["crc32"] == crc and word(data) == pub, kit
    bound = '"0:/KUI/apps/games/retail-native-cdda-%s.kui","%s",%du,0x%su' % (kit, build, r["payload_bytes"], crc)
    assert bound in trials, kit
    readers[kit] = (data, r)
assert len(re.findall(r'"0:/KUI/apps/games/retail-native-cdda-[a-z]\.kui"', trials)) == len(KITS)
gui_recipe = ("build ID %s = the source commit %s (K-UI %s plus the C-L batch 1 GUI ports D %s, F %s with D10 renumbered "
              "to 8, G %s, H %s, I %s, the trial selector %s and the reader-inputs record %s), built in a clean "
              "worktree by docs/evidence/cdda-group-e-round-1/kui_build.sh; boot.kui a copy of runtime.kui"
              % (GUI, source, OLD_GUI, SRC["D"], SRC["F"], SRC["G"], SRC["H"], SRC["I"], SRC["selector"], SRC["pin"]))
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
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music: C-L batch 1, kits D, F, G, H, I as trial readers (docs/cdda-cl-batch1-port.md)",
    "source_commit": source,
    "source_commits": "D %s, F %s, G %s, H %s, I %s, selector %s, reader-inputs record %s; test guard %s (no built "
                      "bytes change)" % (SRC["D"], SRC["F"], SRC["G"], SRC["H"], SRC["I"], SRC["selector"], SRC["pin"],
                                         SRC["guard"]),
    "packaged_at": commit,
    "decisions": "the owner, 19 December: port the first batch (D, F, G, H, I); widen the 2b guard for kit G",
    "gui": {"build": GUI, "replaced": True,
            "status": "changed: K-UI %s replaces K-UI %s" % (GUI, OLD_GUI),
            "check_gui_lines": "python3 tools/check_gui_lines.py at %s: PASS (every active line contained)" % GUI},
    "changed": changed,
    "retained_exact_copies": [],
    "control": [],
    "retained": {
        "KUI/apps/games/retail-native-cdda.kui": "the CD music reader %s; not in this archive and not touched" % STD,
        "KUI/apps/games/retail-native-cdda-exp.kui": "the Expendable reader %s; not touched" % EXP,
        "KUI/apps/games/retail-native-cdda-cart.kui": "the CART reader %s; not touched" % CART,
        "everything else": "every other reader, adapter and helper under KUI/apps, the Windows CE and Smash Pack modules, "
                           "banks and their selection records, settings, virtual VMU cards, saves and the games",
    },
    "excluded": "a CONTROL K-UI (the owner keeps a backup of the card's K-UI), updater packages, activation records, "
                "banks, settings, every other reader module and helper, game data and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "report_file": {"id": stream_id, "slots": 100},
    "console": "not run on a console; host checks only",
    "runs": "Background loading New (X), CD music On, RAM patches Off, Virtual VMU Off; one launch each: 1 Yamazaki "
            "(J, HDR-0050, D6A1CBD6); 2 Vanishing Point (US, T-8110N, 417459B1); 3 Vanishing Point (EU, T-8110D-50, "
            "B0499FC2); 4 Cool Boarders Burrrn! (J, T36901M, 9807B549); 5 Vigilante 8 Second Battle (J, T36501M, "
            "6F076661); 6 Disney Magical Racing (US, T36804N, F3C7105E); 7 Disney Magical Racing (EU, T36809D 50, "
            "35B5983A); 8 Centipede (US, T40602N, 711A898A); 9 Rogue Spear (EU, T45002D-05, 6FD4BAEC), optional; "
            "C Re-Volt (US, T-8109N, 070F7850), the control; bring back KUI/SURVEY/STREAM.TXT and "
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
