#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the merge of the three A+B R3 trial readers (docs/cdda-r3-merge-spec.md) as a manual-copy archive:
K-UI a95d29752500 (KUI/boot.kui and KUI/runtime.kui, identical; kept here as kui-boot- and
kui-runtime-a95d29752500.kui, built by ../cdda-group-e-round-1/kui_build.sh), the merged standard CD music reader
78b9fec622e6 at retail-native-cdda.kui, the Expendable reader 1ad3ccc4bb61 (rebuilt from this tree, byte for byte
the delivered compact trial reader) at retail-native-cdda-exp.kui, and a blank report file. The CART reader stays.
usage: package.py OUTDIR STREAM_ID   (from the repository root)"""
import hashlib, json, os, struct, subprocess, sys, zipfile, datetime, zoneinfo
out, stream_id = sys.argv[1:3]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
EV = os.path.join(REPO, "docs/evidence")
GUI, GUI_SHA, GUI_CRC = "a95d29752500", "1265e22a075fe1b5b02a9addb5fdfc802bf06472e120f01e2ad0deaf7a10773f", "c634826a"
OLD_GUI = "05328bcd4355"
STD, STD_SHA, STD_CRC, STD_WORD = "78b9fec622e6", "3d55f24fea397bf61829ac41559373767ed1a0f2e7c14fe276e6440cfcf84ec4", "cba66e0a", 0xffa407ff
EXP, EXP_SHA, EXP_CRC, EXP_WORD = "1ad3ccc4bb61", "4d968122785d7e9dcb1dbb3bc36e2e8c4fb03e208448e55360f0b9471ec53c36", "87521bd2", 0xffa803ff
GEN = "d485bb93f67b"
CART = "be05b52800ec"
SRC = {"reader": "78b9fec6", "witness": "0ac24002", "route": "d2f05a9b", "pin": "a95d2975"}
E1B = ("TOY_CDDA_SHARE TOY_PORT_SPLIT TOY_EARLY_SDK TOY_PD107 TOY_PD107_RAM_END TOY_ZERO_TAIL TOY_HEAP_CALL "
       "TOY_EARLY_P2_FORM2 TOY_LATE_ROUTE TOY_DISC_CHECK_PASS TOY_ZERO_TAIL_CACHED TOY_ROUTE_BIND_CACHED "
       "TOY_EARLY_P2_FORM3, all 1")
commit = subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip()
source = subprocess.check_output(["git", "-C", REPO, "rev-parse", GUI], text=True).strip()
reader_source = subprocess.check_output(["git", "-C", REPO, "rev-parse", SRC["reader"]], text=True).strip()
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-R3-merge-%s-%s.zip" % (stamp, GUI)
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
std_path = os.path.join(E, "retail-native-cdda-%s.kui" % STD)
exp_path = os.path.join(E, "retail-native-cdda-exp-%s.kui" % EXP)
stream_path = os.path.join(out, "STREAM.TXT")
subprocess.check_call([sys.executable, os.path.join(REPO, "tools/toy_survey.py"), "blank", stream_path, "--slots", "100", "--id", stream_id])
boot, gui, std, exp, stream = read(boot_path), read(gui_path), read(std_path), read(exp_path), read(stream_path)
# K-UI: both files identical, the recorded SHA-256, build = the source commit's first 12 digits.
assert boot == gui and sha(gui) == GUI_SHA and source.startswith(GUI)
rg = runtime(gui_path)
assert rg["build"] == GUI and rg["crc32"] == GUI_CRC
assert b"Running K-UI 3.0 RC1 SD runtime build " + GUI.encode() in gui
assert b"does not fit; freeing the menu music" in gui
assert b"Expendable reader missing or unreadable" in gui and b"A+B R3" not in gui
# Readers: the recorded bytes, label = the reader commit's first 12 digits, published words.
rs, rx = runtime(std_path), runtime(exp_path)
assert sha(std) == STD_SHA and rs["build"] == STD and rs["crc32"] == STD_CRC and word(std) == STD_WORD
assert reader_source.startswith(STD)
assert sha(exp) == EXP_SHA and rx["build"] == EXP and rx["crc32"] == EXP_CRC and word(exp) == EXP_WORD
# The Expendable reader is byte for byte the compact trial reader delivered with K-UI 85eb1c0e71b1.
assert exp == read(os.path.join(EV, "cdda-ab-r3-port/retail-native-cdda-exp3-%s.kui" % EXP))
# K-UI's Expendable route binds this build, size and CRC (src/apps/games_retail.c).
retail = read(os.path.join(REPO, "src/apps/games_retail.c")).decode()
assert '!strcmp(package->info.build,"%s")' % EXP in retail
gui_recipe = ("build ID %s = the source commit %s (K-UI %s plus the merge: the reader switches %s, the relay pin %s, "
              "CD music routed by reader instead of by trial file %s, the reader-inputs record %s), built in a clean "
              "worktree by docs/evidence/cdda-group-e-round-1/kui_build.sh: tools/build_distribution_gui.sh "
              "--candidate's make line with BUILD_ID and KUI_CLEAN_HEAD set to it, tools/runtime_package.py build; "
              "boot.kui a copy of runtime.kui" % (GUI, source, OLD_GUI, SRC["reader"], SRC["witness"], SRC["route"], SRC["pin"]))
std_recipe = ("build label %s = the reader commit %s, built in a clean worktree with "
              "docs/evidence/cdda-stream-ports-round-1/build.sh, the E1b line (%s) plus TOY_EXIT_J=1 TOY_R3_ROWS=1; "
              "published word 0x%08X" % (STD, reader_source, E1B, STD_WORD))
exp_recipe = ("build label %s, built at %s with the same build.sh, the E1b line plus TOY_DIRECT_TAIL=1 TOY_CART_LEASE=1 "
              "TOY_EXP_LEASE=1; byte for byte the compact trial reader (cdda-r3/A-compact) delivered as "
              "retail-native-cdda-exp3.kui; published word 0x%08X" % (EXP, reader_source, EXP_WORD))
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music: the three A+B R3 trial readers merged into the maintained readers (docs/cdda-r3-merge-spec.md)",
    "source_commit": source,
    "source_commits": "%s (reader switches), %s (relay pin), %s (K-UI route by reader), %s (reader-inputs record)"
                      % (SRC["reader"], SRC["witness"], SRC["route"], SRC["pin"]),
    "packaged_at": commit,
    "decisions": "the owner, 19 December: spec and build the merge of the three R3 trial readers into one maintained reader",
    "gui": {"build": GUI, "replaced": True,
            "status": "changed: K-UI %s replaces K-UI %s" % (GUI, OLD_GUI),
            "check_gui_lines": "python3 tools/check_gui_lines.py at %s: PASS (every active line contained)" % GUI},
    "changed": [
        {"path": "KUI/boot.kui", "bytes": len(boot), "sha256": sha(boot), "runtime": rg,
         "status": "changed: K-UI %s; identical to KUI/runtime.kui" % GUI, "recipe": gui_recipe},
        {"path": "KUI/runtime.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
         "status": "changed: K-UI %s; identical to KUI/boot.kui" % GUI, "recipe": gui_recipe},
        {"path": "KUI/apps/games/retail-native-cdda.kui", "bytes": len(std), "sha256": sha(std), "runtime": rs,
         "status": "changed: the CD music reader %s replaces %s" % (STD, GEN), "recipe": std_recipe},
        {"path": "KUI/apps/games/retail-native-cdda-exp.kui", "bytes": len(exp), "sha256": sha(exp), "runtime": rx,
         "status": "added: the Expendable reader %s at the path K-UI %s routes to (the same bytes as "
                   "retail-native-cdda-exp3.kui)" % (EXP, GUI), "recipe": exp_recipe},
        {"path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream), "sha256": sha(stream),
         "status": "replaced: a new blank report file of this round, 100 slots, ID %s; a report file, not software"
                   % stream_id},
    ],
    "retained_exact_copies": [],
    "control": [],
    "retained": {
        "KUI/apps/games/retail-native-cdda-cart.kui": "the CART lease title reader %s; not in this archive and not "
            "touched" % CART,
        "KUI/apps/games/retail-native-cdda-a3.kui, -b3.kui, -exp3.kui": "the R3 trial readers; K-UI %s does not read "
            "them; kept on the card until this round is accepted, for the way back to K-UI %s" % (GUI, OLD_GUI),
        "everything else": "every other reader, adapter and helper under KUI/apps, the Windows CE and Smash Pack modules, "
                           "banks and their selection records, settings, virtual VMU cards, saves and the games",
    },
    "excluded": "a CONTROL K-UI (the owner keeps a backup of the card's K-UI and reader), updater packages, activation "
                "records, banks, settings, every other reader module and helper, game data and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "report_file": {"id": stream_id, "slots": 100},
    "console": "not run on a console; host checks only",
    "runs": "Background loading New (X), CD music On, RAM patches Off, Virtual VMU Off; one launch each: 1 Marionette "
            "Handler 2 (J, T2204M, 0C19FAEA); 2 UEFA Dream Soccer (EU, MK-5109505, 8F9E3F5F); 3 Rush 2049 (EU beta, "
            "9D-0800-50, 4567201C); 4 Expendable (US, T15104N, 593BB9E7); C Re-Volt (US, T-8109N, 070F7850), the "
            "control; bring back KUI/SURVEY/STREAM.TXT and KUI/apps/games/launch-timing.txt",
    "controls": "C Re-Volt US, the one control; its reason is in README.txt",
}
text = read(os.path.join(E, "README.template.txt")).decode("ascii")
for key, value in {"@GUI@": GUI, "@OLD@": OLD_GUI, "@GEN@": GEN, "@CART@": CART, "@STD@": STD, "@EXP@": EXP,
                   "@GUIBYTES@": format(len(gui), ","), "@GUICRC@": rg["crc32"].upper(),
                   "@STDBYTES@": format(len(std), ","), "@STDCRC@": rs["crc32"].upper(),
                   "@EXPBYTES@": format(len(exp), ","), "@EXPCRC@": rx["crc32"].upper(),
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
files = [("README.txt", readme), ("INVENTORY.json", inv),
         ("KUI/boot.kui", boot), ("KUI/runtime.kui", gui),
         ("KUI/apps/games/retail-native-cdda.kui", std), ("KUI/apps/games/retail-native-cdda-exp.kui", exp),
         ("KUI/SURVEY/STREAM.TXT", stream)]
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
                  "std": {"bytes": len(std), "sha256": sha(std), **rs},
                  "exp": {"bytes": len(exp), "sha256": sha(exp), **rx},
                  "stream": {"bytes": len(stream), "sha256": sha(stream), "id": stream_id}}, indent=1))
