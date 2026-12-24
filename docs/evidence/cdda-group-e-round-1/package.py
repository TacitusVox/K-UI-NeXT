#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble CD music group E round 1's manual-copy archive (docs/cdda-group-e-round-1-delivery.md): the new K-UI
2dd9a4d6d048 (KUI/boot.kui and KUI/runtime.kui, identical; kept here as kui-boot- and kui-runtime-2dd9a4d6d048.kui,
built by kui_build.sh), the CD music reader S5 713ffc33dbcf as an exact retained copy (its packaged file in
docs/evidence/cdda-s5-cached-route-bind), and a blank report file. Fix S5's package.py with this round's files. No
CONTROL folder: check 1 did not reproduce the installed K-UI's payload CRC32 C351A138, so there is no rebuilt pair to
go back to; the README has the owner back up the card's K-UI first. Nothing is rebuilt here. The CART lease title
reader (be05b52800ec) is retained on the card and is not in the archive.
usage: package.py OUTDIR STREAM_ID   (from the repository root)"""
import hashlib, json, os, struct, subprocess, sys, zipfile, datetime, zoneinfo
out, stream_id = sys.argv[1:3]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
EV = os.path.join(REPO, "docs/evidence")
GUI, GUI_SHA, GUI_CRC = "2dd9a4d6d048", "858a7a47ce78314599f2cc9a9e61655311b432f75e3ea6eb8e8bced2f42f0f69", "f6edacc3"
OLD_GUI = "67db511b7a9d"
GEN, GEN_SHA, GEN_CRC = "713ffc33dbcf", "74aeedcafe33e88598fbf294e4dd2081b4194f4d17e3ae1764236f8f4a15f369", "e9cbd75c"
CART, CART_SHA = "be05b52800ec", "7806f089a52463c7f5b97143196e2f6e9313c66e1c817aa34827def790c397f5"
C1, C2, REC = "c3acaac7", "4316cf64", "2dd9a4d6"
commit = subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip()
source = subprocess.check_output(["git", "-C", REPO, "rev-parse", GUI], text=True).strip()
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-groupE1-%s-%s-%s.zip" % (stamp, GUI, GEN)
os.makedirs(out, exist_ok=True)
def sha(data): return hashlib.sha256(data).hexdigest()
def read(path): return open(path, "rb").read()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
boot_path = os.path.join(E, "kui-boot-%s.kui" % GUI)
gui_path = os.path.join(E, "kui-runtime-%s.kui" % GUI)
gen_path = os.path.join(EV, "cdda-s5-cached-route-bind/retail-native-cdda-%s.kui" % GEN)
cart_path = os.path.join(EV, "cdda-early-sdk-cart-lease/retail-native-cdda-cart-%s.kui" % CART)
stream_path = os.path.join(out, "STREAM.TXT")
subprocess.check_call([sys.executable, os.path.join(REPO, "tools/toy_survey.py"), "blank", stream_path, "--slots", "100", "--id", stream_id])
boot, gui, gen, cart, stream = read(boot_path), read(gui_path), read(gen_path), read(cart_path), read(stream_path)
# The new K-UI: both files identical, the recorded SHA-256, build 2dd9a4d6d048 (the source commit's first 12 digits).
assert boot == gui and sha(gui) == GUI_SHA and source.startswith(GUI)
rg = runtime(gui_path)
assert rg["build"] == GUI and rg["crc32"] == GUI_CRC
assert b"Running K-UI 3.0 RC1 SD runtime build " + GUI.encode() in gui and b"layout rule D9 1" in gui
# The reader: S5's packaged file, retained byte for byte; the published word with bit 26 (zero tail).
assert sha(gen) == GEN_SHA and ("\nBUILD " + GEN).encode() in gen and sha(cart) == CART_SHA
def words(module, tag):
    at = module.index(tag)
    assert module.find(tag, at + 1) < 0, tag
    return struct.unpack_from("<8I", module, at)
assert words(gen, b"KUIXRL01")[3] == 0xff8003ff and words(gen, b"KUIXRL01")[3] & (1 << 26)
rq = runtime(gen_path)
assert rq["build"] == GEN and rq["crc32"] == GEN_CRC
gui_recipe = ("build ID %s = the source commit %s (the reader-inputs record on commits %s and %s), built in a clean "
              "worktree by docs/evidence/cdda-group-e-round-1/kui_build.sh: tools/build_distribution_gui.sh "
              "--candidate's make line with BUILD_ID and KUI_CLEAN_HEAD set to it (KUI_NATIVE_ENTRY_ROOT on by "
              "Makefile.dc's GUI_ENTRY_ROOT ?= 1), tools/runtime_package.py build; boot.kui a copy of runtime.kui"
              % (GUI, source, C1, C2))
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music: group E round 1, Re-Volt: K-UI's layout rule D9 (the entry root) and Re-Volt's three zero-tail "
             "start rows (PAL, US, J), K-UI only (docs/cdda-group-e-round-1-spec.md; "
             "docs/cdda-group-e-round-1-delivery.md)",
    "source_commit": source,
    "source_commits": "%s (commit 1: layout rule D9 under KUI_NATIVE_ENTRY_ROOT, with host tests), %s (commit 2: "
                      "Re-Volt's three zero-tail rows, with a host test), %s (the reader-inputs record); on Main "
                      "187cea66 (remote Main at packaging)" % (C1, C2, REC),
    "packaged_at": commit,
    "decisions": "the coordinator: \"Port Re-Volt first\"; the build and package of "
                 "docs/cdda-group-e-round-1-spec.md on Main 187cea66 with the CD music reader S5 713ffc33dbcf; "
                 "one control (Dave Mirra Freestyle BMX PAL); one launch per game; the independent read found no "
                 "defects",
    "gui": {"build": GUI, "replaced": True,
            "status": "changed: K-UI %s replaces the installed K-UI %s" % (GUI, OLD_GUI),
            "check_gui_lines": "python3 tools/check_gui_lines.py at %s: PASS (every active line contained)" % GUI},
    "changed": [
        {"path": "KUI/boot.kui", "bytes": len(boot), "sha256": sha(boot), "runtime": rg,
         "status": "changed: K-UI %s; identical to KUI/runtime.kui" % GUI, "recipe": gui_recipe},
        {"path": "KUI/runtime.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
         "status": "changed: K-UI %s; identical to KUI/boot.kui" % GUI, "recipe": gui_recipe},
        {"path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream), "sha256": sha(stream),
         "status": "replaced: a new blank report file of this round, 100 slots, ID %s; a report file, not software"
                   % stream_id},
    ],
    "retained_exact_copies": [
        {"path": "KUI/apps/games/retail-native-cdda.kui", "bytes": len(gen), "sha256": sha(gen), "runtime": rq,
         "status": "retained: the CD music reader %s (fix S5, accepted 15 December), an exact copy of its packaged "
                   "file (docs/evidence/cdda-s5-cached-route-bind/retail-native-cdda-%s.kui), so that the pair is "
                   "complete; copying it over the same file changes nothing" % (GEN, GEN)},
    ],
    "control": [],
    "retained": {
        "KUI/apps/games/retail-native-cdda-cart.kui": "the CART lease title reader %s (%d bytes, SHA-256 %s), on the card "
            "since the CART lease round; not in this archive and not touched" % (CART, len(cart), CART_SHA),
        "everything else": "every other reader, adapter and helper under KUI/apps, the Windows CE and Smash Pack modules, "
                           "banks and their selection records, settings, virtual VMU cards, saves and the games",
    },
    "excluded": "a CONTROL K-UI (check 1 rebuilt the installed K-UI %s's recipe to payload CRC32 743C86AB, not its "
                "C351A138, so no exact pair exists to go back to; the README has the owner back up the card's K-UI "
                "first), updater packages, activation records, banks, settings, every other reader module and "
                "helper, game data and user data" % OLD_GUI,
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "report_file": {"id": stream_id, "slots": 100},
    "console": "not run on a console",
    "runs": "Background loading New (X), CD music On, Virtual VMU Off; on reader %s, one launch each, the discs at "
            "hand: R1 Re-Volt (PAL, T8107D-50, 73EB47AF); R2 Re-Volt (US, T-8109N, 070F7850); R3 Re-Volt (J, "
            "T-8101M, 778C5BF7); C1 Dave Mirra Freestyle BMX (PAL, T8120D-50, 94735121), the control; the report "
            "gesture at the end of each run; bring back KUI/SURVEY/STREAM.TXT and "
            "KUI/apps/games/launch-timing.txt" % GEN,
    "controls": "C1 Dave Mirra Freestyle BMX PAL, the one control; its reason is in README.txt",
}
text = read(os.path.join(E, "README.template.txt")).decode("ascii")
for key, value in {"@GUI@": GUI, "@GEN@": GEN, "@GENCRC@": rq["crc32"].upper(), "@GENBYTES@": format(len(gen), ","),
                   "@GUIBYTES@": format(len(gui), ","), "@GUICRC@": rg["crc32"].upper(),
                   "@CART@": CART, "@STREAMBYTES@": format(len(stream), ","), "@STREAMID@": stream_id}.items():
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
         ("KUI/apps/games/retail-native-cdda.kui", gen), ("KUI/SURVEY/STREAM.TXT", stream)]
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
