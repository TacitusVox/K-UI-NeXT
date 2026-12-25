#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble pd 1.07 round 4's manual-copy archive (docs/cdda-early-sdk-pd107-round-4-delivery.md): the new K-UI
(boot.kui and runtime.kui, identical, from this folder's gui.sh, kept here), a blank report file, and CONTROL/: the
accepted K-UI on the owner's card today (98e7183e1f40, from docs/evidence/cdda-early-sdk-pd107-round-3). Round 3's
package.py without a reader: the CD music reader 36dda6dc085a stays on the card, unchanged (check 2), and the
CART lease title reader be05b52800ec too. Nothing is rebuilt here.
usage: package.py OUTDIR STREAM_ID GUI_BUILD   (from the repository root)"""
import hashlib, json, os, struct, subprocess, sys, zipfile, datetime, zoneinfo
out, stream_id, GUI = sys.argv[1:4]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
EV = os.path.join(REPO, "docs/evidence")
CGUI, GEN = "98e7183e1f40", "36dda6dc085a"
CART, CART_SHA = "be05b52800ec", "7806f089a52463c7f5b97143196e2f6e9313c66e1c817aa34827def790c397f5"
GEN_SHA = "9aab6ad6e7f6b7bed3bfc14f0346e230ead640aeb206276d9d7860976b6115d1"
CGUI_SHA = "b4fb080b24685837ded06f5a7c6516e7caa8cdfb84d1b7b904130b6bca41f3bd"
gui_src = subprocess.check_output(["git", "-C", REPO, "rev-parse", GUI], text=True).strip()
commit = subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip()
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-pd107r4-%s-%s.zip" % (stamp, GUI)
os.makedirs(out, exist_ok=True)
def sha(data): return hashlib.sha256(data).hexdigest()
def read(path): return open(path, "rb").read()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
gui_path = os.path.join(E, "kui-runtime-%s.kui" % GUI)
boot_path = os.path.join(E, "kui-boot-%s.kui" % GUI)
cgui_path = os.path.join(EV, "cdda-early-sdk-pd107-round-3/kui-runtime-%s.kui" % CGUI)
cboot_path = os.path.join(EV, "cdda-early-sdk-pd107-round-3/kui-boot-%s.kui" % CGUI)
gen_path = os.path.join(EV, "cdda-early-sdk-pd107-round-3/retail-native-cdda-%s.kui" % GEN)
cart_path = os.path.join(EV, "cdda-early-sdk-cart-lease/retail-native-cdda-cart-%s.kui" % CART)
stream_path = os.path.join(out, "STREAM.TXT")
subprocess.check_call([sys.executable, os.path.join(REPO, "tools/toy_survey.py"), "blank", stream_path, "--slots", "100", "--id", stream_id])
gui, boot, stream = read(gui_path), read(boot_path), read(stream_path)
cgui, cboot, gen, cart = read(cgui_path), read(cboot_path), read(gen_path), read(cart_path)
assert gui == boot and cgui == cboot and gui != cgui and sha(cgui) == CGUI_SHA
assert sha(gen) == GEN_SHA and ("\nBUILD " + GEN).encode() in gen and sha(cart) == CART_SHA
def words(module, tag):
    at = module.index(tag)
    assert module.find(tag, at + 1) < 0, tag
    return struct.unpack_from("<8I", module, at)
# The retained reader K-UI admits: the 0x47000 lease, the published word 0xF80003FF.
assert words(gen, b"KDR1DUAL")[6:] == (0x47000, 0) and words(gen, b"KUIXRL01")[3] == 0xf80003ff
# K-UI: its build; the CART title route kept; the pd 1.07 lines; the new wrapper line (not in the control).
assert GUI.encode() in gui
for text in (b"retail-native-cdda-cart.kui", b"CART lease route 1", b"CART lease reader", b"controller pd 1.07",
             b"ends 32 bytes past main RAM (1.01's last unit)", b"start-up call through a wrapper", b"layout rule D2"):
    assert text in gui, text
assert b"start-up call through a wrapper" not in cgui
rg, rcg, rq = runtime(gui_path), runtime(cgui_path), runtime(gen_path)
assert rg["build"] == GUI and rcg["build"] == CGUI and rq["build"] == GEN
gui_recipe = ("build %s (source %s): docs/gui-lines.md, Building the owner's K-UI: tools/build_distribution_gui.sh "
              "--candidate, then tools/runtime_package.py build --build-id %s, in a clean worktree at that commit "
              "(docs/evidence/cdda-early-sdk-pd107-round-4/gui.sh)" % (GUI, gui_src, GUI))
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music: pd 1.07 round 4, Godzilla Generations (J) and Monaco Grand Prix Racing Simulation 2 (J) "
             "(docs/cdda-early-sdk-pd107-round-4-spec.md; docs/cdda-early-sdk-pd107-round-4-delivery.md)",
    "source_commit": gui_src,
    "source_commits": "11f7e07a (K-UI: syMalloc 1.01's start-up call through the wrapper form, Godzilla), "
                      "@C2@ (K-UI: layout rule D2 for the pd 1.07 layout and Monaco's start-up row), "
                      "%s (the reader-inputs record)" % gui_src[:8],
    "packaged_at": commit,
    "decisions": "the owner accepted pd 1.07 round 3 (K-UI 98e7183e1f40, reader 36dda6dc085a) and asked for this round "
                 "as docs/cdda-early-sdk-pd107-round-4-spec.md writes it",
    "gui": {"build": GUI, "replaced": True, "recipe": gui_recipe,
            "lines": "python3 tools/check_gui_lines.py: PASS at %s (outputs/gui/check-gui-lines.log)" % GUI},
    "changed": [
        {"path": "KUI/boot.kui", "bytes": len(boot), "sha256": sha(boot), "runtime": rg,
         "status": "replaced: K-UI %s, identical to KUI/runtime.kui. Against %s: K-UI admits Godzilla Generations (J), "
                   "whose syMalloc 1.01 start-up call goes through a wrapper, and Monaco Grand Prix Racing Simulation 2 "
                   "(J), by layout rule D2 for the pd 1.07 layout and a reviewed start-up row, with CD music On, "
                   "Background loading New and Virtual VMU Off; every other route unchanged, the CART title route "
                   "included" % (GUI, CGUI)},
        {"path": "KUI/runtime.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
         "status": "replaced: K-UI %s, identical to KUI/boot.kui" % GUI},
        {"path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream), "sha256": sha(stream),
         "status": "replaced: a new blank report file of this round, 100 slots, ID %s; a report file, not software" % stream_id},
    ],
    "control": [
        {"path": "CONTROL/KUI/boot.kui", "bytes": len(cboot), "sha256": sha(cboot), "runtime": rcg,
         "status": "not copied unless going back: K-UI %s, accepted and on the card today, identical to "
                   "CONTROL/KUI/runtime.kui" % CGUI},
        {"path": "CONTROL/KUI/runtime.kui", "bytes": len(cgui), "sha256": sha(cgui), "runtime": rcg,
         "status": "not copied unless going back: K-UI %s" % CGUI},
    ],
    "retained": {
        "KUI/apps/games/retail-native-cdda.kui": "the CD music reader %s (%d bytes, SHA-256 %s, payload CRC32 %s), on the "
            "card since round 3; not in this archive and not touched. Rebuilt at each of this round's commits by its "
            "own recipe, it gives these bytes (check 2); the new K-UI's production admission ran on them "
            "(outputs/gui/route-packaged.log)" % (GEN, len(gen), GEN_SHA, rq["crc32"].upper()),
        "KUI/apps/games/retail-native-cdda-cart.kui": "the CART lease title reader %s (%d bytes, SHA-256 %s), on the card "
            "since the CART lease round; not in this archive and not touched. The new K-UI keeps its title route, "
            "and its production admission ran on these exact bytes (outputs/gui/route-packaged.log)" % (CART, len(cart), CART_SHA),
        "everything else": "every other reader, adapter and helper under KUI/apps, the Windows CE and Smash Pack modules, "
                           "banks and their selection records, settings, virtual VMU cards, saves and the games",
    },
    "excluded": "updater packages, activation records, banks, settings, every reader module and helper, game data and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "report_file": {"id": stream_id, "slots": 100},
    "console": "not run on a console",
    "controls": "none: the change reaches only the two named programs; host checks show every other program's route, "
                "record and reader bytes unchanged (AGENTS.md, 13 December 2026; README.txt)",
}
c2 = os.environ.get("C2_COMMIT", "")
assert len(c2) >= 8
inventory["source_commits"] = inventory["source_commits"].replace("@C2@", c2[:8])
text = read(os.path.join(E, "README.template.txt")).decode("ascii")
for key, value in {"@GUI@": GUI, "@GUIBYTES@": format(len(gui), ","), "@GUICRC@": rg["crc32"].upper(),
                   "@GEN@": GEN, "@CGUI@": CGUI, "@CGUIBYTES@": format(len(cgui), ","), "@CGUICRC@": rcg["crc32"].upper(),
                   "@CART@": CART, "@STREAMBYTES@": format(len(stream), ","), "@STREAMID@": stream_id}.items():
    assert key in text, key
    text = text.replace(key, value)
assert "@" not in text
assert all(len(l) <= 72 for l in text.splitlines()), [l for l in text.splitlines() if len(l) > 72]
readme = text.encode("ascii")
inv = (json.dumps(inventory, indent=2) + "\n").encode("ascii")
files = [("README.txt", readme), ("INVENTORY.json", inv),
         ("KUI/boot.kui", boot), ("KUI/runtime.kui", gui), ("KUI/SURVEY/STREAM.TXT", stream),
         ("CONTROL/KUI/boot.kui", cboot), ("CONTROL/KUI/runtime.kui", cgui)]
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
z = read(zpath)
print(name, len(z), sha(z))
print(json.dumps({"gui": {"bytes": len(gui), "sha256": sha(gui), **rg},
                  "control_gui": {"bytes": len(cgui), "sha256": sha(cgui), **rcg},
                  "retained_reader": {"bytes": len(gen), "sha256": sha(gen), **rq},
                  "stream": {"bytes": len(stream), "sha256": sha(stream), "id": stream_id}}, indent=1))
