#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the port of CD music group E round 1b (Re-Volt) onto Main 187cea66 as a manual-copy archive
(docs/cdda-group-e-round-1b-port.md): the new K-UI fc488c22a2ff (KUI/boot.kui and KUI/runtime.kui, identical; kept
here as kui-boot- and kui-runtime-fc488c22a2ff.kui, built by ../cdda-group-e-round-1/kui_build.sh), the CD music
reader d485bb93f67b (S5 plus bit 21; built from this tree with that label, byte for byte the reader ChatGPT built and
the owner ran, kept here as retail-native-cdda-d485bb93f67b.kui), a blank report file, and a CONTROL folder with S5
713ffc33dbcf to put the reader back. No CONTROL K-UI: the owner keeps a backup of the card's K-UI. The CART lease
title reader (be05b52800ec) is retained on the card and is not in the archive.
usage: package.py OUTDIR STREAM_ID   (from the repository root)"""
import hashlib, json, os, struct, subprocess, sys, zipfile, datetime, zoneinfo
out, stream_id = sys.argv[1:3]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
EV = os.path.join(REPO, "docs/evidence")
GUI, GUI_SHA, GUI_CRC = "fc488c22a2ff", "f50a7a64121ed12adca7e28dc1c92734fd23938b914a61f1f2172c3095b5d887", "5daa3618"
OLD_GUI = "2dd9a4d6d048"
S5, S5_SHA, S5_CRC = "713ffc33dbcf", "74aeedcafe33e88598fbf294e4dd2081b4194f4d17e3ae1764236f8f4a15f369", "e9cbd75c"
GEN, GEN_SHA, GEN_CRC = "d485bb93f67b", "a721a646df472e3daa0389ee377ec371e608a8f11cc00f635e667b8d252551a2", "74721b53"
CART, CART_SHA = "be05b52800ec", "7806f089a52463c7f5b97143196e2f6e9313c66e1c817aa34827def790c397f5"
C1, C2, FIX, REC = "c3acaac7", "4316cf64", "60c364b3", "fc488c22"
commit = subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip()
source = subprocess.check_output(["git", "-C", REPO, "rev-parse", GUI], text=True).strip()
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-groupE1b-port-%s-%s-%s.zip" % (stamp, GUI, GEN)
os.makedirs(out, exist_ok=True)
def sha(data): return hashlib.sha256(data).hexdigest()
def read(path): return open(path, "rb").read()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
boot_path = os.path.join(E, "kui-boot-%s.kui" % GUI)
gui_path = os.path.join(E, "kui-runtime-%s.kui" % GUI)
gen_path = os.path.join(E, "retail-native-cdda-%s.kui" % GEN)
s5_path = os.path.join(EV, "cdda-s5-cached-route-bind/retail-native-cdda-%s.kui" % S5)
cart_path = os.path.join(EV, "cdda-early-sdk-cart-lease/retail-native-cdda-cart-%s.kui" % CART)
stream_path = os.path.join(out, "STREAM.TXT")
subprocess.check_call([sys.executable, os.path.join(REPO, "tools/toy_survey.py"), "blank", stream_path, "--slots", "100", "--id", stream_id])
boot, gui, gen, cart, stream, s5 = read(boot_path), read(gui_path), read(gen_path), read(cart_path), read(stream_path), read(s5_path)
# The new K-UI: both files identical, the recorded SHA-256, build fc488c22a2ff (the source commit's first 12 digits).
assert boot == gui and sha(gui) == GUI_SHA and source.startswith(GUI)
rg = runtime(gui_path)
assert rg["build"] == GUI and rg["crc32"] == GUI_CRC
assert b"Running K-UI 3.0 RC1 SD runtime build " + GUI.encode() in gui and b"layout rule D9 1" in gui and b"separate heap and controller startup calls" in gui
# The reader: S5 plus bit 21 (split start-up), its published word 0xFFA003FF; S5 for the CONTROL folder.
assert sha(gen) == GEN_SHA and ("\nBUILD " + GEN).encode() in gen and sha(cart) == CART_SHA and sha(s5) == S5_SHA
def words(module, tag):
    at = module.index(tag)
    assert module.find(tag, at + 1) < 0, tag
    return struct.unpack_from("<8I", module, at)
assert words(gen, b"KUIXRL01")[3] == 0xffa003ff and words(s5, b"KUIXRL01")[3] == 0xff8003ff
rq = runtime(gen_path)
assert rq["build"] == GEN and rq["crc32"] == GEN_CRC
rs = runtime(s5_path)
assert rs["build"] == S5 and rs["crc32"] == S5_CRC
gui_recipe = ("build ID %s = the source commit %s (round 1's D9 on %s and %s, the ported round 1b fix %s, the "
              "reader-inputs record %s), built in a clean worktree by docs/evidence/cdda-group-e-round-1/kui_build.sh: "
              "tools/build_distribution_gui.sh --candidate's make line with BUILD_ID and KUI_CLEAN_HEAD set to it "
              "(KUI_NATIVE_ENTRY_ROOT and KUI_NATIVE_EARLY_P2_FORM3 on by Makefile.dc's defaults), "
              "tools/runtime_package.py build; boot.kui a copy of runtime.kui" % (GUI, source, C1, C2, FIX, REC))
gen_recipe = ("build label %s, the source commit ChatGPT built and the owner ran on the console (15 December, "
              "Re-Volt PAL, US and J); rebuilt here from %s with docs/evidence/cdda-stream-ports-round-1/build.sh, "
              "S5's switches plus TOY_EARLY_P2_FORM3=1 and that label, and byte for byte the same file" % (GEN, source))
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music: group E round 1b ported, Re-Volt: ChatGPT's split start-up fix (reader bit 21, K-UI's third "
             "family 3 form, stale family 2 records refused) on round 1's K-UI (docs/cdda-group-e-round-1b-port.md)",
    "source_commit": source,
    "source_commits": "%s and %s (round 1: layout rule D9 and Re-Volt's rows), %s (round 1b's fix a4813ce3, applied "
                      "unchanged), %s (the reader-inputs record); on Main 187cea66" % (C1, C2, FIX, REC),
    "packaged_at": commit,
    "decisions": "the owner, 18 December: import ChatGPT's hardware-tested round 1b (d485bb93f67b), compare, "
                 "preserve newer Main, and do not spend another console round rediscovering the fix",
    "gui": {"build": GUI, "replaced": True,
            "status": "changed: K-UI %s replaces round 1's K-UI %s" % (GUI, OLD_GUI),
            "check_gui_lines": "python3 tools/check_gui_lines.py at %s: PASS (every active line contained)" % GUI},
    "changed": [
        {"path": "KUI/boot.kui", "bytes": len(boot), "sha256": sha(boot), "runtime": rg,
         "status": "changed: K-UI %s; identical to KUI/runtime.kui" % GUI, "recipe": gui_recipe},
        {"path": "KUI/runtime.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
         "status": "changed: K-UI %s; identical to KUI/boot.kui" % GUI, "recipe": gui_recipe},
        {"path": "KUI/apps/games/retail-native-cdda.kui", "bytes": len(gen), "sha256": sha(gen), "runtime": rq,
         "status": "changed: the CD music reader %s (S5 plus bit 21) replaces S5 %s" % (GEN, S5), "recipe": gen_recipe},
        {"path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream), "sha256": sha(stream),
         "status": "replaced: a new blank report file of this round, 100 slots, ID %s; a report file, not software"
                   % stream_id},
    ],
    "retained_exact_copies": [],
    "control": [
        {"path": "CONTROL/KUI/apps/games/retail-native-cdda.kui", "bytes": len(s5), "sha256": sha(s5), "runtime": rs,
         "status": "the way back for the reader: S5 %s, an exact copy of its packaged file" % S5},
    ],
    "retained": {
        "KUI/apps/games/retail-native-cdda-cart.kui": "the CART lease title reader %s (%d bytes, SHA-256 %s), on the card "
            "since the CART lease round; not in this archive and not touched" % (CART, len(cart), CART_SHA),
        "everything else": "every other reader, adapter and helper under KUI/apps, the Windows CE and Smash Pack modules, "
                           "banks and their selection records, settings, virtual VMU cards, saves and the games",
    },
    "excluded": "a CONTROL K-UI (the owner keeps a backup of the card's K-UI), updater packages, activation records, "
                "banks, settings, every other reader module and helper, game data and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "report_file": {"id": stream_id, "slots": 100},
    "console": "not run on a console; the reader's exact bytes and the three Re-Volt launch records match the build "
               "the owner ran on 15 December",
    "runs": "Background loading New (X), CD music On, Virtual VMU Off; one launch each: R1 Re-Volt (PAL, T8107D-50, "
            "73EB47AF); R2 Re-Volt (US, T-8109N, 070F7850); R3 Re-Volt (J, T-8101M, 778C5BF7); C1 Dave Mirra "
            "Freestyle BMX (PAL, T8120D-50, 94735121), the control; the report gesture at the end of each run; bring "
            "back KUI/SURVEY/STREAM.TXT and KUI/apps/games/launch-timing.txt",
    "controls": "C1 Dave Mirra Freestyle BMX PAL, the one control; its reason is in README.txt",
}
text = read(os.path.join(E, "README.template.txt")).decode("ascii")
for key, value in {"@GUI@": GUI, "@GEN@": GEN, "@GENCRC@": rq["crc32"].upper(), "@GENBYTES@": format(len(gen), ","),
                   "@GUIBYTES@": format(len(gui), ","), "@GUICRC@": rg["crc32"].upper(),
                   "@CART@": CART, "@S5@": S5, "@STREAMBYTES@": format(len(stream), ","), "@STREAMID@": stream_id}.items():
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
         ("KUI/apps/games/retail-native-cdda.kui", gen), ("KUI/SURVEY/STREAM.TXT", stream),
         ("CONTROL/KUI/apps/games/retail-native-cdda.kui", s5)]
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
                  "cd_music_reader": {"bytes": len(gen), "sha256": sha(gen), **rq},
                  "stream": {"bytes": len(stream), "sha256": sha(stream), "id": stream_id}}, indent=1))
