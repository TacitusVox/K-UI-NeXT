#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the combined CD music round of 19 December 2026 (docs/cdda-combined-19dec.md) as a manual-copy archive:
K-UI 3b9385f0698b (KUI/boot.kui and KUI/runtime.kui, identical; kept here as kui-boot- and
kui-runtime-3b9385f0698b.kui), kit L's fix L1 reader replacing KUI/apps/games/retail-native-cdda-l.kui, the new trial
reader V at KUI/apps/games/retail-native-cdda-v.kui (each rebuilt at the K-UI source commit by its recipe, byte for
byte the built copy), and a blank report file. The kit files C, D, F, G, H, I and J stay on the card unchanged and are
checked against K-UI's selector here; the standard, Expendable and CART readers stay.
usage: package.py OUTDIR STREAM_ID   (from the repository root)"""
import hashlib, json, os, re, struct, subprocess, sys, zipfile, datetime, zoneinfo
out, stream_id = sys.argv[1:3]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
B1 = os.path.join(E, "../cdda-cl-batch1-port")
B2 = os.path.join(E, "../cdda-cl-batch2-port")
GUI, GUI_SHA, GUI_CRC = "3b9385f0698b", "25f76ade1465c6287df6654e1cf926933eba5e0256c0b6dd729fcd0ed4743475", "da9ea2b1"
OLD_GUI = "0bc8f83d42a4"
STD, EXP, CART = "78b9fec622e6", "1ad3ccc4bb61", "be05b52800ec"
# reader: (build, SHA-256 of the built copy, payload CRC32, published word, targets, what it is)
NEW = {
    "l": ("c40c5bbee67a", "bb2f39ebb173f079d8fa7ec1ad6380daec7d283093158b53084c7163e14e3470", "2c77bc47", 0xffa00bff,
          "Redline Racer J T15002M 48F9DCCB",
          "replaced: kit L's fix L1 (the stage's family finder gets the loop and unrolled switches), replacing kit L "
          "273f0f6037af", "docs/evidence/cdda-stream-ports-round-1/build.sh, the E1b line and TOY_REDLINE=1, label "
                          "c40c5bbee67a (commit c40c5bbe, which adds the switches)"),
    "v": ("eefb4ae97ab7", "adcbd5d0f806f8178cc81dbf9f7064665bfb1f944769b816c22068c3335915bb", "7b390bdc", 0xffb407ff,
          "Viva Rock Vegas PAL T-45003D50 148A42B9",
          "added: group E round 3's trial reader V (the standard reader's recipe plus TOY_VIVA_START=1)",
          "docs/evidence/cdda-group-e-round-3/build_v.sh, label eefb4ae97ab7 (commit eefb4ae9, which adds the recipe)"),
}
# Kit files already on the card, not in this archive; K-UI must bind them unchanged.
KEPT = {"d": (B1, "1926a68fb9b8", "41932b1edba70d3e3d6fafa00d444b2ba046f054bc49e0064b5333642ad5b12e", "6729e20c"),
        "f": (B1, "0ccfad3329b7", "d77d97b3f4f44a52ef88af2092b9d74fa972f39ec2b04d92087a16ad27e187bc", "e87b4ddf"),
        "g": (B1, "b3ece7eaa825", "9214cc5007058238776d2036c49d97ed83fbccb6792dba054197d63a54b0e1b3", "ac340624"),
        "h": (B1, "b945d92b2d6a", "9984385cbe223a88304b507b4c986ab8ab1294d89878929530f516fad7a48637", "6485dba2"),
        "i": (B1, "3a739b73687d", "02421a43a7bef085c5d16e76a35c457ef7ea03b12854227b84adfe5e0d72ffde", "85293ad3"),
        "c": (B2, "03257f9f6577", "1eb44b166f6caf331f466e5e6523482b06887361399a94db26434ccc8ce6156f", "f5f03156"),
        "j": (B2, "f9f17ea86b5e", "54f8a8c70fc23b573a3ffe0a5eb7ae95e5cbb70125eb5b3d3e49545941d232b6", "8f2f8357")}
SRC = {"L1": "c40c5bbe", "L1-selector": "fa74c963", "L1-pin": "63c4f716", "L1-merge": "9651d4ab",
       "V-recipe": "eefb4ae9", "V-row": "477cbc88", "V-merge": "24ef64e2", "twin-merge": "cea240a2",
       "twin-off": "f38348df", "head": "3b9385f0"}
commit = subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip()
source = subprocess.check_output(["git", "-C", REPO, "rev-parse", GUI], text=True).strip()
# Everything since the K-UI source commit is docs: no file outside docs/ differs.
assert subprocess.check_output(["git", "-C", REPO, "diff", "--name-only", GUI, "HEAD", "--", ".", ":!docs"],
                               text=True) == ""
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-Combined-%s-%s.zip" % (stamp, GUI)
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
assert b"273f0f6037af" not in gui
# K-UI's selector binds each reader file's path, build, payload size and CRC (src/apps/games_cdda_trials.inc).
trials = subprocess.check_output(["git", "-C", REPO, "show", GUI + ":src/apps/games_cdda_trials.inc"], text=True)
def bound(kit, path):
    r = runtime(path)
    row = '"0:/KUI/apps/games/retail-native-cdda-%s.kui","%s",%du,0x%su' % (kit, r["build"], r["payload_bytes"], r["crc32"])
    assert row in trials, kit
    return r
readers = {}
for kit, (build, digest, crc, pub, targets, status, recipe) in NEW.items():
    path = os.path.join(E, "retail-native-cdda-%s-%s.kui" % (kit, build))
    data = read(path)
    r = bound(kit, path)
    assert sha(data) == digest and r["build"] == build and r["crc32"] == crc and word(data) == pub, kit
    readers[kit] = (data, r)
kept = {}
for kit, (where, build, digest, crc) in KEPT.items():
    path = os.path.join(where, "retail-native-cdda-%s-%s.kui" % (kit, build))
    r = bound(kit, path)
    data = read(path)
    assert sha(data) == digest and r["build"] == build and r["crc32"] == crc, kit
    kept[kit] = len(data)
assert len(re.findall(r'"0:/KUI/apps/games/retail-native-cdda-[a-z]\.kui"', trials)) == len(NEW) + len(KEPT)
gui_recipe = ("build ID %s = the source commit %s (K-UI %s plus kit L's fix L1 %s, its selector pin %s and reader-inputs "
              "record %s, merged as %s; group E round 3's reader V recipe %s and Viva's row %s, merged as %s; the "
              "Shutokou Battle twin start-up row merged as %s and switched off in %s; docs), built in a clean worktree "
              "by docs/evidence/cdda-group-e-round-1/kui_build.sh; boot.kui a copy of runtime.kui"
              % (GUI, source, OLD_GUI, SRC["L1"], SRC["L1-selector"], SRC["L1-pin"], SRC["L1-merge"], SRC["V-recipe"],
                 SRC["V-row"], SRC["V-merge"], SRC["twin-merge"], SRC["twin-off"]))
changed = [
    {"path": "KUI/boot.kui", "bytes": len(boot), "sha256": sha(boot), "runtime": rg,
     "status": "changed: K-UI %s; identical to KUI/runtime.kui" % GUI, "recipe": gui_recipe},
    {"path": "KUI/runtime.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
     "status": "changed: K-UI %s; identical to KUI/boot.kui" % GUI, "recipe": gui_recipe},
]
for kit, (data, r) in readers.items():
    build, _, _, pub, targets, status, recipe = NEW[kit]
    changed.append({"path": "KUI/apps/games/retail-native-cdda-%s.kui" % kit, "bytes": len(data), "sha256": sha(data),
                    "runtime": r, "status": "%s, for %s" % (status, targets),
                    "recipe": "%s; rebuilt at %s byte for byte; published word 0x%08X" % (recipe, GUI, pub)})
changed.append({"path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream), "sha256": sha(stream),
                "status": "replaced: a new blank report file of this round, 100 slots, ID %s; a report file, not "
                          "software" % stream_id})
retained = {"KUI/apps/games/retail-native-cdda-%s.kui" % kit:
            "C-L kit %s's reader %s (SHA-256 %s, %d bytes); not in this archive and not touched; K-UI %s binds the "
            "same build and CRC" % (kit.upper(), build, digest, kept[kit], GUI)
            for kit, (_, build, digest, crc) in KEPT.items()}
retained.update({
    "KUI/apps/games/retail-native-cdda.kui": "the CD music reader %s; not in this archive and not touched; rebuilt "
                                             "at %s byte for byte" % (STD, GUI),
    "KUI/apps/games/retail-native-cdda-exp.kui": "the Expendable reader %s; not touched" % EXP,
    "KUI/apps/games/retail-native-cdda-cart.kui": "the CART reader %s; not touched" % CART,
    "everything else": "every other reader, adapter and helper under KUI/apps, the Windows CE and Smash Pack modules, "
                       "banks and their selection records, settings, virtual VMU cards, saves and the games",
})
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music: combined round of 19 December 2026: kit L fix L1 (Redline Racer J), trial reader V (Viva "
             "Rock Vegas PAL), and on the standard reader Jet Coaster Dream J, MagForce Racing US and the 17 copies "
             "(docs/cdda-combined-19dec.md)",
    "source_commit": source,
    "source_commits": ", ".join("%s %s" % kv for kv in SRC.items()),
    "packaged_at": commit,
    "decisions": "the owner, 19 December: add Jet Coaster Dream and MagForce, add the 17 copies, pull Shutokou "
                 "Battle out (its twin start-up row stays switched off; K-UI refuses it as before)",
    "gui": {"build": GUI, "replaced": True,
            "status": "changed: K-UI %s replaces K-UI %s" % (GUI, OLD_GUI),
            "check_gui_lines": "python3 tools/check_gui_lines.py at %s: PASS (every active line contained)" % GUI},
    "changed": changed,
    "retained_exact_copies": [],
    "control": [],
    "retained": retained,
    "excluded": "a CONTROL K-UI (the owner keeps a backup of the card's K-UI), the kit files C, D, F, G, H, I, J "
                "(already on the card), updater packages, activation records, banks, settings, every other reader "
                "module and helper, game data and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "report_file": {"id": stream_id, "slots": 100},
    "console": "not run on a console; host checks only",
    "runs": "Background loading New (X), CD music On, RAM patches Off, Virtual VMU Off, one launch each: 1 Redline "
            "Racer (J, T15002M, 48F9DCCB) on L1; 2 Viva Rock Vegas (PAL, T-45003D50, 148A42B9) on V, a lap of a "
            "race, and 2b only if it resets: CD music Off, Background Off; 3 Jet Coaster Dream (J, T40902M, "
            "8075A988); 4 MagForce Racing (US, T40208N, FF1143D5); 5-21 the 17 copies, on the standard reader. "
            "Bring back KUI/apps/games/launch-timing.txt first, then KUI/SURVEY/STREAM.TXT",
    "controls": "none: only Redline Racer and Viva Rock Vegas take a changed route, each on its own reader file; host "
                "checks show every other program's route, record and reader bytes unchanged",
}
text = read(os.path.join(E, "README.template.txt")).decode("ascii")
for key, value in {"@GUI@": GUI, "@OLD@": OLD_GUI, "@CART@": CART, "@STD@": STD, "@EXP@": EXP,
                   "@L@": NEW["l"][0], "@V@": NEW["v"][0],
                   "@LCRC@": NEW["l"][2].upper(), "@VCRC@": NEW["v"][2].upper(),
                   "@LBYTES@": format(len(readers["l"][0]), ","), "@VBYTES@": format(len(readers["v"][0]), ","),
                   "@STDBYTES@": format(os.path.getsize(os.path.join(E, "../cdda-r3-merge/retail-native-cdda-%s.kui" % STD)), ","),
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
