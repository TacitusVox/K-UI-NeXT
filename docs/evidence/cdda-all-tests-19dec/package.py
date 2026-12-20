#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the all-tests round of 19 December 2026 (docs/cdda-all-tests-19dec.md) as one manual-copy archive:
K-UI cc6766ddcea1 (KUI/boot.kui and KUI/runtime.kui, identical; kept here as kui-boot- and kui-runtime-cc6766ddcea1.kui:
design M's N1, Looney Tunes round A, Viva V' and the SCI2 driver cleanup line with its 5 s artwork-save wait), the new
reader M at KUI/apps/games/retail-native-cdda-m.kui, reader V' replacing V at KUI/apps/games/retail-native-cdda-v.kui,
the B1 RAM-map build at KUI/apps/games/retail-native-standalone.kui (the same bytes as the B1 map round's ZIP), and a
blank report file. The kit files C, D, F, G, H, I, J and L and the standard reader stay on the card and are checked
against K-UI's selector here.
usage: package.py OUTDIR STREAM_ID   (from the repository root)"""
import hashlib, json, os, re, struct, subprocess, sys, zipfile, datetime, zoneinfo
out, stream_id = sys.argv[1:3]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
EV = os.path.join(REPO, "docs/evidence")
GUI, GUI_SHA, GUI_CRC = "cc6766ddcea1", "c8f36f5ded95fe2f92740202bf772c5bedb89f0ccb739868d2c3b4643e8a75ac", "249766f7"
OLD_GUI = "3b9385f0698b"
STD, EXP, CART = "78b9fec622e6", "1ad3ccc4bb61", "be05b52800ec"
OLD_V = "eefb4ae97ab7"
SCI2 = "6df45621125c"
# reader: (file in this folder, build, SHA-256, payload CRC32, status, recipe)
NEW = {
    "m": ("retail-native-cdda-m-914a28b493c2.kui", "914a28b493c2",
          "f64a4fc78d18b01b816bf45d306f151b3c114a5ee07bb926bb765e93cbcadcdb", "53b8770e",
          "added: design M's reader, for Star Gladiator 2 trial (J) 780DCABA, Star Gladiator 2 (J) 3235BBF6 and "
          "Plasma Sword (U) 0B9BD71C",
          "docs/evidence/cdda-sg2-round-1/build_m.sh at 914a28b4 (the standard recipe plus KUI_NATIVE_SG2=1)"),
    "v": ("retail-native-cdda-v-639839a7adba.kui", "639839a7adba",
          "ece1b1482a1c53408520535879179b4039bf7dad2bc71751f11d9724d1bf1da3", "7584908e",
          "replaced: reader V' (Viva's stack at the top of RAM) replaces reader V %s, for Viva Rock Vegas (PAL) "
          "148A42B9" % OLD_V,
          "docs/evidence/cdda-viva-stack-build/build_v2.sh at 639839a7 (reader V's recipe plus TOY_VIVA_STACK=1)"),
}
MAP = (os.path.join(EV, "cdda-speed-devils-ram-map/retail-native-standalone-51494846b661.kui"), "51494846b661",
       "1023d060f6e7de929b5aa74c97f84329c400a9fc12a66a2e3f611025a4d2b847", "1ece2350")
B1_ZIP_SHA = "9aba3bf37090fb61444cf50e4e8dcf0689b909f6dda4d0818ef0d09da7382bfc"
B1 = os.path.join(EV, "cdda-cl-batch1-port")
B2 = os.path.join(EV, "cdda-cl-batch2-port")
# Kit files already on the card, not in this archive; K-UI must bind them unchanged.
KEPT = {"d": (B1, "1926a68fb9b8", "41932b1edba70d3e3d6fafa00d444b2ba046f054bc49e0064b5333642ad5b12e"),
        "f": (B1, "0ccfad3329b7", "d77d97b3f4f44a52ef88af2092b9d74fa972f39ec2b04d92087a16ad27e187bc"),
        "g": (B1, "b3ece7eaa825", "9214cc5007058238776d2036c49d97ed83fbccb6792dba054197d63a54b0e1b3"),
        "h": (B1, "b945d92b2d6a", "9984385cbe223a88304b507b4c986ab8ab1294d89878929530f516fad7a48637"),
        "i": (B1, "3a739b73687d", "02421a43a7bef085c5d16e76a35c457ef7ea03b12854227b84adfe5e0d72ffde"),
        "c": (B2, "03257f9f6577", "1eb44b166f6caf331f466e5e6523482b06887361399a94db26434ccc8ce6156f"),
        "j": (B2, "f9f17ea86b5e", "54f8a8c70fc23b573a3ffe0a5eb7ae95e5cbb70125eb5b3d3e49545941d232b6"),
        "l": (os.path.join(EV, "cdda-combined-19dec"), "c40c5bbee67a",
              "bb2f39ebb173f079d8fa7ec1ad6380daec7d283093158b53084c7163e14e3470")}
commit = subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip()
source = subprocess.check_output(["git", "-C", REPO, "rev-parse", GUI], text=True).strip()
# Everything since the K-UI source commit is docs: no file outside docs/ differs.
assert subprocess.check_output(["git", "-C", REPO, "diff", "--name-only", GUI, "HEAD", "--", ".", ":!docs"],
                               text=True) == ""
# The SCI2 cleanup line (the owner's 5 s artwork-save wait) is in the source.
assert subprocess.call(["git", "-C", REPO, "merge-base", "--is-ancestor", SCI2, GUI]) == 0
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-All-Tests-%s-%s.zip" % (stamp, GUI)
os.makedirs(out, exist_ok=True)
def sha(data): return hashlib.sha256(data).hexdigest()
def read(path): return open(path, "rb").read()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
boot_path = os.path.join(E, "kui-boot-%s.kui" % GUI)
gui_path = os.path.join(E, "kui-runtime-%s.kui" % GUI)
stream_path = os.path.join(out, "STREAM.TXT")
subprocess.check_call([sys.executable, os.path.join(REPO, "tools/toy_survey.py"), "blank", stream_path, "--slots", "100", "--id", stream_id])
boot, gui, stream = read(boot_path), read(gui_path), read(stream_path)
assert boot == gui and sha(gui) == GUI_SHA and source.startswith(GUI)
rg = runtime(gui_path)
assert rg["build"] == GUI and rg["crc32"] == GUI_CRC
assert b"Running K-UI 3.0 RC1 SD runtime build " + GUI.encode() in gui
assert b"C-L trial reader missing or unreadable" in gui
assert OLD_V.encode() not in gui and NEW["v"][1].encode() in gui and NEW["m"][1].encode() in gui
# K-UI's selector binds each reader file's path, build, payload size and CRC (src/apps/games_cdda_trials.inc).
trials = subprocess.check_output(["git", "-C", REPO, "show", GUI + ":src/apps/games_cdda_trials.inc"], text=True)
def bound(kit, path):
    r = runtime(path)
    row = '"0:/KUI/apps/games/retail-native-cdda-%s.kui","%s",%du,0x%su' % (kit, r["build"], r["payload_bytes"], r["crc32"])
    assert row in trials, kit
    assert r["build"].encode() in gui, kit
    return r
readers = {}
for kit, (fname, build, digest, crc, status, recipe) in NEW.items():
    path = os.path.join(E, fname)
    data = read(path)
    r = bound(kit, path)
    assert sha(data) == digest and r["build"] == build and r["crc32"] == crc, kit
    readers[kit] = (data, r)
kept = {}
for kit, (where, build, digest) in KEPT.items():
    path = os.path.join(where, "retail-native-cdda-%s-%s.kui" % (kit, build))
    r = bound(kit, path)
    data = read(path)
    assert sha(data) == digest and r["build"] == build, kit
    kept[kit] = len(data)
std_path = os.path.join(EV, "cdda-r3-merge/retail-native-cdda-%s.kui" % STD)
assert runtime(std_path)["build"] == STD  # bound by its manifest; stage_distribution --verify-gui checks it
mpath, mbuild, mdigest, mcrc = MAP
mapdata = read(mpath)
rm = runtime(mpath)
assert sha(mapdata) == mdigest and rm["build"] == mbuild and rm["crc32"] == mcrc
assert b"RAM MAP TEST - FREE PAGES MARKED" in mapdata
gui_recipe = ("build ID %s = the source commit %s (K-UI %s plus design M's N1, Looney Tunes round A and Viva V' from "
              "branch ltv-build merged as b00a8895, then the SCI2 driver cleanup line claude/project-thread-inrmqp "
              "up to %s merged as %s; docs), built in a clean worktree by "
              "docs/evidence/cdda-group-e-round-1/kui_build.sh; boot.kui a copy of runtime.kui" % (GUI, source, OLD_GUI, SCI2, GUI))
changed = [
    {"path": "KUI/boot.kui", "bytes": len(boot), "sha256": sha(boot), "runtime": rg,
     "status": "changed: K-UI %s; identical to KUI/runtime.kui" % GUI, "recipe": gui_recipe},
    {"path": "KUI/runtime.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
     "status": "changed: K-UI %s; identical to KUI/boot.kui" % GUI, "recipe": gui_recipe},
]
for kit, (data, r) in readers.items():
    _, build, _, _, status, recipe = NEW[kit]
    changed.append({"path": "KUI/apps/games/retail-native-cdda-%s.kui" % kit, "bytes": len(data), "sha256": sha(data),
                    "runtime": r, "status": status, "recipe": recipe})
changed.append({"path": "KUI/apps/games/retail-native-standalone.kui", "bytes": len(mapdata), "sha256": mdigest,
                "runtime": rm, "status": "test-only: the B1 RAM-map build %s, the same bytes as the B1 map round's "
                "archive (SHA-256 %s); the owner restores their own standalone reader after the map runs" % (mbuild, B1_ZIP_SHA),
                "recipe": "unchanged since docs/evidence/cdda-speed-devils-ram-map/ (7 December)"})
changed.append({"path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream), "sha256": sha(stream),
                "status": "replaced: a new blank report file of this round, 100 slots, ID %s; a report file, not "
                          "software" % stream_id})
retained = {"KUI/apps/games/retail-native-cdda-%s.kui" % kit:
            "C-L kit %s's reader %s (SHA-256 %s, %d bytes); not in this archive and not touched; K-UI %s binds the "
            "same build and CRC" % (kit.upper(), build, digest, kept[kit], GUI)
            for kit, (_, build, digest) in KEPT.items()}
retained.update({
    "KUI/apps/games/retail-native-cdda.kui": "the CD music reader %s; not in this archive and not touched" % STD,
    "KUI/apps/games/retail-native-cdda-exp.kui": "the Expendable reader %s; not touched" % EXP,
    "KUI/apps/games/retail-native-cdda-cart.kui": "the CART reader %s; not touched" % CART,
    "KUI/apps/games/retail-native-dual.kui": "the combined module; not touched",
    "everything else": "every other reader, adapter and helper under KUI/apps, the Windows CE and Smash Pack modules, "
                       "banks and their selection records, settings, virtual VMU cards, saves and the games",
})
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music: every pending test in one archive (docs/cdda-all-tests-19dec.md): the B1 RAM-map runs "
             "(CD music Off, 9 needed and 4 optional discs), design M (Star Gladiator 2 trial J, Star Gladiator 2 J, "
             "Plasma Sword U), Looney Tunes round A (Space Race EU) and Viva V' (Viva Rock Vegas PAL)",
    "source_commit": source,
    "packaged_at": commit,
    "decisions": "the owner, 19 December 2026: put all the tests in one archive, and keep the SCI2 driver cleanup "
                 "with its 5 s artwork-save wait (console-tested by the owner)",
    "gui": {"build": GUI, "replaced": True,
            "status": "changed: K-UI %s replaces the card's K-UI (%s or the SCI2 thread's test K-UI)" % (GUI, OLD_GUI),
            "check_gui_lines": "python3 tools/check_gui_lines.py at %s: PASS (every active line contained, the SCI2 "
                               "cleanup line included)" % GUI},
    "changed": changed,
    "retained_exact_copies": [],
    "control": [],
    "retained": retained,
    "excluded": "a CONTROL K-UI or standalone reader (the owner keeps backups), the kit files, updater packages, "
                "activation records, banks, settings, every other reader module and helper, game data and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "report_file": {"id": stream_id, "slots": 100},
    "console": "not run on a console; host checks only",
    "controls": "none: the CD music On runs each take their own reader or row; the map runs change only the "
                "standalone file; host checks show every other program's route, record and reader bytes unchanged",
}
text = read(os.path.join(E, "README.template.txt")).decode("ascii")
for key, value in {"@GUI@": GUI, "@OLD@": OLD_GUI, "@STD@": STD, "@M@": NEW["m"][1], "@V@": NEW["v"][1],
                   "@OLDV@": OLD_V, "@MAP@": mbuild,
                   "@MCRC@": NEW["m"][3].upper(), "@VCRC@": NEW["v"][3].upper(), "@MAPCRC@": mcrc.upper(),
                   "@MBYTES@": format(len(readers["m"][0]), ","), "@VBYTES@": format(len(readers["v"][0]), ","),
                   "@MAPBYTES@": format(len(mapdata), ","),
                   "@STDBYTES@": format(os.path.getsize(std_path), ","),
                   "@CBYTES@": format(kept["c"], ","), "@DBYTES@": format(kept["d"], ","),
                   "@FBYTES@": format(kept["f"], ","), "@GBYTES@": format(kept["g"], ","),
                   "@HBYTES@": format(kept["h"], ","), "@IBYTES@": format(kept["i"], ","),
                   "@JBYTES@": format(kept["j"], ","), "@LBYTES@": format(kept["l"], ","),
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
files.append(("KUI/apps/games/retail-native-standalone.kui", mapdata))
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
